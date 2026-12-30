#include "mp4.h"
#include "src/system/decode/growfile.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h> // strcasecmp, for the freeform tag names
#include <unistd.h>

// See mp4.h for why this exists and why the big tables stay in the file.

#define FOURCC(a, b, c, d) (((uint32_t)(a) << 24) | ((uint32_t)(b) << 16) | ((uint32_t)(c) << 8) | (uint32_t)(d))

#define MAX_TRACKS 8
#define MAX_CHAPTERS 2000
#define MAX_RUNS 200000	   // ceiling on stsc/stts entries held in memory
#define SIZE_WINDOW 1024   // sample sizes cached at a time
#define MAX_SMALL_BOX (4 * 1024 * 1024)
#define MAX_DEPTH 12
#define MAX_FREEFORM 8

struct chunk_run {
	uint32_t first_chunk; // 1-based, as the file writes it
	uint32_t samples_per_chunk;
};

struct time_run {
	uint32_t count;
	uint32_t delta;
};

typedef struct {
	uint32_t id;
	uint32_t handler;
	uint16_t volume; // tkhd 8.8 fixed point; 0x0100 is unity
	bool has_volume;
	uint32_t timescale;
	uint64_t duration;
	uint32_t sample_count;

	// The first edit of the edit list: where the presentation starts in the
	// media (in `timescale`) and how long it runs (in the movie's timescale).
	bool has_edit;
	int64_t edit_media_time;
	uint64_t edit_duration;

	// sample sizes: either one number for all of them, or a table left in the
	// file at `size_table_off` with `size_field_bits` bits per entry.
	uint32_t uniform_size;
	uint64_t size_table_off;
	int size_field_bits;

	// chunk offsets, likewise left in the file
	uint64_t chunk_table_off;
	uint32_t chunk_count;
	bool chunk_64;

	struct chunk_run *stsc;
	uint32_t stsc_count;
	struct time_run *stts;
	uint32_t stts_count;

	// For AAC this is the esds AudioSpecificConfig, for ALAC the
	// ALACSpecificConfig of the `alac` box. Both are what the decoder must know
	// before the first frame, so they share one field: the reader already knows
	// which it is, from the codec.
	unsigned char asc[64];
	int asc_len;
	uint32_t sr;
	uint32_t ch;
	mp4_codec_t codec;

	// The declared bitrate, in bits per second, as the esds
	// DecoderConfigDescriptor states it. Zero when the file does not say, which
	// is legal: many encoders leave the field at 0.
	//
	// Used for the now-playing display: AAC has no bit depth of its own, and
	// showing "16/44.1" under a 96 kbps track describes the PCM leaving the
	// decoder, not what is being heard.
	uint32_t avg_bitrate;
	uint32_t max_bitrate;

	uint32_t trex_default_duration;
	uint32_t trex_default_size;

	uint32_t chap_id; // the text track this one takes its chapters from
} track_t;

typedef struct {
	uint64_t first_offset; // file offset of sample 0 in this fragment
	uint32_t first_index;  // global sample index of sample 0
	uint32_t count;		   // samples in this fragment
	uint64_t start_ticks;  // media ticks at sample 0
	uint64_t dur_ticks;	   // total media ticks in this fragment
	uint32_t default_dur;  // used when durs == NULL
	uint32_t *sizes;	   // per-sample byte sizes
	uint32_t *durs;		   // optional per-sample durations; NULL when uniform
} mp4_frag_t;

struct mp4_file {
	int fd;
	growfile_t *growing;
	uint64_t file_size;

	track_t tracks[MAX_TRACKS];
	int track_count;
	int audio; // index into tracks, -1 when none
	uint32_t movie_timescale; // mvhd
	uint64_t movie_duration;  // mvhd
	uint64_t mvex_duration;	  // mehd (in movie_timescale)
	double sidx_duration_secs;
	bool has_mvex;
	bool fragmented;
	uint64_t moov_end;
	uint64_t fmp4_scan_pos;
	bool fmp4_eof;
	uint32_t trex_fallback_id;
	uint32_t trex_fallback_dur;
	uint32_t trex_fallback_size;
	mp4_frag_t *frags;
	int frag_count;
	int frag_cap;
	uint32_t fmp4_sample_count;
	uint64_t fmp4_total_ticks;
	int seq_frag;
	char itunsmpb[160];		  // ----:iTunSMPB, whole
	char itunnorm[160];		  // ----:iTunNORM, whole

	mp4_chapter_t *chapters;
	int chapter_count;
	int chapter_capacity;

	char title[256];
	char artist[256];
	char album_artist[256];
	bool compilation; // the cpil atom
	int advisory;	 // the rtng atom; -1 absent, 1 explicit, 0/2 clean or none
	int freeform_advisory; // ----:ITUNESADVISORY, used when rtng is absent
	char album[256];
	char genre[128];
	int year;
	char date[40]; // the ©day atom whole ("2026-03-12"), not just its year
	int track_number;
	int disc_number;
	char series[256];	  // ----:SERIES, else the movement name
	char series_part[32]; // ----:SERIES-PART, else the movement number
	char *lyrics;		  // the ©lyr atom, malloc'd; NULL when absent
	char *description;	  // ldes, desc or ©cmt, malloc'd; NULL when absent
	int description_rank; // which of the three it came from: 3, 2, 1

	uint64_t cover_off;
	uint32_t cover_size;
	bool cover_png;

	// The iTunes freeform tags worth keeping. Only a handful are ever wanted,
	// and holding every "----" atom a file might carry would mean an allocator
	// for something nobody reads.
	struct {
		char name[40];
		char value[40];
	} freeform[MAX_FREEFORM];
	int freeform_count;

	// the sample-size window
	uint32_t *size_cache;
	uint32_t cache_first;
	uint32_t cache_count;
	int cache_track; // which track the window belongs to

	// Where the next sample begins, when the next sample asked for is the one
	// after the last. See frame_location() for why this is not an optimisation
	// but the difference between playing a book and not.
	int seq_track;
	uint32_t seq_index;	 // the sample this prediction is for
	uint64_t seq_offset; // ...and where it starts
	uint32_t seq_chunk_end;
};

// ---------------------------------------------------------------------------
// raw reads
// ---------------------------------------------------------------------------

static bool read_at(const mp4_file_t *m, uint64_t off, void *buf, size_t len) {
	if (len == 0) {
		return true;
	}
	if (m->growing) {
		return growfile_read_at(m->growing, (long)off, buf, len) == len;
	}
	size_t done = 0;
	while (done < len) {
		ssize_t n = pread(m->fd, (char *)buf + done, len - done, (off_t)(off + done));
		if (n <= 0) {
			return false;
		}
		done += (size_t)n;
	}
	return true;
}

static uint32_t be32(const unsigned char *p) {
	return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}
static uint16_t be16(const unsigned char *p) { return (uint16_t)(((uint32_t)p[0] << 8) | p[1]); }
static uint64_t be64(const unsigned char *p) { return ((uint64_t)be32(p) << 32) | be32(p + 4); }

// ---------------------------------------------------------------------------
// the box walk
// ---------------------------------------------------------------------------

typedef struct {
	uint32_t type;
	uint64_t content;	// where the payload starts
	uint64_t next;		// where the following box starts
	uint64_t body_size; // payload length
} box_t;

static bool read_box(const mp4_file_t *m, uint64_t off, uint64_t limit, box_t *out) {
	if (off + 8 > limit) {
		return false;
	}
	unsigned char head[16];
	if (!read_at(m, off, head, 8)) {
		return false;
	}
	uint64_t size = be32(head);
	out->type = be32(head + 4);
	uint64_t content = off + 8;

	if (size == 1) {
		if (off + 16 > limit || !read_at(m, off + 8, head + 8, 8)) {
			return false;
		}
		size = be64(head + 8);
		content = off + 16;
	} else if (size == 0) {
		size = limit - off; // "to the end of the enclosing box"
	}

	if (size < content - off || off + size > limit) {
		return false;
	}

	out->content = content;
	out->body_size = size - (content - off);
	out->next = off + size;
	return true;
}

// Loads a whole box body. Only ever called for the small ones.
static unsigned char *load_box(const mp4_file_t *m, const box_t *box, size_t *len_out) {
	if (box->body_size == 0 || box->body_size > MAX_SMALL_BOX) {
		return NULL;
	}
	size_t len = (size_t)box->body_size;
	unsigned char *buf = malloc(len);
	if (!buf) {
		return NULL;
	}
	if (!read_at(m, box->content, buf, len)) {
		free(buf);
		return NULL;
	}
	*len_out = len;
	return buf;
}

// ---------------------------------------------------------------------------
// sample tables
// ---------------------------------------------------------------------------

static void parse_stts(track_t *t, const unsigned char *b, size_t len) {
	if (len < 8) {
		return;
	}
	uint32_t n = be32(b + 4);
	if (n == 0 || n > MAX_RUNS || 8 + (uint64_t)n * 8 > len) {
		n = (uint32_t)((len - 8) / 8);
		if (n == 0 || n > MAX_RUNS) {
			return;
		}
	}
	free(t->stts);
	t->stts = calloc(n, sizeof(*t->stts));
	if (!t->stts) {
		return;
	}
	for (uint32_t i = 0; i < n; i++) {
		t->stts[i].count = be32(b + 8 + i * 8);
		t->stts[i].delta = be32(b + 12 + i * 8);
	}
	t->stts_count = n;
}

static void parse_stsc(track_t *t, const unsigned char *b, size_t len) {
	if (len < 8) {
		return;
	}
	uint32_t n = be32(b + 4);
	if (n == 0 || n > MAX_RUNS || 8 + (uint64_t)n * 12 > len) {
		n = (uint32_t)((len - 8) / 12);
		if (n == 0 || n > MAX_RUNS) {
			return;
		}
	}
	free(t->stsc);
	t->stsc = calloc(n, sizeof(*t->stsc));
	if (!t->stsc) {
		return;
	}
	for (uint32_t i = 0; i < n; i++) {
		t->stsc[i].first_chunk = be32(b + 8 + i * 12);
		t->stsc[i].samples_per_chunk = be32(b + 12 + i * 12);
	}
	t->stsc_count = n;
}

// ---------------------------------------------------------------------------
// the sample description: which codec, and its configuration
// ---------------------------------------------------------------------------

// MPEG-4 descriptors carry their length in 7-bit groups, high bit meaning
// "another byte follows".
static uint32_t descriptor_len(const unsigned char *b, size_t len, size_t *pos) {
	uint32_t value = 0;
	for (int i = 0; i < 4 && *pos < len; i++) {
		unsigned char c = b[(*pos)++];
		value = (value << 7) | (c & 0x7F);
		if (!(c & 0x80)) {
			break;
		}
	}
	return value;
}

static void parse_esds(track_t *t, const unsigned char *b, size_t len) {
	size_t pos = 4; // version + flags
	while (pos < len) {
		unsigned char tag = b[pos++];
		uint32_t size = descriptor_len(b, len, &pos);
		if (pos + size > len) {
			size = (uint32_t)(len - pos);
		}
		switch (tag) {
		case 0x03: { // ES_Descriptor
			size_t p = pos;
			if (p + 3 > len) {
				return;
			}
			unsigned char flags = b[p + 2];
			p += 3;
			if (flags & 0x80) {
				p += 2; // dependsOn_ES_ID
			}
			if (flags & 0x40) { // URL
				if (p >= len) {
					return;
				}
				p += 1 + b[p];
			}
			if (flags & 0x20) {
				p += 2; // OCR_ES_Id
			}
			pos = p;
			continue; // descend: the next descriptor is inside this one
		}
		case 0x04: { // DecoderConfigDescriptor
			if (pos + 13 > len) {
				return;
			}
			// The thirteen bytes, in order: objectTypeIndication (1),
			// streamType/upStream/reserved (1), bufferSizeDB (3), maxBitrate
			// (4), avgBitrate (4). Both bitrates are in bits per second.
			t->max_bitrate = be32(b + pos + 5);
			t->avg_bitrate = be32(b + pos + 9);
			pos += 13;
			continue; // descend
		}
		case 0x05: // DecoderSpecificInfo: the AudioSpecificConfig itself
			if (size > 0 && size <= sizeof(t->asc)) {
				memcpy(t->asc, b + pos, size);
				t->asc_len = (int)size;
			}
			return;
		default:
			pos += size;
			break;
		}
	}
}

// The rate and channel count as the AudioSpecificConfig states them: the sample
// entry's own 16.16 rate field cannot hold 88200 and up, and lies about SBR.
static void parse_asc(track_t *t) {
	static const uint32_t RATES[] = {96000, 88200, 64000, 48000, 44100, 32000, 24000,
									 22050, 16000, 12000, 11025, 8000,  7350};
	if (t->asc_len < 2) {
		return;
	}
	uint32_t bits = ((uint32_t)t->asc[0] << 24) | ((uint32_t)t->asc[1] << 16) |
					((uint32_t)(t->asc_len > 2 ? t->asc[2] : 0) << 8) | (t->asc_len > 3 ? t->asc[3] : 0);
	int used = 0;
	uint32_t aot = bits >> 27;
	used = 5;
	if (aot == 31) {
		aot = 32 + ((bits >> 21) & 0x3F);
		used = 11;
	}
	(void)aot;
	uint32_t index = (bits >> (32 - used - 4)) & 0x0F;
	used += 4;
	uint32_t rate;
	if (index == 0x0F) {
		if (t->asc_len < 5) {
			return;
		}
		// 24 explicit bits, which may straddle the four bytes loaded above
		uint64_t wide = 0;
		for (int i = 0; i < 8 && i < t->asc_len; i++) {
			wide = (wide << 8) | t->asc[i];
		}
		int total = (t->asc_len < 8 ? t->asc_len : 8) * 8;
		rate = (uint32_t)((wide >> (total - used - 24)) & 0xFFFFFF);
		used += 24;
		uint32_t ch = (uint32_t)((wide >> (total - used - 4)) & 0x0F);
		if (rate) {
			t->sr = rate;
		}
		if (ch >= 1 && ch <= 7) {
			t->ch = (ch == 7) ? 8 : ch;
		}
		return;
	}
	if (index < sizeof(RATES) / sizeof(RATES[0])) {
		t->sr = RATES[index];
	}
	uint32_t ch = (bits >> (32 - used - 4)) & 0x0F;
	if (ch >= 1 && ch <= 7) {
		t->ch = (ch == 7) ? 8 : ch;
	}
}

// The ALACSpecificConfig: the body of the `alac` box is four bytes of version
// and flags followed by twenty-four bytes of configuration. Some files append
// more (the channel layout), which is of no use here.
#define ALAC_CONFIG_SIZE 24

static void parse_alac_config(track_t *t, const unsigned char *b, size_t len) {
	if (len < 4 + ALAC_CONFIG_SIZE) {
		return;
	}
	memcpy(t->asc, b + 4, ALAC_CONFIG_SIZE);
	t->asc_len = ALAC_CONFIG_SIZE;
}

// Loads the configuration box and hands it to the right parser. Separate
// because the same box can sit in two places -- a direct child of the sample
// entry, or inside `wave`.
static void take_codec_config(mp4_file_t *m, track_t *t, const box_t *box, mp4_codec_t codec) {
	size_t len = 0;
	unsigned char *body = load_box(m, box, &len);
	if (!body) {
		return;
	}
	if (codec == MP4_CODEC_ALAC) {
		parse_alac_config(t, body, len);
	} else {
		parse_esds(t, body, len);
	}
	free(body);
}

static void parse_stsd(mp4_file_t *m, track_t *t, const box_t *stsd) {
	unsigned char head[8];
	if (stsd->body_size < 8 || !read_at(m, stsd->content, head, 8)) {
		return;
	}
	uint64_t pos = stsd->content + 8;
	uint64_t end = stsd->content + stsd->body_size;
	uint32_t entries = be32(head + 4);

	for (uint32_t e = 0; e < entries; e++) {
		box_t entry;
		if (!read_box(m, pos, end, &entry)) {
			return;
		}
		pos = entry.next;

		// The two playable sample entries. A .m4a can hold either and the file
		// name does not tell them apart: this is where it becomes known which
		// of the two decoders is needed.
		mp4_codec_t codec = MP4_CODEC_NONE;
		if (entry.type == FOURCC('m', 'p', '4', 'a')) {
			codec = MP4_CODEC_AAC;
		} else if (entry.type == FOURCC('a', 'l', 'a', 'c')) {
			codec = MP4_CODEC_ALAC;
		} else {
			continue;
		}

		// AudioSampleEntry: 6 reserved + 2 data ref + 8 version block +
		// 2 channels + 2 sample size + 4 pre-defined/reserved + 4 rate(16.16)
		unsigned char audio[28];
		if (entry.body_size < 28 || !read_at(m, entry.content, audio, 28)) {
			continue;
		}
		t->ch = be16(audio + 16);
		t->sr = be32(audio + 24) >> 16;
		t->codec = codec;

		// Which configuration box to look for depends on the codec: `esds` for
		// AAC, `alac` for ALAC -- the latter carrying the same name as the
		// sample entry that contains it, which is how Apple writes it.
		uint32_t want = (codec == MP4_CODEC_ALAC) ? FOURCC('a', 'l', 'a', 'c') : FOURCC('e', 's', 'd', 's');

		// Children of the sample entry: the box directly, or wrapped in `wave`
		// as QuickTime writes it.
		uint64_t child = entry.content + 28;
		uint64_t child_end = entry.content + entry.body_size;
		while (child < child_end) {
			box_t c;
			if (!read_box(m, child, child_end, &c)) {
				break;
			}
			if (c.type == want) {
				take_codec_config(m, t, &c, codec);
			} else if (c.type == FOURCC('w', 'a', 'v', 'e')) {
				uint64_t g = c.content;
				uint64_t g_end = c.content + c.body_size;
				while (g < g_end) {
					box_t inner;
					if (!read_box(m, g, g_end, &inner)) {
						break;
					}
					if (inner.type == want) {
						take_codec_config(m, t, &inner, codec);
					}
					g = inner.next;
				}
			}
			child = c.next;
		}

		// The AudioSpecificConfig corrects what the sample entry gets wrong
		// (SBR, parametric stereo). The ALACSpecificConfig is read by its own
		// decoder and there is nothing to extract from it here.
		if (codec == MP4_CODEC_AAC) {
			parse_asc(t);
		}
		return;
	}
}

// ---------------------------------------------------------------------------
// tags
// ---------------------------------------------------------------------------

static void copy_text(char *dst, size_t dst_size, const unsigned char *src, size_t len) {
	if (len >= dst_size) {
		len = dst_size - 1;
	}
	memcpy(dst, src, len);
	dst[len] = '\0';
}

// Keeps the text when it outranks what is already held. A summary is capped
// at 8 KB: the page that shows it has no use for a store page's worth of text.
static void set_description(mp4_file_t *m, const unsigned char *value, size_t len, int rank) {
	if (len == 0 || rank <= m->description_rank) {
		return;
	}
	if (len > 8192) {
		len = 8192;
	}
	char *text = malloc(len + 1);
	if (!text) {
		return;
	}
	memcpy(text, value, len);
	text[len] = '\0';
	free(m->description);
	m->description = text;
	m->description_rank = rank;
}

// iTunes writes the advisory rating as an integer atom (`rtng`: 0 unrated,
// 1 explicit, 2 clean, 4 explicit), and several taggers instead write a
// freeform ----:ITUNESADVISORY with the same value as text. The freeform
// reader below copies its payload as text, so a 21-type atom holding a single
// byte arrives as 0x01 rather than '1'; both spellings are read.
static int advisory_value(const unsigned char *value, size_t len) {
	while (len > 0 && (*value == ' ' || *value == '\t')) {
		value++;
		len--;
	}
	while (len > 0 && (value[len - 1] == ' ' || value[len - 1] == '\t')) {
		len--;
	}
	if (len == 0) {
		return 0;
	}
	if (len == 1 && (*value == 1 || *value == 4)) {
		return 1; // a freeform integer, not text
	}
	return (len == 1 && (*value == '1' || *value == '4')) ? 1 : 0;
}

static const char *const GENRES[] = {
	"Blues", "Classic Rock", "Country", "Dance", "Disco", "Funk", "Grunge", "Hip-Hop", "Jazz", "Metal",
	"New Age", "Oldies", "Other", "Pop", "R&B", "Rap", "Reggae", "Rock", "Techno", "Industrial",
	"Alternative", "Ska", "Death Metal", "Pranks", "Soundtrack", "Euro-Techno", "Ambient", "Trip-Hop",
	"Vocal", "Jazz+Funk", "Fusion", "Trance", "Classical", "Instrumental", "Acid", "House", "Game",
	"Sound Clip", "Gospel", "Noise", "AlternRock", "Bass", "Soul", "Punk", "Space", "Meditative",
	"Instrumental Pop", "Instrumental Rock", "Ethnic", "Gothic", "Darkwave", "Techno-Industrial",
	"Electronic", "Pop-Folk", "Eurodance", "Dream", "Southern Rock", "Comedy", "Cult", "Gangsta",
	"Top 40", "Christian Rap", "Pop/Funk", "Jungle", "Native American", "Cabaret", "New Wave",
	"Psychadelic", "Rave", "Showtunes", "Trailer", "Lo-Fi", "Tribal", "Acid Punk", "Acid Jazz",
	"Polka", "Retro", "Musical", "Rock & Roll", "Hard Rock", "Audiobook",
};

static void parse_ilst(mp4_file_t *m, const box_t *ilst) {
	uint64_t pos = ilst->content;
	uint64_t end = ilst->content + ilst->body_size;

	while (pos < end) {
		box_t item;
		if (!read_box(m, pos, end, &item)) {
			return;
		}
		pos = item.next;

		// A freeform tag: `mean` (the vendor), `name` (the key) and `data`, as
		// three boxes rather than one. Walked rather than read positionally,
		// because taggers differ about whether `mean` comes first, and handled
		// before the ordinary-item path below, which requires the first child
		// to be a `data` box and would discard every one of these.
		if (item.type == FOURCC('-', '-', '-', '-')) {
			char name[40] = "";
			char value[256] = "";
			uint64_t child = item.content;
			uint64_t child_end = item.content + item.body_size;
			while (child < child_end) {
				box_t c;
				if (!read_box(m, child, child_end, &c)) {
					break;
				}
				if (c.type == FOURCC('n', 'a', 'm', 'e') && c.body_size > 4) {
					unsigned char buf[64];
					size_t len = (size_t)(c.body_size - 4);
					if (len > sizeof(buf)) {
						len = sizeof(buf);
					}
					if (read_at(m, c.content + 4, buf, len)) {
						copy_text(name, sizeof(name), buf, len);
					}
				} else if (c.type == FOURCC('d', 'a', 't', 'a') && c.body_size > 8) {
					unsigned char buf[255];
					size_t len = (size_t)(c.body_size - 8);
					if (len > sizeof(buf)) {
						len = sizeof(buf);
					}
					if (read_at(m, c.content + 8, buf, len)) {
						copy_text(value, sizeof(value), buf, len);
					}
				}
				child = c.next;
			}
			if (name[0] && value[0] && strcasecmp(name, "iTunSMPB") == 0) {
				snprintf(m->itunsmpb, sizeof(m->itunsmpb), "%s", value);
			} else if (name[0] && value[0] && strcasecmp(name, "iTunNORM") == 0) {
				snprintf(m->itunnorm, sizeof(m->itunnorm), "%s", value);
			} else if (name[0] && value[0] && strcasecmp(name, "ITUNESADVISORY") == 0) {
				m->freeform_advisory = advisory_value((const unsigned char *)value, strlen(value));
			} else if (name[0] && value[0] && strcasecmp(name, "SERIES") == 0) {
				snprintf(m->series, sizeof(m->series), "%s", value);
			} else if (name[0] && value[0] && (strcasecmp(name, "SERIES-PART") == 0 || strcasecmp(name, "SERIES_PART") == 0)) {
				snprintf(m->series_part, sizeof(m->series_part), "%s", value);
			} else if (name[0] && value[0] && m->freeform_count < MAX_FREEFORM) {
				snprintf(m->freeform[m->freeform_count].name, sizeof(m->freeform[0].name), "%s", name);
				snprintf(m->freeform[m->freeform_count].value, sizeof(m->freeform[0].value), "%s", value);
				m->freeform_count++;
			}
			continue;
		}

		// Every item holds one `data` box: 4 bytes of type, 4 of locale, payload.
		box_t data;
		if (!read_box(m, item.content, item.content + item.body_size, &data)) {
			continue;
		}
		if (data.type != FOURCC('d', 'a', 't', 'a') || data.body_size < 8) {
			continue;
		}

		if (item.type == FOURCC('c', 'o', 'v', 'r')) {
			unsigned char head[8];
			if (read_at(m, data.content, head, 8)) {
				uint32_t kind = be32(head) & 0x00FFFFFF;
				m->cover_off = data.content + 8;
				m->cover_size = (uint32_t)(data.body_size - 8);
				m->cover_png = (kind == 14);
			}
			continue;
		}

		size_t len = 0;
		unsigned char *body = load_box(m, &data, &len);
		if (!body || len < 8) {
			free(body);
			continue;
		}
		const unsigned char *value = body + 8;
		size_t value_len = len - 8;

		switch (item.type) {
		case FOURCC(0xA9, 'n', 'a', 'm'):
			copy_text(m->title, sizeof(m->title), value, value_len);
			break;
		case FOURCC(0xA9, 'A', 'R', 'T'):
			copy_text(m->artist, sizeof(m->artist), value, value_len);
			break;
		case FOURCC('a', 'A', 'R', 'T'):
			copy_text(m->album_artist, sizeof(m->album_artist), value, value_len);
			break;
		// A one-byte integer, 1 on a compilation.
		case FOURCC('c', 'p', 'i', 'l'):
			m->compilation = value_len >= 1 && value[value_len - 1] != 0;
			break;
		// The parental advisory: 1 (and, from older taggers, 4) is explicit;
		// 0 and 2 say nothing to show. The last byte is the value whether the
		// atom was written as one byte or as a 32-bit integer.
		case FOURCC('r', 't', 'n', 'g'):
			if (m->advisory < 0 && value_len >= 1) {
				m->advisory = advisory_value(value + value_len - 1, 1);
			}
			break;
		case FOURCC(0xA9, 'a', 'l', 'b'):
			copy_text(m->album, sizeof(m->album), value, value_len);
			break;
		case FOURCC(0xA9, 'g', 'e', 'n'):
			copy_text(m->genre, sizeof(m->genre), value, value_len);
			break;
		case FOURCC(0xA9, 'l', 'y', 'r'):
			if (!m->lyrics && value_len > 0) {
				m->lyrics = malloc(value_len + 1);
				if (m->lyrics) {
					memcpy(m->lyrics, value, value_len);
					m->lyrics[value_len] = '\0';
				}
			}
			break;
		// An audiobook's summary. The long description wins over the short one,
		// which wins over a plain comment.
		case FOURCC('l', 'd', 'e', 's'):
			set_description(m, value, value_len, 3);
			break;
		case FOURCC('d', 'e', 's', 'c'):
			set_description(m, value, value_len, 2);
			break;
		case FOURCC(0xA9, 'c', 'm', 't'):
			set_description(m, value, value_len, 1);
			break;
		// The movement pair, which audiobook taggers use for the series: a name,
		// and a 16-bit number.
		case FOURCC(0xA9, 'm', 'v', 'n'):
			if (!m->series[0]) {
				copy_text(m->series, sizeof(m->series), value, value_len);
			}
			break;
		case FOURCC(0xA9, 'm', 'v', 'i'):
			if (!m->series_part[0] && value_len >= 2) {
				snprintf(m->series_part, sizeof(m->series_part), "%u", (unsigned)be16(value + value_len - 2));
			}
			break;
		case FOURCC('g', 'n', 'r', 'e'):
			if (value_len >= 2) {
				uint32_t index = be16(value);
				if (index >= 1 && index <= sizeof(GENRES) / sizeof(GENRES[0])) {
					snprintf(m->genre, sizeof(m->genre), "%s", GENRES[index - 1]);
				}
			}
			break;
		case FOURCC(0xA9, 'd', 'a', 'y'): {
			char buf[32];
			copy_text(buf, sizeof(buf), value, value_len);
			m->year = atoi(buf);
			copy_text(m->date, sizeof(m->date), value, value_len);
			break;
		}
		case FOURCC('t', 'r', 'k', 'n'):
			if (value_len >= 4) {
				m->track_number = be16(value + 2);
			}
			break;
		// The disc pair has the same layout as trkn: a 16-bit pad, the number,
		// then the total.
		case FOURCC('d', 'i', 's', 'k'):
			if (value_len >= 4) {
				m->disc_number = be16(value + 2);
			}
			break;
		default:
			break;
		}
		free(body);
	}
}

// ---------------------------------------------------------------------------
// chapters
// ---------------------------------------------------------------------------

static void add_chapter(mp4_file_t *m, double start, const char *title) {
	if (m->chapter_count >= MAX_CHAPTERS) {
		return;
	}
	// Grown in blocks rather than allocated at the cap: a chapter entry is
	// two hundred bytes, and most books have twenty of them, not two thousand.
	if (m->chapter_count >= m->chapter_capacity) {
		int want = m->chapter_capacity ? m->chapter_capacity * 2 : 32;
		mp4_chapter_t *grown = realloc(m->chapters, (size_t)want * sizeof(*grown));
		if (!grown) {
			return;
		}
		m->chapters = grown;
		m->chapter_capacity = want;
	}
	mp4_chapter_t *c = &m->chapters[m->chapter_count++];
	c->start = start < 0 ? 0 : start;
	snprintf(c->title, sizeof(c->title), "%s", title ? title : "");
}

// Nero's list, the one most conversion tools write.
static void parse_chpl(mp4_file_t *m, const box_t *box) {
	size_t len = 0;
	unsigned char *b = load_box(m, box, &len);
	if (!b) {
		return;
	}
	size_t pos = 0;
	if (len < 5) {
		free(b);
		return;
	}
	unsigned char version = b[0];
	pos = 4;
	if (version) {
		pos += 4; // a word nobody has ever documented
	}
	if (pos >= len) {
		free(b);
		return;
	}
	unsigned int count = b[pos++];

	for (unsigned int i = 0; i < count; i++) {
		if (pos + 9 > len) {
			break;
		}
		uint64_t start = be64(b + pos);
		pos += 8;
		unsigned int name_len = b[pos++];
		if (pos + name_len > len) {
			break;
		}
		char title[192];
		copy_text(title, sizeof(title), b + pos, name_len);
		pos += name_len;
		add_chapter(m, (double)start / 10000000.0, title); // 100-nanosecond units
	}
	free(b);
}

static bool frame_location(mp4_file_t *m, int track_index, uint32_t index, uint64_t *offset, uint32_t *size);

// QuickTime's way: a text track the audio track points at, one sample per
// chapter, each holding its own title.
static void parse_chapter_track(mp4_file_t *m, const track_t *text) {
	int index = (int)(text - m->tracks);
	uint32_t count = text->sample_count;
	if (count > MAX_CHAPTERS) {
		count = MAX_CHAPTERS;
	}

	uint64_t ticks = 0;
	uint32_t run = 0, in_run = 0;

	for (uint32_t i = 0; i < count; i++) {
		uint64_t offset = 0;
		uint32_t size = 0;
		if (!frame_location(m, index, i, &offset, &size)) {
			break;
		}

		char title[192] = "";
		if (size >= 2) {
			unsigned char head[2];
			if (read_at(m, offset, head, 2)) {
				uint32_t text_len = be16(head);
				if (text_len > size - 2) {
					text_len = size - 2;
				}
				if (text_len > sizeof(title) - 1) {
					text_len = sizeof(title) - 1;
				}
				unsigned char buf[192];
				if (text_len && read_at(m, offset + 2, buf, text_len)) {
					// A byte-order mark means UTF-16, which is not carried
					// into the interface; leaving the title empty is better
					// than showing mojibake.
					if (!(text_len >= 2 && ((buf[0] == 0xFE && buf[1] == 0xFF) || (buf[0] == 0xFF && buf[1] == 0xFE)))) {
						copy_text(title, sizeof(title), buf, text_len);
					}
				}
			}
		}

		// An unnamed chapter is handed over unnamed. Naming it is the job of
		// whoever shows it, which is the only place that knows the language.
		double when = text->timescale ? (double)ticks / (double)text->timescale : 0;
		add_chapter(m, when, title);

		// advance the clock by this sample's duration
		while (run < text->stts_count && in_run >= text->stts[run].count) {
			run++;
			in_run = 0;
		}
		if (run < text->stts_count) {
			ticks += text->stts[run].delta;
			in_run++;
		}
	}
}

static int chapter_compare(const void *a, const void *b) {
	const mp4_chapter_t *x = a, *y = b;
	if (x->start < y->start) {
		return -1;
	}
	if (x->start > y->start) {
		return 1;
	}
	return 0;
}

// ---------------------------------------------------------------------------
// fragmented MP4 (DASH fMP4: mvex/trex/sidx + moof/mdat)
// ---------------------------------------------------------------------------

static void fmp4_parse_sidx(mp4_file_t *m, uint64_t content, uint64_t body_size) {
	if (body_size < 24 || m->sidx_duration_secs > 0.0) {
		return;
	}
	unsigned char head[32];
	size_t hdr_need = 24;
	if (!read_at(m, content, head, 4)) {
		return;
	}
	uint8_t ver = head[0];
	hdr_need = (ver == 1) ? 32 : 24;
	if (body_size < hdr_need || !read_at(m, content, head, hdr_need)) {
		return;
	}
	uint32_t timescale = be32(head + 8);
	uint16_t ref_count = be16(head + hdr_need - 2);
	if (timescale == 0 || ref_count == 0) {
		return;
	}
	uint64_t off = content + hdr_need;
	uint64_t total_dur = 0;
	for (uint16_t i = 0; i < ref_count; i++) {
		if (off + 12 > content + body_size) {
			break;
		}
		unsigned char ent[12];
		if (!read_at(m, off, ent, 12)) {
			break;
		}
		total_dur += be32(ent + 4);
		off += 12;
	}
	if (total_dur > 0) {
		m->sidx_duration_secs = (double)total_dur / (double)timescale;
	}
}

static uint32_t fmp4_find_child_mem(const unsigned char *buf, size_t len, size_t start, uint32_t want,
									size_t *out_body_off, size_t *out_body_len, size_t *out_next) {
	size_t pos = start;
	while (pos + 8 <= len) {
		uint32_t sz = be32(buf + pos);
		uint32_t tp = be32(buf + pos + 4);
		size_t hdr = 8;
		uint64_t full = sz;
		if (sz == 1) {
			if (pos + 16 > len) return 0;
			full = be64(buf + pos + 8);
			hdr = 16;
		} else if (sz == 0) {
			full = len - pos;
		}
		if (full < hdr || pos + full > len) return 0;
		if (tp == want) {
			if (out_body_off) *out_body_off = pos + hdr;
			if (out_body_len) *out_body_len = (size_t)(full - hdr);
			if (out_next) *out_next = (size_t)(pos + full);
			return tp;
		}
		pos += (size_t)full;
	}
	return 0;
}

static bool fmp4_push_frag(mp4_file_t *m, const mp4_frag_t *frag) {
	if (m->frag_count >= m->frag_cap) {
		int next_cap = m->frag_cap ? m->frag_cap * 2 : 32;
		mp4_frag_t *grown = realloc(m->frags, (size_t)next_cap * sizeof(*grown));
		if (!grown) {
			return false;
		}
		m->frags = grown;
		m->frag_cap = next_cap;
	}
	m->frags[m->frag_count++] = *frag;
	m->fmp4_sample_count += frag->count;
	m->fmp4_total_ticks += frag->dur_ticks;
	return true;
}

static bool fmp4_read_next_fragment(mp4_file_t *m) {
	if (!m || !m->fragmented || m->fmp4_eof || m->audio < 0) {
		return false;
	}
	const track_t *t = &m->tracks[m->audio];
	uint64_t pos = m->fmp4_scan_pos;

	for (int iter = 0; iter < 128; iter++) {
		if (!m->growing && pos + 8 > m->file_size) {
			m->fmp4_eof = true;
			return false;
		}
		unsigned char head[16];
		if (!read_at(m, pos, head, 8)) {
			m->fmp4_eof = true;
			return false;
		}
		uint64_t sz = be32(head);
		uint32_t tp = be32(head + 4);
		uint64_t hdr = 8;
		if (sz == 1) {
			if (!read_at(m, pos + 8, head + 8, 8)) {
				m->fmp4_eof = true;
				return false;
			}
			sz = be64(head + 8);
			hdr = 16;
		} else if (sz == 0) {
			if (m->growing) {
				m->fmp4_eof = true;
				return false;
			}
			sz = m->file_size - pos;
		}
		if (sz < hdr || (!m->growing && pos + sz > m->file_size)) {
			m->fmp4_eof = true;
			return false;
		}
		uint64_t box_body = pos + hdr;
		uint64_t box_body_len = sz - hdr;
		uint64_t box_next = pos + sz;

		if (tp == FOURCC('s', 'i', 'd', 'x')) {
			fmp4_parse_sidx(m, box_body, box_body_len);
			pos = box_next;
			m->fmp4_scan_pos = pos;
			continue;
		}
		if (tp != FOURCC('m', 'o', 'o', 'f')) {
			pos = box_next;
			m->fmp4_scan_pos = pos;
			continue;
		}

		// Found moof: load body and locate matching traf + following mdat.
		if (box_body_len == 0 || box_body_len > MAX_SMALL_BOX) {
			pos = box_next;
			m->fmp4_scan_pos = pos;
			continue;
		}
		uint64_t moof_pos = pos;
		unsigned char *moof = malloc((size_t)box_body_len);
		if (!moof) {
			m->fmp4_eof = true;
			return false;
		}
		if (!read_at(m, box_body, moof, (size_t)box_body_len)) {
			free(moof);
			m->fmp4_eof = true;
			return false;
		}

		// Locate mdat right after moof (skipping optional free/skip padding).
		uint64_t mpos = box_next;
		uint64_t mdat_content = 0;
		uint64_t mdat_end = 0;
		bool got_mdat = false;
		for (int skip_boxes = 0; skip_boxes < 4; skip_boxes++) {
			if (!m->growing && mpos + 8 > m->file_size) {
				break;
			}
			unsigned char mh[16];
			if (!read_at(m, mpos, mh, 8)) {
				break;
			}
			uint64_t msz = be32(mh);
			uint32_t mtp = be32(mh + 4);
			uint64_t mhdr = 8;
			if (msz == 1) {
				if (!read_at(m, mpos + 8, mh + 8, 8)) break;
				msz = be64(mh + 8);
				mhdr = 16;
			} else if (msz == 0) {
				if (m->growing) break;
				msz = m->file_size - mpos;
			}
			if (msz < mhdr || (!m->growing && mpos + msz > m->file_size)) break;
			if (mtp == FOURCC('m', 'd', 'a', 't')) {
				mdat_content = mpos + mhdr;
				mdat_end = mpos + msz;
				got_mdat = true;
				break;
			}
			if (mtp != FOURCC('f', 'r', 'e', 'e') && mtp != FOURCC('s', 'k', 'i', 'p')) {
				break;
			}
			mpos += msz;
		}
		if (!got_mdat) {
			free(moof);
			m->fmp4_eof = true;
			return false;
		}

		// Find matching traf inside moof.
		size_t traf_search = 0;
		bool added_any = false;
		while (traf_search < (size_t)box_body_len) {
			size_t traf_off = 0, traf_len = 0, traf_next = 0;
			if (!fmp4_find_child_mem(moof, (size_t)box_body_len, traf_search,
									 FOURCC('t', 'r', 'a', 'f'), &traf_off, &traf_len, &traf_next)) {
				break;
			}
			traf_search = traf_next;
			const unsigned char *traf = moof + traf_off;

			size_t tfhd_off = 0, tfhd_len = 0;
			if (!fmp4_find_child_mem(traf, traf_len, 0, FOURCC('t', 'f', 'h', 'd'), &tfhd_off, &tfhd_len, NULL) ||
				tfhd_len < 8) {
				continue;
			}
			const unsigned char *tfhd = traf + tfhd_off;
			uint32_t tfhd_flags = ((uint32_t)tfhd[1] << 16) | ((uint32_t)tfhd[2] << 8) | tfhd[3];
			uint32_t tfhd_tid = be32(tfhd + 4);
			if (m->track_count > 1 && t->id != 0 && tfhd_tid != t->id) {
				continue;
			}

			size_t toff = 8;
			bool has_base = false;
			uint64_t base_offset = moof_pos;
			uint32_t def_dur = t->trex_default_duration;
			uint32_t def_size = t->trex_default_size;
			if (tfhd_flags & 0x000001u) {
				if (toff + 8 > tfhd_len) continue;
				base_offset = be64(tfhd + toff);
				has_base = true;
				toff += 8;
			}
			if (tfhd_flags & 0x000002u) {
				if (toff + 4 > tfhd_len) continue;
				toff += 4;
			}
			if (tfhd_flags & 0x000008u) {
				if (toff + 4 > tfhd_len) continue;
				def_dur = be32(tfhd + toff);
				toff += 4;
			}
			if (tfhd_flags & 0x000010u) {
				if (toff + 4 > tfhd_len) continue;
				def_size = be32(tfhd + toff);
				toff += 4;
			}
			if (tfhd_flags & 0x000020u) {
				if (toff + 4 > tfhd_len) continue;
				toff += 4;
			}
			bool base_is_moof = (tfhd_flags & 0x020000u) != 0;
			if (!has_base && base_is_moof) {
				base_offset = moof_pos;
			}

			uint64_t cursor_off = mdat_content;
			size_t trun_search = 0;
			while (trun_search < traf_len) {
				size_t trun_off = 0, trun_len = 0, trun_next = 0;
				if (!fmp4_find_child_mem(traf, traf_len, trun_search,
										 FOURCC('t', 'r', 'u', 'n'), &trun_off, &trun_len, &trun_next)) {
					break;
				}
				trun_search = trun_next;
				if (trun_len < 8) continue;

				const unsigned char *tb = traf + trun_off;
				uint32_t trun_flags = ((uint32_t)tb[1] << 16) | ((uint32_t)tb[2] << 8) | tb[3];
				uint32_t scount = be32(tb + 4);
				if (scount == 0 || scount > MAX_RUNS) continue;

				size_t roff = 8;
				bool has_data_off = (trun_flags & 0x000001u) != 0;
				int32_t data_off = 0;
				if (has_data_off) {
					if (roff + 4 > trun_len) continue;
					data_off = (int32_t)be32(tb + roff);
					roff += 4;
				}
				if (trun_flags & 0x000004u) {
					if (roff + 4 > trun_len) continue;
					roff += 4;
				}
				bool has_dur = (trun_flags & 0x000100u) != 0;
				bool has_size = (trun_flags & 0x000200u) != 0;
				bool has_flags = (trun_flags & 0x000400u) != 0;
				bool has_cto = (trun_flags & 0x000800u) != 0;

				uint64_t sample_off = cursor_off;
				if (has_data_off) {
					int64_t cand = (int64_t)base_offset + (int64_t)data_off;
					if (cand >= (int64_t)mdat_content && (uint64_t)cand < mdat_end) {
						sample_off = (uint64_t)cand;
					} else {
						sample_off = mdat_content;
					}
				}

				uint32_t *sizes = calloc(scount, sizeof(uint32_t));
				uint32_t *durs = has_dur ? calloc(scount, sizeof(uint32_t)) : NULL;
				if (!sizes || (has_dur && !durs)) {
					free(sizes);
					free(durs);
					continue;
				}

				uint32_t fallback_dur = def_dur ? def_dur : (t->codec == MP4_CODEC_AAC ? 1024u : 0u);
				uint64_t frag_dur = 0;
				uint64_t frag_bytes = 0;
				uint32_t got_samples = 0;
				for (uint32_t i = 0; i < scount; i++) {
					uint32_t sdur = fallback_dur;
					uint32_t ssz = def_size;
					if (has_dur) {
						if (roff + 4 > trun_len) break;
						sdur = be32(tb + roff);
						roff += 4;
					}
					if (has_size) {
						if (roff + 4 > trun_len) break;
						ssz = be32(tb + roff);
						roff += 4;
					}
					if (has_flags) {
						if (roff + 4 > trun_len) break;
						roff += 4;
					}
					if (has_cto) {
						if (roff + 4 > trun_len) break;
						roff += 4;
					}
					sizes[got_samples] = ssz;
					if (durs) durs[got_samples] = sdur;
					frag_dur += sdur;
					frag_bytes += ssz;
					got_samples++;
				}
				if (got_samples == 0) {
					free(sizes);
					free(durs);
					continue;
				}

				mp4_frag_t frag = {
					.first_offset = sample_off,
					.first_index = m->fmp4_sample_count,
					.count = got_samples,
					.start_ticks = m->fmp4_total_ticks,
					.dur_ticks = frag_dur,
					.default_dur = fallback_dur,
					.sizes = sizes,
					.durs = durs,
				};
				if (!fmp4_push_frag(m, &frag)) {
					free(sizes);
					free(durs);
					free(moof);
					m->fmp4_eof = true;
					return false;
				}
				cursor_off = sample_off + frag_bytes;
				added_any = true;
			}
			break;
		}

		free(moof);
		m->fmp4_scan_pos = mdat_end;
		pos = mdat_end;
		if (added_any) {
			return true;
		}
	}
	return false;
}

static bool fmp4_frame_location(mp4_file_t *m, uint32_t index, uint64_t *offset, uint32_t *size) {
	while (index >= m->fmp4_sample_count && !m->fmp4_eof) {
		if (!fmp4_read_next_fragment(m)) {
			break;
		}
	}
	if (index >= m->fmp4_sample_count || m->frag_count == 0) {
		return false;
	}

	// O(1) fast path for sequential frame playback.
	if (m->seq_track == m->audio && m->seq_index == index &&
		m->seq_frag >= 0 && m->seq_frag < m->frag_count) {
		const mp4_frag_t *f = &m->frags[m->seq_frag];
		if (index >= f->first_index && index < f->first_index + f->count) {
			uint32_t local = index - f->first_index;
			*offset = m->seq_offset;
			*size = f->sizes[local];
			m->seq_index = index + 1;
			m->seq_offset += *size;
			return true;
		}
	}

	int lo = 0, hi = m->frag_count - 1;
	int found = -1;
	while (lo <= hi) {
		int mid = lo + (hi - lo) / 2;
		const mp4_frag_t *f = &m->frags[mid];
		if (index < f->first_index) {
			hi = mid - 1;
		} else if (index >= f->first_index + f->count) {
			lo = mid + 1;
		} else {
			found = mid;
			break;
		}
	}
	if (found < 0) {
		return false;
	}

	const mp4_frag_t *f = &m->frags[found];
	uint32_t local = index - f->first_index;
	uint64_t off = f->first_offset;
	for (uint32_t i = 0; i < local; i++) {
		off += f->sizes[i];
	}
	*offset = off;
	*size = f->sizes[local];
	m->seq_track = m->audio;
	m->seq_frag = found;
	m->seq_index = index + 1;
	m->seq_offset = off + *size;
	return true;
}

// ---------------------------------------------------------------------------
// the recursive parse
// ---------------------------------------------------------------------------

static void parse_boxes(mp4_file_t *m, uint64_t start, uint64_t end, track_t *current, int depth) {
	if (depth > MAX_DEPTH) {
		return;
	}
	uint64_t pos = start;

	while (pos < end) {
		box_t box;
		if (!read_box(m, pos, end, &box)) {
			return;
		}
		uint64_t next = box.next;

		switch (box.type) {
		case FOURCC('m', 'o', 'o', 'v'):
			if (depth == 0) {
				m->moov_end = box.next;
			}
			parse_boxes(m, box.content, box.content + box.body_size, current, depth + 1);
			break;

		case FOURCC('m', 'o', 'o', 'f'):
			if (depth == 0) {
				if (m->fmp4_scan_pos == 0) {
					m->fmp4_scan_pos = pos;
				}
				return; // fragments are parsed on demand
			}
			break;

		case FOURCC('m', 'v', 'e', 'x'):
			m->has_mvex = true;
			parse_boxes(m, box.content, box.content + box.body_size, current, depth + 1);
			break;

		case FOURCC('m', 'e', 'h', 'd'): {
			unsigned char b[16];
			if (box.body_size >= 8 && read_at(m, box.content, b, box.body_size >= 12 ? 12 : 8)) {
				m->mvex_duration = (b[0] == 1 && box.body_size >= 12) ? be64(b + 4) : be32(b + 4);
			}
			break;
		}

		case FOURCC('t', 'r', 'e', 'x'): {
			unsigned char b[24];
			if (box.body_size >= 24 && read_at(m, box.content, b, 24)) {
				uint32_t tid = be32(b + 4);
				uint32_t def_dur = be32(b + 12);
				uint32_t def_size = be32(b + 16);
				if (m->trex_fallback_id == 0) {
					m->trex_fallback_id = tid;
					m->trex_fallback_dur = def_dur;
					m->trex_fallback_size = def_size;
				}
				for (int i = 0; i < m->track_count; i++) {
					if (m->tracks[i].id == tid) {
						m->tracks[i].trex_default_duration = def_dur;
						m->tracks[i].trex_default_size = def_size;
						break;
					}
				}
			}
			break;
		}

		case FOURCC('s', 'i', 'd', 'x'):
			if (depth == 0) {
				fmp4_parse_sidx(m, box.content, box.body_size);
			}
			break;

		case FOURCC('m', 'd', 'i', 'a'):
		case FOURCC('m', 'i', 'n', 'f'):
		case FOURCC('s', 't', 'b', 'l'):
		case FOURCC('u', 'd', 't', 'a'):
		case FOURCC('t', 'r', 'e', 'f'):
		case FOURCC('e', 'd', 't', 's'):
			parse_boxes(m, box.content, box.content + box.body_size, current, depth + 1);
			break;

		case FOURCC('t', 'r', 'a', 'k'):
			if (m->track_count < MAX_TRACKS) {
				track_t *t = &m->tracks[m->track_count++];
				memset(t, 0, sizeof(*t));
				parse_boxes(m, box.content, box.content + box.body_size, t, depth + 1);
			}
			break;

		case FOURCC('m', 'v', 'h', 'd'): {
			unsigned char b[32];
			if (read_at(m, box.content, b, box.body_size >= 32 ? 32 : 24)) {
				if (b[0] == 1 && box.body_size >= 32) {
					m->movie_timescale = be32(b + 20);
					m->movie_duration = be64(b + 24);
				} else {
					m->movie_timescale = be32(b + 12);
					m->movie_duration = be32(b + 16);
				}
			}
			break;
		}

		// Only the first edit that is not an empty one: an encoder writes a
		// single edit whose media time is its priming.
		case FOURCC('e', 'l', 's', 't'):
			if (current && !current->has_edit) {
				unsigned char b[8 + 20];
				if (read_at(m, box.content, b, 8)) {
					uint32_t entries = be32(b + 4);
					bool v1 = b[0] == 1;
					size_t entry = v1 ? 20 : 12;
					for (uint32_t i = 0; i < entries && i < 4; i++) {
						if (!read_at(m, box.content + 8 + i * entry, b, entry)) {
							break;
						}
						int64_t media_time = v1 ? (int64_t)be64(b + 8) : (int64_t)(int32_t)be32(b + 4);
						if (media_time < 0) {
							continue; // an empty edit
						}
						current->edit_duration = v1 ? be64(b) : be32(b);
						current->edit_media_time = media_time;
						current->has_edit = true;
						break;
					}
				}
			}
			break;

		case FOURCC('t', 'k', 'h', 'd'):
			if (current) {
				unsigned char b[50];
				if (read_at(m, box.content, b, 24)) {
					bool version_one = b[0] == 1;
					current->id = version_one ? be32(b + 20) : be32(b + 12);
					// Track Header volume is an 8.8 fixed-point mix level. It
					// follows the layer and alternate-group fields; version 1
					// adds eight bytes to each of its time fields.
					size_t volume_offset = version_one ? 48 : 36;
					if ((b[0] == 0 || version_one) && box.body_size >= volume_offset + 2 &&
						read_at(m, box.content + volume_offset, b + volume_offset, 2)) {
						current->volume = be16(b + volume_offset);
						current->has_volume = true;
					}
				}
			}
			break;

		case FOURCC('m', 'd', 'h', 'd'):
			if (current) {
				unsigned char b[32];
				if (read_at(m, box.content, b, 32)) {
					if (b[0] == 1) {
						current->timescale = be32(b + 20);
						current->duration = be64(b + 24);
					} else {
						current->timescale = be32(b + 12);
						current->duration = be32(b + 16);
					}
				}
			}
			break;

		case FOURCC('h', 'd', 'l', 'r'):
			if (current) {
				unsigned char b[12];
				if (read_at(m, box.content, b, 12)) {
					current->handler = be32(b + 8);
				}
			}
			break;

		case FOURCC('c', 'h', 'a', 'p'):
			if (current && box.body_size >= 4) {
				unsigned char b[4];
				if (read_at(m, box.content, b, 4)) {
					current->chap_id = be32(b);
				}
			}
			break;

		case FOURCC('s', 't', 's', 'd'):
			if (current) {
				parse_stsd(m, current, &box);
			}
			break;

		case FOURCC('s', 't', 't', 's'):
			if (current) {
				size_t len = 0;
				unsigned char *b = load_box(m, &box, &len);
				if (b) {
					parse_stts(current, b, len);
					free(b);
				}
			}
			break;

		case FOURCC('s', 't', 's', 'c'):
			if (current) {
				size_t len = 0;
				unsigned char *b = load_box(m, &box, &len);
				if (b) {
					parse_stsc(current, b, len);
					free(b);
				}
			}
			break;

		case FOURCC('s', 't', 's', 'z'):
			if (current && box.body_size >= 12) {
				unsigned char b[12];
				if (read_at(m, box.content, b, 12)) {
					current->uniform_size = be32(b + 4);
					current->sample_count = be32(b + 8);
					current->size_table_off = box.content + 12;
					current->size_field_bits = 32;
				}
			}
			break;

		case FOURCC('s', 't', 'z', '2'):
			if (current && box.body_size >= 12) {
				unsigned char b[12];
				if (read_at(m, box.content, b, 12)) {
					current->uniform_size = 0;
					current->size_field_bits = b[7]; // 4, 8 or 16
					current->sample_count = be32(b + 8);
					current->size_table_off = box.content + 12;
				}
			}
			break;

		case FOURCC('s', 't', 'c', 'o'):
			if (current && box.body_size >= 8) {
				unsigned char b[8];
				if (read_at(m, box.content, b, 8)) {
					current->chunk_count = be32(b + 4);
					current->chunk_table_off = box.content + 8;
					current->chunk_64 = false;
				}
			}
			break;

		case FOURCC('c', 'o', '6', '4'):
			if (current && box.body_size >= 8) {
				unsigned char b[8];
				if (read_at(m, box.content, b, 8)) {
					current->chunk_count = be32(b + 4);
					current->chunk_table_off = box.content + 8;
					current->chunk_64 = true;
				}
			}
			break;

		case FOURCC('m', 'e', 't', 'a'): {
			// A FullBox everywhere except in files QuickTime wrote, where the
			// four version bytes are simply absent. Told apart by looking for
			// a box type where the first child should be.
			unsigned char probe[8];
			uint64_t child = box.content;
			if (box.body_size >= 8 && read_at(m, box.content, probe, 8)) {
				uint32_t maybe = be32(probe + 4);
				if (maybe != FOURCC('h', 'd', 'l', 'r') && maybe != FOURCC('i', 'l', 's', 't') &&
					maybe != FOURCC('k', 'e', 'y', 's')) {
					child += 4;
				}
			} else {
				child += 4;
			}
			parse_boxes(m, child, box.content + box.body_size, current, depth + 1);
			break;
		}

		case FOURCC('i', 'l', 's', 't'):
			parse_ilst(m, &box);
			break;

		case FOURCC('c', 'h', 'p', 'l'):
			parse_chpl(m, &box);
			break;

		default:
			break;
		}

		if (next <= pos) {
			return; // a zero-length box would spin forever
		}
		pos = next;
	}
}

// ---------------------------------------------------------------------------
// locating a sample
// ---------------------------------------------------------------------------

static bool size_at(mp4_file_t *m, int track_index, uint32_t index, uint32_t *out) {
	track_t *t = &m->tracks[track_index];

	if (t->uniform_size) {
		*out = t->uniform_size;
		return true;
	}
	if (index >= t->sample_count || t->size_field_bits <= 0) {
		return false;
	}

	if (m->cache_track != track_index || index < m->cache_first || index >= m->cache_first + m->cache_count) {
		if (!m->size_cache) {
			m->size_cache = malloc(SIZE_WINDOW * sizeof(uint32_t));
			if (!m->size_cache) {
				return false;
			}
		}
		uint32_t first = index;
		uint32_t want = t->sample_count - first;
		if (want > SIZE_WINDOW) {
			want = SIZE_WINDOW;
		}

		unsigned char raw[SIZE_WINDOW * 4];
		size_t bytes;
		uint64_t off;
		switch (t->size_field_bits) {
		case 32:
			bytes = (size_t)want * 4;
			off = t->size_table_off + (uint64_t)first * 4;
			break;
		case 16:
			bytes = (size_t)want * 2;
			off = t->size_table_off + (uint64_t)first * 2;
			break;
		case 8:
			bytes = want;
			off = t->size_table_off + first;
			break;
		case 4:
			// two per byte; start on a byte boundary and drop the odd first
			first &= ~1u;
			want = t->sample_count - first;
			if (want > SIZE_WINDOW) {
				want = SIZE_WINDOW;
			}
			bytes = (size_t)(want + 1) / 2;
			off = t->size_table_off + first / 2;
			break;
		default:
			return false;
		}
		if (!read_at(m, off, raw, bytes)) {
			return false;
		}
		for (uint32_t i = 0; i < want; i++) {
			switch (t->size_field_bits) {
			case 32:
				m->size_cache[i] = be32(raw + i * 4);
				break;
			case 16:
				m->size_cache[i] = be16(raw + i * 2);
				break;
			case 8:
				m->size_cache[i] = raw[i];
				break;
			default:
				m->size_cache[i] = (i & 1) ? (raw[i / 2] & 0x0F) : (raw[i / 2] >> 4);
				break;
			}
		}
		m->cache_first = first;
		m->cache_count = want;
		m->cache_track = track_index;
	}

	*out = m->size_cache[index - m->cache_first];
	return true;
}

static bool chunk_offset(const mp4_file_t *m, const track_t *t, uint32_t chunk /* 1-based */, uint64_t *out) {
	if (chunk == 0 || chunk > t->chunk_count) {
		return false;
	}
	unsigned char b[8];
	if (t->chunk_64) {
		if (!read_at(m, t->chunk_table_off + (uint64_t)(chunk - 1) * 8, b, 8)) {
			return false;
		}
		*out = be64(b);
	} else {
		if (!read_at(m, t->chunk_table_off + (uint64_t)(chunk - 1) * 4, b, 4)) {
			return false;
		}
		*out = be32(b);
	}
	return true;
}

// Where sample `index` of a track lives, and how long it is. The chunk map is
// walked run by run -- there are a handful of runs even in a long book.
//
// The fast path at the top is not a nicety. A sample's offset is its chunk's
// offset plus the sizes of every sample before it *in that chunk*, and ffmpeg
// writes audio chunks of five and a half thousand samples, so working that sum
// out from scratch for every frame re-reads kilobytes of the size table per
// twenty-three milliseconds of audio -- about a megabyte a second off the card.
// Playback asks for frame N+1 after frame N, so the answer is carried forward.
static bool frame_location(mp4_file_t *m, int track_index, uint32_t index, uint64_t *offset, uint32_t *size) {
	track_t *t = &m->tracks[track_index];
	if (index >= t->sample_count || t->stsc_count == 0 || t->chunk_count == 0) {
		return false;
	}

	if (track_index == m->seq_track && index == m->seq_index && index < m->seq_chunk_end) {
		if (!size_at(m, track_index, index, size)) {
			return false;
		}
		*offset = m->seq_offset;
		m->seq_index = index + 1;
		m->seq_offset += *size;
		return true;
	}

	uint32_t chunk = 0, chunk_first_sample = 0, chunk_last_sample = 0;
	uint64_t seen = 0;
	bool found = false;

	for (uint32_t r = 0; r < t->stsc_count; r++) {
		uint32_t first = t->stsc[r].first_chunk;
		uint32_t spc = t->stsc[r].samples_per_chunk;
		uint32_t last = (r + 1 < t->stsc_count) ? t->stsc[r + 1].first_chunk : t->chunk_count + 1;
		if (spc == 0 || last <= first) {
			continue;
		}
		uint64_t in_run = (uint64_t)(last - first) * spc;
		if ((uint64_t)index < seen + in_run) {
			uint32_t k = (uint32_t)(((uint64_t)index - seen) / spc);
			chunk = first + k;
			chunk_first_sample = (uint32_t)(seen + (uint64_t)k * spc);
			chunk_last_sample = chunk_first_sample + spc; // the first sample of the next chunk
			found = true;
			break;
		}
		seen += in_run;
	}
	if (!found) {
		return false;
	}

	uint64_t base;
	if (!chunk_offset(m, t, chunk, &base)) {
		return false;
	}

	for (uint32_t i = chunk_first_sample; i < index; i++) {
		uint32_t s = 0;
		if (!size_at(m, track_index, i, &s)) {
			return false;
		}
		base += s;
	}
	if (!size_at(m, track_index, index, size)) {
		return false;
	}
	*offset = base;

	// Hand the next sample its answer, so playing straight through a chunk
	// costs one walk rather than one per frame.
	m->seq_track = track_index;
	m->seq_index = index + 1;
	m->seq_offset = base + *size;
	m->seq_chunk_end = chunk_last_sample;
	return true;
}

// ---------------------------------------------------------------------------
// public interface
// ---------------------------------------------------------------------------

bool mp4_probe(const char *path) {
	int fd = open(path, O_RDONLY);
	if (fd < 0) {
		return false;
	}
	unsigned char head[8];
	bool ok = false;
	if (read(fd, head, 8) == 8) {
		uint32_t type = be32(head + 4);
		ok = type == FOURCC('f', 't', 'y', 'p') || type == FOURCC('m', 'o', 'o', 'v') ||
			 type == FOURCC('s', 'k', 'i', 'p') || type == FOURCC('w', 'i', 'd', 'e') ||
			 type == FOURCC('f', 'r', 'e', 'e') || type == FOURCC('m', 'd', 'a', 't');
	}
	close(fd);
	return ok;
}

mp4_file_t *mp4_open(const char *path) {
	mp4_file_t *m = calloc(1, sizeof(*m));
	if (!m) {
		return NULL;
	}
	m->audio = -1;
	m->cache_track = -1;
	m->advisory = -1;
	m->seq_frag = -1;

	m->fd = open(path, O_RDONLY);
	if (m->fd < 0) {
		free(m);
		return NULL;
	}
	if (growfile_is_growing(path)) {
		m->growing = growfile_open(path);
	}
	off_t end = lseek(m->fd, 0, SEEK_END);
	if (end <= 0 && !m->growing) {
		close(m->fd);
		free(m);
		return NULL;
	}
	m->file_size = end > 0 ? (uint64_t)end : 0;

	parse_boxes(m, 0, m->file_size, NULL, 0);

	for (int i = 0; i < m->track_count; i++) {
		track_t *t = &m->tracks[i];
		if (t->handler == FOURCC('s', 'o', 'u', 'n') && t->codec != MP4_CODEC_NONE && t->asc_len > 0) {
			if (t->sample_count > 0) {
				m->audio = i;
				break;
			}
			if (m->has_mvex || m->fmp4_scan_pos > 0) {
				m->audio = i;
				m->fragmented = true;
				break;
			}
		}
	}
	if (m->audio < 0) {
		mp4_close(m);
		return NULL;
	}
	if (m->fragmented) {
		track_t *t = &m->tracks[m->audio];
		if (m->fmp4_scan_pos == 0) {
			m->fmp4_scan_pos = m->moov_end;
		}
		if (t->trex_default_duration == 0 &&
			(m->trex_fallback_id == 0 || m->trex_fallback_id == t->id)) {
			t->trex_default_duration = m->trex_fallback_dur;
			if (t->trex_default_size == 0) {
				t->trex_default_size = m->trex_fallback_size;
			}
		}
		if (!fmp4_read_next_fragment(m) || m->fmp4_sample_count == 0) {
			mp4_close(m);
			return NULL;
		}
	}

	// Chapters: the audio track's own text track if it names one, otherwise
	// whatever `chpl` already put in the list.
	uint32_t chap = m->tracks[m->audio].chap_id;
	if (chap && m->chapter_count == 0) {
		for (int i = 0; i < m->track_count; i++) {
			if (m->tracks[i].id == chap && m->tracks[i].sample_count > 0) {
				parse_chapter_track(m, &m->tracks[i]);
				break;
			}
		}
	}
	if (m->chapter_count > 1) {
		qsort(m->chapters, (size_t)m->chapter_count, sizeof(*m->chapters), chapter_compare);
	}
	// A mark past the end of the audio is not a chapter anybody can reach --
	// it happens when a chapter file was written for a longer edit of the same
	// book -- and leaving it in the list gives a row that seeks into silence.
	double length = mp4_duration_seconds(m);
	if (length > 0) {
		while (m->chapter_count > 0 && m->chapters[m->chapter_count - 1].start >= length) {
			m->chapter_count--;
		}
	}
	// A single mark at zero is not a chapter list, it is the whole book.
	if (m->chapter_count == 1 && m->chapters[0].start <= 0.001) {
		m->chapter_count = 0;
	}

	return m;
}

void mp4_close(mp4_file_t *m) {
	if (!m) {
		return;
	}
	for (int i = 0; i < m->track_count; i++) {
		free(m->tracks[i].stsc);
		free(m->tracks[i].stts);
	}
	for (int i = 0; i < m->frag_count; i++) {
		free(m->frags[i].sizes);
		free(m->frags[i].durs);
	}
	free(m->frags);
	growfile_close(m->growing);
	free(m->chapters);
	free(m->lyrics);
	free(m->description);
	free(m->size_cache);
	if (m->fd >= 0) {
		close(m->fd);
	}
	free(m);
}

mp4_codec_t mp4_audio_codec(const mp4_file_t *m) {
	if (!m || m->audio < 0) {
		return MP4_CODEC_NONE;
	}
	return m->tracks[m->audio].codec;
}

bool mp4_is_fragmented(const mp4_file_t *m) {
	return m != NULL && m->fragmented;
}

bool mp4_has_video(const mp4_file_t *m) {
	if (!m) {
		return false;
	}
	for (int i = 0; i < m->track_count; i++) {
		// A single frame is cover art written as a video track -- some
		// encoders do this -- and must not disqualify an album.
		if (m->tracks[i].handler == FOURCC('v', 'i', 'd', 'e') && m->tracks[i].sample_count > 1) {
			return true;
		}
	}
	return false;
}

bool mp4_file_has_video(const char *path) {
	mp4_file_t *m = mp4_open(path);
	if (!m) {
		// Not an MP4 this code can read: there is no video to keep out, and
		// the caller will not index it anyway.
		return false;
	}
	bool video = mp4_has_video(m);
	mp4_close(m);
	return video;
}

const unsigned char *mp4_audio_config(const mp4_file_t *m, int *len) {
	if (!m || m->audio < 0) {
		return NULL;
	}
	if (len) {
		*len = m->tracks[m->audio].asc_len;
	}
	return m->tracks[m->audio].asc;
}

int mp4_audio_channels(const mp4_file_t *m) {
	return (m && m->audio >= 0) ? (int)m->tracks[m->audio].ch : 0;
}

int mp4_audio_sample_rate(const mp4_file_t *m) {
	return (m && m->audio >= 0) ? (int)m->tracks[m->audio].sr : 0;
}

uint16_t mp4_audio_volume(const mp4_file_t *m) {
	if (!m || m->audio < 0) {
		return 0x0100;
	}
	const track_t *track = &m->tracks[m->audio];
	return track->has_volume ? track->volume : 0x0100;
}

bool mp4_audio_gapless(const mp4_file_t *m, uint64_t *priming, uint64_t *length, uint32_t *timescale) {
	if (!m || m->audio < 0) {
		return false;
	}
	const track_t *t = &m->tracks[m->audio];
	if (t->timescale == 0) {
		return false;
	}
	*timescale = t->timescale;

	// " 00000000 00000840 000001CA 00000000003F31F6 ...": zero, priming,
	// padding, then the real length, all in hex.
	if (m->itunsmpb[0]) {
		unsigned long long f[4] = {0};
		if (sscanf(m->itunsmpb, " %llx %llx %llx %llx", &f[0], &f[1], &f[2], &f[3]) == 4 && f[3] > 0) {
			*priming = f[1];
			*length = f[3];
			return true;
		}
	}
	if (t->has_edit && m->movie_timescale > 0 && t->edit_duration > 0) {
		*priming = (uint64_t)t->edit_media_time;
		*length = t->edit_duration * t->timescale / m->movie_timescale;
		return true;
	}
	return false;
}

double mp4_duration_seconds(const mp4_file_t *m) {
	if (!m || m->audio < 0) {
		return 0;
	}
	const track_t *t = &m->tracks[m->audio];
	if (t->timescale == 0) {
		return 0;
	}
	if (t->duration) {
		return (double)t->duration / (double)t->timescale;
	}
	if (m->fragmented) {
		if (m->mvex_duration > 0 && m->movie_timescale > 0) {
			return (double)m->mvex_duration / (double)m->movie_timescale;
		}
		if (m->movie_duration > 0 && m->movie_timescale > 0) {
			return (double)m->movie_duration / (double)m->movie_timescale;
		}
		if (m->sidx_duration_secs > 0.0) {
			return m->sidx_duration_secs;
		}
		return (double)m->fmp4_total_ticks / (double)t->timescale;
	}
	uint64_t ticks = 0;
	for (uint32_t i = 0; i < t->stts_count; i++) {
		ticks += (uint64_t)t->stts[i].count * t->stts[i].delta;
	}
	return (double)ticks / (double)t->timescale;
}

uint32_t mp4_audio_frame_count(const mp4_file_t *m) {
	if (!m || m->audio < 0) {
		return 0;
	}
	return m->fragmented ? m->fmp4_sample_count : m->tracks[m->audio].sample_count;
}

int mp4_audio_bitrate_kbps(const mp4_file_t *m) {
	if (!m || m->audio < 0) {
		return 0;
	}
	const track_t *t = &m->tracks[m->audio];
	// The average when present, the maximum when the average is zero: many
	// encoders fill in only the latter, and for a constant-bitrate stream --
	// which is what streaming services send -- the two are the same number.
	uint32_t bps = t->avg_bitrate ? t->avg_bitrate : t->max_bitrate;
	if (bps == 0) {
		return 0;
	}
	// Bits per second to kbps, rounded: 320000 -> 320, 319998 -> 320.
	return (int)((bps + 500) / 1000);
}

uint32_t mp4_max_frame_size(const mp4_file_t *m) {
	// Exact when every frame is the same length; otherwise unknown, because
	// finding the real maximum means reading the whole size table -- six
	// megabytes for a long book, for a number the grow-on-demand path in
	// mp4_read_audio_frame() supplies for free.
	return (m && m->audio >= 0) ? m->tracks[m->audio].uniform_size : 0;
}

int mp4_read_audio_frame(mp4_file_t *m, uint32_t index, unsigned char *buf, uint32_t buf_size) {
	if (!m || m->audio < 0) {
		return 0;
	}
	uint64_t offset = 0;
	uint32_t size = 0;
	bool ok = m->fragmented ? fmp4_frame_location(m, index, &offset, &size)
							: frame_location(m, m->audio, index, &offset, &size);
	if (!ok || size == 0) {
		return 0;
	}
	if (size > buf_size) {
		return -(int)size;
	}
	if (!read_at(m, offset, buf, size)) {
		return 0;
	}
	return (int)size;
}

double mp4_frame_time(const mp4_file_t *m, uint32_t index) {
	if (!m || m->audio < 0) {
		return 0;
	}
	const track_t *t = &m->tracks[m->audio];
	if (t->timescale == 0) {
		return 0;
	}
	if (m->fragmented) {
		int lo = 0, hi = m->frag_count - 1;
		while (lo <= hi) {
			int mid = lo + (hi - lo) / 2;
			const mp4_frag_t *f = &m->frags[mid];
			if (index < f->first_index) {
				hi = mid - 1;
			} else if (index >= f->first_index + f->count) {
				lo = mid + 1;
			} else {
				uint32_t local = index - f->first_index;
				uint64_t ticks = f->start_ticks;
				if (f->durs) {
					for (uint32_t i = 0; i < local; i++) ticks += f->durs[i];
				} else {
					ticks += (uint64_t)local * f->default_dur;
				}
				return (double)ticks / (double)t->timescale;
			}
		}
		return (double)m->fmp4_total_ticks / (double)t->timescale;
	}
	uint64_t ticks = 0, seen = 0;
	for (uint32_t r = 0; r < t->stts_count; r++) {
		uint64_t count = t->stts[r].count;
		if ((uint64_t)index < seen + count) {
			ticks += ((uint64_t)index - seen) * t->stts[r].delta;
			return (double)ticks / (double)t->timescale;
		}
		seen += count;
		ticks += count * t->stts[r].delta;
	}
	return (double)ticks / (double)t->timescale;
}

uint32_t mp4_frame_at_time(const mp4_file_t *m, double secs) {
	if (!m || m->audio < 0) {
		return 0;
	}
	const track_t *t = &m->tracks[m->audio];
	if (t->timescale == 0 || secs <= 0) {
		return 0;
	}
	uint64_t want = (uint64_t)(secs * (double)t->timescale);
	if (m->fragmented) {
		// Parse ahead only while bytes are already buffered so seeking never
		// blocks waiting for undownloaded tail fragments.
		while (want >= m->fmp4_total_ticks && !m->fmp4_eof) {
			if (m->growing && growfile_active(m->growing)) {
				long done = 0, total = 0;
				if (growfile_span(m->growing, &done, &total)) {
					if ((uint64_t)done <= m->fmp4_scan_pos + 4096) {
						break;
					}
				} else {
					break;
				}
			}
			if (!fmp4_read_next_fragment(m)) {
				break;
			}
		}
		if (m->frag_count == 0) {
			return 0;
		}
		for (int i = 0; i < m->frag_count; i++) {
			const mp4_frag_t *f = &m->frags[i];
			if (want < f->start_ticks + f->dur_ticks) {
				uint64_t ticks = f->start_ticks;
				for (uint32_t k = 0; k < f->count; k++) {
					uint32_t d = f->durs ? f->durs[k] : f->default_dur;
					if (d == 0 || want < ticks + d) {
						return f->first_index + k;
					}
					ticks += d;
				}
				return f->first_index + (f->count ? f->count - 1 : 0);
			}
		}
		return m->fmp4_sample_count ? m->fmp4_sample_count - 1 : 0;
	}
	uint64_t ticks = 0, seen = 0;
	for (uint32_t r = 0; r < t->stts_count; r++) {
		uint64_t count = t->stts[r].count;
		uint64_t delta = t->stts[r].delta;
		if (delta == 0) {
			seen += count;
			continue;
		}
		uint64_t span = count * delta;
		if (want < ticks + span) {
			uint64_t index = seen + (want - ticks) / delta;
			return index >= t->sample_count ? t->sample_count - 1 : (uint32_t)index;
		}
		ticks += span;
		seen += count;
	}
	return t->sample_count ? t->sample_count - 1 : 0;
}

int mp4_chapter_count(const mp4_file_t *m) { return m ? m->chapter_count : 0; }

const mp4_chapter_t *mp4_chapter(const mp4_file_t *m, int index) {
	if (!m || index < 0 || index >= m->chapter_count) {
		return NULL;
	}
	return &m->chapters[index];
}

int mp4_chapter_at_time(const mp4_file_t *m, double secs) {
	if (!m || m->chapter_count == 0) {
		return -1;
	}
	int found = 0;
	for (int i = 0; i < m->chapter_count; i++) {
		if (m->chapters[i].start <= secs + 0.001) {
			found = i;
		} else {
			break;
		}
	}
	return found;
}

const char *mp4_tag_title(const mp4_file_t *m) { return m ? m->title : ""; }
const char *mp4_tag_artist(const mp4_file_t *m) { return m ? m->artist : ""; }
const char *mp4_tag_album_artist(const mp4_file_t *m) { return m ? m->album_artist : ""; }
bool mp4_tag_compilation(const mp4_file_t *m) { return m && m->compilation; }
int mp4_tag_advisory(const mp4_file_t *m) {
	if (!m) {
		return 0;
	}
	return m->advisory >= 0 ? m->advisory : m->freeform_advisory;
}
const char *mp4_tag_album(const mp4_file_t *m) { return m ? m->album : ""; }
const char *mp4_tag_genre(const mp4_file_t *m) { return m ? m->genre : ""; }
int mp4_tag_year(const mp4_file_t *m) { return m ? m->year : 0; }
const char *mp4_tag_date(const mp4_file_t *m) { return m ? m->date : ""; }

const char *mp4_tag_series(const mp4_file_t *m) { return m ? m->series : ""; }

const char *mp4_tag_series_part(const mp4_file_t *m) { return m ? m->series_part : ""; }
const char *mp4_tag_lyrics(const mp4_file_t *m) { return m ? m->lyrics : NULL; }

const char *mp4_tag_description(const mp4_file_t *m) { return m ? m->description : NULL; }

int mp4_tag_description_rank(const mp4_file_t *m) { return m ? m->description_rank : 0; }

const char *mp4_tag_freeform(const mp4_file_t *m, const char *name) {
	if (!m || !name) {
		return NULL;
	}
	for (int i = 0; i < m->freeform_count; i++) {
		if (strcasecmp(m->freeform[i].name, name) == 0) {
			return m->freeform[i].value;
		}
	}
	return NULL;
}
const char *mp4_tag_itunnorm(const mp4_file_t *m) { return m ? m->itunnorm : ""; }
int mp4_tag_track_number(const mp4_file_t *m) { return m ? m->track_number : 0; }
int mp4_tag_disc_number(const mp4_file_t *m) { return m ? m->disc_number : 0; }

bool mp4_cover_art(const mp4_file_t *m, uint64_t *offset, uint32_t *size, bool *is_png) {
	if (!m || m->cover_size == 0) {
		return false;
	}
	if (offset) {
		*offset = m->cover_off;
	}
	if (size) {
		*size = m->cover_size;
	}
	if (is_png) {
		*is_png = m->cover_png;
	}
	return true;
}
