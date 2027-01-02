#include "sonixlink.h"
#include "sonixlink_bt.h"

#include "src/system/core/respath.h"

#include <arpa/inet.h>
#include <dirent.h>
#include <limits.h>
#include <errno.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <pthread.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <time.h>
#include <unistd.h>

#include "src/system/addons/addons.h"
#include "src/system/addons/extplugins.h"
#include "src/system/audio/alsa-controls.h"
#include "src/system/audio/audio.h"
#include "src/system/audio/autoeq_out.h"
#include "src/system/audio/eq.h"
#include "src/system/audio/replaygain.h"
#include "src/system/audio/usbdac.h"
#include "src/system/core/lang.h"
#include "src/system/core/logging.h"
#include "src/system/device/axpcharge.h"
#include "src/system/device/led.h"
#include "src/system/device/opmode.h"
#include "src/system/device/ota.h"
#include "src/system/device/screenshot.h"
#include "src/system/input/keymap.h"
#include "src/system/core/region.h"
#include "src/system/library/albumart.h"
#include "src/system/image/art_shrink.h"
#include "src/system/core/config.h"
#include "src/system/library/cue.h"
#include "src/system/playback/playlist.h"
// SQLite is vendored: this header, not the system's.
#include "src/system/db/sqlite3.h"
#include "src/system/device/sysinfo.h"
#include "src/system/core/utils.h"
#include "src/system/net/wifi.h"
#include "src/system/streaming/stockkeys.h"
#include "src/system/streaming/streamkeys.h"
#include "src/system/streaming/ytmusic.h"

// ---------------------------------------------------------------------------
// The numbers
// ---------------------------------------------------------------------------

#define BEACON_PORT 7801
#define BEACON_MS 2000
#define TICK_MS 200

// A phone counts as present for this long after its last request. The app
// polls every few seconds for as long as it is connected (its heartbeat), so
// this outlasts several missed polls on a busy network or a phone that has
// briefly held its network back. An app that leaves on purpose says so with
// /api/bye and is forgotten at once.
#define PEER_ALIVE_MS 20000

// The most rows one /api/browse answer carries: the file browser's own ceiling.
#define BROWSE_MAX 5000

#define MDNS_ADDR "224.0.0.251"
#define MDNS_PORT 5353
#define MDNS_TTL 120
#define MDNS_ANNOUNCE_MS 30000

#define SERVICE_TYPE "_sonixlink._tcp.local"

#define NAME_PATH RESOURCE_DIR "/bt_name"
#define DEFAULT_NAME "Sonix Player"

#define CMD_QUEUE_LEN 16
// One more than a phone polling over Wi-Fi needs at once, plus the Bluetooth
// link, which keeps its slot for as long as it stays up.
#define MAX_CLIENTS 6

// A Bluetooth link with no request for this long is closed: the app sends one
// every few seconds for as long as it is connected.
#define PERSISTENT_IDLE_MS 30000
#define PENDING_LINKS 2

// How much of a request is read before it is judged nonsense. These are short.
#define REQUEST_MAX 2048

// ---------------------------------------------------------------------------
// Shared state
// ---------------------------------------------------------------------------

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_t worker;
static bool worker_running;
static bool enabled;
static bool nii_enabled;
static bool allow_control;
static bool verbose;
static char auth_code[SONIXLINK_CODE_LEN + 1];
static int auth_fail_count;
static uint32_t auth_lockout_until_ms;

#define SONIXLINK_AUTH_MAX_FAILS 5
#define SONIXLINK_AUTH_LOCKOUT_MS 60000u

static char peer_text[64];
static char address_text[64];
static uint32_t last_seen_ms;
static uint32_t last_active_ms;
static uint32_t enabled_since_ms;

static char db_path[600];
static char thumbs_path[600];
static char card_root[600];
static char device_name_text[128];

static sonixlink_state_t g_state;
static bool have_state;

static sonixlink_command_t queue[CMD_QUEUE_LEN];
static int queue_head;
static int queue_count;
static char pending_path[SONIXLINK_PATH_MAX];

// The queue window the interface last handed over. One arena of packed strings
// plus an index: two hundred paths cost about sixteen kilobytes rather than the
// hundred a fixed-width array of the same length would take.
// Bluetooth links handed over by sonixlink_bt.c, waiting for the worker to give
// them a client slot.
static int pending_links[PENDING_LINKS];
static int pending_link_count;

static char *queue_arena;
static size_t queue_arena_len;
static int queue_offsets[SONIXLINK_QUEUE_WINDOW];
static int queue_window_count;
static int queue_window_first;
static int queue_total;
static int queue_position;
static unsigned queue_revision;
static int queue_wanted = -1;

static uint32_t now_ms(void) {
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (uint32_t)(ts.tv_sec * 1000u + (uint32_t)(ts.tv_nsec / 1000000));
}

// ---------------------------------------------------------------------------
// The public face
// ---------------------------------------------------------------------------

static void push_command_list(sonixlink_command_kind_t kind, int arg, const char *path, int list,
							  const char *value) {
	pthread_mutex_lock(&lock);
	if (queue_count < CMD_QUEUE_LEN) {
		sonixlink_command_t *slot = &queue[(queue_head + queue_count) % CMD_QUEUE_LEN];
		memset(slot, 0, sizeof(*slot));
		slot->kind = kind;
		slot->arg = arg;
		if (path && path[0]) {
			snprintf(slot->path, sizeof(slot->path), "%s", path);
			// Kept as well for sonixlink_take_path(), which predates commands
			// carrying their own.
			snprintf(pending_path, sizeof(pending_path), "%s", path);
		}
		slot->list = list;
		if (value && value[0]) {
			snprintf(slot->value, sizeof(slot->value), "%s", value);
		}
		queue_count++;
	}
	pthread_mutex_unlock(&lock);
}

// A command carrying a selection: `paths` (owned from here on, freed when the
// command cannot be queued) and the list or playlist it is about.
static void push_command_paths(sonixlink_command_kind_t kind, int arg, char *paths, int path_count,
							   const char *value) {
	pthread_mutex_lock(&lock);
	if (queue_count < CMD_QUEUE_LEN) {
		sonixlink_command_t *slot = &queue[(queue_head + queue_count) % CMD_QUEUE_LEN];
		memset(slot, 0, sizeof(*slot));
		slot->kind = kind;
		slot->arg = arg;
		if (value && value[0]) {
			snprintf(slot->value, sizeof(slot->value), "%s", value);
		}
		slot->paths = paths;
		slot->path_count = path_count;
		paths = NULL;
		queue_count++;
	}
	pthread_mutex_unlock(&lock);
	free(paths);
}

// A command filled in by the caller, for the queue page's ones with numbers of
// their own. `paths`, when set, is owned from here on.
static void push_command_whole(sonixlink_command_t *cmd) {
	pthread_mutex_lock(&lock);
	if (queue_count < CMD_QUEUE_LEN) {
		queue[(queue_head + queue_count) % CMD_QUEUE_LEN] = *cmd;
		cmd->paths = NULL;
		queue_count++;
	}
	pthread_mutex_unlock(&lock);
	free(cmd->paths);
	cmd->paths = NULL;
}

void sonixlink_command_free(sonixlink_command_t *cmd) {
	if (!cmd) {
		return;
	}
	free(cmd->paths);
	cmd->paths = NULL;
	cmd->path_count = 0;
}

static void push_command_path(sonixlink_command_kind_t kind, int arg, const char *path) {
	push_command_list(kind, arg, path, SONIXLINK_LIST_ALL, NULL);
}

static void push_command(sonixlink_command_kind_t kind, int arg) { push_command_path(kind, arg, NULL); }

bool sonixlink_take_command(sonixlink_command_t *out) {
	bool got = false;
	pthread_mutex_lock(&lock);
	if (queue_count > 0) {
		*out = queue[queue_head];
		queue_head = (queue_head + 1) % CMD_QUEUE_LEN;
		queue_count--;
		got = true;
	}
	pthread_mutex_unlock(&lock);
	return got;
}

void sonixlink_take_path(char *out, size_t out_size) {
	if (!out || out_size == 0) {
		return;
	}
	pthread_mutex_lock(&lock);
	snprintf(out, out_size, "%s", pending_path);
	pthread_mutex_unlock(&lock);
}

void sonixlink_publish_queue(int total, int position, int first, const char *const *paths, int count,
							 unsigned revision) {
	if (count < 0) {
		count = 0;
	}
	if (count > SONIXLINK_QUEUE_WINDOW) {
		count = SONIXLINK_QUEUE_WINDOW;
	}

	size_t needed = 1;
	for (int i = 0; i < count; i++) {
		needed += (paths && paths[i]) ? strlen(paths[i]) + 1 : 1;
	}

	char *arena = malloc(needed);
	if (!arena) {
		return;
	}
	int offsets[SONIXLINK_QUEUE_WINDOW];
	size_t at = 0;
	for (int i = 0; i < count; i++) {
		const char *p = (paths && paths[i]) ? paths[i] : "";
		offsets[i] = (int)at;
		size_t n = strlen(p) + 1;
		memcpy(arena + at, p, n);
		at += n;
	}

	pthread_mutex_lock(&lock);
	free(queue_arena);
	queue_arena = arena;
	queue_arena_len = at;
	memcpy(queue_offsets, offsets, sizeof(int) * (size_t)count);
	queue_window_count = count;
	queue_window_first = first < 0 ? 0 : first;
	queue_total = total < 0 ? 0 : total;
	queue_position = position;
	queue_revision = revision;
	pthread_mutex_unlock(&lock);
}

int sonixlink_queue_wanted(void) {
	pthread_mutex_lock(&lock);
	int wanted = queue_wanted;
	pthread_mutex_unlock(&lock);
	return wanted;
}

static void art_prepare_for(const char *path);

void sonixlink_publish(const sonixlink_state_t *state) {
	if (!state) {
		return;
	}
	pthread_mutex_lock(&lock);
	bool new_track = strcmp(g_state.path, state->path) != 0;
	g_state = *state;
	have_state = true;
	pthread_mutex_unlock(&lock);
	if (new_track) {
		art_prepare_for(state->path);
	}
}

void sonixlink_adopt_link(int fd) {
	if (fd < 0) {
		return;
	}
	pthread_mutex_lock(&lock);
	bool kept = enabled && pending_link_count < PENDING_LINKS;
	if (kept) {
		pending_links[pending_link_count++] = fd;
	}
	pthread_mutex_unlock(&lock);
	if (!kept) {
		close(fd);
	}
}

// Provided by src/system/device/power.c without pulling lvgl.h into src/system/.
extern int power_get_temp_c(void);
extern bool power_thermal_throttled(void);
extern bool power_charge_limit_supported(void);
extern bool power_charging_held(void);

bool sonixlink_is_connected(void) {
	pthread_mutex_lock(&lock);
	bool recent = last_seen_ms != 0 && (uint32_t)(now_ms() - last_seen_ms) < PEER_ALIVE_MS;
	pthread_mutex_unlock(&lock);
	return recent;
}

uint32_t sonixlink_idle_ms(void) {
	pthread_mutex_lock(&lock);
	if (!enabled && !nii_enabled) {
		pthread_mutex_unlock(&lock);
		return 0;
	}
	uint32_t ref = enabled_since_ms;
	if (last_seen_ms != 0 && (ref == 0 || (int32_t)(last_seen_ms - ref) > 0)) {
		ref = last_seen_ms;
	}
	uint32_t idle = ref ? (uint32_t)(now_ms() - ref) : 0;
	pthread_mutex_unlock(&lock);
	return idle;
}

uint32_t sonixlink_active_idle_ms(void) {
	pthread_mutex_lock(&lock);
	if (!enabled && !nii_enabled) {
		pthread_mutex_unlock(&lock);
		return 0;
	}
	uint32_t ref = enabled_since_ms;
	if (last_active_ms != 0 && (ref == 0 || (int32_t)(last_active_ms - ref) > 0)) {
		ref = last_active_ms;
	}
	uint32_t idle = ref ? (uint32_t)(now_ms() - ref) : 0;
	pthread_mutex_unlock(&lock);
	return idle;
}

void sonixlink_peer(char *out, size_t out_size) {
	if (!out || out_size == 0) {
		return;
	}
	pthread_mutex_lock(&lock);
	snprintf(out, out_size, "%s", peer_text);
	pthread_mutex_unlock(&lock);
}

void sonixlink_address(char *out, size_t out_size) {
	if (!out || out_size == 0) {
		return;
	}
	pthread_mutex_lock(&lock);
	snprintf(out, out_size, "%s", address_text);
	pthread_mutex_unlock(&lock);
}

void sonixlink_set_db_path(const char *path) {
	pthread_mutex_lock(&lock);
	snprintf(db_path, sizeof(db_path), "%s", path ? path : "");
	pthread_mutex_unlock(&lock);
}

static void export_web_ui_to_sd(const char *root);
static void get_card_root_copy(char *out, size_t out_sz);
static int theme_name_to_id(const char *name);

static long bl_min = 1;
static long bl_max = 255;

void sonixlink_set_backlight_range(long min_val, long max_val) {
	pthread_mutex_lock(&lock);
	if (max_val > min_val) {
		bl_min = min_val;
		bl_max = max_val;
	}
	pthread_mutex_unlock(&lock);
}

void sonixlink_set_card_root(const char *path) {
	pthread_mutex_lock(&lock);
	snprintf(card_root, sizeof(card_root), "%s", path ? path : "");
	// Without the trailing slash, so "<root>/" and "<root>" compare the same.
	size_t n = strlen(card_root);
	while (n > 1 && card_root[n - 1] == '/') {
		card_root[--n] = '\0';
	}
	char copy[sizeof(card_root)];
	snprintf(copy, sizeof(copy), "%s", card_root);
	pthread_mutex_unlock(&lock);
	if (copy[0]) {
		export_web_ui_to_sd(copy);
	}
}

static pthread_mutex_t thumbs_db_lock = PTHREAD_MUTEX_INITIALIZER;
static sqlite3 *thumbs_db;
static char thumbs_db_path[600];

void sonixlink_set_thumbs_path(const char *path) {
	pthread_mutex_lock(&lock);
	snprintf(thumbs_path, sizeof(thumbs_path), "%s", path ? path : "");
	pthread_mutex_unlock(&lock);

	pthread_mutex_lock(&thumbs_db_lock);
	if (thumbs_db && (!path || !path[0] || strcmp(thumbs_db_path, path) != 0)) {
		sqlite3_close(thumbs_db);
		thumbs_db = NULL;
		thumbs_db_path[0] = '\0';
	}
	pthread_mutex_unlock(&thumbs_db_lock);
}

static void generate_auth_code_locked(void) {
	static const char alphabet[] = "23456789ABCDEFGHJKLMNPQRSTUVWXYZ";
	unsigned char rnd[SONIXLINK_CODE_LEN];
	size_t got = 0;
	int fd = open("/dev/urandom", O_RDONLY);
	if (fd >= 0) {
		while (got < sizeof(rnd)) {
			ssize_t n = read(fd, rnd + got, sizeof(rnd) - got);
			if (n < 0 && errno == EINTR) continue;
			if (n <= 0) break;
			got += (size_t)n;
		}
		close(fd);
	}
	if (got != sizeof(rnd)) {
		struct timespec ts;
		clock_gettime(CLOCK_MONOTONIC, &ts);
		uint32_t seed = (uint32_t)ts.tv_nsec ^ ((uint32_t)ts.tv_sec << 11) ^ (uint32_t)getpid();
		for (size_t i = 0; i < sizeof(rnd); i++) {
			seed = seed * 1664525u + 1013904223u;
			rnd[i] = (unsigned char)(seed >> 24);
		}
	}
	for (size_t i = 0; i < SONIXLINK_CODE_LEN; i++) {
		auth_code[i] = alphabet[rnd[i] & 31];
	}
	auth_code[SONIXLINK_CODE_LEN] = '\0';
}

void sonixlink_get_code(char *out, size_t out_size) {
	if (!out || out_size == 0) return;
	pthread_mutex_lock(&lock);
	if (nii_enabled && allow_control && auth_code[0] == '\0') {
		generate_auth_code_locked();
	}
	snprintf(out, out_size, "%s", (nii_enabled && allow_control) ? auth_code : "");
	pthread_mutex_unlock(&lock);
}

bool sonixlink_get_allow_control(void) {
	pthread_mutex_lock(&lock);
	bool on = allow_control;
	pthread_mutex_unlock(&lock);
	return on;
}

void sonixlink_set_allow_control(bool allow) {
	pthread_mutex_lock(&lock);
	allow_control = allow;
	auth_fail_count = 0;
	auth_lockout_until_ms = 0;
	if (allow && nii_enabled) {
		generate_auth_code_locked();
	} else {
		auth_code[0] = '\0';
	}
	pthread_mutex_unlock(&lock);
	config_set_int("wireless", "sonixlink_allow_control", allow ? 1 : 0);
	config_save();
}

bool niihub_get_enabled(void) {
	pthread_mutex_lock(&lock);
	bool on = nii_enabled;
	pthread_mutex_unlock(&lock);
	return on;
}

void niihub_set_enabled(bool on) {
#ifdef __EMSCRIPTEN__
	(void)on;
	return;
#endif
	bool regenerated = false;
	pthread_mutex_lock(&lock);
	bool was = nii_enabled;
	nii_enabled = on;
	if (on && !was) {
		uint32_t t = now_ms();
		enabled_since_ms = t;
		last_active_ms = t;
		if (last_seen_ms != 0 && (uint32_t)(t - last_seen_ms) >= PEER_ALIVE_MS) {
			last_seen_ms = 0;
		}
	} else if (!on && !enabled) {
		enabled_since_ms = 0;
		last_seen_ms = 0;
		last_active_ms = 0;
	}
	auth_fail_count = 0;
	auth_lockout_until_ms = 0;
	if (on && allow_control && (!was || auth_code[0] == '\0')) {
		generate_auth_code_locked();
		regenerated = true;
	} else if (!on || !allow_control) {
		auth_code[0] = '\0';
	}
	pthread_mutex_unlock(&lock);
	if (regenerated) {
		printf("niihub: generated new web pairing code\n");
	}
	config_set_int("wireless", "nii_hub", on ? 1 : 0);
	config_save();
}

bool sonixlink_get_enabled(void) {
	pthread_mutex_lock(&lock);
	bool on = enabled;
	pthread_mutex_unlock(&lock);
	return on;
}

void sonixlink_set_enabled(bool on) {
#ifdef __EMSCRIPTEN__
	(void)on;
	return;
#endif
	pthread_mutex_lock(&lock);
	bool was = enabled;
	enabled = on;
	if (on && !was) {
		uint32_t t = now_ms();
		enabled_since_ms = t;
		last_active_ms = t;
		if (last_seen_ms != 0 && (uint32_t)(t - last_seen_ms) >= PEER_ALIVE_MS) {
			last_seen_ms = 0;
		}
	} else if (!on && !nii_enabled) {
		enabled_since_ms = 0;
		last_seen_ms = 0;
		last_active_ms = 0;
	}
	pthread_mutex_unlock(&lock);
	config_set_int("wireless", "sonixlink", on ? 1 : 0);
	config_save();
}

// ---------------------------------------------------------------------------
// The device's own details
// ---------------------------------------------------------------------------

static void read_device_name(char *out, size_t out_size) {
	FILE *f = fopen(NAME_PATH, "r");
	if (f) {
		if (fgets(out, (int)out_size, f)) {
			out[strcspn(out, "\r\n")] = '\0';
			fclose(f);
			if (out[0]) {
				return;
			}
		} else {
			fclose(f);
		}
	}
	snprintf(out, out_size, "%s", DEFAULT_NAME);
}

// The address to announce. The Wi-Fi module's own answer first; the interface
// list is the fallback, which is also what makes this work on a desktop where
// there is no wlan0 to ask about.
static bool local_address(char *out, size_t out_size) {
#ifdef __EMSCRIPTEN__
	if (out && out_size) {
		out[0] = '\0';
	}
	return false;
#endif
	wifi_status_t status;
	wifi_get_status(&status);
	if (status.ip[0]) {
		snprintf(out, out_size, "%s", status.ip);
		return true;
	}

	struct ifaddrs *list = NULL;
	if (getifaddrs(&list) != 0) {
		return false;
	}
	bool found = false;
	for (struct ifaddrs *it = list; it && !found; it = it->ifa_next) {
		if (!it->ifa_addr || it->ifa_addr->sa_family != AF_INET) {
			continue;
		}
		if (!(it->ifa_flags & IFF_UP) || (it->ifa_flags & IFF_LOOPBACK)) {
			continue;
		}
		struct sockaddr_in *in = (struct sockaddr_in *)it->ifa_addr;
		if (inet_ntop(AF_INET, &in->sin_addr, out, (socklen_t)out_size)) {
			found = true;
		}
	}
	freeifaddrs(list);
	return found;
}

// ---------------------------------------------------------------------------
// A growable byte buffer, for building a reply
// ---------------------------------------------------------------------------

typedef struct {
	char *data;
	size_t len;
	size_t cap;
	bool failed;
} buf_t;

static void buf_free(buf_t *b) {
	free(b->data);
	memset(b, 0, sizeof(*b));
}

static bool buf_room(buf_t *b, size_t extra) {
	if (b->failed) {
		return false;
	}
	if (b->len + extra + 1 <= b->cap) {
		return true;
	}
	size_t want = b->cap ? b->cap : 512;
	while (want < b->len + extra + 1) {
		want *= 2;
	}
	char *grown = realloc(b->data, want);
	if (!grown) {
		b->failed = true;
		return false;
	}
	b->data = grown;
	b->cap = want;
	return true;
}

static void buf_add(buf_t *b, const char *text, size_t len) {
	if (!buf_room(b, len)) {
		return;
	}
	memcpy(b->data + b->len, text, len);
	b->len += len;
	b->data[b->len] = '\0';
}

static void buf_str(buf_t *b, const char *text) { buf_add(b, text, strlen(text)); }

static void buf_fmt(buf_t *b, const char *fmt, ...) __attribute__((format(printf, 2, 3)));

static void buf_fmt(buf_t *b, const char *fmt, ...) {
	char line[1024];
	va_list ap;
	va_start(ap, fmt);
	int n = vsnprintf(line, sizeof(line), fmt, ap);
	va_end(ap);
	if (n > 0) {
		buf_add(b, line, (size_t)n < sizeof(line) ? (size_t)n : sizeof(line) - 1);
	}
}

// A JSON string, with the five characters JSON insists on and anything below a
// space written as \u00xx. Bytes above 127 go through untouched: the index
// holds UTF-8 and JSON carries UTF-8.
static void buf_json_string(buf_t *b, const char *text) {
	buf_str(b, "\"");
	for (const unsigned char *p = (const unsigned char *)(text ? text : ""); *p; p++) {
		switch (*p) {
		case '"':
			buf_str(b, "\\\"");
			break;
		case '\\':
			buf_str(b, "\\\\");
			break;
		case '\n':
			buf_str(b, "\\n");
			break;
		case '\r':
			buf_str(b, "\\r");
			break;
		case '\t':
			buf_str(b, "\\t");
			break;
		default:
			if (*p < 0x20) {
				buf_fmt(b, "\\u%04x", *p);
			} else {
				buf_add(b, (const char *)p, 1);
			}
			break;
		}
	}
	buf_str(b, "\"");
}

static void buf_json_field(buf_t *b, const char *name, const char *value, bool comma) {
	buf_fmt(b, "\"%s\":", name);
	buf_json_string(b, value);
	if (comma) {
		buf_str(b, ",");
	}
}

// ---------------------------------------------------------------------------
// One client
//
// A request is short and a reply is usually short; the index file is the
// exception and is sent straight from disk in pieces, so a library of any size
// costs one buffer of a few kilobytes rather than its own size in memory.
// ---------------------------------------------------------------------------

typedef struct {
	int fd;
	char request[REQUEST_MAX];
	size_t request_len;

	buf_t out;	 // headers, and the body when it is not a file
	size_t sent; // how much of `out` has gone

	FILE *file;			// the index file, while one is being sent
	long file_left;		// how much of it is left
	uint32_t opened_ms; // when this client arrived (or last asked), so a stalled one can go

	// A Bluetooth link: one connection carries every request, so a finished
	// reply readies it for the next one instead of closing it.
	bool persistent;

	// A request with a body (a selection of tracks): how long the body is,
	// and as much of it as has arrived.
	size_t body_want;
	buf_t body;
} client_t;

static client_t clients[MAX_CLIENTS];

static const char *connection_header(const client_t *c) {
	return c->persistent ? "Connection: keep-alive\r\n\r\n" : "Connection: close\r\n\r\n";
}

// A reply has gone out whole: a persistent link waits for its next request, any
// other connection is closed.
static void client_done(client_t *c);

static void client_close(client_t *c) {
	if (c->fd >= 0) {
		close(c->fd);
	}
	if (c->file) {
		fclose(c->file);
	}
	buf_free(&c->out);
	buf_free(&c->body);
	memset(c, 0, sizeof(*c));
	c->fd = -1;
}

static void client_done(client_t *c) {
	if (!c->persistent) {
		client_close(c);
		return;
	}
	if (c->file) {
		fclose(c->file);
		c->file = NULL;
	}
	c->file_left = 0;
	buf_free(&c->out);
	buf_free(&c->body);
	c->body_want = 0;
	c->sent = 0;
	c->request_len = 0;
	c->request[0] = '\0';
	c->opened_ms = now_ms();
}

// ---------------------------------------------------------------------------
// Replies
// ---------------------------------------------------------------------------

static void reply_raw(client_t *c, const char *status, const char *type, const char *body, size_t body_len) {
	buf_fmt(&c->out, "HTTP/1.1 %s\r\n", status);
	buf_fmt(&c->out, "Content-Type: %s\r\n", type);
	buf_fmt(&c->out, "Content-Length: %zu\r\n", body_len);
	// The phone is on the same network and nothing here is a secret, but a
	// browser opening this from a page still has to be told it may.
	buf_str(&c->out, "Access-Control-Allow-Origin: *\r\n");
	buf_str(&c->out, connection_header(c));
	if (body && body_len) {
		buf_add(&c->out, body, body_len);
	}
}

static void reply_json_status(client_t *c, const char *status, buf_t *json) {
	buf_t head;
	memset(&head, 0, sizeof(head));
	buf_fmt(&head, "HTTP/1.1 %s\r\n", status);
	buf_str(&head, "Content-Type: application/json; charset=utf-8\r\n");
	buf_fmt(&head, "Content-Length: %zu\r\n", json->len);
	buf_str(&head, "Access-Control-Allow-Origin: *\r\n");
	buf_str(&head, connection_header(c));
	buf_add(&head, json->data ? json->data : "", json->len);

	buf_free(&c->out);
	c->out = head;
	buf_free(json);
}

static void reply_json(client_t *c, buf_t *json) {
	reply_json_status(c, "200 OK", json);
}

static void reply_status(client_t *c, const char *status, const char *message) {
	reply_raw(c, status, "text/plain; charset=utf-8", message, strlen(message));
}

// ---------------------------------------------------------------------------
// The routes
// ---------------------------------------------------------------------------

static const char *mode_name(int mode) {
	switch (mode) {
	case SONIXLINK_MODE_REPEAT_ALL:
		return "repeat_all";
	case SONIXLINK_MODE_REPEAT_ONE:
		return "repeat_one";
	case SONIXLINK_MODE_SHUFFLE:
		return "shuffle";
	case SONIXLINK_MODE_SHUFFLE_REPEAT:
		return "shuffle_repeat";
	case SONIXLINK_MODE_NORMAL:
	default:
		return "normal";
	}
}

static int mode_from_name(const char *name) {
	if (!name) {
		return -1;
	}
	if (strcmp(name, "repeat_all") == 0) {
		return SONIXLINK_MODE_REPEAT_ALL;
	}
	if (strcmp(name, "repeat_one") == 0) {
		return SONIXLINK_MODE_REPEAT_ONE;
	}
	if (strcmp(name, "shuffle") == 0) {
		return SONIXLINK_MODE_SHUFFLE;
	}
	if (strcmp(name, "shuffle_repeat") == 0) {
		return SONIXLINK_MODE_SHUFFLE_REPEAT;
	}
	if (strcmp(name, "normal") == 0 || strcmp(name, "off") == 0) {
		return SONIXLINK_MODE_NORMAL;
	}
	return -1;
}

static void state_copy(sonixlink_state_t *out) {
	pthread_mutex_lock(&lock);
	*out = g_state;
	pthread_mutex_unlock(&lock);
}

// The size and mtime of the index, so the phone can tell whether the copy it
// already has is still the current one.
static bool db_stat(long *size_out, long *mtime_out) {
	char path[sizeof(db_path)];
	pthread_mutex_lock(&lock);
	snprintf(path, sizeof(path), "%s", db_path);
	pthread_mutex_unlock(&lock);

	struct stat st;
	if (!path[0] || stat(path, &st) != 0 || !S_ISREG(st.st_mode)) {
		return false;
	}
	*size_out = (long)st.st_size;
	*mtime_out = (long)st.st_mtime;
	return true;
}

// ---------------------------------------------------------------------------
// Content fingerprints
//
// The phone keeps its copy of the index and of the thumbnails between one
// connection and the next, and has to tell whether they are still current. The
// files' mtimes cannot say: the index is also where the player keeps where
// playback was left, the saved queue and the playlist counts, so it is written
// on every change of track, and the thumbnails file every time a list draws a
// cover it had not drawn before. Asking by mtime meant a full download at
// nearly every connection.
//
// So what is compared is a hash of what the phone actually reads: the library
// tables and the playlists for the index (the favourites travel live, through
// /api/favourites), the thumbnail keys for the thumbnails (a key names the
// track, its mtime, its size and the box, so the pixels behind a key never
// change without the key changing). Each row is hashed on its own and the row
// hashes are summed, so the order the rows sit in -- which a rescan reshuffles
// -- does not count.
//
// Computing it reads the whole table, about half a second for a large library
// on this processor, so the result is kept against the file's size and mtime
// and computed again only when those move.
// ---------------------------------------------------------------------------

#define FNV_OFFSET 0xcbf29ce484222325ULL
#define FNV_PRIME 0x100000001b3ULL

static uint64_t fnv_bytes(uint64_t h, const void *data, size_t len) {
	const uint8_t *p = data;
	for (size_t i = 0; i < len; i++) {
		h ^= p[i];
		h *= FNV_PRIME;
	}
	return h;
}

// Every row of one query folded into the running sum. False when the query
// could not run -- a table that does not exist on this card, for one.
static bool hash_rows(sqlite3 *db, const char *sql, uint64_t *sum, uint64_t *rows) {
	sqlite3_stmt *st = NULL;
	if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK) {
		sqlite3_finalize(st);
		return false;
	}
	int columns = sqlite3_column_count(st);
	int rc;
	while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
		uint64_t h = FNV_OFFSET;
		for (int i = 0; i < columns; i++) {
			int type = sqlite3_column_type(st, i);
			uint8_t tag = (uint8_t)type;
			h = fnv_bytes(h, &tag, 1);
			if (type == SQLITE_INTEGER) {
				int64_t v = sqlite3_column_int64(st, i);
				h = fnv_bytes(h, &v, sizeof(v));
			} else if (type == SQLITE_FLOAT) {
				double v = sqlite3_column_double(st, i);
				h = fnv_bytes(h, &v, sizeof(v));
			} else if (type == SQLITE_TEXT || type == SQLITE_BLOB) {
				const void *v = sqlite3_column_blob(st, i);
				int n = sqlite3_column_bytes(st, i);
				if (v && n > 0) {
					h = fnv_bytes(h, v, (size_t)n);
				}
			}
		}
		*sum += h;
		(*rows)++;
	}
	sqlite3_finalize(st);
	return rc == SQLITE_DONE;
}

static bool hash_index(const char *path, uint64_t *out) {
	sqlite3 *db = NULL;
	if (sqlite3_open_v2(path, &db, SQLITE_OPEN_READONLY, NULL) != SQLITE_OK) {
		sqlite3_close(db);
		return false;
	}
	sqlite3_busy_timeout(db, 1000);

	static const char *const TABLES[] = {
		"MEDIA_TABLE", "ALBUM_TABLE", "ALBUM_GROUP_TABLE", "ARTIST_TABLE",
		"ALBUM_ARTIST_TABLE", "GENRE_TABLE", "ARTIST_LINK", "GENRE_LINK",
	};
	uint64_t total = FNV_OFFSET;
	bool ok = true;
	for (size_t t = 0; t < sizeof(TABLES) / sizeof(TABLES[0]) && ok; t++) {
		char sql[96];
		snprintf(sql, sizeof(sql), "SELECT * FROM %s", TABLES[t]);
		uint64_t sum = 0, rows = 0;
		// A table missing from an older card is not an error: it is empty.
		hash_rows(db, sql, &sum, &rows);
		total = fnv_bytes(total, &sum, sizeof(sum));
		total = fnv_bytes(total, &rows, sizeof(rows));
	}

	// The playlists: one table each, found by name. The name goes into the
	// hash too, so renaming a playlist counts.
	sqlite3_stmt *names = NULL;
	if (sqlite3_prepare_v2(db,
						   "SELECT name FROM sqlite_master WHERE type='table' AND substr(name,1,4)='M3U_' ORDER BY name",
						   -1, &names, NULL) == SQLITE_OK) {
		while (sqlite3_step(names) == SQLITE_ROW) {
			const char *name = (const char *)sqlite3_column_text(names, 0);
			if (!name || strchr(name, '"')) {
				continue;
			}
			char sql[400];
			snprintf(sql, sizeof(sql), "SELECT * FROM \"%.300s\"", name);
			uint64_t sum = 0, rows = 0;
			hash_rows(db, sql, &sum, &rows);
			total = fnv_bytes(total, name, strlen(name));
			total = fnv_bytes(total, &sum, sizeof(sum));
			total = fnv_bytes(total, &rows, sizeof(rows));
		}
	} else {
		ok = false;
	}
	sqlite3_finalize(names);
	sqlite3_close(db);
	*out = total;
	return ok;
}

static bool hash_thumbs(const char *path, uint64_t *out) {
	sqlite3 *db = NULL;
	if (sqlite3_open_v2(path, &db, SQLITE_OPEN_READONLY, NULL) != SQLITE_OK) {
		sqlite3_close(db);
		return false;
	}
	sqlite3_busy_timeout(db, 1000);
	uint64_t sum = 0, rows = 0;
	bool ok = hash_rows(db, "SELECT key FROM thumbs", &sum, &rows);
	sqlite3_close(db);
	uint64_t total = FNV_OFFSET;
	total = fnv_bytes(total, &sum, sizeof(sum));
	total = fnv_bytes(total, &rows, sizeof(rows));
	*out = total;
	return ok;
}

typedef struct {
	char path[600];
	long size;
	long mtime;
	char text[20];
} fingerprint_t;

// Worker thread only: the cache needs no lock.
static fingerprint_t index_print, thumbs_print;

// The fingerprint of a file, as 16 hex digits, or "" when it cannot be had.
static const char *fingerprint(fingerprint_t *cache, const char *path, long size, long mtime,
							   bool (*hash)(const char *, uint64_t *)) {
	if (strcmp(cache->path, path) == 0 && cache->size == size && cache->mtime == mtime && cache->text[0]) {
		return cache->text;
	}
	uint64_t h = 0;
	uint32_t began = now_ms();
	if (!hash(path, &h)) {
		cache->text[0] = '\0';
		return cache->text;
	}
	snprintf(cache->path, sizeof(cache->path), "%s", path);
	cache->size = size;
	cache->mtime = mtime;
	snprintf(cache->text, sizeof(cache->text), "%016llx", (unsigned long long)h);
	if (verbose) {
		printf("sonixlink: fingerprint of %s is %s (%u ms)\n", path, cache->text, now_ms() - began);
	}
	return cache->text;
}

// How the player orders its lists, as a JSON field (with its trailing comma).
static void buf_sort_field(buf_t *j, const sonixlink_state_t *s) {
	buf_fmt(j, "\"sort\":{\"desc\":%u,\"added\":%u,\"artist_by_album\":%s,\"favourites_reversed\":%s},",
			s->sort_desc, s->sort_added, s->artist_by_album ? "true" : "false",
			s->favourites_reversed ? "true" : "false");
}

static void route_info(client_t *c) {
	sonixlink_state_t s;
	state_copy(&s);

	long size = 0, mtime = 0;
	bool have_db = db_stat(&size, &mtime);

	buf_t j;
	memset(&j, 0, sizeof(j));
	buf_str(&j, "{");
	buf_json_field(&j, "name", device_name_text, true);
	buf_json_field(&j, "brand", "V3 Blade Nii", true);
	const char *model_name = sysinfo_device_name();
	buf_json_field(&j, "model", (model_name && model_name[0]) ? model_name : "TempoTec V3 Blaze", true);
	const char *os_ver = sysinfo_os_version();
	buf_json_field(&j, "firmware", (os_ver && os_ver[0]) ? os_ver : "V3 Blade Nii 2.6.2", true);
	buf_json_field(&j, "os_version", (os_ver && os_ver[0]) ? os_ver : "V3 Blade Nii 2.6.2", true);
	const char *build_ver = sysinfo_build_version();
	buf_json_field(&j, "build_version", (build_ver && build_ver[0]) ? build_ver : "2.6.2", true);
	buf_json_field(&j, "serial", sysinfo_serial_number(), true);
	const char *cur_lang = lang_current();
	buf_json_field(&j, "language", (cur_lang && cur_lang[0]) ? cur_lang : "English", true);
	const char *cur_font = config_get("ui", "font", "notosans");
	buf_json_field(&j, "active_font", (cur_font && cur_font[0]) ? cur_font : "notosans", true);
	buf_json_field(&j, "webui_source", sonixlink_webui_is_sd() ? "sd" : "rom", true);
	char root_chk[sizeof(card_root)];
	get_card_root_copy(root_chk, sizeof(root_chk));
	struct stat rst;
	buf_fmt(&j, "\"sd_present\":%s,", (root_chk[0] && stat(root_chk, &rst) == 0 && S_ISDIR(rst.st_mode)) ? "true" : "false");
	buf_fmt(&j, "\"api\":1,\"port\":%d,", SONIXLINK_PORT);
	buf_fmt(&j, "\"tracks\":%u,", s.track_count);
	buf_fmt(&j, "\"scanning\":%s,", s.scanning ? "true" : "false");
	buf_sort_field(&j, &s);
	buf_fmt(&j, "\"db_available\":%s,", have_db ? "true" : "false");
	buf_fmt(&j, "\"db_size\":%ld,\"db_mtime\":%ld,", size, mtime);
	if (have_db && !s.scanning) {
		char path[sizeof(db_path)];
		pthread_mutex_lock(&lock);
		snprintf(path, sizeof(path), "%s", db_path);
		pthread_mutex_unlock(&lock);
		buf_json_field(&j, "db_hash", fingerprint(&index_print, path, size, mtime, hash_index), true);
	}

	char thumbs[sizeof(thumbs_path)];
	pthread_mutex_lock(&lock);
	snprintf(thumbs, sizeof(thumbs), "%s", thumbs_path);
	pthread_mutex_unlock(&lock);

	long covers_size = 0, covers_mtime = 0;
	struct stat cst;
	bool have_covers = thumbs[0] && stat(thumbs, &cst) == 0 && S_ISREG(cst.st_mode) && cst.st_size > 0;
	if (have_covers) {
		covers_size = (long)cst.st_size;
		covers_mtime = (long)cst.st_mtime;
	}
	if (have_covers) {
		buf_json_field(&j, "covers_hash", fingerprint(&thumbs_print, thumbs, covers_size, covers_mtime, hash_thumbs),
					   true);
	}
	buf_json_field(&j, "accent", s.accent[0] ? s.accent : "#3584e4", true);
	buf_fmt(&j, "\"covers_available\":%s,", have_covers ? "true" : "false");
	buf_fmt(&j, "\"covers_size\":%ld,\"covers_mtime\":%ld}", covers_size, covers_mtime);
	reply_json(c, &j);
}

static void route_state(client_t *c) {
	sonixlink_state_t s;
	state_copy(&s);

	buf_t j;
	memset(&j, 0, sizeof(j));
	buf_str(&j, "{");
	buf_fmt(&j, "\"state\":%d,", s.play_state);
	buf_json_field(&j, "mode", mode_name(s.play_mode), true);
	buf_fmt(&j, "\"volume\":%d,", s.volume);
	buf_fmt(&j, "\"position\":%u,\"duration\":%u,", s.progress_secs, s.duration_secs);
	buf_json_field(&j, "title", s.title, true);
	buf_json_field(&j, "artist", s.artist, true);
	buf_json_field(&j, "album", s.album, true);
	buf_json_field(&j, "album_artist", s.album_artist, true);
	buf_json_field(&j, "path", s.path, true);
	buf_fmt(&j, "\"sample_rate\":%u,\"bitrate\":%u,\"bits\":%u,", s.sample_rate, s.bitrate, s.bits);
	buf_fmt(&j, "\"lossless\":%s,", s.lossless ? "true" : "false");
	buf_fmt(&j, "\"battery\":%d,\"charging\":%s,", s.battery_percent, s.charging ? "true" : "false");
	buf_fmt(&j, "\"favourite\":%s,", s.favourite ? "true" : "false");
	buf_json_field(&j, "accent", s.accent[0] ? s.accent : "#3584e4", true);
	buf_fmt(&j, "\"theme\":%d,", theme_name_to_id(config_get("ui", "theme", "dark")));
	buf_fmt(&j, "\"player_layout\":%d,", (int)config_get_int("screen", "player_layout_alt", 0));
	buf_fmt(&j, "\"aura_light\":%s,", config_get_bool("screen", "player_aura_light", false) ? "true" : "false");
	const char *st_lang = lang_current();
	buf_json_field(&j, "language", (st_lang && st_lang[0]) ? st_lang : "English", true);
	const char *st_font = config_get("ui", "font", "notosans");
	buf_json_field(&j, "active_font", (st_font && st_font[0]) ? st_font : "notosans", true);
	buf_sort_field(&j, &s);
	buf_fmt(&j, "\"queue_position\":%d,\"queue_count\":%d,\"queue_revision\":%u,", s.queue_position, s.queue_count,
			s.queue_revision);
	buf_fmt(&j, "\"history_revision\":%lld,", s.history_revision);
	buf_fmt(&j, "\"display_position\":%d,\"display_count\":%d,", s.display_position, s.display_count);
	buf_fmt(&j, "\"favourites_revision\":%u,\"playlists_revision\":%u,", s.favourites_revision,
			s.playlists_revision);
	buf_fmt(&j, "\"scanning\":%s,\"scan_count\":%u,\"tracks\":%u}", s.scanning ? "true" : "false", s.scan_count,
			s.track_count);
	reply_json(c, &j);
}

// The index file, sent from disk. Refused while a scan is running: the file is
// being rewritten, and half a database is worse than none.
static void route_db(client_t *c) {
	sonixlink_state_t s;
	state_copy(&s);
	if (s.scanning) {
		reply_status(c, "503 Service Unavailable", "scanning");
		return;
	}

	long size = 0, mtime = 0;
	if (!db_stat(&size, &mtime)) {
		reply_status(c, "404 Not Found", "no database");
		return;
	}

	char path[sizeof(db_path)];
	pthread_mutex_lock(&lock);
	snprintf(path, sizeof(path), "%s", db_path);
	pthread_mutex_unlock(&lock);

	FILE *f = fopen(path, "rb");
	if (!f) {
		reply_status(c, "500 Internal Server Error", "cannot open the database");
		return;
	}

	buf_fmt(&c->out, "HTTP/1.1 200 OK\r\n");
	buf_str(&c->out, "Content-Type: application/vnd.sqlite3\r\n");
	buf_fmt(&c->out, "Content-Length: %ld\r\n", size);
	buf_fmt(&c->out, "X-Sonix-Db-Mtime: %ld\r\n", mtime);
	buf_str(&c->out, "Access-Control-Allow-Origin: *\r\n");
	buf_str(&c->out, connection_header(c));

	c->file = f;
	c->file_left = size;
	printf("sonixlink: sending the database, %ld bytes\n", size);
}

// One percent-escape, or -1 when the two characters after the % are not hex.
static int hex_pair(const char *p) {
	int hi = -1, lo = -1;
	for (int i = 0; i < 2; i++) {
		char ch = p[i];
		int v = -1;
		if (ch >= '0' && ch <= '9') {
			v = ch - '0';
		} else if (ch >= 'a' && ch <= 'f') {
			v = ch - 'a' + 10;
		} else if (ch >= 'A' && ch <= 'F') {
			v = ch - 'A' + 10;
		} else {
			return -1;
		}
		if (i == 0) {
			hi = v;
		} else {
			lo = v;
		}
	}
	return (hi << 4) | lo;
}

// Copies one query parameter's value out of `query`, undoing the escaping. A
// path arrives this way, so it has to survive spaces, accents and '&'.
static bool query_value(const char *query, const char *key, char *out, size_t out_size) {
	size_t key_len = strlen(key);
	const char *at = query;

	while (at && *at) {
		const char *end = strchr(at, '&');
		size_t pair_len = end ? (size_t)(end - at) : strlen(at);

		if (pair_len > key_len && at[key_len] == '=' && strncmp(at, key, key_len) == 0) {
			const char *value = at + key_len + 1;
			size_t value_len = pair_len - key_len - 1;
			size_t n = 0;
			for (size_t i = 0; i < value_len && n + 1 < out_size; i++) {
				if (value[i] == '%' && i + 2 < value_len + 1 && i + 2 <= value_len) {
					int byte = hex_pair(value + i + 1);
					if (byte >= 0) {
						out[n++] = (char)byte;
						i += 2;
						continue;
					}
				}
				out[n++] = value[i] == '+' ? ' ' : value[i];
			}
			out[n] = '\0';
			return true;
		}
		at = end ? end + 1 : NULL;
	}
	out[0] = '\0';
	return false;
}

static int list_from_name(const char *name) {
	if (!name || !name[0] || strcmp(name, "all") == 0) {
		return SONIXLINK_LIST_ALL;
	}
	if (strcmp(name, "album") == 0) {
		return SONIXLINK_LIST_ALBUM;
	}
	if (strcmp(name, "artist") == 0) {
		return SONIXLINK_LIST_ARTIST;
	}
	if (strcmp(name, "album_artist") == 0) {
		return SONIXLINK_LIST_ALBUM_ARTIST;
	}
	if (strcmp(name, "genre") == 0) {
		return SONIXLINK_LIST_GENRE;
	}
	if (strcmp(name, "favourites") == 0) {
		return SONIXLINK_LIST_FAVOURITES;
	}
	if (strcmp(name, "playlist") == 0) {
		return SONIXLINK_LIST_PLAYLIST;
	}
	if (strcmp(name, "queue") == 0) {
		return SONIXLINK_LIST_QUEUE;
	}
	if (strcmp(name, "albums") == 0) {
		return SONIXLINK_LIST_ALBUMS;
	}
	if (strcmp(name, "folder") == 0) {
		return SONIXLINK_LIST_FOLDER;
	}
	return -1;
}

// The paths in a request's body, one a line, copied into one block of
// NUL-ended strings (the shape sonixlink_command_t carries). Returns how many.
#define BODY_PATHS_MAX 5000

static int body_paths(client_t *c, char **out) {
	*out = NULL;
	if (!c->body.data || c->body.len == 0) {
		return 0;
	}
	char *block = malloc(c->body.len + 1);
	if (!block) {
		return 0;
	}
	int count = 0;
	size_t at = 0;
	const char *line = c->body.data;
	const char *end = c->body.data + c->body.len;
	while (line < end && count < BODY_PATHS_MAX) {
		const char *eol = memchr(line, '\n', (size_t)(end - line));
		size_t len = eol ? (size_t)(eol - line) : (size_t)(end - line);
		if (len > 0 && line[len - 1] == '\r') {
			len--;
		}
		if (len > 0 && len < SONIXLINK_PATH_MAX) {
			memcpy(block + at, line, len);
			at += len;
			block[at++] = '\0';
			count++;
		}
		line = eol ? eol + 1 : end;
	}
	if (count == 0) {
		free(block);
		return 0;
	}
	*out = block;
	return count;
}

static void route_command(client_t *c, const char *query) {
	if (!sonixlink_get_allow_control()) {
		buf_t b;
		memset(&b, 0, sizeof(b));
		buf_str(&b, "{\"ok\":false,\"error\":\"remote_control_disabled\"}");
		reply_json_status(c, "403 Forbidden", &b);
		return;
	}
	char what[32] = "";
	char value[SONIXLINK_PATH_MAX] = "";
	query_value(query, "do", what, sizeof(what));
	query_value(query, "value", value, sizeof(value));

	int number = value[0] ? atoi(value) : 0;
	bool known = true;

	if (strcmp(what, "play") == 0) {
		push_command(SONIXLINK_CMD_PLAY, 0);
	} else if (strcmp(what, "pause") == 0) {
		push_command(SONIXLINK_CMD_PAUSE, 0);
	} else if (strcmp(what, "toggle") == 0) {
		push_command(SONIXLINK_CMD_TOGGLE, 0);
	} else if (strcmp(what, "stop") == 0) {
		push_command(SONIXLINK_CMD_STOP, 0);
	} else if (strcmp(what, "next") == 0) {
		push_command(SONIXLINK_CMD_NEXT, 0);
	} else if (strcmp(what, "prev") == 0) {
		push_command(SONIXLINK_CMD_PREV, 0);
	} else if (strcmp(what, "seek") == 0) {
		push_command(SONIXLINK_CMD_SEEK, number);
	} else if (strcmp(what, "volume") == 0) {
		push_command(SONIXLINK_CMD_VOLUME, number < 0 ? 0 : (number > 100 ? 100 : number));
	} else if (strcmp(what, "mode") == 0) {
		int mode = mode_from_name(value);
		if (mode < 0) {
			reply_status(c, "400 Bad Request", "unknown mode");
			return;
		}
		push_command(SONIXLINK_CMD_MODE, mode);
	} else if (strcmp(what, "play_path") == 0) {
		char path[SONIXLINK_PATH_MAX] = "";
		query_value(query, "path", path, sizeof(path));
		if (!path[0]) {
			reply_status(c, "400 Bad Request", "no path");
			return;
		}
		// Where the track was picked from. Without it every track played from
		// the app would put the whole library in the queue.
		char list_name[32] = "";
		char list_value[SONIXLINK_TEXT_MAX] = "";
		query_value(query, "list", list_name, sizeof(list_name));
		query_value(query, "value", list_value, sizeof(list_value));
		int list = list_from_name(list_name);
		if (list < 0) {
			reply_status(c, "400 Bad Request", "unknown list");
			return;
		}
		push_command_list(SONIXLINK_CMD_PLAY_PATH, 0, path, list, list_value);
	} else if (strcmp(what, "favourite") == 0) {
		char path[SONIXLINK_PATH_MAX] = "";
		query_value(query, "path", path, sizeof(path));
		if (!path[0]) {
			reply_status(c, "400 Bad Request", "no path");
			return;
		}
		// Nothing said means toggle, which is what a star being tapped means.
		int want = -1;
		if (strcmp(value, "1") == 0 || strcmp(value, "true") == 0) {
			want = 1;
		} else if (strcmp(value, "0") == 0 || strcmp(value, "false") == 0) {
			want = 0;
		}
		push_command_path(SONIXLINK_CMD_FAVOURITE, want, path);
	} else if (strcmp(what, "queue_index") == 0) {
		push_command(SONIXLINK_CMD_QUEUE_INDEX, number);
	} else if (strcmp(what, "play_all") == 0) {
		char list_name[32] = "";
		char how[16] = "";
		query_value(query, "list", list_name, sizeof(list_name));
		query_value(query, "how", how, sizeof(how));
		int list = list_from_name(list_name);
		if (list < 0 || list == SONIXLINK_LIST_QUEUE || list == SONIXLINK_LIST_FOLDER) {
			reply_status(c, "400 Bad Request", "unknown list");
			return;
		}
		int arg = strcmp(how, "shuffle") == 0  ? SONIXLINK_PLAY_SHUFFLE
				  : strcmp(how, "random") == 0 ? SONIXLINK_PLAY_RANDOM_TO_QUEUE
											   : SONIXLINK_PLAY_SEQUENCE;
		push_command_list(SONIXLINK_CMD_PLAY_ALL, arg, NULL, list, value);
	} else if (strcmp(what, "queue_next") == 0 || strcmp(what, "favourites_add") == 0 ||
			   strcmp(what, "favourites_remove") == 0 || strcmp(what, "playlist_add") == 0 ||
			   strcmp(what, "playlist_remove") == 0) {
		bool to_playlist = strncmp(what, "playlist_", 9) == 0;
		if (to_playlist && !value[0]) {
			reply_status(c, "400 Bad Request", "no playlist");
			return;
		}
		char *paths = NULL;
		int count = body_paths(c, &paths);
		if (count == 0) {
			reply_status(c, "400 Bad Request", "no paths");
			return;
		}
		sonixlink_command_kind_t kind = strcmp(what, "queue_next") == 0		  ? SONIXLINK_CMD_QUEUE_NEXT
										: strcmp(what, "favourites_add") == 0	  ? SONIXLINK_CMD_FAVOURITES_ADD
										: strcmp(what, "favourites_remove") == 0 ? SONIXLINK_CMD_FAVOURITES_REMOVE
										: strcmp(what, "playlist_add") == 0	  ? SONIXLINK_CMD_PLAYLIST_ADD
																				  : SONIXLINK_CMD_PLAYLIST_REMOVE;
		push_command_paths(kind, 0, paths, count, value);
	} else if (strcmp(what, "queue_remove") == 0 || strcmp(what, "queue_move") == 0 || strcmp(what, "history_play") == 0 || strcmp(what, "history_insert") == 0) {
		sonixlink_command_t cmd;
		memset(&cmd, 0, sizeof(cmd));
		char number_text[32] = "";
		if (query_value(query, "rev", number_text, sizeof(number_text)) && number_text[0]) {
			cmd.revision = (unsigned)strtoul(number_text, NULL, 10);
			cmd.has_revision = true;
		}
		if (strcmp(what, "queue_remove") == 0) {
			cmd.kind = SONIXLINK_CMD_QUEUE_REMOVE;
			cmd.path_count = body_paths(c, &cmd.paths);
			if (cmd.path_count == 0) {
				reply_status(c, "400 Bad Request", "no entries");
				return;
			}
		} else if (strcmp(what, "queue_move") == 0) {
			char from[16] = "", to[16] = "";
			if (!query_value(query, "from", from, sizeof(from)) || !query_value(query, "to", to, sizeof(to)) || !from[0] || !to[0]) {
				reply_status(c, "400 Bad Request", "from and to");
				return;
			}
			cmd.kind = SONIXLINK_CMD_QUEUE_MOVE;
			cmd.arg = atoi(from);
			cmd.arg2 = atoi(to);
		} else {
			char id[32] = "";
			if (!query_value(query, "id", id, sizeof(id)) || !id[0]) {
				reply_status(c, "400 Bad Request", "which entry?");
				return;
			}
			cmd.id = strtoll(id, NULL, 10);
			cmd.kind = SONIXLINK_CMD_HISTORY_PLAY;
			if (strcmp(what, "history_insert") == 0) {
				char at[16] = "";
				if (!query_value(query, "at", at, sizeof(at)) || !at[0]) {
					reply_status(c, "400 Bad Request", "where?");
					return;
				}
				cmd.kind = SONIXLINK_CMD_HISTORY_INSERT;
				cmd.arg = atoi(at);
			}
		}
		push_command_whole(&cmd);
	} else if (strcmp(what, "scan") == 0) {
		push_command(SONIXLINK_CMD_SCAN, 0);
	} else {
		known = false;
	}

	if (!known) {
		reply_status(c, "400 Bad Request", "unknown command");
		return;
	}
	if (verbose) {
		printf("sonixlink: command %s %s\n", what, value);
	}
	reply_status(c, "200 OK", "ok");
}

// The artwork the scan wrote down beside a track, when there is one. Nothing is
// decoded here: it is a file on the card, sent as it is.
static void route_cover(client_t *c, const char *query) {
	char path[SONIXLINK_PATH_MAX] = "";
	if (!query_value(query, "path", path, sizeof(path)) || !path[0]) {
		reply_status(c, "400 Bad Request", "no path");
		return;
	}

	struct stat st;
	if (stat(path, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size <= 0 || st.st_size > 8 * 1024 * 1024) {
		reply_status(c, "404 Not Found", "no cover");
		return;
	}
	FILE *f = fopen(path, "rb");
	if (!f) {
		reply_status(c, "404 Not Found", "no cover");
		return;
	}

	const char *type = "image/jpeg";
	size_t len = strlen(path);
	if (len > 4 && strcasecmp(path + len - 4, ".png") == 0) {
		type = "image/png";
	}

	buf_fmt(&c->out, "HTTP/1.1 200 OK\r\n");
	buf_fmt(&c->out, "Content-Type: %s\r\n", type);
	buf_fmt(&c->out, "Content-Length: %ld\r\n", (long)st.st_size);
	buf_str(&c->out, "Access-Control-Allow-Origin: *\r\n");
	buf_str(&c->out, connection_header(c));
	c->file = f;
	c->file_left = (long)st.st_size;
}


// The queue as the interface last handed it over, with the paths only. The
// phone already has the index, so it looks up title and artist there instead of
// being sent them again.
//
// Without `from` the answer is the window as it stands, around the track
// playing now. With it, the phone wants the stretch starting there: the
// interface is asked for it, and until its next pump has published it the
// answer says "pending" with no paths, and the phone asks again.
static void route_queue(client_t *c, const char *query) {
	char from_text[16] = "";
	int from = -1;
	if (query_value(query, "from", from_text, sizeof(from_text)) && from_text[0]) {
		from = atoi(from_text);
		if (from < 0) {
			from = 0;
		}
	}

	buf_t j;
	memset(&j, 0, sizeof(j));

	pthread_mutex_lock(&lock);
	int total = queue_total;
	int position = queue_position;
	int first = queue_window_first;
	int count = queue_window_count;
	unsigned revision = queue_revision;
	bool pending = false;
	if (from >= 0) {
		queue_wanted = from;
		pending = from < total && first != from;
	}

	buf_str(&j, "{");
	buf_fmt(&j, "\"count\":%d,\"position\":%d,\"revision\":%u,\"pending\":%s,", total, position, revision,
			pending ? "true" : "false");
	if (pending) {
		count = 0;
		first = from;
	}
	buf_fmt(&j, "\"first\":%d,\"paths\":[", first);
	for (int i = 0; i < count; i++) {
		size_t at = (size_t)queue_offsets[i];
		const char *path = (queue_arena && at < queue_arena_len) ? queue_arena + at : "";
		if (i) {
			buf_str(&j, ",");
		}
		buf_json_string(&j, path);
	}
	buf_str(&j, "]}");
	pthread_mutex_unlock(&lock);

	reply_json(c, &j);
}

// The starred tracks, read straight from the index with a connection of this
// thread's own. It is a small table, and reading it here rather than through
// the interface means the phone sees a star it has just set without waiting for
// the next index download.
static void route_favourites(client_t *c) {
	char path[sizeof(db_path)];
	pthread_mutex_lock(&lock);
	snprintf(path, sizeof(path), "%s", db_path);
	pthread_mutex_unlock(&lock);

	buf_t j;
	memset(&j, 0, sizeof(j));
	buf_str(&j, "{\"favourites\":[");

	sqlite3 *db = NULL;
	if (path[0] && sqlite3_open_v2(path, &db, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK) {
		sqlite3_stmt *st = NULL;
		if (sqlite3_prepare_v2(db, "SELECT path,name,artist FROM FAVOURITES ORDER BY added_at DESC", -1, &st, NULL) ==
			SQLITE_OK) {
			bool first = true;
			while (sqlite3_step(st) == SQLITE_ROW) {
				const char *p = (const char *)sqlite3_column_text(st, 0);
				if (!p || !p[0]) {
					continue;
				}
				const char *name = (const char *)sqlite3_column_text(st, 1);
				const char *artist = (const char *)sqlite3_column_text(st, 2);
				buf_str(&j, first ? "{" : ",{");
				first = false;
				buf_json_field(&j, "path", p, true);
				buf_json_field(&j, "name", name ? name : "", true);
				buf_json_field(&j, "artist", artist ? artist : "", false);
				buf_str(&j, "}");
			}
		}
		sqlite3_finalize(st);
	}
	sqlite3_close(db);

	buf_str(&j, "]}");
	reply_json(c, &j);
}

// The index's path, or false when there is none yet.
static bool index_path(char *out, size_t out_size) {
	pthread_mutex_lock(&lock);
	snprintf(out, out_size, "%s", db_path);
	pthread_mutex_unlock(&lock);
	return out[0] != '\0';
}

// The latest entries of the history, oldest first, as the player's queue page
// lists them above Now playing: read live, like the favourites, with the title
// and artist written down when the entry was, so an entry outlives a rescan.
#define HISTORY_DEFAULT_LIMIT 200
#define HISTORY_MAX_LIMIT 1000

static void route_history(client_t *c, const char *query) {
	char limit_text[16] = "";
	int limit = HISTORY_DEFAULT_LIMIT;
	if (query_value(query, "limit", limit_text, sizeof(limit_text)) && limit_text[0]) {
		limit = atoi(limit_text);
	}
	if (limit < 1) {
		limit = 1;
	} else if (limit > HISTORY_MAX_LIMIT) {
		limit = HISTORY_MAX_LIMIT;
	}

	char path[sizeof(db_path)];
	sonixlink_state_t s;
	state_copy(&s);

	buf_t j;
	memset(&j, 0, sizeof(j));
	buf_fmt(&j, "{\"revision\":%lld,\"items\":[", s.history_revision);

	sqlite3 *db = NULL;
	if (index_path(path, sizeof(path)) && sqlite3_open_v2(path, &db, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK) {
		sqlite3_busy_timeout(db, 1000);
		sqlite3_stmt *st = NULL;
		if (sqlite3_prepare_v2(db,
							   "SELECT id, path, name, artist, played_at FROM"
							   " (SELECT * FROM PLAY_HISTORY ORDER BY id DESC LIMIT ?1) ORDER BY id",
							   -1, &st, NULL) == SQLITE_OK) {
			sqlite3_bind_int(st, 1, limit);
			bool first = true;
			while (sqlite3_step(st) == SQLITE_ROW) {
				const char *p = (const char *)sqlite3_column_text(st, 1);
				const char *name = (const char *)sqlite3_column_text(st, 2);
				const char *artist = (const char *)sqlite3_column_text(st, 3);
				if (!p || !p[0]) {
					continue;
				}
				buf_str(&j, first ? "{" : ",{");
				first = false;
				buf_fmt(&j, "\"id\":%lld,", (long long)sqlite3_column_int64(st, 0));
				buf_json_field(&j, "path", p, true);
				buf_json_field(&j, "title", name ? name : "", true);
				buf_json_field(&j, "artist", artist ? artist : "", true);
				buf_fmt(&j, "\"played_at\":%lld}", (long long)sqlite3_column_int64(st, 4));
			}
		}
		sqlite3_finalize(st);
	}
	sqlite3_close(db);

	buf_str(&j, "]}");
	reply_json(c, &j);
}

// The playlists, read live like the favourites: the copy of the index on the
// phone is only as fresh as its last download, and a playlist made a moment ago
// on the player or from the phone belongs in the list now. Names with their
// track counts; the order is the app's to apply.
static void route_playlists(client_t *c) {
	char path[sizeof(db_path)];
	sonixlink_state_t s;
	state_copy(&s);

	buf_t j;
	memset(&j, 0, sizeof(j));
	buf_fmt(&j, "{\"revision\":%u,\"playlists\":[", s.playlists_revision);

	sqlite3 *db = NULL;
	if (index_path(path, sizeof(path)) && sqlite3_open_v2(path, &db, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK) {
		sqlite3_busy_timeout(db, 1000);
		sqlite3_stmt *names = NULL;
		if (sqlite3_prepare_v2(db,
							   "SELECT name FROM sqlite_master WHERE type='table'"
							   " AND name LIKE 'M3U\\_%' ESCAPE '\\' ORDER BY name",
							   -1, &names, NULL) == SQLITE_OK) {
			bool first = true;
			while (sqlite3_step(names) == SQLITE_ROW) {
				const char *table = (const char *)sqlite3_column_text(names, 0);
				if (!table || strlen(table) <= 4 || strchr(table, '"')) {
					continue;
				}
				char sql[400];
				snprintf(sql, sizeof(sql), "SELECT COUNT(*) FROM \"%.300s\" WHERE present<>0", table);
				int count = 0;
				sqlite3_stmt *st = NULL;
				if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) == SQLITE_OK && sqlite3_step(st) == SQLITE_ROW) {
					count = sqlite3_column_int(st, 0);
				}
				sqlite3_finalize(st);
				buf_str(&j, first ? "{" : ",{");
				first = false;
				buf_json_field(&j, "name", table + 4, true);
				buf_fmt(&j, "\"count\":%d}", count);
			}
		}
		sqlite3_finalize(names);
	}
	sqlite3_close(db);

	buf_str(&j, "]}");
	reply_json(c, &j);
}

// One playlist's tracks in the order it was built, as the player's playlist
// page lists them (only those on the card): path, title and artist, which is
// all a row needs; the rest the phone finds in its index by path.
static void route_playlist(client_t *c, const char *query) {
	char name[300];
	char path[sizeof(db_path)];
	if (!query_value(query, "name", name, sizeof(name)) || !name[0] || strchr(name, '"')) {
		reply_status(c, "400 Bad Request", "which playlist?");
		return;
	}

	buf_t j;
	memset(&j, 0, sizeof(j));
	buf_str(&j, "{");
	buf_json_field(&j, "name", name, true);
	buf_str(&j, "\"tracks\":[");

	sqlite3 *db = NULL;
	if (index_path(path, sizeof(path)) && sqlite3_open_v2(path, &db, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK) {
		sqlite3_busy_timeout(db, 1000);
		char sql[420];
		snprintf(sql, sizeof(sql), "SELECT path,title,artist FROM \"M3U_%s\" WHERE present<>0 ORDER BY idx", name);
		sqlite3_stmt *st = NULL;
		if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) == SQLITE_OK) {
			bool first = true;
			while (sqlite3_step(st) == SQLITE_ROW) {
				const char *p = (const char *)sqlite3_column_text(st, 0);
				const char *title = (const char *)sqlite3_column_text(st, 1);
				const char *artist = (const char *)sqlite3_column_text(st, 2);
				if (!p || !p[0]) {
					continue;
				}
				buf_str(&j, first ? "{" : ",{");
				first = false;
				buf_json_field(&j, "path", p, true);
				buf_json_field(&j, "title", title ? title : "", true);
				buf_json_field(&j, "artist", artist ? artist : "", false);
				buf_str(&j, "}");
			}
		}
		sqlite3_finalize(st);
	}
	sqlite3_close(db);

	buf_str(&j, "]}");
	reply_json(c, &j);
}

// The player's own thumbnail cache, sent as it stands.
//
// Not a second database built for the phone: this is the file cover.c already
// fills while the player's lists are drawn, keyed by a hash of the track's path,
// its box size, its mtime and its size -- all of which the phone can work out
// from the index it has. What is inside is already decoded and scaled, so the
// phone neither decodes nor resizes anything.
static void route_covers(client_t *c) {
	char path[sizeof(thumbs_path)];
	pthread_mutex_lock(&lock);
	snprintf(path, sizeof(path), "%s", thumbs_path);
	pthread_mutex_unlock(&lock);

	struct stat st;
	if (!path[0] || stat(path, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size <= 0) {
		reply_status(c, "404 Not Found", "no thumbnails yet");
		return;
	}
	FILE *f = fopen(path, "rb");
	if (!f) {
		reply_status(c, "500 Internal Server Error", "cannot open the thumbnails");
		return;
	}

	buf_fmt(&c->out, "HTTP/1.1 200 OK\r\n");
	buf_str(&c->out, "Content-Type: application/vnd.sqlite3\r\n");
	buf_fmt(&c->out, "Content-Length: %ld\r\n", (long)st.st_size);
	buf_fmt(&c->out, "X-Sonix-Covers-Mtime: %ld\r\n", (long)st.st_mtime);
	buf_str(&c->out, "Access-Control-Allow-Origin: *\r\n");
	buf_str(&c->out, connection_header(c));
	c->file = f;
	c->file_left = (long)st.st_size;
	printf("sonixlink: sending the thumbnails, %ld bytes\n", (long)st.st_size);
}

// ---------------------------------------------------------------------------
// Thumbnails one at a time
//
// The whole thumbnails file can be a hundred megabytes: every cover the player
// has drawn at every size it draws. Over Bluetooth that is most of an hour. So
// the phone asks for the thumbnails it is about to show, a screenful at a time,
// and keeps what it receives: the pixels behind a key never change (the key
// names the track's path, mtime, size and the box), so nothing is asked twice.
//
//   /api/thumbkeys          every key the file holds, 8 bytes each (the key's
//                           64 bits, little-endian): how the phone knows which
//                           tracks it can ask about without asking for every
//                           one. All of them, those without a picture too: the
//                           keys alone come out of the primary key's index,
//                           while telling which have a picture means reading
//                           every row, which in a file this size is most of it.
//   /api/thumbs?keys=k,k,.. up to THUMBS_PER_ASK keys of 16 hex digits. For
//                           each one the file holds: the 16 digits, width and
//                           height (u16 LE), the pixel bytes' length (u32 LE)
//                           and the RGB565 pixels. Width and height at zero
//                           is "looked, no artwork". A key the file does not
//                           hold is left out.
//
// The connection to the file stays open between requests: a screenful of rows
// scrolled past is several requests a second.
// ---------------------------------------------------------------------------

#define THUMBS_PER_ASK 64

// Caller holds thumbs_db_lock.
static sqlite3 *thumbs_open_locked(void) {
	char path[sizeof(thumbs_path)];
	pthread_mutex_lock(&lock);
	snprintf(path, sizeof(path), "%s", thumbs_path);
	pthread_mutex_unlock(&lock);
	if (!path[0]) {
		if (thumbs_db) {
			sqlite3_close(thumbs_db);
			thumbs_db = NULL;
			thumbs_db_path[0] = '\0';
		}
		return NULL;
	}
	if (thumbs_db && strcmp(thumbs_db_path, path) == 0) {
		return thumbs_db;
	}
	if (thumbs_db) {
		sqlite3_close(thumbs_db);
		thumbs_db = NULL;
	}
	if (sqlite3_open_v2(path, &thumbs_db, SQLITE_OPEN_READONLY, NULL) != SQLITE_OK) {
		sqlite3_close(thumbs_db);
		thumbs_db = NULL;
		return NULL;
	}
	// The interface writes this file while lists draw; a read waits its turn.
	sqlite3_busy_timeout(thumbs_db, 1000);
	// Only what one request reads: the pages are not worth keeping.
	sqlite3_exec(thumbs_db, "PRAGMA cache_size=-64", NULL, NULL, NULL);
	snprintf(thumbs_db_path, sizeof(thumbs_db_path), "%s", path);
	return thumbs_db;
}

// A statement failed: the file may have been replaced under the connection.
static void thumbs_forget_locked(void) {
	if (thumbs_db) {
		sqlite3_close(thumbs_db);
		thumbs_db = NULL;
		thumbs_db_path[0] = '\0';
	}
}

static int hex_digit(char ch) {
	if (ch >= '0' && ch <= '9') {
		return ch - '0';
	}
	if (ch >= 'a' && ch <= 'f') {
		return ch - 'a' + 10;
	}
	if (ch >= 'A' && ch <= 'F') {
		return ch - 'A' + 10;
	}
	return -1;
}

static void buf_u16(buf_t *b, unsigned v) {
	char bytes[2] = {(char)(v & 0xff), (char)((v >> 8) & 0xff)};
	buf_add(b, bytes, 2);
}

static void buf_u32(buf_t *b, uint32_t v) {
	char bytes[4] = {(char)(v & 0xff), (char)((v >> 8) & 0xff), (char)((v >> 16) & 0xff), (char)((v >> 24) & 0xff)};
	buf_add(b, bytes, 4);
}

static void route_thumbkeys(client_t *c) {
	pthread_mutex_lock(&thumbs_db_lock);
	sqlite3 *db = thumbs_open_locked();
	if (!db) {
		pthread_mutex_unlock(&thumbs_db_lock);
		reply_status(c, "404 Not Found", "no thumbnails yet");
		return;
	}
	sqlite3_stmt *st = NULL;
	if (sqlite3_prepare_v2(db, "SELECT key FROM thumbs", -1, &st, NULL) != SQLITE_OK) {
		sqlite3_finalize(st);
		thumbs_forget_locked();
		pthread_mutex_unlock(&thumbs_db_lock);
		reply_status(c, "500 Internal Server Error", "cannot read the thumbnails");
		return;
	}
	buf_t body;
	memset(&body, 0, sizeof(body));
	while (sqlite3_step(st) == SQLITE_ROW) {
		const char *key = (const char *)sqlite3_column_text(st, 0);
		if (!key || strlen(key) != 16) {
			continue;
		}
		uint64_t v = 0;
		bool ok = true;
		for (int i = 0; i < 16 && ok; i++) {
			int d = hex_digit(key[i]);
			ok = d >= 0;
			v = (v << 4) | (uint64_t)(d < 0 ? 0 : d);
		}
		if (!ok) {
			continue;
		}
		char bytes[8];
		for (int i = 0; i < 8; i++) {
			bytes[i] = (char)((v >> (8 * i)) & 0xff);
		}
		buf_add(&body, bytes, 8);
	}
	sqlite3_finalize(st);
	pthread_mutex_unlock(&thumbs_db_lock);
	if (body.failed) {
		buf_free(&body);
		reply_status(c, "500 Internal Server Error", "out of memory");
		return;
	}
	reply_raw(c, "200 OK", "application/octet-stream", body.data, body.len);
	buf_free(&body);
}

static void route_thumbs(client_t *c, const char *query) {
	char list[THUMBS_PER_ASK * 17 + 1] = "";
	if (!query_value(query, "keys", list, sizeof(list)) || !list[0]) {
		reply_status(c, "400 Bad Request", "no keys");
		return;
	}
	pthread_mutex_lock(&thumbs_db_lock);
	sqlite3 *db = thumbs_open_locked();
	if (!db) {
		pthread_mutex_unlock(&thumbs_db_lock);
		reply_status(c, "404 Not Found", "no thumbnails yet");
		return;
	}
	sqlite3_stmt *st = NULL;
	if (sqlite3_prepare_v2(db, "SELECT w,h,pixels FROM thumbs WHERE key=?", -1, &st, NULL) != SQLITE_OK) {
		sqlite3_finalize(st);
		thumbs_forget_locked();
		pthread_mutex_unlock(&thumbs_db_lock);
		reply_status(c, "500 Internal Server Error", "cannot read the thumbnails");
		return;
	}

	buf_t body;
	memset(&body, 0, sizeof(body));
	int asked = 0;
	for (char *key = strtok(list, ","); key && asked < THUMBS_PER_ASK; key = strtok(NULL, ",")) {
		if (strlen(key) != 16) {
			continue;
		}
		asked++;
		sqlite3_reset(st);
		sqlite3_bind_text(st, 1, key, 16, SQLITE_TRANSIENT);
		if (sqlite3_step(st) != SQLITE_ROW) {
			continue;
		}
		int w = sqlite3_column_int(st, 0);
		int h = sqlite3_column_int(st, 1);
		const void *pixels = sqlite3_column_blob(st, 2);
		int n = sqlite3_column_bytes(st, 2);
		bool picture = w > 0 && h > 0 && w <= 1024 && h <= 1024 && pixels && n >= w * h * 2;
		buf_add(&body, key, 16);
		buf_u16(&body, picture ? (unsigned)w : 0);
		buf_u16(&body, picture ? (unsigned)h : 0);
		uint32_t len = picture ? (uint32_t)(w * h * 2) : 0;
		buf_u32(&body, len);
		if (len) {
			buf_add(&body, pixels, len);
		}
	}
	sqlite3_finalize(st);
	pthread_mutex_unlock(&thumbs_db_lock);
	if (body.failed) {
		buf_free(&body);
		reply_status(c, "500 Internal Server Error", "out of memory");
		return;
	}
	reply_raw(c, "200 OK", "application/octet-stream", body.data ? body.data : "", body.len);
	buf_free(&body);
}

// The artwork of a track, whole and undecoded: the picture inside the tags, or
// the cover file beside it. The thumbnails file answers the lists; this answers
// the one screen that wants the real thing, and the phone decodes it.
//
// With `max=<pixels>` the picture is made to fit that size and sent as a JPEG
// of a few tens of kilobytes (art_shrink.h). Making it is a decode of a cover
// that can be several megabytes, a second or more on this processor, and it is
// not done here: this thread serves every phone and every request, and over
// Bluetooth one request at a time -- a state read waiting a second behind a
// cover is the progress bar standing still at 0:00. So the picture is made on
// a thread of its own (art_worker), and until it is ready the answer is
// "202 Accepted" at once; the phone asks again a moment later, and the link is
// free in between. The thread also starts on its own when the track changes,
// at the size a phone last asked for, so the cover is usually ready before
// anyone asks.
// ---------------------------------------------------------------------------

#define ART_MAX_SIDE_LIMIT 1280
#define ART_JPEG_QUALITY 85
#define ART_KEPT 3

// A phone that asked for a fitted cover this recently gets the next track's
// made ahead of time.
#define ART_PREPARE_FOR_MS (10 * 60 * 1000)

typedef struct {
	char path[SONIXLINK_PATH_MAX];
	int side;
	bool missing;  // the track has no artwork
	uint8_t *data; // what to send: the fitted JPEG, or the original when it is small
	size_t len;
	const char *type;
	uint32_t used_ms;
} art_entry_t;

// Under art_lock.
static pthread_mutex_t art_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t art_wake = PTHREAD_COND_INITIALIZER;
static art_entry_t art_kept[ART_KEPT];
static char art_job_path[SONIXLINK_PATH_MAX];
static int art_job_side;
static bool art_job_queued;
static char art_busy_path[SONIXLINK_PATH_MAX];
static int art_busy_side;
static int art_last_side;
static uint32_t art_last_asked_ms;
static bool art_thread_started;
static pthread_t art_thread;

static const char *art_type_of(const uint8_t *data, size_t size) {
	if (size > 3 && data[0] == 0xFF && data[1] == 0xD8) {
		return "image/jpeg";
	}
	if (size > 8 && data[0] == 0x89 && data[1] == 'P' && data[2] == 'N' && data[3] == 'G') {
		return "image/png";
	}
	return "application/octet-stream";
}

// Under art_lock.
static art_entry_t *art_find(const char *path, int side) {
	for (int i = 0; i < ART_KEPT; i++) {
		if ((art_kept[i].data || art_kept[i].missing) && art_kept[i].side == side &&
			strcmp(art_kept[i].path, path) == 0) {
			return &art_kept[i];
		}
	}
	return NULL;
}

// Under art_lock: the entry that has gone longest unused, emptied.
static art_entry_t *art_slot(void) {
	art_entry_t *oldest = &art_kept[0];
	for (int i = 0; i < ART_KEPT; i++) {
		if (!art_kept[i].data && !art_kept[i].missing) {
			oldest = &art_kept[i];
			break;
		}
		if (art_kept[i].used_ms < oldest->used_ms) {
			oldest = &art_kept[i];
		}
	}
	free(oldest->data);
	memset(oldest, 0, sizeof(*oldest));
	return oldest;
}

static void *art_worker(void *unused) {
	(void)unused;
	thread_be_background("sonixlink art");
	for (;;) {
		char path[SONIXLINK_PATH_MAX];
		int side;
		pthread_mutex_lock(&art_lock);
		while (!art_job_queued) {
			pthread_cond_wait(&art_wake, &art_lock);
		}
		snprintf(path, sizeof(path), "%s", art_job_path);
		side = art_job_side;
		art_job_queued = false;
		snprintf(art_busy_path, sizeof(art_busy_path), "%s", path);
		art_busy_side = side;
		bool done_already = art_find(path, side) != NULL;
		pthread_mutex_unlock(&art_lock);

		uint8_t *data = NULL;
		size_t len = 0;
		const char *type = "image/jpeg";
		bool missing = false;
		if (!done_already) {
			uint32_t began = now_ms();
			albumart_t art;
			memset(&art, 0, sizeof(art));
			if (!albumart_load_for_file(path, &art) || !art.data || art.size == 0) {
				missing = true;
			} else {
				data = art_shrink_to_jpeg(art.data, art.size, side, ART_JPEG_QUALITY, &len);
				if (data) {
					if (verbose) {
						printf("sonixlink: artwork %zu -> %zu bytes at %d px in %u ms\n", art.size, len, side,
							   now_ms() - began);
					}
				} else {
					// Already small, or not a picture the shrink can read: sent
					// as it is, so it is kept as it is.
					data = malloc(art.size);
					if (data) {
						memcpy(data, art.data, art.size);
						len = art.size;
						type = art_type_of(art.data, art.size);
					} else {
						missing = true;
					}
				}
			}
			// A card pulled out under the read: zeros, not artwork.
			if (data && albumart_faulted(&art)) {
				free(data);
				data = NULL;
				missing = true;
			}
			albumart_free(&art);
		}

		pthread_mutex_lock(&art_lock);
		if (!done_already) {
			art_entry_t *e = art_slot();
			snprintf(e->path, sizeof(e->path), "%s", path);
			e->side = side;
			e->missing = missing || !data;
			e->data = data;
			e->len = len;
			e->type = type;
			e->used_ms = now_ms();
		}
		art_busy_path[0] = '\0';
		pthread_mutex_unlock(&art_lock);
	}
	return NULL;
}

// Under art_lock: makes `path` at `side` the next job (replacing one not yet
// started: only the newest track matters).
static void art_queue_locked(const char *path, int side) {
	if (art_find(path, side)) {
		return;
	}
	if (art_busy_path[0] && art_busy_side == side && strcmp(art_busy_path, path) == 0) {
		return;
	}
	snprintf(art_job_path, sizeof(art_job_path), "%s", path);
	art_job_side = side;
	art_job_queued = true;
	if (!art_thread_started) {
		if (pthread_create(&art_thread, NULL, art_worker, NULL) == 0) {
			pthread_detach(art_thread);
			art_thread_started = true;
		}
	}
	pthread_cond_signal(&art_wake);
}

// The track has changed: its cover is made now, at the size the phone last
// asked for, if a phone is asking for fitted covers at all.
static void art_prepare_for(const char *path) {
	if (!path || !path[0]) {
		return;
	}
	pthread_mutex_lock(&art_lock);
	if (art_last_side > 0 && (uint32_t)(now_ms() - art_last_asked_ms) < ART_PREPARE_FOR_MS) {
		art_queue_locked(path, art_last_side);
	}
	pthread_mutex_unlock(&art_lock);
}

static void reply_art_bytes(client_t *c, const char *type, const uint8_t *data, size_t len) {
	buf_fmt(&c->out, "HTTP/1.1 200 OK\r\n");
	buf_fmt(&c->out, "Content-Type: %s\r\n", type);
	buf_fmt(&c->out, "Content-Length: %zu\r\n", len);
	buf_str(&c->out, "Access-Control-Allow-Origin: *\r\n");
	buf_str(&c->out, connection_header(c));
	buf_add(&c->out, (const char *)data, len);
}

static void route_art(client_t *c, const char *query) {
	char path[SONIXLINK_PATH_MAX] = "";
	if (!query_value(query, "path", path, sizeof(path)) || !path[0]) {
		reply_status(c, "400 Bad Request", "no path");
		return;
	}
	char max_text[16] = "";
	int max_side = 0;
	if (query_value(query, "max", max_text, sizeof(max_text)) && max_text[0]) {
		max_side = atoi(max_text);
		if (max_side < 64 || max_side > ART_MAX_SIDE_LIMIT) {
			max_side = 0;
		}
	}

	if (max_side) {
		pthread_mutex_lock(&art_lock);
		art_last_side = max_side;
		art_last_asked_ms = now_ms();
		art_entry_t *e = art_find(path, max_side);
		if (e) {
			e->used_ms = now_ms();
			if (e->missing) {
				pthread_mutex_unlock(&art_lock);
				reply_status(c, "404 Not Found", "no artwork");
				return;
			}
			reply_art_bytes(c, e->type, e->data, e->len);
			pthread_mutex_unlock(&art_lock);
			return;
		}
		art_queue_locked(path, max_side);
		pthread_mutex_unlock(&art_lock);
		// Not ready: asked again shortly. Retry-After in milliseconds is not
		// HTTP, so the app's own pace decides.
		reply_status(c, "202 Accepted", "preparing");
		return;
	}

	albumart_t art;
	memset(&art, 0, sizeof(art));
	if (!albumart_load_for_file(path, &art) || !art.data || art.size == 0) {
		albumart_free(&art);
		reply_status(c, "404 Not Found", "no artwork");
		return;
	}
	// What it is, from the bytes rather than from a file name: an embedded
	// picture has no name to read an extension off.
	size_t before = c->out.len;
	reply_art_bytes(c, art_type_of(art.data, art.size), art.data, art.size);
	if (albumart_faulted(&art)) {
		// A card pulled out under the copy: zeros, not artwork.
		c->out.len = before;
		albumart_free(&art);
		reply_status(c, "404 Not Found", "no artwork");
		return;
	}
	albumart_free(&art);
}

// The app has let go of the player: the status bar stops showing it now rather
// than when PEER_ALIVE_MS runs out.
static void route_bye(client_t *c) {
	pthread_mutex_lock(&lock);
	last_seen_ms = 0;
	last_active_ms = 0;
	peer_text[0] = '\0';
	pthread_mutex_unlock(&lock);
	reply_status(c, "200 OK", "bye");
}

// ---------------------------------------------------------------------------
// /api/browse: one folder of the card, as the file browser lists it
//
// Folders first, then what can be played, each alphabetically without regard
// to case; hidden entries and what a desktop leaves behind are skipped. A cue
// sheet is listed track by track ("3. Title", played through the virtual path
// "album.cue?track=3") and the file it cuts up is left out, as in browser.c.
// ---------------------------------------------------------------------------

typedef struct {
	char *label; // what the row says
	char *file;	 // the name inside the folder: the real one, or the sheet's virtual one
	bool dir;
} browse_entry_t;

typedef struct {
	browse_entry_t *items;
	int count;
	int cap;
} browse_list_t;

typedef enum {
	BROWSE_FILTER_MEDIA = 0, // default: audio + audiobooks/ebooks
	BROWSE_FILTER_AUDIO,
	BROWSE_FILTER_IMAGE,
	BROWSE_FILTER_BOOK,
	BROWSE_FILTER_FONT,
	BROWSE_FILTER_OTHER,
	BROWSE_FILTER_ALL,
} browse_filter_t;

static browse_filter_t parse_browse_filter(const char *s) {
	if (!s || !s[0] || strcmp(s, "media") == 0) return BROWSE_FILTER_MEDIA;
	if (strcmp(s, "audio") == 0) return BROWSE_FILTER_AUDIO;
	if (strcmp(s, "image") == 0 || strcmp(s, "images") == 0) return BROWSE_FILTER_IMAGE;
	if (strcmp(s, "book") == 0 || strcmp(s, "books") == 0 || strcmp(s, "ebook") == 0) return BROWSE_FILTER_BOOK;
	if (strcmp(s, "font") == 0 || strcmp(s, "fonts") == 0) return BROWSE_FILTER_FONT;
	if (strcmp(s, "other") == 0 || strcmp(s, "games") == 0) return BROWSE_FILTER_OTHER;
	if (strcmp(s, "all") == 0) return BROWSE_FILTER_ALL;
	return BROWSE_FILTER_MEDIA;
}

static bool has_any_ext(const char *name, const char *const *exts, size_t n) {
	for (size_t i = 0; i < n; i++) {
		if (has_extension(name, exts[i])) return true;
	}
	return false;
}

static bool browse_is_audio(const char *name) {
	static const char *const exts[] = {".wav", ".mp3", ".flac", ".ogg", ".m4a", ".alac", ".aac", ".dsf",
									   ".dff", ".aif", ".aiff", ".aifc", ".caf", ".opus", ".wv", ".ape"};
	return has_any_ext(name, exts, sizeof(exts) / sizeof(exts[0]));
}

static bool browse_is_book(const char *name) {
	static const char *const exts[] = {".m4b", ".epub", ".pdf", ".txt", ".mobi", ".azw3"};
	return has_any_ext(name, exts, sizeof(exts) / sizeof(exts[0]));
}

static bool browse_is_image(const char *name) {
	static const char *const exts[] = {".jpg", ".jpeg", ".png", ".gif", ".webp", ".bmp", ".svg"};
	return has_any_ext(name, exts, sizeof(exts) / sizeof(exts[0]));
}

static bool browse_is_font(const char *name) {
	static const char *const exts[] = {".ttf", ".otf", ".ttc"};
	return has_any_ext(name, exts, sizeof(exts) / sizeof(exts[0]));
}

static bool browse_matches_filter(const char *name, browse_filter_t filter) {
	if (playlist_is_junk_name(name)) {
		return false;
	}
	switch (filter) {
	case BROWSE_FILTER_AUDIO:
		return browse_is_audio(name);
	case BROWSE_FILTER_IMAGE:
		return browse_is_image(name);
	case BROWSE_FILTER_BOOK:
		return browse_is_book(name);
	case BROWSE_FILTER_FONT:
		return browse_is_font(name);
	case BROWSE_FILTER_OTHER:
		return !browse_is_audio(name) && !browse_is_book(name) && !browse_is_image(name) && !browse_is_font(name);
	case BROWSE_FILTER_ALL:
		return true;
	case BROWSE_FILTER_MEDIA:
	default:
		return browse_is_audio(name) || browse_is_book(name);
	}
}

static bool browse_playable(const char *name) {
	return browse_is_audio(name) || browse_is_book(name);
}

static bool browse_add(browse_list_t *l, const char *label, const char *file, bool dir) {
	if (l->count >= BROWSE_MAX) {
		return false;
	}
	if (l->count == l->cap) {
		int cap = l->cap ? l->cap * 2 : 64;
		browse_entry_t *grown = realloc(l->items, sizeof(*grown) * (size_t)cap);
		if (!grown) {
			return false;
		}
		l->items = grown;
		l->cap = cap;
	}
	browse_entry_t *e = &l->items[l->count];
	e->label = strdup(label);
	e->file = strdup(file);
	e->dir = dir;
	if (!e->label || !e->file) {
		free(e->label);
		free(e->file);
		return false;
	}
	l->count++;
	return true;
}

static void browse_free(browse_list_t *l) {
	for (int i = 0; i < l->count; i++) {
		free(l->items[i].label);
		free(l->items[i].file);
	}
	free(l->items);
	memset(l, 0, sizeof(*l));
}

static int browse_cmp(const void *a, const void *b) {
	const browse_entry_t *ea = a;
	const browse_entry_t *eb = b;
	if (ea->dir != eb->dir) {
		return ea->dir ? -1 : 1;
	}
	int by_track = 0;
	if (cue_order_tracks(ea->file, eb->file, &by_track)) {
		return by_track;
	}
	return strcasecmp(ea->file, eb->file);
}

#define BROWSE_CLAIMS 256

static void browse_read(const char *path, browse_list_t *out, browse_filter_t filter) {
	DIR *dir = opendir(path);
	if (!dir) {
		return;
	}

	// The sheets first (only for media/audio/all views): what they cut up is not listed a second time.
	char (*claims)[256] = calloc(BROWSE_CLAIMS, 256);
	int claim_count = 0;
	bool want_cue = (filter == BROWSE_FILTER_MEDIA || filter == BROWSE_FILTER_AUDIO || filter == BROWSE_FILTER_ALL);
	cue_sheet_t *sheet = want_cue ? malloc(sizeof(*sheet)) : NULL;
	struct dirent *de;
	while (sheet && claims && (de = readdir(dir)) != NULL) {
		if (de->d_name[0] == '.' || !cue_is_sheet(de->d_name)) {
			continue;
		}
		char sheet_path[PATH_MAX + 260];
		snprintf(sheet_path, sizeof(sheet_path), "%s/%s", path, de->d_name);
		if (!cue_parse(sheet_path, sheet)) {
			continue;
		}
		for (int t = 0; t < sheet->track_count; t++) {
			char file[320];
			char label[220];
			cue_virtual_path(de->d_name, sheet->tracks[t].number, file, sizeof(file));
			if (sheet->tracks[t].title[0]) {
				snprintf(label, sizeof(label), "%d. %s", sheet->tracks[t].number, sheet->tracks[t].title);
			} else {
				snprintf(label, sizeof(label), "%d", sheet->tracks[t].number);
			}
			browse_add(out, label, file, false);
		}
		for (int t = 0; t < sheet->track_count && claim_count < BROWSE_CLAIMS; t++) {
			const char *audio = sheet->tracks[t].audio_path;
			const char *slash = strrchr(audio, '/');
			if (slash && (size_t)(slash - audio) == strlen(path) && strncmp(audio, path, strlen(path)) == 0) {
				snprintf(claims[claim_count++], 256, "%.255s", slash + 1);
			}
		}
	}
	free(sheet);
	rewinddir(dir);

	while ((de = readdir(dir)) != NULL) {
		if (de->d_name[0] == '.' || playlist_is_junk_name(de->d_name)) {
			continue;
		}
		bool is_dir;
		if (de->d_type == DT_DIR) {
			is_dir = true;
		} else if (de->d_type == DT_REG || de->d_type == DT_LNK || browse_playable(de->d_name)) {
			is_dir = false;
		} else {
			char entry[PATH_MAX + 260];
			snprintf(entry, sizeof(entry), "%s/%s", path, de->d_name);
			struct stat st;
			if (stat(entry, &st) != 0) {
				continue;
			}
			is_dir = S_ISDIR(st.st_mode);
		}
		if (!is_dir && !browse_matches_filter(de->d_name, filter)) {
			continue;
		}
		bool claimed = false;
		for (int i = 0; !is_dir && claims && i < claim_count && !claimed; i++) {
			claimed = strcmp(claims[i], de->d_name) == 0;
		}
		if (!claimed && !browse_add(out, de->d_name, de->d_name, is_dir)) {
			break;
		}
	}
	free(claims);
	closedir(dir);
	qsort(out->items, (size_t)out->count, sizeof(*out->items), browse_cmp);
}

static void route_browse(client_t *c, const char *query) {
	char root[sizeof(card_root)];
	pthread_mutex_lock(&lock);
	snprintf(root, sizeof(root), "%s", card_root);
	pthread_mutex_unlock(&lock);

	char asked[SONIXLINK_PATH_MAX] = "";
	query_value(query, "path", asked, sizeof(asked));
	char filter_s[32] = "";
	query_value(query, "filter", filter_s, sizeof(filter_s));
	browse_filter_t filter = parse_browse_filter(filter_s);

	// Only inside the card: the path is resolved first, so neither ".." nor a
	// link leads out of it.
	char real_root[PATH_MAX];
	char real[PATH_MAX];
	if (!root[0] || !realpath(root, real_root)) {
		reply_status(c, "404 Not Found", "no card");
		return;
	}
	if (!realpath(asked[0] ? asked : root, real)) {
		reply_status(c, "404 Not Found", "no such folder");
		return;
	}
	size_t root_len = strlen(real_root);
	if (strncmp(real, real_root, root_len) != 0 || (real[root_len] != '\0' && real[root_len] != '/')) {
		reply_status(c, "403 Forbidden", "outside the card");
		return;
	}
	struct stat st;
	if (stat(real, &st) != 0 || !S_ISDIR(st.st_mode)) {
		reply_status(c, "404 Not Found", "not a folder");
		return;
	}

	// The paths go out under the root as the player spells it, which is how the
	// index spells them too, so the app can match them against it.
	char shown[PATH_MAX + sizeof(root)];
	snprintf(shown, sizeof(shown), "%s%s", root, real + root_len);
	char parent[sizeof(shown)] = "";
	if (real[root_len] != '\0') {
		snprintf(parent, sizeof(parent), "%s", shown);
		char *slash = strrchr(parent, '/');
		if (slash) {
			*slash = '\0';
		}
	}

	browse_list_t list;
	memset(&list, 0, sizeof(list));
	browse_read(real, &list, filter);

	buf_t j;
	memset(&j, 0, sizeof(j));
	buf_str(&j, "{");
	buf_json_field(&j, "path", shown, true);
	buf_json_field(&j, "root", root, true);
	buf_json_field(&j, "parent", parent, true);
	buf_str(&j, "\"entries\":[");
	for (int i = 0; i < list.count; i++) {
		char full[sizeof(shown) + 330];
		char disk[PATH_MAX + 330];
		snprintf(full, sizeof(full), "%s/%s", shown, list.items[i].file);
		snprintf(disk, sizeof(disk), "%s/%s", real, list.items[i].file);
		long long fsize = 0;
		long long fmtime = 0;
		struct stat est;
		if (stat(disk, &est) == 0) {
			fsize = list.items[i].dir ? 0 : (long long)est.st_size;
			fmtime = (long long)est.st_mtime;
		}
		buf_str(&j, i ? ",{" : "{");
		buf_json_field(&j, "name", list.items[i].label, true);
		buf_json_field(&j, "path", full, true);
		buf_fmt(&j, "\"dir\":%s,\"size\":%lld,\"mtime\":%lld}", list.items[i].dir ? "true" : "false", fsize, fmtime);
	}
	buf_str(&j, "]}");
	browse_free(&list);
	reply_json(c, &j);
}

// ---------------------------------------------------------------------------
// Mobile Web Remote / PWA (externalized to <SD>/SonixLink/, ROM fallback)
// ---------------------------------------------------------------------------

static bool copy_web_file(const char *src, const char *dst) {
	FILE *in = fopen(src, "rb");
	if (!in) return false;
	FILE *out = fopen(dst, "wb");
	if (!out) {
		fclose(in);
		return false;
	}
	char buf[4096];
	size_t n;
	bool ok = true;
	while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
		if (fwrite(buf, 1, n, out) != n) {
			ok = false;
			break;
		}
	}
	if (ferror(in)) ok = false;
	fclose(in);
	if (fclose(out) != 0) ok = false;
	if (!ok) remove(dst);
	return ok;
}

static bool find_rom_web_asset(const char *filename, char *out, size_t out_sz) {
	static const char *const bases[] = {
		SONIX_RESOURCE_DIR "/sonixlink_web",
		RESOURCE_DIR "/sonixlink_web",
		"../sonix-packer/assets/V3_Blaze/usr/resource/sonix/sonixlink_web",
		"assets/sonixlink_web",
		NULL,
	};
	for (int i = 0; bases[i]; i++) {
		int n = snprintf(out, out_sz, "%s/%s", bases[i], filename);
		if (n > 0 && (size_t)n < out_sz && access(out, R_OK) == 0) {
			return true;
		}
	}
	return false;
}

static void export_web_ui_to_sd_ex(const char *root, bool force, bool *wrote_index) {
	static const char *const files[] = {"index.html", "app.css", "app.js", "manifest.json", NULL};
	if (wrote_index) *wrote_index = false;
	if (!root || !root[0]) return;
	char dir[PATH_MAX], marker[PATH_MAX];
	if (snprintf(dir, sizeof(dir), "%s/SonixLink", root) >= (int)sizeof(dir)) return;
	mkdir(dir, 0755);
	bool refresh = force;
	if (snprintf(marker, sizeof(marker), "%s/.sonixlink_web_v25", dir) < (int)sizeof(marker)) {
		if (access(marker, F_OK) != 0) refresh = true;
	}
	bool have_index = false;
	for (int i = 0; files[i]; i++) {
		char dst[PATH_MAX], src[PATH_MAX];
		if (snprintf(dst, sizeof(dst), "%s/%s", dir, files[i]) >= (int)sizeof(dst)) continue;
		if (!refresh && access(dst, F_OK) == 0) {
			if (i == 0) have_index = true;
			continue; // keep user customizations after v12 sync
		}
		if (find_rom_web_asset(files[i], src, sizeof(src)) && copy_web_file(src, dst)) {
			if (i == 0) have_index = true;
		}
	}
	if (wrote_index) *wrote_index = have_index;
	if (refresh && have_index) {
		FILE *mf = fopen(marker, "wb");
		if (mf) {
			fputs("ok\n", mf);
			fclose(mf);
		}
	}
}

static void export_web_ui_to_sd(const char *root) {
	export_web_ui_to_sd_ex(root, false, NULL);
}

bool sonixlink_webui_is_sd(void) {
	char root[sizeof(card_root)];
	get_card_root_copy(root, sizeof(root));
	if (!root[0]) return false;
	char idx[PATH_MAX];
	if (snprintf(idx, sizeof(idx), "%s/SonixLink/index.html", root) >= (int)sizeof(idx)) return false;
	struct stat st;
	return stat(idx, &st) == 0 && S_ISREG(st.st_mode) && st.st_size >= 512;
}

bool sonixlink_restore_web_ui(void) {
	char root[sizeof(card_root)];
	get_card_root_copy(root, sizeof(root));
	if (!root[0]) return false;
	bool wrote = false;
	export_web_ui_to_sd_ex(root, true, &wrote);
	return wrote;
}

// ---------------------------------------------------------------------------
// Remote Control Hub APIs (Addons, Audio/DAC/MSEB/EQ/DSP, Settings, Logs, Files)
// ---------------------------------------------------------------------------

#define SONIXLINK_AUTH_COOKIE "sonixlink_auth="

static bool request_header_value(const char *req, const char *name, char *out, size_t out_sz) {
	if (!req || !name || !out || out_sz == 0) return false;
	out[0] = '\0';
	size_t nlen = strlen(name);
	const char *at = strstr(req, "\r\n");
	if (!at) at = strchr(req, '\n');
	if (!at) return false;
	while (*at == '\r' || *at == '\n') at++;
	while (*at) {
		const char *eol = strpbrk(at, "\r\n");
		size_t line_len = eol ? (size_t)(eol - at) : strlen(at);
		if (line_len == 0) break;
		if (line_len > nlen + 1 && at[nlen] == ':' && strncasecmp(at, name, nlen) == 0) {
			const char *val = at + nlen + 1;
			size_t vlen = line_len - nlen - 1;
			while (vlen > 0 && (*val == ' ' || *val == '\t')) {
				val++;
				vlen--;
			}
			while (vlen > 0 && (val[vlen - 1] == ' ' || val[vlen - 1] == '\t')) {
				vlen--;
			}
			if (vlen >= out_sz) vlen = out_sz - 1;
			memcpy(out, val, vlen);
			out[vlen] = '\0';
			return true;
		}
		if (!eol) break;
		at = eol;
		while (*at == '\r' || *at == '\n') at++;
	}
	return false;
}

static bool auth_code_matches(const char *candidate) {
	if (!candidate) return false;
	char norm[SONIXLINK_CODE_LEN + 4];
	size_t n = 0;
	for (const char *p = candidate; *p && n < sizeof(norm) - 1; p++) {
		unsigned char ch = (unsigned char)*p;
		if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' || ch == '-') continue;
		if (ch >= 'a' && ch <= 'z') ch = (unsigned char)(ch - 'a' + 'A');
		norm[n++] = (char)ch;
	}
	norm[n] = '\0';
	if (n != SONIXLINK_CODE_LEN) return false;

	char expected[SONIXLINK_CODE_LEN + 1];
	pthread_mutex_lock(&lock);
	snprintf(expected, sizeof(expected), "%s", auth_code);
	pthread_mutex_unlock(&lock);
	if (strlen(expected) != SONIXLINK_CODE_LEN) return false;

	unsigned diff = 0;
	for (size_t i = 0; i < SONIXLINK_CODE_LEN; i++) {
		diff |= (unsigned char)norm[i] ^ (unsigned char)expected[i];
	}
	return diff == 0;
}

static bool request_is_authenticated(client_t *c, const char *query) {
	char hdr[256];
	if (request_header_value(c->request, "X-Sonix-Code", hdr, sizeof(hdr)) && auth_code_matches(hdr)) {
		return true;
	}
	if (request_header_value(c->request, "Cookie", hdr, sizeof(hdr))) {
		const char *p = hdr;
		size_t plen = sizeof(SONIXLINK_AUTH_COOKIE) - 1;
		while (*p) {
			while (*p == ' ' || *p == '\t' || *p == ';') p++;
			const char *end = strchr(p, ';');
			size_t len = end ? (size_t)(end - p) : strlen(p);
			if (len > plen && strncmp(p, SONIXLINK_AUTH_COOKIE, plen) == 0) {
				char val[32];
				size_t vlen = len - plen;
				if (vlen < sizeof(val)) {
					memcpy(val, p + plen, vlen);
					val[vlen] = '\0';
					if (auth_code_matches(val)) return true;
				}
			}
			if (!end) break;
			p = end + 1;
		}
	}
	if (query && query[0] && query_value(query, "code", hdr, sizeof(hdr)) && auth_code_matches(hdr)) {
		return true;
	}
	return false;
}

static bool require_auth(client_t *c, const char *query) {
	if (!sonixlink_get_allow_control()) {
		buf_t b;
		memset(&b, 0, sizeof(b));
		buf_str(&b, "{\"ok\":false,\"error\":\"remote_control_disabled\"}");
		reply_json_status(c, "403 Forbidden", &b);
		return false;
	}
	if (request_is_authenticated(c, query)) {
		return true;
	}
	buf_t b;
	memset(&b, 0, sizeof(b));
	buf_str(&b, "{\"ok\":false,\"error\":\"auth_required\"}");
	reply_json_status(c, "401 Unauthorized", &b);
	return false;
}

static bool body_kv_value(const buf_t *body, const char *key, char *out, size_t out_sz) {
	if (!body || !body->data || body->len == 0 || !key || !key[0] || !out || out_sz == 0) {
		return false;
	}
	char *copy = malloc(body->len + 1);
	if (!copy) {
		return false;
	}
	memcpy(copy, body->data, body->len);
	copy[body->len] = '\0';

	bool found = false;
	if (strchr(copy, '\n') == NULL && strchr(copy, '\r') == NULL) {
		found = query_value(copy, key, out, out_sz);
	}
	if (!found) {
		size_t klen = strlen(key);
		char *at = copy;
		while (*at) {
			char *eol = strpbrk(at, "\r\n");
			if (eol) *eol = '\0';
			if (strncmp(at, key, klen) == 0 && at[klen] == '=') {
				snprintf(out, out_sz, "%s", at + klen + 1);
				found = true;
				break;
			}
			if (!eol) break;
			at = eol + 1;
			while (*at == '\r' || *at == '\n') at++;
		}
	}
	free(copy);
	return found;
}

static bool param_get(client_t *c, const char *query, const char *key, char *out, size_t out_sz) {
	if (query && query[0] && query_value(query, key, out, out_sz)) {
		return true;
	}
	return body_kv_value(&c->body, key, out, out_sz);
}

static bool param_int(client_t *c, const char *query, const char *key, int *out_val) {
	char tmp[64];
	if (!param_get(c, query, key, tmp, sizeof(tmp)) || !tmp[0]) {
		return false;
	}
	char *end = NULL;
	long v = strtol(tmp, &end, 10);
	if (end == tmp) {
		return false;
	}
	*out_val = (int)v;
	return true;
}

static bool param_bool(client_t *c, const char *query, const char *key, bool *out_val) {
	char tmp[32];
	if (!param_get(c, query, key, tmp, sizeof(tmp)) || !tmp[0]) {
		return false;
	}
	if (strcmp(tmp, "1") == 0 || strcasecmp(tmp, "true") == 0 || strcasecmp(tmp, "on") == 0 || strcasecmp(tmp, "yes") == 0) {
		*out_val = true;
		return true;
	}
	if (strcmp(tmp, "0") == 0 || strcasecmp(tmp, "false") == 0 || strcasecmp(tmp, "off") == 0 || strcasecmp(tmp, "no") == 0) {
		*out_val = false;
		return true;
	}
	return false;
}

static void enqueue_setting(const char *key, int arg) {
	push_command_list(SONIXLINK_CMD_APPLY_SETTING, arg, NULL, 0, key);
}

static void enqueue_setting_path(const char *key, int arg, const char *path) {
	push_command_list(SONIXLINK_CMD_APPLY_SETTING, arg, path, 0, key);
}

static void enqueue_system_action(const char *action) {
	push_command_list(SONIXLINK_CMD_SYSTEM_ACTION, 0, NULL, 0, action);
}

static void get_card_root_copy(char *out, size_t out_sz) {
	pthread_mutex_lock(&lock);
	snprintf(out, out_sz, "%s", card_root);
	pthread_mutex_unlock(&lock);
}

static bool sd_is_writable(const char *root) {
	if (!root || !root[0]) return false;
	struct statvfs sv;
	if (statvfs(root, &sv) != 0) return false;
	if (sv.f_flag & ST_RDONLY) return false;
	return access(root, W_OK) == 0;
}

static bool sd_valid_basename(const char *name) {
	if (!name || !name[0]) return false;
	if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) return false;
	size_t n = 0;
	for (const unsigned char *p = (const unsigned char *)name; *p; p++, n++) {
		if (*p == '/' || *p == '\\' || *p < 0x20) return false;
	}
	return n <= 240;
}

static bool sd_jail_check(const char *real_root, const char *real_target) {
	size_t rlen = strlen(real_root);
	return strncmp(real_target, real_root, rlen) == 0 && (real_target[rlen] == '\0' || real_target[rlen] == '/');
}

static int rm_rf_bounded(const char *path, int depth) {
	if (depth > 16) return -1;
	struct stat st;
	if (lstat(path, &st) != 0) return -1;
	if (!S_ISDIR(st.st_mode)) {
		return unlink(path);
	}
	DIR *dir = opendir(path);
	if (!dir) return -1;
	int rc = 0;
	struct dirent *de;
	while ((de = readdir(dir)) != NULL) {
		if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
		char child[PATH_MAX];
		if (snprintf(child, sizeof(child), "%s/%s", path, de->d_name) >= (int)sizeof(child)) {
			rc = -1;
			break;
		}
		if (rm_rf_bounded(child, depth + 1) != 0) {
			rc = -1;
			break;
		}
	}
	closedir(dir);
	if (rc == 0) rc = rmdir(path);
	return rc;
}

static const char *guess_file_mime(const char *path) {
	const char *dot = strrchr(path ? path : "", '.');
	if (!dot) return "application/octet-stream";
	const char *ext = dot + 1;
	if (strcasecmp(ext, "jpg") == 0 || strcasecmp(ext, "jpeg") == 0) return "image/jpeg";
	if (strcasecmp(ext, "png") == 0) return "image/png";
	if (strcasecmp(ext, "gif") == 0) return "image/gif";
	if (strcasecmp(ext, "webp") == 0) return "image/webp";
	if (strcasecmp(ext, "svg") == 0) return "image/svg+xml";
	if (strcasecmp(ext, "bmp") == 0) return "image/bmp";
	if (strcasecmp(ext, "txt") == 0 || strcasecmp(ext, "log") == 0 || strcasecmp(ext, "ini") == 0 ||
		strcasecmp(ext, "cfg") == 0 || strcasecmp(ext, "lrc") == 0 || strcasecmp(ext, "csv") == 0 ||
		strcasecmp(ext, "md") == 0 || strcasecmp(ext, "conf") == 0)
		return "text/plain; charset=utf-8";
	if (strcasecmp(ext, "json") == 0) return "application/json; charset=utf-8";
	if (strcasecmp(ext, "xml") == 0) return "application/xml; charset=utf-8";
	if (strcasecmp(ext, "css") == 0) return "text/css; charset=utf-8";
	if (strcasecmp(ext, "js") == 0) return "application/javascript; charset=utf-8";
	if (strcasecmp(ext, "html") == 0 || strcasecmp(ext, "htm") == 0) return "text/html; charset=utf-8";
	if (strcasecmp(ext, "flac") == 0) return "audio/flac";
	if (strcasecmp(ext, "mp3") == 0) return "audio/mpeg";
	if (strcasecmp(ext, "wav") == 0) return "audio/wav";
	if (strcasecmp(ext, "ogg") == 0 || strcasecmp(ext, "opus") == 0) return "audio/ogg";
	if (strcasecmp(ext, "m4a") == 0 || strcasecmp(ext, "aac") == 0) return "audio/mp4";
	return "application/octet-stream";
}

static uint32_t auth_retry_after_sec(void) {
	uint32_t now = now_ms();
	uint32_t until = 0;
	pthread_mutex_lock(&lock);
	until = auth_lockout_until_ms;
	pthread_mutex_unlock(&lock);
	if (until == 0 || (int32_t)(until - now) <= 0) {
		return 0;
	}
	return (uint32_t)(((until - now) + 999u) / 1000u);
}

static void route_auth_status(client_t *c, const char *query) {
	bool allow = sonixlink_get_allow_control();
	uint32_t retry = auth_retry_after_sec();
	buf_t b;
	memset(&b, 0, sizeof(b));
	buf_fmt(&b, "{\"locked\":true,\"code_required\":true,\"allow_control\":%s,\"authenticated\":%s,\"locked_out\":%s,\"retry_after\":%u}",
			allow ? "true" : "false",
			(allow && request_is_authenticated(c, query)) ? "true" : "false",
			retry > 0 ? "true" : "false",
			(unsigned)retry);
	reply_json(c, &b);
}

static void route_auth_login(client_t *c, const char *query) {
	buf_t b;
	memset(&b, 0, sizeof(b));
	if (!sonixlink_get_allow_control()) {
		buf_str(&b, "{\"ok\":false,\"error\":\"remote_control_disabled\"}");
		reply_json_status(c, "403 Forbidden", &b);
		return;
	}
	uint32_t retry = auth_retry_after_sec();
	if (retry > 0) {
		buf_fmt(&b, "{\"ok\":false,\"error\":\"too_many_attempts\",\"retry_after\":%u}", (unsigned)retry);
		reply_json_status(c, "429 Too Many Requests", &b);
		return;
	}
	char code[32] = "";
	if (!request_header_value(c->request, "X-Sonix-Code", code, sizeof(code)) || !code[0]) {
		param_get(c, query, "code", code, sizeof(code));
	}
	if (!auth_code_matches(code)) {
		uint32_t lock_sec = 0;
		pthread_mutex_lock(&lock);
		auth_fail_count++;
		if (auth_fail_count >= SONIXLINK_AUTH_MAX_FAILS) {
			auth_fail_count = 0;
			auth_lockout_until_ms = now_ms() + SONIXLINK_AUTH_LOCKOUT_MS;
			lock_sec = SONIXLINK_AUTH_LOCKOUT_MS / 1000u;
		}
		pthread_mutex_unlock(&lock);
		if (lock_sec > 0) {
			buf_fmt(&b, "{\"ok\":false,\"error\":\"too_many_attempts\",\"retry_after\":%u}", (unsigned)lock_sec);
			reply_json_status(c, "429 Too Many Requests", &b);
		} else {
			buf_str(&b, "{\"ok\":false,\"error\":\"invalid_code\"}");
			reply_json_status(c, "401 Unauthorized", &b);
		}
		return;
	}
	pthread_mutex_lock(&lock);
	auth_fail_count = 0;
	auth_lockout_until_ms = 0;
	pthread_mutex_unlock(&lock);
	char cur[SONIXLINK_CODE_LEN + 1];
	sonixlink_get_code(cur, sizeof(cur));
	static const char body[] = "{\"ok\":true,\"authenticated\":true}";
	buf_str(&c->out, "HTTP/1.1 200 OK\r\n");
	buf_str(&c->out, "Content-Type: application/json; charset=utf-8\r\n");
	buf_fmt(&c->out, "Set-Cookie: " SONIXLINK_AUTH_COOKIE "%s; Path=/; HttpOnly; SameSite=Strict\r\n", cur);
	buf_fmt(&c->out, "Content-Length: %zu\r\n", sizeof(body) - 1);
	buf_str(&c->out, "Access-Control-Allow-Origin: *\r\n");
	buf_str(&c->out, connection_header(c));
	buf_add(&c->out, body, sizeof(body) - 1);
}

static void route_auth_logout(client_t *c) {
	static const char body[] = "{\"ok\":true,\"authenticated\":false}";
	buf_str(&c->out, "HTTP/1.1 200 OK\r\n");
	buf_str(&c->out, "Content-Type: application/json; charset=utf-8\r\n");
	buf_str(&c->out, "Set-Cookie: " SONIXLINK_AUTH_COOKIE "; Path=/; Max-Age=0; HttpOnly; SameSite=Strict\r\n");
	buf_fmt(&c->out, "Content-Length: %zu\r\n", sizeof(body) - 1);
	buf_str(&c->out, "Access-Control-Allow-Origin: *\r\n");
	buf_str(&c->out, connection_header(c));
	buf_add(&c->out, body, sizeof(body) - 1);
}

// --- Addons / Plugins ---
static void route_addons(client_t *c) {
	buf_t b;
	memset(&b, 0, sizeof(b));
	buf_str(&b, "{\"addons\":[");
	int n = addons_count();
	for (int i = 0; i < n; i++) {
		const addon_t *a = addons_at(i);
		if (!a) continue;
		buf_str(&b, i ? ",{" : "{");
		buf_json_field(&b, "id", a->id ? a->id : "", true);
		buf_json_field(&b, "label", (a->label && a->label[0]) ? tr(a->label) : "", true);
		buf_json_field(&b, "label_key", a->label ? a->label : "", true);
		buf_json_field(&b, "note", (a->note && a->note[0]) ? tr(a->note) : "", true);
		buf_json_field(&b, "note_key", a->note ? a->note : "", true);
		buf_json_field(&b, "section", (a->section && a->section[0]) ? tr(a->section) : "", true);
		buf_json_field(&b, "section_key", a->section ? a->section : "", true);
		buf_fmt(&b, "\"enabled\":%s}", addons_enabled(a->id) ? "true" : "false");
	}
	buf_str(&b, "]}");
	reply_json(c, &b);
}

static void route_addons_set(client_t *c, const char *query) {
	char id[64] = "";
	bool on = false;
	buf_t b;
	memset(&b, 0, sizeof(b));
	if (!param_get(c, query, "id", id, sizeof(id)) || !id[0] || !param_bool(c, query, "enabled", &on)) {
		buf_str(&b, "{\"ok\":false,\"error\":\"bad_params\"}");
		reply_json_status(c, "400 Bad Request", &b);
		return;
	}
	if (!addons_find(id)) {
		buf_str(&b, "{\"ok\":false,\"error\":\"unknown_addon\"}");
		reply_json_status(c, "404 Not Found", &b);
		return;
	}
	bool ok = addons_set(id, on);
	buf_fmt(&b, "{\"ok\":%s,", ok ? "true" : "false");
	buf_json_field(&b, "id", id, true);
	buf_fmt(&b, "\"enabled\":%s,\"restart_required\":true}", addons_enabled(id) ? "true" : "false");
	reply_json(c, &b);
}

static const char *extplugin_state_str(extplugin_state_t st) {
	switch (st) {
		case EXTPLUGIN_READY: return "ready";
		case EXTPLUGIN_LOADED: return "loaded";
		case EXTPLUGIN_ERROR: return "error";
		case EXTPLUGIN_CRASHED: return "crashed";
		case EXTPLUGIN_UNSUPPORTED: return "unsupported";
		default: return "disabled";
	}
}

static void route_extplugins(client_t *c) {
	buf_t b;
	memset(&b, 0, sizeof(b));
	buf_str(&b, "{\"plugins\":[");
	int n = extplugins_count();
	for (int i = 0; i < n; i++) {
		const extplugin_entry_t *p = extplugins_at(i);
		if (!p) continue;
		buf_str(&b, i ? ",{" : "{");
		buf_json_field(&b, "id", p->id, true);
		buf_json_field(&b, "name", p->name, true);
		buf_json_field(&b, "version", p->version, true);
		buf_json_field(&b, "author", p->author, true);
		buf_json_field(&b, "description", p->description, true);
		buf_fmt(&b, "\"enabled\":%s,", p->enabled ? "true" : "false");
		buf_fmt(&b, "\"autostart\":%s,", p->autostart ? "true" : "false");
		buf_fmt(&b, "\"has_open\":%s,", p->has_open ? "true" : "false");
		buf_json_field(&b, "state", extplugin_state_str(p->state), true);
		buf_json_field(&b, "error", p->error, false);
		buf_str(&b, "}");
	}
	buf_str(&b, "]}");
	reply_json(c, &b);
}

static void route_extplugins_set(client_t *c, const char *query) {
	char id[64] = "";
	bool has_en = false, en = false;
	bool has_auto = false, au = false;
	buf_t b;
	memset(&b, 0, sizeof(b));
	if (!param_get(c, query, "id", id, sizeof(id)) || !id[0]) {
		buf_str(&b, "{\"ok\":false,\"error\":\"missing_id\"}");
		reply_json_status(c, "400 Bad Request", &b);
		return;
	}
	has_en = param_bool(c, query, "enabled", &en);
	has_auto = param_bool(c, query, "autostart", &au);
	if (!has_en && !has_auto) {
		buf_str(&b, "{\"ok\":false,\"error\":\"bad_params\"}");
		reply_json_status(c, "400 Bad Request", &b);
		return;
	}
	if (has_auto) {
		enqueue_setting_path("extplugin_autostart", au ? 1 : 0, id);
	}
	if (has_en) {
		enqueue_setting_path("extplugin_enable", en ? 1 : 0, id);
	}
	buf_fmt(&b, "{\"ok\":true,");
	buf_json_field(&b, "id", id, false);
	buf_str(&b, "}");
	reply_json(c, &b);
}

static void route_extplugins_stop(client_t *c, const char *query) {
	char id[64] = "";
	buf_t b;
	memset(&b, 0, sizeof(b));
	if (!param_get(c, query, "id", id, sizeof(id)) || !id[0]) {
		buf_str(&b, "{\"ok\":false,\"error\":\"missing_id\"}");
		reply_json_status(c, "400 Bad Request", &b);
		return;
	}
	enqueue_setting_path("extplugin_stop", 0, id);
	buf_str(&b, "{\"ok\":true,");
	buf_json_field(&b, "id", id, false);
	buf_str(&b, "}");
	reply_json(c, &b);
}

static void route_extplugins_rescan(client_t *c) {
	buf_t b;
	memset(&b, 0, sizeof(b));
	enqueue_setting("extplugin_rescan", 0);
	buf_str(&b, "{\"ok\":true}");
	reply_json(c, &b);
}

// --- Audio / DAC / MSEB / EQ / DSP ---
typedef struct {
	buf_t *b;
	int count;
} eq_preset_json_ctx_t;

static bool eq_preset_json_cb(const char *name, void *user) {
	eq_preset_json_ctx_t *ctx = (eq_preset_json_ctx_t *)user;
	if (!name || !name[0]) return true;
	if (ctx->count > 0) buf_str(ctx->b, ",");
	buf_json_string(ctx->b, name);
	ctx->count++;
	return true;
}

static void route_audio_get(client_t *c) {
	buf_t b;
	memset(&b, 0, sizeof(b));
	int gain_cnt = alsa_gain_level_count();
	int gain_val = get_gain_level();
	if (gain_val < 0) gain_val = 0;
	if (gain_cnt > 0 && gain_val >= gain_cnt) gain_val = gain_cnt - 1;
	int flt_cnt = alsa_dac_filter_count();
	int flt_val = get_dac_filter();
	if (flt_val < 0) flt_val = 0;
	if (flt_cnt > 0 && flt_val >= flt_cnt) flt_val = flt_cnt - 1;
	buf_str(&b, "{\"dac\":{");
	buf_fmt(&b, "\"is_ak4493\":%s,", alsa_board_is_ak4493() ? "true" : "false");
	buf_fmt(&b, "\"gain\":%d,", gain_val);
	buf_fmt(&b, "\"gain_count\":%d,", gain_cnt);
	buf_fmt(&b, "\"filter\":%d,", flt_val);
	buf_fmt(&b, "\"filter_count\":%d,", flt_cnt);
	buf_fmt(&b, "\"nos_supported\":%s,", (!alsa_board_is_cs43131() && !alsa_board_is_ak4493()) ? "true" : "false");
	buf_fmt(&b, "\"dre_supported\":%s,", (!alsa_board_is_cs43131() && !alsa_board_is_ak4493()) ? "true" : "false");
	buf_fmt(&b, "\"dsd_gain\":%d,", alsa_dsd_gain_index());
	buf_fmt(&b, "\"nos\":%s,", get_dac_nos() ? "true" : "false");
	buf_fmt(&b, "\"dre\":%s,", get_dac_dre() ? "true" : "false");
	buf_fmt(&b, "\"dop\":%s,", get_dac_dop() ? "true" : "false");
	buf_fmt(&b, "\"lineout\":%s,", lineout_is_active() ? "true" : "false");
	buf_fmt(&b, "\"volume_limit\":%s,", volume_limit_enabled() ? "true" : "false");
	buf_fmt(&b, "\"gapless\":%s,", audio_get_gapless() ? "true" : "false");
	usbdac_state_t dac_st;
	usbdac_get_state(&dac_st);
	buf_fmt(&b, "\"autoeq_out\":%s,", autoeq_out_enabled() ? "true" : "false");
	buf_fmt(&b, "\"autoeq_current\":%d,", (int)autoeq_out_current());
	buf_str(&b, "\"autoeq_bindings\":[");
	for (int s = 0; s < AUTOEQ_OUT_COUNT; s++) {
		if (s > 0) buf_str(&b, ",");
		buf_json_string(&b, autoeq_out_get_binding((autoeq_out_slot_t)s));
	}
	buf_str(&b, "],");
	buf_fmt(&b, "\"usbdac_active\":%s,", dac_st.active ? "true" : "false");
	buf_fmt(&b, "\"usbdac_starting\":%s,", dac_st.starting ? "true" : "false");
	buf_fmt(&b, "\"usbdac_streaming\":%s,", dac_st.streaming ? "true" : "false");
	buf_fmt(&b, "\"usbdac_sample_rate\":%d,", dac_st.sample_rate);
	buf_fmt(&b, "\"usbdac_dsd\":%s,", dac_st.dsd ? "true" : "false");
	buf_fmt(&b, "\"usbdac_low_latency\":%s,", usbdac_low_latency_enabled() ? "true" : "false");
	buf_fmt(&b, "\"jack\":%d", headphone_jack_state());
	buf_str(&b, "},\"mseb\":{");
	buf_fmt(&b, "\"enabled\":%s,\"bands\":[", mseb_get_enabled() ? "true" : "false");
	for (int i = 0; i < MSEB_BANDS; i++) {
		buf_str(&b, i ? ",{" : "{");
		buf_fmt(&b, "\"index\":%d,", i);
		const char *mk = mseb_band_name[i] ? mseb_band_name[i] : "";
		buf_json_field(&b, "key", mk, true);
		buf_json_field(&b, "name", mk[0] ? tr(mk) : "", true);
		buf_fmt(&b, "\"value\":%d}", mseb_get_value(i));
	}
	buf_str(&b, "]},\"eq\":{");
	buf_fmt(&b, "\"enabled\":%s,", eq_get_enabled() ? "true" : "false");
	buf_fmt(&b, "\"auto_level\":%s,\"bands\":[", eq_get_auto_level() ? "true" : "false");
	for (int i = 0; i < EQ_BANDS; i++) {
		buf_fmt(&b, "%s{\"index\":%d,\"freq\":%d,\"tenths\":%d}", i ? "," : "", i, eq_band_freq[i],
				eq_get_band_tenths(i));
	}
	buf_str(&b, "],\"presets\":[");
	eq_preset_json_ctx_t pctx = {.b = &b, .count = 0};
	for (int i = 0; i < EQ_DEFAULT_PRESET_COUNT; i++) {
		eq_preset_json_cb(EQ_DEFAULT_PRESETS[i].name, &pctx);
	}
	eq_preset_for_each(eq_preset_json_cb, &pctx);
	buf_str(&b, "],\"preset_labels\":[");
	for (int i = 0; i < EQ_DEFAULT_PRESET_COUNT; i++) {
		if (i > 0) buf_str(&b, ",");
		const char *pk = EQ_DEFAULT_PRESETS[i].name ? EQ_DEFAULT_PRESETS[i].name : "";
		buf_json_string(&b, pk[0] ? tr(pk) : "");
	}
	buf_str(&b, "]},\"dsp\":{");
	buf_fmt(&b, "\"soundfield_enabled\":%s,", soundfield_get_enabled() ? "true" : "false");
	buf_fmt(&b, "\"soundfield_width\":%d,", soundfield_get_width());
	buf_fmt(&b, "\"crossfeed_enabled\":%s,", crossfeed_get_enabled() ? "true" : "false");
	buf_fmt(&b, "\"crossfeed_level\":%d,", crossfeed_get_level());
	buf_fmt(&b, "\"balance_enabled\":%s,", balance_get_enabled() ? "true" : "false");
	buf_fmt(&b, "\"balance_value\":%d,", balance_get_value());
	buf_fmt(&b, "\"mono_enabled\":%s", mono_get_enabled() ? "true" : "false");
	buf_str(&b, "}}");
	reply_json(c, &b);
}

static void route_audio_set(client_t *c, const char *query) {
	int iv = 0;
	bool bv = false;
	bool eq_dirty = false;
	bool mseb_dirty = false;
	bool cfg_dirty = false;
	char str[128] = "";

	bool refresh_audio_ui = false;
	if (param_int(c, query, "gain", &iv)) {
		int max_g = alsa_gain_level_count() - 1;
		if (iv < 0) iv = 0;
		if (max_g >= 0 && iv > max_g) iv = max_g;
		set_gain_level(iv);
		config_set_int("audio", "gain_level", iv);
		config_set_int("audio", "high_gain", iv >= max_g ? 1 : 0);
		cfg_dirty = true;
		refresh_audio_ui = true;
	}
	if (param_int(c, query, "filter", &iv)) {
		int max_f = alsa_dac_filter_count() - 1;
		if (iv < 0) iv = 0;
		if (max_f >= 0 && iv > max_f) iv = max_f;
		set_dac_filter(iv);
		config_set_int("audio", "dac_filter", iv);
		cfg_dirty = true;
	}
	if (param_bool(c, query, "nos", &bv)) {
		set_dac_nos(bv ? 1 : 0);
		config_set_int("audio", "dac_nos", bv ? 1 : 0);
		cfg_dirty = true;
	}
	if (param_bool(c, query, "dre", &bv)) {
		set_dac_dre(bv ? 1 : 0);
		config_set_int("audio", "dac_dre", bv ? 1 : 0);
		cfg_dirty = true;
	}
	if (param_int(c, query, "dsd_gain", &iv)) {
		if (iv < 0) iv = 0;
		if (iv > DSD_GAIN_MAX_DB) iv = DSD_GAIN_MAX_DB;
		alsa_set_dsd_gain_index(iv);
		config_set_int("audio", "dsd_gain", iv);
		if (iv > 0) config_set_int("audio", "dsd_gain_last", iv);
		cfg_dirty = true;
		refresh_audio_ui = true;
	}
	if (param_bool(c, query, "lineout", &bv)) lineout_set(bv);
	if (param_bool(c, query, "volume_limit", &bv)) {
		volume_limit_set_enabled(bv);
		cfg_dirty = true;
	}
	if (param_bool(c, query, "gapless", &bv)) {
		audio_set_gapless(bv);
		config_set_int("audio", "gapless", bv ? 1 : 0);
		cfg_dirty = true;
	}
	if (refresh_audio_ui) enqueue_setting("refresh_audio_ui", 1);
	if (param_bool(c, query, "autoeq_out", &bv)) {
		autoeq_out_set_enabled(bv);
		cfg_dirty = true;
	}
	if (param_bool(c, query, "usbdac_low_latency", &bv)) {
		usbdac_set_low_latency(bv);
		cfg_dirty = true;
	}
	int aeq_slot = -1;
	if (param_int(c, query, "autoeq_slot", &aeq_slot) && aeq_slot >= 0 && aeq_slot < AUTOEQ_OUT_COUNT) {
		char spec[128] = "";
		(void)param_get(c, query, "autoeq_spec", spec, sizeof(spec));
		autoeq_out_set_binding((autoeq_out_slot_t)aeq_slot, spec);
		if (autoeq_out_enabled() && aeq_slot == (int)autoeq_out_current()) {
			(void)autoeq_out_apply((autoeq_out_slot_t)aeq_slot);
		}
		cfg_dirty = true;
	}

	if (param_bool(c, query, "mseb_enabled", &bv)) {
		mseb_set_enabled(bv);
		cfg_dirty = true;
	}
	if (param_bool(c, query, "mseb_reset", &bv) && bv) {
		mseb_reset();
		mseb_dirty = true;
	}
	int mband = -1, mval = 0;
	if (param_int(c, query, "mseb_band", &mband) && param_int(c, query, "mseb_val", &mval)) {
		if (mband >= 0 && mband < MSEB_BANDS) {
			mseb_set_value(mband, mval);
			mseb_dirty = true;
		}
	}
	for (int i = 0; i < MSEB_BANDS; i++) {
		char k[16];
		snprintf(k, sizeof(k), "mseb_b%d", i);
		if (param_int(c, query, k, &mval)) {
			mseb_set_value(i, mval);
			mseb_dirty = true;
		}
	}

	if (param_bool(c, query, "eq_enabled", &bv)) {
		eq_set_enabled(bv);
		cfg_dirty = true;
	}
	if (param_bool(c, query, "eq_auto_level", &bv)) {
		eq_set_auto_level(bv);
		cfg_dirty = true;
	}
	if (param_bool(c, query, "eq_reset", &bv) && bv) {
		eq_reset();
		eq_dirty = true;
	}
	if (param_get(c, query, "eq_preset", str, sizeof(str)) && str[0]) {
		bool applied = false;
		for (int i = 0; i < EQ_DEFAULT_PRESET_COUNT; i++) {
			if (EQ_DEFAULT_PRESETS[i].name && strcmp(EQ_DEFAULT_PRESETS[i].name, str) == 0) {
				eq_apply_preset(&EQ_DEFAULT_PRESETS[i]);
				applied = true;
				break;
			}
		}
		if (!applied) {
			eq_preset_load(str);
		}
		eq_dirty = true;
	}
	int eband = -1, etenths = 0;
	if (param_int(c, query, "eq_band", &eband) && param_int(c, query, "eq_tenths", &etenths)) {
		if (eband >= 0 && eband < EQ_BANDS) {
			eq_set_band_tenths(eband, etenths);
			eq_dirty = true;
		}
	}
	for (int i = 0; i < EQ_BANDS; i++) {
		char k[16];
		snprintf(k, sizeof(k), "eq_b%d", i);
		if (param_int(c, query, k, &etenths)) {
			eq_set_band_tenths(i, etenths);
			eq_dirty = true;
		}
	}

	if (param_bool(c, query, "soundfield_enabled", &bv)) {
		soundfield_set_enabled(bv);
		cfg_dirty = true;
	}
	if (param_int(c, query, "soundfield_width", &iv)) {
		soundfield_set_width(iv);
		cfg_dirty = true;
	}
	if (param_bool(c, query, "crossfeed_enabled", &bv)) {
		crossfeed_set_enabled(bv);
		cfg_dirty = true;
	}
	if (param_int(c, query, "crossfeed_level", &iv)) {
		crossfeed_set_level(iv);
		cfg_dirty = true;
	}
	if (param_bool(c, query, "balance_enabled", &bv)) {
		balance_set_enabled(bv);
		cfg_dirty = true;
	}
	if (param_int(c, query, "balance_value", &iv)) {
		balance_set_value(iv);
		cfg_dirty = true;
	}
	if (param_bool(c, query, "mono_enabled", &bv)) {
		mono_set_enabled(bv);
		cfg_dirty = true;
	}

	if (mseb_dirty) mseb_save();
	if (eq_dirty) eq_save();
	if (cfg_dirty || mseb_dirty || eq_dirty) config_save();
	route_audio_get(c);
}

// --- Display, Theme, LED & System Settings ---
static int theme_name_to_id(const char *name) {
	if (!name || !name[0] || strcmp(name, "dark") == 0) return 0;
	if (strcmp(name, "light") == 0) return 1;
	if (strcmp(name, "tokyo-night") == 0 || strcmp(name, "tokyo_night") == 0) return 2;
	if (strcmp(name, "amber-on-black") == 0 || strcmp(name, "amber") == 0) return 3;
	if (strcmp(name, "oled") == 0) return 4;
	if (strcmp(name, "transparent") == 0 || strcmp(name, "liquid-glass") == 0 || strcmp(name, "glass") == 0) return 5;
	if (strcmp(name, "colorful") == 0) return 6;
	return 0;
}

static long read_sysfs_long(const char *path, long fallback) {
	FILE *f = fopen(path, "r");
	if (!f) return fallback;
	long v = fallback;
	if (fscanf(f, "%ld", &v) != 1) v = fallback;
	fclose(f);
	return v;
}

static void read_mem_uptime(long *ram_total_kb, long *ram_avail_kb, long *uptime_sec) {
	*ram_total_kb = 0;
	*ram_avail_kb = 0;
	*uptime_sec = 0;
	FILE *fm = fopen("/proc/meminfo", "r");
	if (fm) {
		char line[128];
		while (fgets(line, sizeof(line), fm)) {
			long val = 0;
			if (sscanf(line, "MemTotal: %ld kB", &val) == 1) *ram_total_kb = val;
			else if (sscanf(line, "MemAvailable: %ld kB", &val) == 1) *ram_avail_kb = val;
		}
		fclose(fm);
	}
	FILE *fu = fopen("/proc/uptime", "r");
	if (fu) {
		double up = 0.0;
		if (fscanf(fu, "%lf", &up) == 1) *uptime_sec = (long)up;
		fclose(fu);
	}
}

static int parse_hex_color(const char *s, int *out_rgb) {
	if (!s || !s[0]) return 0;
	if (*s == '#') s++;
	if (strlen(s) != 6) return 0;
	char *end = NULL;
	unsigned long v = strtoul(s, &end, 16);
	if (!end || *end != '\0') return 0;
	*out_rgb = (int)(v & 0xFFFFFFu);
	return 1;
}

static void route_settings_get(client_t *c) {
	const char *tname = config_get("ui", "theme", "dark");
	int tid = theme_name_to_id(tname);
	long accent_rgb = config_get_int("ui", "accent_custom", 0x3584e4) & 0xFFFFFFl;
	char accent_hex[16];
	snprintf(accent_hex, sizeof(accent_hex), "#%06lx", accent_rgb);

	long lo, hi;
	pthread_mutex_lock(&lock);
	lo = bl_min;
	hi = bl_max;
	pthread_mutex_unlock(&lock);
	if (hi <= lo) {
		lo = 1;
		hi = 255;
	}
	long cur_bl = config_get_int("screen", "brightness", hi);
	if (cur_bl < 0) cur_bl = read_sysfs_long("/sys/class/backlight/backlight_pwm0/brightness", hi);
	if (cur_bl < lo) cur_bl = lo;
	if (cur_bl > hi) cur_bl = hi;
	int bl_pct = (int)(((cur_bl - lo) * 100 + (hi - lo) / 2) / (hi - lo));
	if (bl_pct < 0) bl_pct = 0;
	if (bl_pct > 100) bl_pct = 100;

	int screen_off_sec = (int)config_get_int("power", "screen_off_seconds", 30);
	bool auto_off_on = config_get_bool("power", "auto_off", false);
	int auto_off_min = (int)config_get_int("power", "auto_off_minutes", 30);
	const sysinfo_model_t *model = sysinfo_model();
	bool dtap_supported = model ? model->tap_wake : true;
	bool dtap_enabled = config_get_int("screen", "double_tap_wake", dtap_supported ? 1 : 0) != 0;
	const char *usb_mode = config_get("usb", "mode", "storage");
	if (!usb_mode || !usb_mode[0]) usb_mode = "storage";

	char root[sizeof(card_root)];
	get_card_root_copy(root, sizeof(root));
	long ram_total = 0, ram_avail = 0, up_sec = 0;
	read_mem_uptime(&ram_total, &ram_avail, &up_sec);

	buf_t b;
	memset(&b, 0, sizeof(b));
	buf_str(&b, "{");
	buf_fmt(&b, "\"theme\":%d,", tid);
	buf_json_field(&b, "theme_name", tname ? tname : "dark", true);
	buf_json_field(&b, "accent", accent_hex, true);
	buf_fmt(&b, "\"player_layout\":%d,", (int)config_get_int("screen", "player_layout_alt", 0));
	buf_fmt(&b, "\"aura_light\":%s,", config_get_bool("screen", "player_aura_light", false) ? "true" : "false");
	buf_fmt(&b, "\"brightness_pct\":%d,", bl_pct);
	buf_fmt(&b, "\"screen_off_enabled\":%s,", screen_off_sec > 0 ? "true" : "false");
	buf_fmt(&b, "\"screen_off_sec\":%d,", screen_off_sec > 0 ? screen_off_sec : 0);
	buf_fmt(&b, "\"auto_off_enabled\":%s,", auto_off_on ? "true" : "false");
	buf_fmt(&b, "\"auto_off_min\":%d,", auto_off_on ? auto_off_min : 0);
	buf_fmt(&b, "\"led_enabled\":%s,", config_get_bool("power", "led_on", true) ? "true" : "false");
	buf_fmt(&b, "\"led_stealth\":%s,", config_get_bool("power", "led_stealth", false) ? "true" : "false");
	buf_fmt(&b, "\"led_idle_off\":%s,", config_get_bool("power", "led_off_standby", true) ? "true" : "false");
	buf_fmt(&b, "\"led_brightness\":%d,", (int)config_get_int("power", "led_brightness", 5));
	buf_fmt(&b, "\"led_transition_ms\":%d,", (int)config_get_int("power", "led_transition_ms", 400));
	buf_fmt(&b, "\"led_visualizer\":%s,", config_get_bool("power", "led_visualizer", false) ? "true" : "false");
	buf_fmt(&b, "\"led_visualizer_style\":%d,", (int)config_get_int("power", "led_visualizer_style", 1));
	buf_fmt(&b, "\"led_effects_available\":%s,", led_effects_available() ? "true" : "false");
	buf_fmt(&b, "\"charge_limit_80\":%s,", config_get_bool("power", "charge_limit_80", false) ? "true" : "false");
	buf_fmt(&b, "\"full_charge_cutoff\":%s,", config_get_bool("power", "full_charge_cutoff", false) ? "true" : "false");
	buf_fmt(&b, "\"charge_500ma\":%s,", config_get_bool("power", "charge_500ma", false) ? "true" : "false");
	buf_fmt(&b, "\"charge_limit_supported\":%s,", (axpcharge_applies() || power_charge_limit_supported()) ? "true" : "false");
	buf_fmt(&b, "\"charging_held\":%s,", power_charging_held() ? "true" : "false");
	buf_fmt(&b, "\"standby_mem\":%s,", config_get_bool("power", "standby_mem", true) ? "true" : "false");
	buf_fmt(&b, "\"lock_keys_screen_off\":%s,", config_get_bool("power", "lock_keys_screen_off", false) ? "true" : "false");
	buf_fmt(&b, "\"lock_skip_screen_off\":%s,", config_get_bool("power", "lock_skip_screen_off", false) ? "true" : "false");
	buf_fmt(&b, "\"hold_power_menu\":%s,", config_get_bool("power", "hold_power_menu", true) ? "true" : "false");
	buf_fmt(&b, "\"yt_keepalive\":%s,", ytmusic_keepalive_get_enabled() ? "true" : "false");
	buf_fmt(&b, "\"auto_ota\":%s,", config_get_bool("system", "auto_update_notices", true) ? "true" : "false");
	buf_fmt(&b, "\"screenshot_enabled\":%s,", screenshot_enabled() ? "true" : "false");
	buf_fmt(&b, "\"log_to_sd\":%s,", logging_to_sd() ? "true" : "false");
	buf_fmt(&b, "\"log_auto_daily\":%s,", logging_auto_daily() ? "true" : "false");
	buf_fmt(&b, "\"log_retention_days\":%d,", logging_retention_days());
	buf_fmt(&b, "\"operating_mode\":%d,", (int)opmode_get());
	buf_fmt(&b, "\"temp_c\":%d,", power_get_temp_c());
	buf_fmt(&b, "\"thermal_throttled\":%s,", power_thermal_throttled() ? "true" : "false");
	buf_json_field(&b, "log_path", logging_path() ? logging_path() : "", true);
	buf_fmt(&b, "\"sd_writable\":%s,", sd_is_writable(root) ? "true" : "false");
	buf_fmt(&b, "\"ram_total_kb\":%ld,", ram_total);
	buf_fmt(&b, "\"ram_avail_kb\":%ld,", ram_avail);
	buf_fmt(&b, "\"uptime_sec\":%ld,", up_sec);
	buf_fmt(&b, "\"double_tap_supported\":%s,", dtap_supported ? "true" : "false");
	buf_fmt(&b, "\"double_tap_wake\":%s,", dtap_enabled ? "true" : "false");
	buf_json_field(&b, "usb_mode", usb_mode, true);
	buf_json_field(&b, "language", lang_current() ? lang_current() : "English", true);
	const char *langs[24];
	int lang_n = lang_list(langs, 24);
	buf_str(&b, "\"languages\":[");
	for (int li = 0; li < lang_n; li++) {
		if (li) buf_str(&b, ",");
		char dname[64];
		lang_display_name(langs[li], dname, sizeof(dname));
		buf_str(&b, "{");
		buf_json_field(&b, "id", langs[li], true);
		buf_json_field(&b, "label", dname, false);
		buf_str(&b, "}");
	}
	buf_str(&b, "],");
	buf_fmt(&b, "\"rotation\":%d,", (int)config_get_int("screen", "rotation", 0));
	buf_fmt(&b, "\"top_swipe_action\":%d,", (int)config_get_int("ui", "top_swipe_action", 0));
	buf_fmt(&b, "\"battery_percent\":%s,", config_get_int("screen", "battery_percent", 1) != 0 ? "true" : "false");
	buf_fmt(&b, "\"clock_pos\":%d,", (int)config_get_int("screen", "clock_pos", 1));
	buf_fmt(&b, "\"screensaver\":%s,", config_get_bool("screen", "screensaver", false) ? "true" : "false");
	buf_fmt(&b, "\"fade\":%s,", config_get_bool("audio", "fade", false) ? "true" : "false");
	buf_fmt(&b, "\"fade_seconds\":%d,", (int)config_get_int("audio", "fade_seconds", 3));
	buf_fmt(&b, "\"ab_loop\":%s,", config_get_bool("player", "ab_loop", true) ? "true" : "false");
	buf_fmt(&b, "\"remember_track\":%s,", config_get_int("player", "remember_track", 0) != 0 ? "true" : "false");
	buf_fmt(&b, "\"remember_volume\":%s,", config_get_int("player", "remember_volume", 0) != 0 ? "true" : "false");
	buf_fmt(&b, "\"nowplaying_at_boot\":%s,", config_get_bool("music", "nowplaying_at_boot", false) ? "true" : "false");
	buf_fmt(&b, "\"replaygain\":%d,", (int)replaygain_mode());
	buf_fmt(&b, "\"browse_covers\":%s,", config_get_bool("library", "browse_covers", false) ? "true" : "false");
	buf_fmt(&b, "\"browse_grid\":%s,", config_get_bool("library", "browse_grid", false) ? "true" : "false");
	buf_fmt(&b, "\"album_grid\":%s,", config_get_bool("library", "album_grid", false) ? "true" : "false");
	buf_fmt(&b, "\"tracks_grid\":%s,", config_get_bool("library", "tracks_grid", false) ? "true" : "false");
	int gcols = (int)config_get_int("library", "grid_columns", 2);
	if (gcols < 2 || gcols > 4) gcols = 2;
	buf_fmt(&b, "\"grid_columns\":%d,", gcols);
	buf_fmt(&b, "\"hs_enabled\":%s,", config_get_bool("homescreen", "enabled", true) ? "true" : "false");
	buf_fmt(&b, "\"hs_mode\":%d,", (int)config_get_int("homescreen", "mode", 0));
	buf_fmt(&b, "\"hs_clock_style\":%d,", (int)config_get_int("homescreen", "clock_style", 0));
	buf_fmt(&b, "\"hs_clock_pos\":%d,", (int)config_get_int("homescreen", "clock_pos", 0));
	buf_fmt(&b, "\"hs_clock_size\":%d,", (int)config_get_int("homescreen", "clock_size", 1));
	buf_fmt(&b, "\"hs_align\":%d,", (int)config_get_int("homescreen", "clock_align", 1));
	buf_fmt(&b, "\"hs_show_seconds\":%s,", config_get_bool("homescreen", "show_seconds", false) ? "true" : "false");
	buf_fmt(&b, "\"hs_show_lunar\":%s,", config_get_bool("lunar_calendar", "show_on_home", false) ? "true" : "false");
	buf_fmt(&b, "\"lunar_enabled\":%s,", config_get_bool("extplugins", "lunar_calendar", false) ? "true" : "false");
	buf_json_field(&b, "webui_source", sonixlink_webui_is_sd() ? "sd" : "rom", true);
	buf_fmt(&b, "\"niihub_enabled\":%s,", niihub_get_enabled() ? "true" : "false");
	buf_fmt(&b, "\"sonixlink_enabled\":%s,", sonixlink_get_enabled() ? "true" : "false");
	char yt_r[16] = "", yt_l[16] = "";
	ytmusic_region_active(yt_r, sizeof(yt_r), yt_l, sizeof(yt_l));
	buf_json_field(&b, "yt_region", yt_r[0] ? yt_r : "US", true);
	struct stat sr_st;
	buf_fmt(&b, "\"sd_present\":%s,", (root[0] && stat(root, &sr_st) == 0 && S_ISDIR(sr_st.st_mode)) ? "true" : "false");
	const char *hs_ct = config_get("homescreen", "custom_text", "");
	buf_json_field(&b, "hs_custom_text", hs_ct ? hs_ct : "", false);
	buf_str(&b, "}");
	reply_json(c, &b);
}

static void route_settings_set(client_t *c, const char *query) {
	int iv = 0;
	bool bv = false;
	char str[64] = "";
	bool cfg_dirty = false;

	if (param_bool(c, query, "led_enabled", &bv)) {
		led_set_enabled(bv);
		config_set_bool("power", "led_on", bv);
		cfg_dirty = true;
	}
	if (param_bool(c, query, "led_stealth", &bv)) {
		led_set_stealth(bv);
		config_set_bool("power", "led_stealth", bv);
		cfg_dirty = true;
	}
	if (param_bool(c, query, "led_idle_off", &bv)) {
		led_set_idle_off(bv);
		config_set_bool("power", "led_off_standby", bv);
		cfg_dirty = true;
	}
	if (param_int(c, query, "led_brightness", &iv)) {
		if (iv < 1) iv = 1;
		if (iv > 10) iv = 10;
		led_set_brightness(iv);
		config_set_int("power", "led_brightness", iv);
		cfg_dirty = true;
	}
	if (param_int(c, query, "led_transition_ms", &iv)) {
		if (iv < 20) iv = 20;
		if (iv > 2000) iv = 2000;
		led_set_transition_ms(iv);
		config_set_int("power", "led_transition_ms", iv);
		cfg_dirty = true;
	}
	if (param_bool(c, query, "led_visualizer", &bv)) {
		led_set_visualizer(bv);
		config_set_bool("power", "led_visualizer", bv);
		cfg_dirty = true;
	}
	if (param_int(c, query, "led_visualizer_style", &iv)) {
		if (iv >= 1 && iv <= 3) {
			led_set_visualizer_style((led_visualizer_style_t)iv);
			config_set_int("power", "led_visualizer_style", iv);
			cfg_dirty = true;
		}
	}
	if (param_bool(c, query, "charge_limit_80", &bv)) {
		enqueue_setting("charge_limit_80", bv ? 1 : 0);
	}
	if (param_bool(c, query, "full_charge_cutoff", &bv)) {
		enqueue_setting("full_charge_cutoff", bv ? 1 : 0);
	}
	if (param_bool(c, query, "charge_500ma", &bv)) {
		enqueue_setting("charge_500ma", bv ? 1 : 0);
	}
	if (param_bool(c, query, "standby_mem", &bv)) {
		enqueue_setting("standby_mem", bv ? 1 : 0);
	}
	if (param_bool(c, query, "lock_keys_screen_off", &bv)) {
		enqueue_setting("lock_keys_screen_off", bv ? 1 : 0);
	}
	if (param_bool(c, query, "lock_skip_screen_off", &bv)) {
		enqueue_setting("lock_skip_screen_off", bv ? 1 : 0);
	}
	if (param_bool(c, query, "hold_power_menu", &bv)) {
		enqueue_setting("hold_power_menu", bv ? 1 : 0);
	}
	if (param_bool(c, query, "yt_keepalive", &bv)) {
		ytmusic_keepalive_set_enabled(bv);
	}
	if (param_bool(c, query, "auto_ota", &bv)) {
		enqueue_setting("auto_ota", bv ? 1 : 0);
	}
	if (param_bool(c, query, "screenshot_enabled", &bv)) {
		screenshot_set_enabled(bv);
		cfg_dirty = true;
	}
	if (param_bool(c, query, "log_to_sd", &bv)) {
		logging_set_to_sd(bv);
		cfg_dirty = true;
	}
	if (param_bool(c, query, "log_auto_daily", &bv)) {
		logging_set_auto_daily(bv);
		cfg_dirty = true;
	}
	if (param_int(c, query, "log_retention_days", &iv)) {
		logging_set_retention_days(iv);
		cfg_dirty = true;
	}
	if (param_int(c, query, "operating_mode", &iv)) {
		if (iv >= 0 && iv < OPMODE_COUNT) {
			enqueue_setting("operating_mode", iv);
		}
	}
	if (cfg_dirty) {
		config_save();
	}

	if (param_int(c, query, "theme", &iv)) {
		enqueue_setting("theme", iv);
	} else if (param_get(c, query, "theme_name", str, sizeof(str)) && str[0]) {
		enqueue_setting("theme", theme_name_to_id(str));
	}
	if (param_get(c, query, "accent", str, sizeof(str)) && str[0]) {
		int rgb = 0;
		if (parse_hex_color(str, &rgb)) {
			enqueue_setting("accent_hex", rgb);
		}
	}
	if (param_int(c, query, "player_layout", &iv)) {
		enqueue_setting("player_layout", iv);
	}
	if (param_bool(c, query, "aura_light", &bv)) {
		enqueue_setting("aura_light", bv ? 1 : 0);
	}
	if (param_int(c, query, "brightness_pct", &iv)) {
		enqueue_setting("brightness_pct", iv);
	}
	if (param_bool(c, query, "screen_off_enabled", &bv)) {
		enqueue_setting("screen_off_enabled", bv ? 1 : 0);
	}
	if (param_int(c, query, "screen_off_sec", &iv)) {
		enqueue_setting("screen_off_sec", iv);
	}
	if (param_int(c, query, "auto_off_min", &iv)) {
		enqueue_setting("auto_off_min", iv);
	}
	if (param_bool(c, query, "double_tap_wake", &bv)) {
		enqueue_setting("double_tap_wake", bv ? 1 : 0);
	}
	if (param_get(c, query, "usb_mode", str, sizeof(str)) && str[0]) {
		int um = 0;
		if (strcmp(str, "dac") == 0 || strcmp(str, "1") == 0) um = 1;
		else if (strcmp(str, "charge") == 0 || strcmp(str, "2") == 0) um = 2;
		enqueue_setting("usb_mode", um);
	}
	if (param_get(c, query, "language", str, sizeof(str)) && str[0]) {
		const char *langs[24];
		int lang_n = lang_list(langs, 24);
		for (int li = 0; li < lang_n; li++) {
			if (langs[li] && strcmp(langs[li], str) == 0) {
				enqueue_setting("language_idx", li);
				break;
			}
		}
	}
	if (param_int(c, query, "rotation", &iv)) {
		if (iv == 0 || iv == 90 || iv == 180 || iv == 270) {
			enqueue_setting("rotation", iv);
		}
	}
	if (param_int(c, query, "top_swipe_action", &iv)) {
		if (iv >= 0 && iv <= 3) {
			config_set_int("ui", "top_swipe_action", iv);
			config_save();
		}
	}
	if (param_bool(c, query, "battery_percent", &bv)) {
		enqueue_setting("battery_percent", bv ? 1 : 0);
	}
	if (param_int(c, query, "clock_pos", &iv)) {
		if (iv >= 0 && iv <= 2) enqueue_setting("clock_pos", iv);
	}
	if (param_bool(c, query, "screensaver", &bv)) {
		enqueue_setting("screensaver", bv ? 1 : 0);
	}
	if (param_bool(c, query, "fade", &bv)) {
		enqueue_setting("fade", bv ? 1 : 0);
	}
	if (param_int(c, query, "fade_seconds", &iv)) {
		if (iv < 1) iv = 1;
		if (iv > 12) iv = 12;
		enqueue_setting("fade_seconds", iv);
	}
	if (param_bool(c, query, "ab_loop", &bv)) {
		enqueue_setting("ab_loop", bv ? 1 : 0);
	}
	if (param_bool(c, query, "remember_track", &bv)) {
		enqueue_setting("remember_track", bv ? 1 : 0);
	}
	if (param_bool(c, query, "remember_volume", &bv)) {
		enqueue_setting("remember_volume", bv ? 1 : 0);
	}
	if (param_bool(c, query, "nowplaying_at_boot", &bv)) {
		enqueue_setting("nowplaying_at_boot", bv ? 1 : 0);
	}
	if (param_int(c, query, "replaygain", &iv)) {
		if (iv >= 0 && iv <= 3) enqueue_setting("replaygain", iv);
	}
	if (param_bool(c, query, "browse_covers", &bv)) {
		enqueue_setting("browse_covers", bv ? 1 : 0);
	}
	if (param_bool(c, query, "browse_grid", &bv)) {
		enqueue_setting("browse_grid", bv ? 1 : 0);
	}
	if (param_bool(c, query, "album_grid", &bv)) {
		enqueue_setting("album_grid", bv ? 1 : 0);
	}
	if (param_bool(c, query, "tracks_grid", &bv)) {
		enqueue_setting("tracks_grid", bv ? 1 : 0);
	}
	if (param_int(c, query, "grid_columns", &iv)) {
		if (iv < 2) iv = 2;
		if (iv > 4) iv = 4;
		enqueue_setting("grid_columns", iv);
	}
	bool hs_dirty = false;
	if (param_bool(c, query, "hs_enabled", &bv)) {
		config_set_bool("homescreen", "enabled", bv);
		hs_dirty = true;
	}
	if (param_int(c, query, "hs_mode", &iv)) {
		if (iv >= 0 && iv <= 3) {
			config_set_int("homescreen", "mode", iv);
			hs_dirty = true;
		}
	}
	if (param_int(c, query, "hs_clock_style", &iv)) {
		if (iv >= 0 && iv <= 2) {
			config_set_int("homescreen", "clock_style", iv);
			hs_dirty = true;
		}
	}
	if (param_int(c, query, "hs_clock_pos", &iv)) {
		if (iv >= 0 && iv <= 2) {
			config_set_int("homescreen", "clock_pos", iv);
			hs_dirty = true;
		}
	}
	if (param_int(c, query, "hs_clock_size", &iv)) {
		if (iv >= 0 && iv <= 2) {
			config_set_int("homescreen", "clock_size", iv);
			hs_dirty = true;
		}
	}
	if (param_int(c, query, "hs_align", &iv)) {
		if (iv >= 0 && iv <= 2) {
			config_set_int("homescreen", "clock_align", iv);
			hs_dirty = true;
		}
	}
	if (param_bool(c, query, "hs_show_seconds", &bv)) {
		config_set_bool("homescreen", "show_seconds", bv);
		hs_dirty = true;
	}
	if (param_bool(c, query, "hs_show_lunar", &bv)) {
		config_set_bool("lunar_calendar", "show_on_home", bv);
		hs_dirty = true;
	}
	char yt_reg_buf[16] = "";
	if (param_get(c, query, "yt_region", yt_reg_buf, sizeof(yt_reg_buf)) && yt_reg_buf[0]) {
		region_t rlist[REGION_LIST_MAX];
		int rc = region_list(rlist, REGION_LIST_MAX);
		for (int ri = 0; ri < rc; ri++) {
			const char *cc = rlist[ri].country[0] ? rlist[ri].country : "US";
			if (strcasecmp(cc, yt_reg_buf) == 0 || strcasecmp(rlist[ri].id, yt_reg_buf) == 0) {
				region_select(ri);
				break;
			}
		}
	}
	char hs_ct_buf[128] = "";
	if (param_get(c, query, "hs_custom_text", hs_ct_buf, sizeof(hs_ct_buf))) {
		config_set("homescreen", "custom_text", hs_ct_buf);
		hs_dirty = true;
	}
	if (hs_dirty) {
		config_save();
		enqueue_setting("homescreen_reload", 0);
	}

	buf_t b;
	memset(&b, 0, sizeof(b));
	buf_str(&b, "{\"ok\":true}");
	reply_json(c, &b);
}

static void route_system(client_t *c, const char *query) {
	char action[32] = "";
	buf_t b;
	memset(&b, 0, sizeof(b));
	if (!param_get(c, query, "action", action, sizeof(action)) || !action[0]) {
		buf_str(&b, "{\"ok\":false,\"error\":\"missing_action\"}");
		reply_json_status(c, "400 Bad Request", &b);
		return;
	}
	if (strcmp(action, "restore_webui") == 0) {
		bool wrote = sonixlink_restore_web_ui();
		buf_str(&b, "{\"ok\":true,\"action\":\"restore_webui\",");
		buf_fmt(&b, "\"restored_to_sd\":%s,", wrote ? "true" : "false");
		buf_json_field(&b, "webui_source", sonixlink_webui_is_sd() ? "sd" : "rom", false);
		buf_str(&b, "}");
		reply_json(c, &b);
		return;
	}
	if (strcmp(action, "ota_check") == 0) {
		bool started = ota_check_start();
		ota_state_t st = ota_state();
		ota_result_t res = ota_result();
		const ota_release_t *rel = ota_release();
		const char *cur = ota_installed_version();
		buf_str(&b, "{\"ok\":true,\"action\":\"ota_check\",");
		buf_fmt(&b, "\"started\":%s,", started ? "true" : "false");
		buf_fmt(&b, "\"state\":%d,\"result\":%d,", (int)st, (int)res);
		buf_json_field(&b, "current", cur ? cur : "", true);
		buf_json_field(&b, "latest_tag", (rel && res == OTA_OK) ? rel->tag : "", true);
		buf_json_field(&b, "latest_name", (rel && res == OTA_OK) ? rel->name : "", false);
		buf_str(&b, "}");
		reply_json(c, &b);
		return;
	}
	if (strcmp(action, "ota_status") == 0) {
		ota_state_t st = ota_state();
		ota_result_t res = ota_result();
		const ota_release_t *rel = ota_release();
		const char *cur = ota_installed_version();
		buf_str(&b, "{\"ok\":true,\"action\":\"ota_status\",");
		buf_fmt(&b, "\"state\":%d,\"result\":%d,", (int)st, (int)res);
		buf_json_field(&b, "current", cur ? cur : "", true);
		buf_json_field(&b, "latest_tag", (rel && res == OTA_OK) ? rel->tag : "", true);
		buf_json_field(&b, "latest_name", (rel && res == OTA_OK) ? rel->name : "", false);
		buf_str(&b, "}");
		reply_json(c, &b);
		return;
	}
	if (strcmp(action, "screen_on") != 0 && strcmp(action, "screen_off") != 0 &&
		strcmp(action, "screen_toggle") != 0 && strcmp(action, "screenshot") != 0 &&
		strcmp(action, "reboot") != 0 && strcmp(action, "poweroff") != 0 &&
		strcmp(action, "reload_streamkeys") != 0) {
		buf_str(&b, "{\"ok\":false,\"error\":\"invalid_action\"}");
		reply_json_status(c, "400 Bad Request", &b);
		return;
	}
	enqueue_system_action(action);
	buf_str(&b, "{\"ok\":true,");
	buf_json_field(&b, "action", action, false);
	buf_str(&b, "}");
	reply_json(c, &b);
}

// --- Live & Downloadable Logs ---
static void route_logs(client_t *c, const char *query) {
	int cap = 24576;
	char max_s[16];
	if (query && query_value(query, "max", max_s, sizeof(max_s))) {
		int req = atoi(max_s);
		if (req >= 1024 && req <= 32768) cap = req;
	}
	char *text = malloc((size_t)cap);
	if (!text) {
		reply_status(c, "500 Internal Server Error", "oom");
		return;
	}
	size_t n = logging_copy_tail(text, (size_t)cap);
	buf_t b;
	memset(&b, 0, sizeof(b));
	buf_str(&b, "{");
	buf_fmt(&b, "\"log_to_sd\":%s,", logging_to_sd() ? "true" : "false");
	buf_fmt(&b, "\"auto_daily\":%s,", logging_auto_daily() ? "true" : "false");
	buf_fmt(&b, "\"retention_days\":%d,", logging_retention_days());
	buf_json_field(&b, "path", logging_path() ? logging_path() : "", true);
	buf_fmt(&b, "\"bytes\":%zu,", n);
	buf_json_field(&b, "text", text, false);
	buf_str(&b, "}");
	free(text);
	reply_json(c, &b);
}

static void route_logs_download(client_t *c) {
	const char *lpath = logging_path();
	if (lpath && lpath[0]) {
		struct stat st;
		if (stat(lpath, &st) == 0 && S_ISREG(st.st_mode) && st.st_size > 0) {
			FILE *f = fopen(lpath, "rb");
			if (f) {
				buf_str(&c->out, "HTTP/1.1 200 OK\r\n");
				buf_str(&c->out, "Content-Type: text/plain; charset=utf-8\r\n");
				buf_str(&c->out, "Content-Disposition: attachment; filename=\"sonix-v3-log.txt\"\r\n");
				buf_fmt(&c->out, "Content-Length: %lld\r\n", (long long)st.st_size);
				buf_str(&c->out, "Cache-Control: no-cache\r\n");
				buf_str(&c->out, "Access-Control-Allow-Origin: *\r\n");
				buf_str(&c->out, connection_header(c));
				c->file = f;
				c->file_left = (long)st.st_size;
				return;
			}
		}
	}
	char *text = malloc(32768);
	if (!text) {
		reply_status(c, "500 Internal Server Error", "oom");
		return;
	}
	size_t n = logging_copy_tail(text, 32768);
	buf_str(&c->out, "HTTP/1.1 200 OK\r\n");
	buf_str(&c->out, "Content-Type: text/plain; charset=utf-8\r\n");
	buf_str(&c->out, "Content-Disposition: attachment; filename=\"sonix-v3-log.txt\"\r\n");
	buf_fmt(&c->out, "Content-Length: %zu\r\n", n);
	buf_str(&c->out, "Access-Control-Allow-Origin: *\r\n");
	buf_str(&c->out, connection_header(c));
	if (n > 0) buf_add(&c->out, text, n);
	free(text);
}

// --- microSD File Manager (strictly jailed to card_root) ---
static void sanitize_header_name(const char *src, char *dst, size_t dst_sz) {
	size_t n = 0;
	for (const unsigned char *p = (const unsigned char *)(src ? src : "file"); *p && n + 1 < dst_sz; p++) {
		if (*p == '"' || *p == '\\' || *p < 0x20 || *p == 0x7f) dst[n++] = '_';
		else dst[n++] = (char)*p;
	}
	dst[n] = '\0';
}

static void route_file_get(client_t *c, const char *query) {
	char root[sizeof(card_root)];
	get_card_root_copy(root, sizeof(root));
	char asked[SONIXLINK_PATH_MAX] = "";
	query_value(query, "path", asked, sizeof(asked));
	char dl_s[8] = "";
	query_value(query, "download", dl_s, sizeof(dl_s));
	bool download = (strcmp(dl_s, "1") == 0 || strcasecmp(dl_s, "true") == 0);

	char real_root[PATH_MAX], real[PATH_MAX];
	if (!root[0] || !realpath(root, real_root)) {
		reply_status(c, "404 Not Found", "no card");
		return;
	}
	if (!asked[0] || !realpath(asked, real)) {
		reply_status(c, "404 Not Found", "not found");
		return;
	}
	if (!sd_jail_check(real_root, real)) {
		reply_status(c, "403 Forbidden", "outside the card");
		return;
	}
	struct stat st;
	if (stat(real, &st) != 0 || !S_ISREG(st.st_mode)) {
		reply_status(c, "404 Not Found", "not a file");
		return;
	}
	FILE *f = fopen(real, "rb");
	if (!f) {
		reply_status(c, "403 Forbidden", "cannot open file");
		return;
	}
	const char *base = strrchr(real, '/');
	base = base ? base + 1 : real;
	char safe_name[256];
	sanitize_header_name(base, safe_name, sizeof(safe_name));

	buf_str(&c->out, "HTTP/1.1 200 OK\r\n");
	buf_fmt(&c->out, "Content-Type: %s\r\n", guess_file_mime(base));
	if (download) {
		buf_fmt(&c->out, "Content-Disposition: attachment; filename=\"%s\"\r\n", safe_name);
	}
	buf_fmt(&c->out, "Content-Length: %lld\r\n", (long long)st.st_size);
	buf_str(&c->out, "Cache-Control: no-cache\r\n");
	buf_str(&c->out, "Access-Control-Allow-Origin: *\r\n");
	buf_str(&c->out, connection_header(c));
	c->file = f;
	c->file_left = (long)st.st_size;
}

static void route_file_mkdir(client_t *c, const char *query) {
	char root[sizeof(card_root)];
	get_card_root_copy(root, sizeof(root));
	buf_t b;
	memset(&b, 0, sizeof(b));
	if (!sd_is_writable(root)) {
		buf_str(&b, "{\"ok\":false,\"error\":\"card_readonly\"}");
		reply_json_status(c, "403 Forbidden", &b);
		return;
	}
	char parent[SONIXLINK_PATH_MAX] = "";
	char name[256] = "";
	param_get(c, query, "path", parent, sizeof(parent));
	param_get(c, query, "name", name, sizeof(name));
	if (!sd_valid_basename(name)) {
		buf_str(&b, "{\"ok\":false,\"error\":\"invalid_name\"}");
		reply_json_status(c, "400 Bad Request", &b);
		return;
	}
	char real_root[PATH_MAX], real_parent[PATH_MAX], target[PATH_MAX + 260];
	if (!realpath(root, real_root) || !realpath(parent[0] ? parent : root, real_parent) ||
		!sd_jail_check(real_root, real_parent)) {
		buf_str(&b, "{\"ok\":false,\"error\":\"outside_card\"}");
		reply_json_status(c, "403 Forbidden", &b);
		return;
	}
	if (snprintf(target, sizeof(target), "%s/%s", real_parent, name) >= (int)sizeof(target)) {
		buf_str(&b, "{\"ok\":false,\"error\":\"path_too_long\"}");
		reply_json_status(c, "400 Bad Request", &b);
		return;
	}
	if (mkdir(target, 0755) != 0) {
		buf_fmt(&b, "{\"ok\":false,\"error\":");
		buf_json_string(&b, strerror(errno));
		buf_str(&b, "}");
		reply_json_status(c, errno == EACCES || errno == EROFS ? "403 Forbidden" : "400 Bad Request", &b);
		return;
	}
	buf_str(&b, "{\"ok\":true,");
	buf_json_field(&b, "path", target, false);
	buf_str(&b, "}");
	reply_json(c, &b);
}

static void route_file_delete(client_t *c, const char *query) {
	char root[sizeof(card_root)];
	get_card_root_copy(root, sizeof(root));
	buf_t b;
	memset(&b, 0, sizeof(b));
	if (!sd_is_writable(root)) {
		buf_str(&b, "{\"ok\":false,\"error\":\"card_readonly\"}");
		reply_json_status(c, "403 Forbidden", &b);
		return;
	}
	char asked[SONIXLINK_PATH_MAX] = "";
	param_get(c, query, "path", asked, sizeof(asked));
	char real_root[PATH_MAX], real_target[PATH_MAX];
	if (!asked[0] || !realpath(root, real_root) || !realpath(asked, real_target)) {
		buf_str(&b, "{\"ok\":false,\"error\":\"not_found\"}");
		reply_json_status(c, "404 Not Found", &b);
		return;
	}
	if (!sd_jail_check(real_root, real_target) || strcmp(real_root, real_target) == 0) {
		buf_str(&b, "{\"ok\":false,\"error\":\"forbidden\"}");
		reply_json_status(c, "403 Forbidden", &b);
		return;
	}
	if (rm_rf_bounded(real_target, 0) != 0) {
		buf_str(&b, "{\"ok\":false,\"error\":");
		buf_json_string(&b, strerror(errno));
		buf_str(&b, "}");
		reply_json_status(c, "500 Internal Server Error", &b);
		return;
	}
	buf_str(&b, "{\"ok\":true}");
	reply_json(c, &b);
}

static void route_file_rename(client_t *c, const char *query) {
	char root[sizeof(card_root)];
	get_card_root_copy(root, sizeof(root));
	buf_t b;
	memset(&b, 0, sizeof(b));
	if (!sd_is_writable(root)) {
		buf_str(&b, "{\"ok\":false,\"error\":\"card_readonly\"}");
		reply_json_status(c, "403 Forbidden", &b);
		return;
	}
	char asked[SONIXLINK_PATH_MAX] = "";
	char new_name[256] = "";
	param_get(c, query, "path", asked, sizeof(asked));
	param_get(c, query, "name", new_name, sizeof(new_name));
	if (!sd_valid_basename(new_name)) {
		buf_str(&b, "{\"ok\":false,\"error\":\"invalid_name\"}");
		reply_json_status(c, "400 Bad Request", &b);
		return;
	}
	char real_root[PATH_MAX], real_target[PATH_MAX], dst[PATH_MAX + 260];
	if (!asked[0] || !realpath(root, real_root) || !realpath(asked, real_target)) {
		buf_str(&b, "{\"ok\":false,\"error\":\"not_found\"}");
		reply_json_status(c, "404 Not Found", &b);
		return;
	}
	if (!sd_jail_check(real_root, real_target) || strcmp(real_root, real_target) == 0) {
		buf_str(&b, "{\"ok\":false,\"error\":\"forbidden\"}");
		reply_json_status(c, "403 Forbidden", &b);
		return;
	}
	char parent[PATH_MAX];
	snprintf(parent, sizeof(parent), "%s", real_target);
	char *slash = strrchr(parent, '/');
	if (!slash) {
		buf_str(&b, "{\"ok\":false,\"error\":\"forbidden\"}");
		reply_json_status(c, "403 Forbidden", &b);
		return;
	}
	*slash = '\0';
	if (!sd_jail_check(real_root, parent) ||
		snprintf(dst, sizeof(dst), "%s/%s", parent, new_name) >= (int)sizeof(dst)) {
		buf_str(&b, "{\"ok\":false,\"error\":\"path_too_long\"}");
		reply_json_status(c, "400 Bad Request", &b);
		return;
	}
	if (rename(real_target, dst) != 0) {
		buf_str(&b, "{\"ok\":false,\"error\":");
		buf_json_string(&b, strerror(errno));
		buf_str(&b, "}");
		reply_json_status(c, "500 Internal Server Error", &b);
		return;
	}
	buf_str(&b, "{\"ok\":true,");
	buf_json_field(&b, "path", dst, false);
	buf_str(&b, "}");
	reply_json(c, &b);
}

static int write_chunked_upload(client_t *c, const char *query, const char *dst, const char *part,
								bool *out_final, long long *out_size, const char **out_err) {
	char off_s[32] = "";
	char fin_s[8] = "";
	bool chunked = query_value(query, "offset", off_s, sizeof(off_s)) && off_s[0] != '\0';
	long long offset = 0;
	bool is_final = true;

	if (chunked) {
		char *end = NULL;
		errno = 0;
		offset = strtoll(off_s, &end, 10);
		if (errno != 0 || !end || *end != '\0' || offset < 0) {
			buf_free(&c->body);
			*out_err = "invalid_offset";
			return 400;
		}
		if (query_value(query, "final", fin_s, sizeof(fin_s))) {
			is_final = (strcmp(fin_s, "1") == 0);
		} else {
			is_final = false;
		}
	}

	FILE *f = NULL;
	if (!chunked || offset == 0) {
		f = fopen(part, "wb");
		if (!f) {
			buf_free(&c->body);
			*out_err = "open_failed";
			return 403;
		}
	} else {
		struct stat st;
		if (stat(part, &st) != 0 || !S_ISREG(st.st_mode) || (long long)st.st_size < offset) {
			buf_free(&c->body);
			*out_err = "chunk_offset_mismatch";
			return 409;
		}
		f = fopen(part, "r+b");
		if (!f) {
			buf_free(&c->body);
			*out_err = "open_failed";
			return 403;
		}
		if (fseeko(f, (off_t)offset, SEEK_SET) != 0) {
			fclose(f);
			buf_free(&c->body);
			*out_err = "seek_failed";
			return 500;
		}
	}

	bool ok = true;
	size_t chunk_len = c->body.len;
	if (c->body.data && chunk_len > 0) {
		ok = (fwrite(c->body.data, 1, chunk_len, f) == chunk_len);
	}
	if (ok && fflush(f) != 0) ok = false;
	if (ok && is_final) {
		fsync(fileno(f));
	}
	if (fclose(f) != 0) ok = false;
	buf_free(&c->body);

	if (!ok) {
		if (!chunked || offset == 0) remove(part);
		*out_err = "write_failed";
		return 500;
	}
	if (is_final) {
		if (rename(part, dst) != 0) {
			unlink(dst);
			if (rename(part, dst) != 0) {
				remove(part);
				*out_err = "write_failed";
				return 500;
			}
		}
	}
	*out_final = is_final;
	*out_size = offset + (long long)chunk_len;
	return 200;
}

static const char *http_status_line(int code) {
	switch (code) {
	case 400: return "400 Bad Request";
	case 403: return "403 Forbidden";
	case 409: return "409 Conflict";
	default:  return "500 Internal Server Error";
	}
}

static void route_file_upload(client_t *c, const char *query) {
	char root[sizeof(card_root)];
	get_card_root_copy(root, sizeof(root));
	buf_t b;
	memset(&b, 0, sizeof(b));
	if (!sd_is_writable(root)) {
		buf_str(&b, "{\"ok\":false,\"error\":\"card_readonly\"}");
		reply_json_status(c, "403 Forbidden", &b);
		return;
	}
	char dir[SONIXLINK_PATH_MAX] = "";
	char name[256] = "";
	query_value(query, "dir", dir, sizeof(dir));
	query_value(query, "name", name, sizeof(name));
	if (!sd_valid_basename(name)) {
		buf_str(&b, "{\"ok\":false,\"error\":\"invalid_name\"}");
		reply_json_status(c, "400 Bad Request", &b);
		return;
	}
	char real_root[PATH_MAX], real_dir[PATH_MAX], dst[PATH_MAX + 260], part[PATH_MAX + 280];
	if (!realpath(root, real_root) || !realpath(dir[0] ? dir : root, real_dir) ||
		!sd_jail_check(real_root, real_dir)) {
		buf_str(&b, "{\"ok\":false,\"error\":\"outside_card\"}");
		reply_json_status(c, "403 Forbidden", &b);
		return;
	}
	if (snprintf(dst, sizeof(dst), "%s/%s", real_dir, name) >= (int)sizeof(dst) ||
		snprintf(part, sizeof(part), "%s.sonixpart", dst) >= (int)sizeof(part)) {
		buf_str(&b, "{\"ok\":false,\"error\":\"path_too_long\"}");
		reply_json_status(c, "400 Bad Request", &b);
		return;
	}
	bool is_final = true;
	long long total = 0;
	const char *err = "write_failed";
	int code = write_chunked_upload(c, query, dst, part, &is_final, &total, &err);
	if (code != 200) {
		buf_str(&b, "{\"ok\":false,\"error\":");
		buf_json_string(&b, err);
		buf_str(&b, "}");
		reply_json_status(c, http_status_line(code), &b);
		return;
	}
	if (!is_final) {
		buf_fmt(&b, "{\"ok\":true,\"offset\":%lld,\"final\":false}", total);
		reply_json(c, &b);
		return;
	}
	buf_str(&b, "{\"ok\":true,");
	buf_json_field(&b, "path", dst, true);
	buf_fmt(&b, "\"size\":%lld,\"final\":true}", total);
	reply_json(c, &b);
}

// --- Fonts & Wallpapers Manager APIs ---
static void route_fonts_list(client_t *c) {
	char root[sizeof(card_root)];
	get_card_root_copy(root, sizeof(root));
	const char *cur = config_get("ui", "font", "notosans");
	const char *clk = config_get("ui", "clock_font", "");

	buf_t b;
	memset(&b, 0, sizeof(b));
	buf_str(&b, "{");
	buf_json_field(&b, "current", (cur && cur[0]) ? cur : "notosans", true);
	buf_json_field(&b, "clock_font", clk ? clk : "", true);
	buf_str(&b, "\"items\":[{\"id\":\"notosans\",\"label\":\"Noto Sans (Default)\",\"builtin\":true},{\"id\":\"pixel\",\"label\":\"Pixel (VT323)\",\"builtin\":true},{\"id\":\"handwritten\",\"label\":\"Handwritten\",\"builtin\":true}");
	if (root[0]) {
		char fdir[PATH_MAX];
		if (snprintf(fdir, sizeof(fdir), "%s/Fonts", root) < (int)sizeof(fdir)) {
			DIR *d = opendir(fdir);
			if (d) {
				struct dirent *de;
				while ((de = readdir(d)) != NULL) {
					if (de->d_name[0] == '.' || !browse_is_font(de->d_name)) continue;
					char fp[PATH_MAX + 260];
					if (snprintf(fp, sizeof(fp), "%s/%s", fdir, de->d_name) >= (int)sizeof(fp)) continue;
					struct stat st;
					if (stat(fp, &st) != 0 || !S_ISREG(st.st_mode)) continue;
					char id[300];
					snprintf(id, sizeof(id), "card:%s", de->d_name);
					char label[256];
					snprintf(label, sizeof(label), "%s", de->d_name);
					char *dot = strrchr(label, '.');
					if (dot) *dot = '\0';
					buf_str(&b, ",{");
					buf_json_field(&b, "id", id, true);
					buf_json_field(&b, "label", label, true);
					buf_fmt(&b, "\"name\":");
					buf_json_string(&b, de->d_name);
					buf_fmt(&b, ",\"size\":%lld,\"builtin\":false}", (long long)st.st_size);
				}
				closedir(d);
			}
		}
	}
	buf_str(&b, "]}");
	reply_json(c, &b);
}

static void route_fonts_set(client_t *c, const char *query) {
	char id[256] = "";
	char section[32] = "ui";
	param_get(c, query, "font", id, sizeof(id));
	param_get(c, query, "section", section, sizeof(section));
	buf_t b;
	memset(&b, 0, sizeof(b));
	if (strcmp(section, "clock") == 0) {
		enqueue_setting_path("clock_font", 0, id);
	} else {
		if (!id[0]) snprintf(id, sizeof(id), "%s", "notosans");
		enqueue_setting_path("ui_font", 0, id);
	}
	buf_str(&b, "{\"ok\":true,");
	buf_json_field(&b, "font", id, false);
	buf_str(&b, "}");
	reply_json(c, &b);
}

static void route_fonts_upload(client_t *c, const char *query) {
	char root[sizeof(card_root)];
	get_card_root_copy(root, sizeof(root));
	buf_t b;
	memset(&b, 0, sizeof(b));
	if (!sd_is_writable(root)) {
		buf_str(&b, "{\"ok\":false,\"error\":\"card_readonly\"}");
		reply_json_status(c, "403 Forbidden", &b);
		return;
	}
	char name[256] = "";
	query_value(query, "name", name, sizeof(name));
	bool apply_now = false;
	param_bool(c, query, "apply", &apply_now);
	if (!sd_valid_basename(name) || !browse_is_font(name)) {
		buf_str(&b, "{\"ok\":false,\"error\":\"invalid_font\"}");
		reply_json_status(c, "400 Bad Request", &b);
		return;
	}
	char dir[PATH_MAX], dst[PATH_MAX + 260], part[PATH_MAX + 280];
	if (snprintf(dir, sizeof(dir), "%s/Fonts", root) >= (int)sizeof(dir)) {
		buf_str(&b, "{\"ok\":false,\"error\":\"path_too_long\"}");
		reply_json_status(c, "400 Bad Request", &b);
		return;
	}
	mkdir(dir, 0755);
	if (snprintf(dst, sizeof(dst), "%s/%s", dir, name) >= (int)sizeof(dst) ||
		snprintf(part, sizeof(part), "%s.sonixpart", dst) >= (int)sizeof(part)) {
		buf_str(&b, "{\"ok\":false,\"error\":\"path_too_long\"}");
		reply_json_status(c, "400 Bad Request", &b);
		return;
	}
	bool is_final = true;
	long long total = 0;
	const char *err = "write_failed";
	int code = write_chunked_upload(c, query, dst, part, &is_final, &total, &err);
	if (code != 200) {
		buf_str(&b, "{\"ok\":false,\"error\":");
		buf_json_string(&b, err);
		buf_str(&b, "}");
		reply_json_status(c, http_status_line(code), &b);
		return;
	}
	if (!is_final) {
		buf_fmt(&b, "{\"ok\":true,\"offset\":%lld,\"final\":false}", total);
		reply_json(c, &b);
		return;
	}
	char id[300];
	snprintf(id, sizeof(id), "card:%s", name);
	if (apply_now) {
		enqueue_setting_path("ui_font", 0, id);
	}
	buf_str(&b, "{\"ok\":true,");
	buf_json_field(&b, "id", id, true);
	buf_fmt(&b, "\"size\":%lld,\"final\":true}", total);
	reply_json(c, &b);
}

static void route_wallpapers_list(client_t *c) {
	char root[sizeof(card_root)];
	get_card_root_copy(root, sizeof(root));
	const char *cur = config_get("ui", "glass_wallpaper", "");

	buf_t b;
	memset(&b, 0, sizeof(b));
	buf_str(&b, "{");
	buf_json_field(&b, "current", cur ? cur : "", true);
	buf_str(&b, "\"items\":[{\"path\":\"\",\"full\":\"\",\"name\":\"Default\",\"builtin\":true}");
	if (root[0]) {
		char wdir[PATH_MAX];
		if (snprintf(wdir, sizeof(wdir), "%s/bg", root) < (int)sizeof(wdir)) {
			DIR *d = opendir(wdir);
			if (d) {
				struct dirent *de;
				while ((de = readdir(d)) != NULL) {
					if (de->d_name[0] == '.' || !browse_is_image(de->d_name)) continue;
					if (!has_extension(de->d_name, ".jpg") && !has_extension(de->d_name, ".jpeg") &&
						!has_extension(de->d_name, ".png")) continue;
					char fp[PATH_MAX + 260], rel[300];
					if (snprintf(fp, sizeof(fp), "%s/%s", wdir, de->d_name) >= (int)sizeof(fp)) continue;
					struct stat st;
					if (stat(fp, &st) != 0 || !S_ISREG(st.st_mode)) continue;
					snprintf(rel, sizeof(rel), "bg/%s", de->d_name);
					buf_str(&b, ",{");
					buf_json_field(&b, "path", rel, true);
					buf_json_field(&b, "full", fp, true);
					buf_json_field(&b, "name", de->d_name, true);
					buf_fmt(&b, "\"size\":%lld,\"builtin\":false}", (long long)st.st_size);
				}
				closedir(d);
			}
		}
	}
	buf_str(&b, "]}");
	reply_json(c, &b);
}

static void route_wallpapers_set(client_t *c, const char *query) {
	char rel[SONIXLINK_PATH_MAX] = "";
	param_get(c, query, "path", rel, sizeof(rel));
	enqueue_setting_path("wallpaper", 0, rel);
	buf_t b;
	memset(&b, 0, sizeof(b));
	buf_str(&b, "{\"ok\":true,");
	buf_json_field(&b, "path", rel, false);
	buf_str(&b, "}");
	reply_json(c, &b);
}

static void route_wallpapers_upload(client_t *c, const char *query) {
	char root[sizeof(card_root)];
	get_card_root_copy(root, sizeof(root));
	buf_t b;
	memset(&b, 0, sizeof(b));
	if (!sd_is_writable(root)) {
		buf_str(&b, "{\"ok\":false,\"error\":\"card_readonly\"}");
		reply_json_status(c, "403 Forbidden", &b);
		return;
	}
	char name[256] = "";
	query_value(query, "name", name, sizeof(name));
	bool apply_now = false;
	param_bool(c, query, "apply", &apply_now);
	bool ok_img = has_extension(name, ".jpg") || has_extension(name, ".jpeg") || has_extension(name, ".png");
	if (!sd_valid_basename(name) || !ok_img) {
		buf_str(&b, "{\"ok\":false,\"error\":\"invalid_image\"}");
		reply_json_status(c, "400 Bad Request", &b);
		return;
	}
	char dir[PATH_MAX], dst[PATH_MAX + 260], part[PATH_MAX + 280];
	if (snprintf(dir, sizeof(dir), "%s/bg", root) >= (int)sizeof(dir)) {
		buf_str(&b, "{\"ok\":false,\"error\":\"path_too_long\"}");
		reply_json_status(c, "400 Bad Request", &b);
		return;
	}
	mkdir(dir, 0755);
	if (snprintf(dst, sizeof(dst), "%s/%s", dir, name) >= (int)sizeof(dst) ||
		snprintf(part, sizeof(part), "%s.sonixpart", dst) >= (int)sizeof(part)) {
		buf_str(&b, "{\"ok\":false,\"error\":\"path_too_long\"}");
		reply_json_status(c, "400 Bad Request", &b);
		return;
	}
	bool is_final = true;
	long long total = 0;
	const char *err = "write_failed";
	int code = write_chunked_upload(c, query, dst, part, &is_final, &total, &err);
	if (code != 200) {
		buf_str(&b, "{\"ok\":false,\"error\":");
		buf_json_string(&b, err);
		buf_str(&b, "}");
		reply_json_status(c, http_status_line(code), &b);
		return;
	}
	if (!is_final) {
		buf_fmt(&b, "{\"ok\":true,\"offset\":%lld,\"final\":false}", total);
		reply_json(c, &b);
		return;
	}
	char rel[300];
	snprintf(rel, sizeof(rel), "bg/%s", name);
	if (apply_now) {
		enqueue_setting_path("wallpaper", 0, rel);
	}
	buf_str(&b, "{\"ok\":true,");
	buf_json_field(&b, "path", rel, true);
	buf_fmt(&b, "\"size\":%lld,\"final\":true}", total);
	reply_json(c, &b);
}

// ---------------------------------------------------------------------------
// YouTube Music remote session & configuration APIs
// ---------------------------------------------------------------------------

static void yt_append_status_fields(buf_t *b) {
	char source[YTMUSIC_SOURCE_MAX] = "";
	ytmusic_source_active(source, sizeof(source));
	const char *relay = config_get("ytmusic", "relay_base", "");
	const char *rtok = config_get("ytmusic", "relay_token", "");
	const char *api_key = config_get("ytmusic", "api_key", "");
	char oauth_cid[YTMUSIC_OAUTH_CLIENT_MAX] = "";
	ytmusic_oauth_get_client_id(oauth_cid, sizeof(oauth_cid));
	const char *auth_mode = ytmusic_session_cookie_attached()
								? (ytmusic_auth_is_oauth() ? "oauth" : "cookie")
								: "none";
	buf_fmt(b, "\"signed_in\":%s,", ytmusic_session_cookie_attached() ? "true" : "false");
	buf_json_field(b, "auth_mode", auth_mode, true);
	buf_fmt(b, "\"oauth_configured\":%s,", ytmusic_oauth_configured() ? "true" : "false");
	buf_json_field(b, "oauth_client_id", oauth_cid, true);
	buf_fmt(b, "\"keepalive\":%s,", ytmusic_keepalive_get_enabled() ? "true" : "false");
	buf_json_field(b, "source", source[0] ? source : "auto", true);
	buf_json_field(b, "relay_base", relay ? relay : "", true);
	buf_fmt(b, "\"has_relay_token\":%s,", (rtok && rtok[0]) ? "true" : "false");
	buf_fmt(b, "\"has_api_key\":%s", (api_key && api_key[0]) ? "true" : "false");
}

static void route_ytmusic_status(client_t *c) {
	buf_t b;
	memset(&b, 0, sizeof(b));
	buf_str(&b, "{");
	yt_append_status_fields(&b);
	buf_str(&b, "}");
	reply_json(c, &b);
}

static void route_ytmusic_session(client_t *c) {
	buf_t b;
	memset(&b, 0, sizeof(b));
	if (!c->body.data || c->body.len == 0) {
		buf_str(&b, "{\"ok\":false,\"signed_in\":");
		buf_str(&b, ytmusic_session_cookie_attached() ? "true" : "false");
		buf_str(&b, ",\"error\":\"empty_body\"}");
		reply_json_status(c, "400 Bad Request", &b);
		return;
	}
	char err[96] = "";
	bool ok = ytmusic_import_session_text(c->body.data, c->body.len, err, sizeof(err));
	memset(c->body.data, 0, c->body.len);
	c->body.len = 0;

	if (ok) {
		buf_str(&b, "{\"ok\":true,\"signed_in\":true}");
		reply_json(c, &b);
	} else {
		buf_fmt(&b, "{\"ok\":false,\"signed_in\":%s,", ytmusic_session_cookie_attached() ? "true" : "false");
		buf_json_field(&b, "error", err[0] ? err : "ytmusic_session_file_invalid", false);
		buf_str(&b, "}");
		reply_json_status(c, "400 Bad Request", &b);
	}
}

static void route_ytmusic_logout(client_t *c) {
	ytmusic_logout();
	buf_t b;
	memset(&b, 0, sizeof(b));
	buf_str(&b, "{\"ok\":true,\"signed_in\":false}");
	reply_json(c, &b);
}

static pthread_mutex_t g_yt_oauth_lock = PTHREAD_MUTEX_INITIALIZER;
static ytmusic_oauth_login_t g_yt_oauth_login;

static void route_ytmusic_oauth_config(client_t *c, const char *query) {
	char cid[YTMUSIC_OAUTH_CLIENT_MAX] = "";
	char csec[YTMUSIC_OAUTH_CLIENT_MAX] = "";
	if (query && query[0]) {
		query_value(query, "client_id", cid, sizeof(cid));
		query_value(query, "client_secret", csec, sizeof(csec));
	}
	if (c->body.data && c->body.len > 0) {
		char *copy = malloc(c->body.len + 1);
		if (copy) {
			memcpy(copy, c->body.data, c->body.len);
			copy[c->body.len] = '\0';
			if (strpbrk(copy, "\r\n")) {
				char *at = copy;
				while (*at) {
					char *eol = strpbrk(at, "\r\n");
					if (eol) *eol = '\0';
					if (strncmp(at, "client_id=", 10) == 0 && !cid[0]) snprintf(cid, sizeof(cid), "%s", at + 10);
					else if (strncmp(at, "client_secret=", 14) == 0 && !csec[0]) snprintf(csec, sizeof(csec), "%s", at + 14);
					if (!eol) break;
					at = eol + 1;
				}
			} else {
				if (!cid[0]) query_value(copy, "client_id", cid, sizeof(cid));
				if (!csec[0]) query_value(copy, "client_secret", csec, sizeof(csec));
			}
			memset(copy, 0, c->body.len);
			free(copy);
		}
		memset(c->body.data, 0, c->body.len);
		c->body.len = 0;
	}
	buf_t b;
	memset(&b, 0, sizeof(b));
	if (!ytmusic_oauth_set_client(cid, csec)) {
		memset(csec, 0, sizeof(csec));
		buf_str(&b, "{\"ok\":false,\"error\":\"ytmusic_oauth_no_client\"}");
		reply_json_status(c, "400 Bad Request", &b);
		return;
	}
	memset(csec, 0, sizeof(csec));
	buf_str(&b, "{\"ok\":true,\"oauth_configured\":true}");
	reply_json(c, &b);
}

static void route_ytmusic_oauth_start(client_t *c) {
	ytmusic_oauth_login_t login;
	char err[96] = "";
	buf_t b;
	memset(&b, 0, sizeof(b));
	if (!ytmusic_oauth_start(&login, err, sizeof(err))) {
		buf_str(&b, "{\"ok\":false,");
		buf_json_field(&b, "error", err[0] ? err : "ytmusic_request_refused", false);
		buf_str(&b, "}");
		reply_json_status(c, "400 Bad Request", &b);
		return;
	}
	pthread_mutex_lock(&g_yt_oauth_lock);
	g_yt_oauth_login = login;
	pthread_mutex_unlock(&g_yt_oauth_lock);
	buf_str(&b, "{\"ok\":true,");
	buf_json_field(&b, "user_code", login.user_code, true);
	buf_json_field(&b, "verification_url", login.verification_url, true);
	buf_fmt(&b, "\"expires_in\":%d,\"interval\":%d}", login.expires_in, login.interval);
	reply_json(c, &b);
}

static void route_ytmusic_oauth_poll(client_t *c) {
	ytmusic_oauth_login_t login;
	pthread_mutex_lock(&g_yt_oauth_lock);
	login = g_yt_oauth_login;
	pthread_mutex_unlock(&g_yt_oauth_lock);
	char err[96] = "";
	ytmusic_oauth_poll_t st = ytmusic_oauth_poll(&login, err, sizeof(err));
	const char *status_str = "pending";
	if (st == YTMUSIC_OAUTH_OK) {
		status_str = "ok";
		pthread_mutex_lock(&g_yt_oauth_lock);
		memset(&g_yt_oauth_login, 0, sizeof(g_yt_oauth_login));
		pthread_mutex_unlock(&g_yt_oauth_lock);
	} else if (st == YTMUSIC_OAUTH_SLOW_DOWN) status_str = "slow_down";
	else if (st == YTMUSIC_OAUTH_EXPIRED) status_str = "expired";
	else if (st == YTMUSIC_OAUTH_DENIED) status_str = "denied";
	else if (st == YTMUSIC_OAUTH_ERROR) status_str = "error";
	buf_t b;
	memset(&b, 0, sizeof(b));
	buf_str(&b, "{\"ok\":true,");
	buf_json_field(&b, "status", status_str, true);
	buf_json_field(&b, "error", err, false);
	buf_str(&b, "}");
	reply_json(c, &b);
}

static void route_keymap_get(client_t *c) {
	buf_t b;
	memset(&b, 0, sizeof(b));
	buf_fmt(&b,
			"{\"prev\":%d,\"play\":%d,\"next\":%d,\"vol_up\":%d,\"vol_down\":%d,"
			"\"double_btn\":%d,\"double_action\":%d}",
			(int)keymap_get(KEYMAP_BTN_PREV),
			(int)keymap_get(KEYMAP_BTN_PLAY),
			(int)keymap_get(KEYMAP_BTN_NEXT),
			(int)keymap_get(KEYMAP_BTN_VOL_UP),
			(int)keymap_get(KEYMAP_BTN_VOL_DOWN),
			(int)keymap_double_button(),
			(int)keymap_double_action());
	reply_json(c, &b);
}

static void route_keymap_set(client_t *c, const char *query) {
	bool do_reset = false;
	if (param_bool(c, query, "reset", &do_reset) && do_reset) {
		keymap_set(KEYMAP_BTN_PREV, KEYMAP_ACTION_PREV);
		keymap_set(KEYMAP_BTN_PLAY, KEYMAP_ACTION_PLAY_PAUSE);
		keymap_set(KEYMAP_BTN_NEXT, KEYMAP_ACTION_NEXT);
		keymap_set(KEYMAP_BTN_VOL_UP, KEYMAP_ACTION_VOLUME_UP);
		keymap_set(KEYMAP_BTN_VOL_DOWN, KEYMAP_ACTION_VOLUME_DOWN);
		keymap_set_double(KEYMAP_BTN_PLAY, KEYMAP_ACTION_BACK);
		route_keymap_get(c);
		return;
	}
	int iv = 0;
	if (param_int(c, query, "prev", &iv) && iv >= 0 && iv < KEYMAP_ACTION_COUNT)
		keymap_set(KEYMAP_BTN_PREV, (keymap_action_t)iv);
	if (param_int(c, query, "play", &iv) && iv >= 0 && iv < KEYMAP_ACTION_COUNT)
		keymap_set(KEYMAP_BTN_PLAY, (keymap_action_t)iv);
	if (param_int(c, query, "next", &iv) && iv >= 0 && iv < KEYMAP_ACTION_COUNT)
		keymap_set(KEYMAP_BTN_NEXT, (keymap_action_t)iv);
	if (param_int(c, query, "vol_up", &iv) && iv >= 0 && iv < KEYMAP_ACTION_COUNT)
		keymap_set(KEYMAP_BTN_VOL_UP, (keymap_action_t)iv);
	if (param_int(c, query, "vol_down", &iv) && iv >= 0 && iv < KEYMAP_ACTION_COUNT)
		keymap_set(KEYMAP_BTN_VOL_DOWN, (keymap_action_t)iv);
	int db = (int)keymap_double_button();
	int da = (int)keymap_double_action();
	bool ch_d = false;
	if (param_int(c, query, "double_btn", &iv) && iv >= 0 && iv <= KEYMAP_BTN_COUNT) {
		db = iv;
		ch_d = true;
	}
	if (param_int(c, query, "double_action", &iv) && iv >= 0 && iv < KEYMAP_ACTION_COUNT) {
		da = iv;
		ch_d = true;
	}
	if (ch_d) {
		keymap_set_double((keymap_button_t)db, (keymap_action_t)da);
	}
	route_keymap_get(c);
}

static bool stockkeys_reload_queued;

static const char *stockkeys_state_str(stockkeys_state_t st) {
	switch (st) {
	case STOCKKEYS_RUNNING: return "running";
	case STOCKKEYS_FINISHED: return "finished";
	default: return "idle";
	}
}

static const char *stockkeys_phase_str(stockkeys_phase_t ph) {
	switch (ph) {
	case STOCKKEYS_PHASE_SCANNING: return "scanning";
	case STOCKKEYS_PHASE_DOWNLOADING: return "downloading";
	case STOCKKEYS_PHASE_EXTRACTING: return "extracting";
	default: return "scanning";
	}
}

static const char *stockkeys_result_str(stockkeys_result_t r) {
	switch (r) {
	case STOCKKEYS_OK: return "ok";
	case STOCKKEYS_CANCELLED: return "cancelled";
	case STOCKKEYS_NO_SOURCE_OFFLINE: return "no_source";
	case STOCKKEYS_NO_SPACE: return "no_space";
	case STOCKKEYS_DOWNLOAD_FAILED: return "download_failed";
	case STOCKKEYS_EXTRACT_FAILED: return "extract_failed";
	case STOCKKEYS_SAVE_FAILED: return "save_failed";
	default: return "unknown";
	}
}

static void route_stockkeys_status(client_t *c) {
	char root[sizeof(card_root)];
	get_card_root_copy(root, sizeof(root));
	stockkeys_state_t st = stockkeys_state();
	stockkeys_phase_t ph = stockkeys_phase();
	stockkeys_result_t res = stockkeys_result();
	const char *err = stockkeys_error_detail();
	bool sd_cand = stockkeys_has_sd_candidate(root);

	bool need_reload = false;
	pthread_mutex_lock(&lock);
	if (st == STOCKKEYS_FINISHED && res == STOCKKEYS_OK && !stockkeys_reload_queued) {
		stockkeys_reload_queued = true;
		need_reload = true;
	}
	pthread_mutex_unlock(&lock);
	if (need_reload) {
		enqueue_system_action("reload_streamkeys");
	}

	bool has_tidal = streamkeys_tidal_client_id() && streamkeys_tidal_client_secret();
	bool has_qobuz = streamkeys_qobuz_app_id() && streamkeys_qobuz_app_secret();

	buf_t b;
	memset(&b, 0, sizeof(b));
	buf_str(&b, "{");
	buf_fmt(&b, "\"has_tidal\":%s,", has_tidal ? "true" : "false");
	buf_fmt(&b, "\"has_qobuz\":%s,", has_qobuz ? "true" : "false");
	buf_fmt(&b, "\"sd_candidate\":%s,", sd_cand ? "true" : "false");
	buf_fmt(&b, "\"busy\":%s,", st == STOCKKEYS_RUNNING ? "true" : "false");
	buf_json_field(&b, "state", stockkeys_state_str(st), true);
	buf_json_field(&b, "phase", stockkeys_phase_str(ph), true);
	buf_json_field(&b, "result", stockkeys_result_str(res), true);
	buf_json_field(&b, "error", err ? err : "", false);
	buf_str(&b, "}");
	reply_json(c, &b);
}

static void route_stockkeys_extract(client_t *c) {
	char root[sizeof(card_root)];
	get_card_root_copy(root, sizeof(root));
	const char *custom_url = config_get("streaming", "stock_firmware_url", NULL);
	bool has_url = custom_url && custom_url[0] != '\0';

	buf_t b;
	memset(&b, 0, sizeof(b));
	if (stockkeys_state() == STOCKKEYS_RUNNING) {
		buf_str(&b, "{\"ok\":true,\"started\":false,\"busy\":true}");
		reply_json(c, &b);
		return;
	}
	if (!stockkeys_has_sd_candidate(root) && !has_url) {
		buf_str(&b, "{\"ok\":false,\"error\":\"no_stock_file\"}");
		reply_json_status(c, "400 Bad Request", &b);
		return;
	}
	stockkeys_acknowledge();
	pthread_mutex_lock(&lock);
	stockkeys_reload_queued = false;
	pthread_mutex_unlock(&lock);
	bool started = stockkeys_start();
	buf_fmt(&b, "{\"ok\":%s,\"started\":%s}", started ? "true" : "false", started ? "true" : "false");
	reply_json(c, &b);
}

static void route_ytmusic_verify(client_t *c) {
	ytmusic_session_info_t info;
	bool valid = ytmusic_verify_session(&info);
	buf_t b;
	memset(&b, 0, sizeof(b));
	buf_fmt(&b,
			"{\"ok\":true,\"valid\":%s,\"cookie_attached\":%s,\"has_sapisid\":%s,"
			"\"clock_ok\":%s,\"device_time\":%ld,\"http_status\":%d,\"liked_count\":%d,",
			valid ? "true" : "false",
			info.cookie_attached ? "true" : "false",
			info.has_sapisid ? "true" : "false",
			info.clock_ok ? "true" : "false",
			info.device_time,
			info.http_status,
			info.liked_count);
	buf_json_field(&b, "account_name", info.account_name, true);
	buf_json_field(&b, "account_handle", info.account_handle, true);
	buf_json_field(&b, "error", info.error, false);
	buf_str(&b, "}");
	reply_json(c, &b);
}

static void route_ytmusic_config(client_t *c, const char *query) {
	char source[YTMUSIC_SOURCE_MAX] = "";
	char relay[256] = "";
	char relay_token[128] = "";
	char api_key[128] = "";
	bool has_source = false;
	bool has_relay = false;
	bool has_relay_token = false;
	bool clear_relay_token = false;
	bool has_key = false;
	bool clear_key = false;

	if (query && query[0]) {
		has_source = query_value(query, "source", source, sizeof(source));
		has_relay = query_value(query, "relay_base", relay, sizeof(relay));
		has_relay_token = query_value(query, "relay_token", relay_token, sizeof(relay_token));
		has_key = query_value(query, "api_key", api_key, sizeof(api_key));
	}

	if (c->body.data && c->body.len > 0) {
		char *copy = malloc(c->body.len + 1);
		if (copy) {
			memcpy(copy, c->body.data, c->body.len);
			copy[c->body.len] = '\0';
			char *at = copy;
			while (*at) {
				char *eol = strpbrk(at, "\r\n");
				if (eol) *eol = '\0';
				if (strncmp(at, "source=", 7) == 0) {
					snprintf(source, sizeof(source), "%s", at + 7);
					has_source = true;
				} else if (strncmp(at, "relay_base=", 11) == 0) {
					snprintf(relay, sizeof(relay), "%s", at + 11);
					has_relay = true;
				} else if (strncmp(at, "relay_token=", 12) == 0) {
					snprintf(relay_token, sizeof(relay_token), "%s", at + 12);
					has_relay_token = true;
				} else if (strcmp(at, "clear_relay_token=1") == 0) {
					clear_relay_token = true;
				} else if (strncmp(at, "api_key=", 8) == 0) {
					snprintf(api_key, sizeof(api_key), "%s", at + 8);
					has_key = true;
				} else if (strcmp(at, "clear_api_key=1") == 0) {
					clear_key = true;
				} else if (strncmp(at, "keepalive=", 10) == 0) {
					ytmusic_keepalive_set_enabled(at[10] == '1' || strcasecmp(at + 10, "true") == 0);
				}
				if (!eol) break;
				at = eol + 1;
				while (*at == '\r' || *at == '\n') at++;
			}
			memset(copy, 0, c->body.len);
			free(copy);
		}
		memset(c->body.data, 0, c->body.len);
		c->body.len = 0;
	}

	buf_t b;
	memset(&b, 0, sizeof(b));
	if (has_relay) {
		size_t rl = strlen(relay);
		while (rl > 0 && (relay[rl - 1] == '/' || relay[rl - 1] == ' ' || relay[rl - 1] == '\t')) {
			relay[--rl] = '\0';
		}
		if (rl > 0 && strncasecmp(relay, "http://", 7) != 0 && strncasecmp(relay, "https://", 8) != 0) {
			buf_str(&b, "{\"ok\":false,\"error\":\"invalid_relay_url\"}");
			reply_json_status(c, "400 Bad Request", &b);
			return;
		}
		config_set("ytmusic", "relay_base", relay);
	}
	if (clear_relay_token) {
		config_set("ytmusic", "relay_token", "");
	} else if (has_relay_token && relay_token[0]) {
		config_set("ytmusic", "relay_token", relay_token);
	}
	if (clear_key) {
		config_set("ytmusic", "api_key", "");
		ytmusic_reset_context();
	} else if (has_key && api_key[0]) {
		config_set("ytmusic", "api_key", api_key);
		ytmusic_reset_context();
	}
	if (has_source && source[0]) {
		if (!ytmusic_source_select(source)) {
			buf_str(&b, "{\"ok\":false,\"error\":\"invalid_source\"}");
			reply_json_status(c, "400 Bad Request", &b);
			return;
		}
	}
	config_save();

	buf_str(&b, "{\"ok\":true,");
	yt_append_status_fields(&b);
	buf_str(&b, "}");
	reply_json(c, &b);
}

static bool find_rom_font_asset(const char *filename, char *out, size_t out_sz) {
	static const char *const bases[] = {
		SONIX_RESOURCE_DIR "/fonts",
		RESOURCE_DIR "/fonts",
		"assets/fonts",
		"../sonix-packer/assets/V3_Blaze/usr/resource/sonix/fonts",
		NULL,
	};
	for (int i = 0; bases[i]; i++) {
		int n = snprintf(out, out_sz, "%s/%s", bases[i], filename);
		if (n > 0 && (size_t)n < out_sz && access(out, R_OK) == 0) {
			return true;
		}
	}
	return false;
}

static void route_font_active(client_t *c) {
	const char *id = config_get("ui", "font", "notosans");
	if (!id || !id[0]) id = "notosans";
	char path[PATH_MAX] = "";
	bool found = false;

	if (strcmp(id, "pixel") == 0) {
		found = find_rom_font_asset("Pixel-VT323.ttf", path, sizeof(path));
	} else if (strcmp(id, "handwritten") == 0) {
		found = find_rom_font_asset("Handwritten.ttf", path, sizeof(path));
	} else if (strncmp(id, "card:", 5) == 0) {
		const char *name = id + 5;
		if (sd_valid_basename(name) && browse_is_font(name)) {
			char root[sizeof(card_root)];
			get_card_root_copy(root, sizeof(root));
			if (root[0]) {
				int n = snprintf(path, sizeof(path), "%s/Fonts/%s", root, name);
				if (n > 0 && (size_t)n < sizeof(path) && access(path, R_OK) == 0) {
					found = true;
				}
			}
			if (!found && strcasecmp(name, "Pixel.ttf") == 0) {
				found = find_rom_font_asset("Pixel-VT323.ttf", path, sizeof(path));
			}
		}
	}
	if (!found) {
		found = find_rom_font_asset("NotoSans-Regular.ttf", path, sizeof(path));
	}
	if (!found) {
		found = find_rom_font_asset("default.otf", path, sizeof(path));
	}
	if (!found) {
		reply_status(c, "404 Not Found", "font missing");
		return;
	}
	struct stat st;
	if (stat(path, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size <= 0) {
		reply_status(c, "404 Not Found", "font missing");
		return;
	}
	FILE *f = fopen(path, "rb");
	if (!f) {
		reply_status(c, "404 Not Found", "font unreadable");
		return;
	}
	const char *mime = has_extension(path, ".otf") ? "font/otf" : "font/ttf";
	buf_fmt(&c->out, "HTTP/1.1 200 OK\r\n");
	buf_fmt(&c->out, "Content-Type: %s\r\n", mime);
	buf_fmt(&c->out, "Content-Length: %lld\r\n", (long long)st.st_size);
	buf_str(&c->out, "Cache-Control: no-cache\r\n");
	buf_str(&c->out, "Access-Control-Allow-Origin: *\r\n");
	buf_str(&c->out, connection_header(c));
	c->file = f;
	c->file_left = (long)st.st_size;
}

static long min_web_asset_size(const char *filename) {
	if (strcmp(filename, "index.html") == 0 || strcmp(filename, "app.js") == 0) return 512;
	if (strcmp(filename, "app.css") == 0) return 256;
	if (strcmp(filename, "manifest.json") == 0) return 32;
	return 1;
}

static bool serve_web_asset(client_t *c, const char *filename, const char *mime, bool force_rom) {
	if (!filename || !filename[0] || strchr(filename, '/') || strstr(filename, "..")) {
		return false;
	}
	char root[sizeof(card_root)];
	get_card_root_copy(root, sizeof(root));

	char path[PATH_MAX] = "";
	bool found = false;
	long min_sz = min_web_asset_size(filename);
	if (!force_rom && root[0]) {
		static const char *const sd_dirs[] = {"NiiHub", "SonixLink", NULL};
		for (int di = 0; sd_dirs[di] && !found; di++) {
			int n = snprintf(path, sizeof(path), "%s/%s/%s", root, sd_dirs[di], filename);
			if (n > 0 && (size_t)n < sizeof(path)) {
				struct stat sst;
				if (stat(path, &sst) == 0 && S_ISREG(sst.st_mode) && sst.st_size >= min_sz && access(path, R_OK) == 0) {
					found = true;
				}
			}
		}
	}
	if (!found) {
		found = find_rom_web_asset(filename, path, sizeof(path));
	}
	if (!found) return false;

	struct stat st;
	if (stat(path, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size <= 0) {
		return false;
	}
	FILE *f = fopen(path, "rb");
	if (!f) return false;

	buf_fmt(&c->out, "HTTP/1.1 200 OK\r\n");
	buf_fmt(&c->out, "Content-Type: %s\r\n", mime);
	buf_fmt(&c->out, "Content-Length: %lld\r\n", (long long)st.st_size);
	buf_str(&c->out, "Cache-Control: no-cache\r\n");
	buf_str(&c->out, "Access-Control-Allow-Origin: *\r\n");
	buf_str(&c->out, connection_header(c));
	c->file = f;
	c->file_left = (long)st.st_size;
	return true;
}

// A page for a browser, so the player can be checked without the app at all.
static void route_root(client_t *c, bool force_rom) {
	if (serve_web_asset(c, "index.html", "text/html; charset=utf-8", force_rom)) {
		return;
	}
	sonixlink_state_t s;
	state_copy(&s);

	buf_t b;
	memset(&b, 0, sizeof(b));
	buf_str(&b, "<!doctype html><meta charset=\"utf-8\">");
	buf_str(&b, "<title>SonixLink</title>");
	buf_str(&b, "<style>body{font:16px system-ui;margin:2rem;max-width:34rem}"
				"a{display:inline-block;margin:.2rem .4rem .2rem 0}</style>");
	buf_fmt(&b, "<h1>%s</h1>", device_name_text);
	buf_fmt(&b, "<p>%u tracks in the index.</p>", s.track_count);
	buf_str(&b, "<p><a href=\"/api/info\">/api/info</a> <a href=\"/api/state\">/api/state</a> "
				"<a href=\"/api/db\">/api/db</a></p>");
	buf_str(&b, "<p>Commands: <code>/api/command?do=play</code>, <code>?do=pause</code>, "
				"<code>?do=next</code>, <code>?do=prev</code>, <code>?do=volume&amp;value=50</code>, "
				"<code>?do=mode&amp;value=shuffle</code>.</p>");
	reply_raw(c, "200 OK", "text/html; charset=utf-8", b.data ? b.data : "", b.len);
	buf_free(&b);
}

// ---------------------------------------------------------------------------
// The request
// ---------------------------------------------------------------------------

static bool require_niihub(client_t *c, bool is_html) {
	if (niihub_get_enabled()) {
		return true;
	}
	if (is_html) {
		static const char html[] =
			"<!doctype html><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
			"<title>Nii Web Hub</title>"
			"<body style=\"font:16px system-ui;background:#0b0d14;color:#e5e7eb;padding:2rem;text-align:center\">"
			"<h2>Nii Web Hub is turned off</h2>"
			"<p>Turn on <b>Wireless &rarr; SonixLink &rarr; Nii</b> on your V3 Blade Nii to open the web control panel.</p></body>";
		reply_raw(c, "403 Forbidden", "text/html; charset=utf-8", html, sizeof(html) - 1);
		return false;
	}
	buf_t b;
	memset(&b, 0, sizeof(b));
	buf_str(&b, "{\"ok\":false,\"error\":\"niihub_disabled\"}");
	reply_json_status(c, "403 Forbidden", &b);
	return false;
}

static void serve_request(client_t *c) {
	// "METHOD /path?query HTTP/1.1". The method is not looked at: nothing here
	// is destructive enough to need protecting from a browser, and every
	// argument travels in the query.
	char line[REQUEST_MAX];
	snprintf(line, sizeof(line), "%s", c->request);
	char *first_eol = strpbrk(line, "\r\n");
	if (first_eol) {
		*first_eol = '\0';
	}

	char *target = strchr(line, ' ');
	if (!target) {
		reply_status(c, "400 Bad Request", "malformed request");
		return;
	}
	target++;
	char *after = strchr(target, ' ');
	if (after) {
		*after = '\0';
	}

	char *query = strchr(target, '?');
	if (query) {
		*query++ = '\0';
	} else {
		query = (char *)"";
	}

	if (verbose) {
		printf("sonixlink: %s?%s\n", target, query);
	}

	bool passive_poll =
		strcmp(target, "/api/state") == 0 ||
		strcmp(target, "/api/info") == 0 ||
		strcmp(target, "/api/ping") == 0 ||
		strcmp(target, "/api/auth/status") == 0 ||
		strcmp(target, "/api/logs") == 0;
	if (!passive_poll) {
		pthread_mutex_lock(&lock);
		last_active_ms = now_ms();
		pthread_mutex_unlock(&lock);
	}

	if (strcmp(target, "/api/info") == 0) {
		route_info(c);
	} else if (strcmp(target, "/api/state") == 0) {
		route_state(c);
	} else if (strcmp(target, "/api/db") == 0) {
		route_db(c);
	} else if (strcmp(target, "/api/command") == 0) {
		route_command(c, query);
	} else if (strcmp(target, "/api/cover") == 0) {
		route_cover(c, query);
	} else if (strcmp(target, "/api/art") == 0) {
		route_art(c, query);
	} else if (strcmp(target, "/api/covers") == 0) {
		route_covers(c);
	} else if (strcmp(target, "/api/thumbs") == 0) {
		route_thumbs(c, query);
	} else if (strcmp(target, "/api/thumbkeys") == 0) {
		route_thumbkeys(c);
	} else if (strcmp(target, "/api/queue") == 0) {
		route_queue(c, query);
	} else if (strcmp(target, "/api/history") == 0) {
		route_history(c, query);
	} else if (strcmp(target, "/api/browse") == 0) {
		route_browse(c, query);
	} else if (strcmp(target, "/api/ping") == 0) {
		reply_status(c, "200 OK", "ok");
	} else if (strcmp(target, "/api/bye") == 0) {
		route_bye(c);
	} else if (strcmp(target, "/api/favourites") == 0) {
		route_favourites(c);
	} else if (strcmp(target, "/api/playlists") == 0) {
		route_playlists(c);
	} else if (strcmp(target, "/api/playlist") == 0) {
		route_playlist(c, query);
	} else if (strcmp(target, "/api/auth/status") == 0) {
		if (!require_niihub(c, false)) return;
		route_auth_status(c, query);
	} else if (strcmp(target, "/api/auth/login") == 0) {
		if (!require_niihub(c, false)) return;
		route_auth_login(c, query);
	} else if (strcmp(target, "/api/auth/logout") == 0) {
		if (!require_niihub(c, false)) return;
		route_auth_logout(c);
	} else if (strcmp(target, "/api/ytmusic/status") == 0) {
		if (!require_niihub(c, false)) return;
		if (!require_auth(c, query)) return;
		route_ytmusic_status(c);
	} else if (strcmp(target, "/api/ytmusic/session") == 0) {
		if (!require_niihub(c, false)) return;
		if (!require_auth(c, query)) return;
		route_ytmusic_session(c);
	} else if (strcmp(target, "/api/ytmusic/logout") == 0) {
		if (!require_niihub(c, false)) return;
		if (!require_auth(c, query)) return;
		route_ytmusic_logout(c);
	} else if (strcmp(target, "/api/ytmusic/config") == 0) {
		if (!require_niihub(c, false)) return;
		if (!require_auth(c, query)) return;
		route_ytmusic_config(c, query);
	} else if (strcmp(target, "/api/ytmusic/verify") == 0) {
		if (!require_niihub(c, false)) return;
		if (!require_auth(c, query)) return;
		route_ytmusic_verify(c);
	} else if (strcmp(target, "/api/ytmusic/oauth/config") == 0) {
		if (!require_niihub(c, false)) return;
		if (!require_auth(c, query)) return;
		route_ytmusic_oauth_config(c, query);
	} else if (strcmp(target, "/api/ytmusic/oauth/start") == 0) {
		if (!require_niihub(c, false)) return;
		if (!require_auth(c, query)) return;
		route_ytmusic_oauth_start(c);
	} else if (strcmp(target, "/api/ytmusic/oauth/poll") == 0) {
		if (!require_niihub(c, false)) return;
		if (!require_auth(c, query)) return;
		route_ytmusic_oauth_poll(c);
	} else if (strcmp(target, "/api/keymap") == 0) {
		if (!require_niihub(c, false)) return;
		if (!require_auth(c, query)) return;
		if (strncmp(line, "POST ", 5) == 0 || (c->body.data && c->body.len > 0) || (query && query[0])) {
			route_keymap_set(c, query);
		} else {
			route_keymap_get(c);
		}
	} else if (strcmp(target, "/api/stockkeys/status") == 0) {
		if (!require_niihub(c, false)) return;
		if (!require_auth(c, query)) return;
		route_stockkeys_status(c);
	} else if (strcmp(target, "/api/stockkeys/extract") == 0) {
		if (!require_niihub(c, false)) return;
		if (!require_auth(c, query)) return;
		route_stockkeys_extract(c);
	} else if (strcmp(target, "/api/addons") == 0) {
		if (!require_niihub(c, false)) return;
		route_addons(c);
	} else if (strcmp(target, "/api/addons/set") == 0) {
		if (!require_niihub(c, false)) return;
		if (!require_auth(c, query)) return;
		route_addons_set(c, query);
	} else if (strcmp(target, "/api/extplugins") == 0) {
		if (!require_niihub(c, false)) return;
		route_extplugins(c);
	} else if (strcmp(target, "/api/extplugins/set") == 0) {
		if (!require_niihub(c, false)) return;
		if (!require_auth(c, query)) return;
		route_extplugins_set(c, query);
	} else if (strcmp(target, "/api/extplugins/stop") == 0) {
		if (!require_niihub(c, false)) return;
		if (!require_auth(c, query)) return;
		route_extplugins_stop(c, query);
	} else if (strcmp(target, "/api/extplugins/rescan") == 0) {
		if (!require_niihub(c, false)) return;
		if (!require_auth(c, query)) return;
		route_extplugins_rescan(c);
	} else if (strcmp(target, "/api/audio") == 0) {
		if (!require_niihub(c, false)) return;
		if (strncmp(line, "POST ", 5) == 0 || (c->body.data && c->body.len > 0) || (query && query[0])) {
			if (!require_auth(c, query)) return;
			route_audio_set(c, query);
		} else {
			route_audio_get(c);
		}
	} else if (strcmp(target, "/api/settings") == 0) {
		if (!require_niihub(c, false)) return;
		if (strncmp(line, "POST ", 5) == 0 || (c->body.data && c->body.len > 0) || (query && query[0])) {
			if (!require_auth(c, query)) return;
			route_settings_set(c, query);
		} else {
			route_settings_get(c);
		}
	} else if (strcmp(target, "/api/system") == 0) {
		if (!require_niihub(c, false)) return;
		if (!require_auth(c, query)) return;
		route_system(c, query);
	} else if (strcmp(target, "/api/logs") == 0) {
		if (!require_niihub(c, false)) return;
		if (!require_auth(c, query)) return;
		route_logs(c, query);
	} else if (strcmp(target, "/api/logs/download") == 0) {
		if (!require_niihub(c, false)) return;
		if (!require_auth(c, query)) return;
		route_logs_download(c);
	} else if (strcmp(target, "/api/file") == 0) {
		if (!require_niihub(c, false)) return;
		if (!require_auth(c, query)) return;
		route_file_get(c, query);
	} else if (strcmp(target, "/api/file/mkdir") == 0) {
		if (!require_niihub(c, false)) return;
		if (!require_auth(c, query)) return;
		route_file_mkdir(c, query);
	} else if (strcmp(target, "/api/file/delete") == 0) {
		if (!require_niihub(c, false)) return;
		if (!require_auth(c, query)) return;
		route_file_delete(c, query);
	} else if (strcmp(target, "/api/file/rename") == 0) {
		if (!require_niihub(c, false)) return;
		if (!require_auth(c, query)) return;
		route_file_rename(c, query);
	} else if (strcmp(target, "/api/file/upload") == 0) {
		if (!require_niihub(c, false)) return;
		if (!require_auth(c, query)) return;
		route_file_upload(c, query);
	} else if (strcmp(target, "/api/font/active") == 0) {
		if (!require_niihub(c, false)) return;
		route_font_active(c);
	} else if (strcmp(target, "/api/fonts") == 0) {
		if (!require_niihub(c, false)) return;
		if (!require_auth(c, query)) return;
		route_fonts_list(c);
	} else if (strcmp(target, "/api/fonts/set") == 0) {
		if (!require_niihub(c, false)) return;
		if (!require_auth(c, query)) return;
		route_fonts_set(c, query);
	} else if (strcmp(target, "/api/fonts/upload") == 0) {
		if (!require_niihub(c, false)) return;
		if (!require_auth(c, query)) return;
		route_fonts_upload(c, query);
	} else if (strcmp(target, "/api/wallpapers") == 0) {
		if (!require_niihub(c, false)) return;
		if (!require_auth(c, query)) return;
		route_wallpapers_list(c);
	} else if (strcmp(target, "/api/wallpapers/set") == 0) {
		if (!require_niihub(c, false)) return;
		if (!require_auth(c, query)) return;
		route_wallpapers_set(c, query);
	} else if (strcmp(target, "/api/wallpapers/upload") == 0) {
		if (!require_niihub(c, false)) return;
		if (!require_auth(c, query)) return;
		route_wallpapers_upload(c, query);
	} else if (strcmp(target, "/") == 0 || strcmp(target, "/index.html") == 0) {
		if (!require_niihub(c, true)) return;
		char rom_s[8] = "";
		bool force_rom = query_value(query, "rom", rom_s, sizeof(rom_s)) && strcmp(rom_s, "1") == 0;
		route_root(c, force_rom);
	} else if (strcmp(target, "/app.css") == 0) {
		if (!require_niihub(c, false)) return;
		char rom_s[8] = "";
		bool force_rom = query_value(query, "rom", rom_s, sizeof(rom_s)) && strcmp(rom_s, "1") == 0;
		if (!serve_web_asset(c, "app.css", "text/css; charset=utf-8", force_rom)) reply_status(c, "404 Not Found", "missing");
	} else if (strcmp(target, "/app.js") == 0) {
		if (!require_niihub(c, false)) return;
		char rom_s[8] = "";
		bool force_rom = query_value(query, "rom", rom_s, sizeof(rom_s)) && strcmp(rom_s, "1") == 0;
		if (!serve_web_asset(c, "app.js", "application/javascript; charset=utf-8", force_rom)) reply_status(c, "404 Not Found", "missing");
	} else if (strcmp(target, "/manifest.json") == 0) {
		if (!require_niihub(c, false)) return;
		char rom_s[8] = "";
		bool force_rom = query_value(query, "rom", rom_s, sizeof(rom_s)) && strcmp(rom_s, "1") == 0;
		if (!serve_web_asset(c, "manifest.json", "application/manifest+json; charset=utf-8", force_rom)) reply_status(c, "404 Not Found", "missing");
	} else {
		reply_status(c, "404 Not Found", "no such thing");
	}
}

// ---------------------------------------------------------------------------
// Sockets
// ---------------------------------------------------------------------------

static int listen_on(int port) {
	int fd = socket(AF_INET, SOCK_STREAM, 0);
	if (fd < 0) {
		return -1;
	}
	int one = 1;
	setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));

	struct sockaddr_in addr;
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_ANY);
	addr.sin_port = htons((uint16_t)port);
	if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) != 0 || listen(fd, 4) != 0) {
		fprintf(stderr, "sonixlink: port %d unavailable: %s\n", port, strerror(errno));
		close(fd);
		return -1;
	}
	return fd;
}

static void accept_client(int listener) {
	struct sockaddr_in from;
	socklen_t len = sizeof(from);
	int fd = accept(listener, (struct sockaddr *)&from, &len);
	if (fd < 0) {
		return;
	}

	client_t *slot = NULL;
	for (int i = 0; i < MAX_CLIENTS; i++) {
		if (clients[i].fd < 0) {
			slot = &clients[i];
			break;
		}
	}
	if (!slot) {
		// Every slot busy. Refusing is better than queueing: the phone retries
		// its next poll a moment later.
		close(fd);
		return;
	}

	int one = 1;
	setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));
	struct timeval timeout = {.tv_sec = 5, .tv_usec = 0};
	setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

	slot->fd = fd;
	slot->opened_ms = now_ms();

	char who[INET_ADDRSTRLEN] = "";
	inet_ntop(AF_INET, &from.sin_addr, who, sizeof(who));
	pthread_mutex_lock(&lock);
	snprintf(peer_text, sizeof(peer_text), "%s", who);
	last_seen_ms = now_ms();
	pthread_mutex_unlock(&lock);
}

// Reads until the blank line that ends the headers, then answers. A request
// bigger than the buffer is refused rather than grown into.
// The Content-Length a request's headers declare, 0 when they declare none.
static long request_content_length(const char *request, size_t head_len) {
	const char *at = request;
	const char *end = request + head_len;
	while (at < end) {
		const char *eol = memchr(at, '\n', (size_t)(end - at));
		if (!eol) {
			break;
		}
		if ((size_t)(eol - at) > 15 && strncasecmp(at, "Content-Length:", 15) == 0) {
			return strtol(at + 15, NULL, 10);
		}
		at = eol + 1;
	}
	return 0;
}

// The most a body may be: file uploads, track selections, or cookie dumps.
#define BODY_MAX (8 * 1024 * 1024)

static void read_client(client_t *c) {
	if (c->body_want) {
		char chunk[16384];
		ssize_t n = recv(c->fd, chunk, sizeof(chunk), 0);
		if (n <= 0) {
			if (n < 0 && (errno == EINTR || errno == EAGAIN)) {
				return;
			}
			client_close(c);
			return;
		}
		buf_add(&c->body, chunk, (size_t)n);
		if (c->body.failed) {
			c->body_want = 0;
			reply_status(c, "500 Internal Server Error", "out of memory");
			return;
		}
		if (c->body.len >= c->body_want) {
			c->body_want = 0;
			serve_request(c);
		}
		return;
	}

	ssize_t n = recv(c->fd, c->request + c->request_len, sizeof(c->request) - c->request_len - 1, 0);
	if (n <= 0) {
		if (n < 0 && (errno == EINTR || errno == EAGAIN)) {
			return;
		}
		client_close(c);
		return;
	}
	c->request_len += (size_t)n;
	c->request[c->request_len] = '\0';

	char *end = strstr(c->request, "\r\n\r\n");
	size_t head_len = end ? (size_t)(end - c->request) + 4 : 0;
	if (!end) {
		end = strstr(c->request, "\n\n");
		head_len = end ? (size_t)(end - c->request) + 2 : 0;
	}
	if (!end) {
		if (c->request_len + 1 >= sizeof(c->request)) {
			reply_status(c, "431 Request Header Fields Too Large", "too long");
		}
		return;
	}

	// A body, when the request has one: what arrived with the headers first,
	// the rest as it comes.
	long length = request_content_length(c->request, head_len);
	if (length > 0) {
		if (length > BODY_MAX) {
			reply_status(c, "413 Payload Too Large", "too long");
			return;
		}
		buf_free(&c->body);
		size_t already = c->request_len - head_len;
		if (already > (size_t)length) {
			already = (size_t)length;
		}
		buf_add(&c->body, c->request + head_len, already);
		c->request[head_len] = '\0';
		c->request_len = head_len;
		if (c->body.len < (size_t)length) {
			c->body_want = (size_t)length;
			return;
		}
	}

	serve_request(c);
}

// Writes what is ready, then the file if there is one. Never blocks: whatever
// the socket would not take now goes on the next turn of the loop.
static void write_client(client_t *c) {
	while (c->sent < c->out.len) {
		ssize_t n = send(c->fd, c->out.data + c->sent, c->out.len - c->sent, MSG_NOSIGNAL);
		if (n > 0) {
			c->sent += (size_t)n;
			continue;
		}
		if (n < 0 && (errno == EINTR)) {
			continue;
		}
		if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
			return;
		}
		client_close(c);
		return;
	}

	if (!c->file) {
		client_done(c); // everything has gone
		return;
	}

	char chunk[8192];
	size_t want = sizeof(chunk);
	if ((long)want > c->file_left) {
		want = (size_t)c->file_left;
	}
	size_t got = want ? fread(chunk, 1, want, c->file) : 0;
	if (got == 0) {
		// A file shorter than it said: the reply is broken, so is the link.
		client_close(c);
		return;
	}

	size_t at = 0;
	while (at < got) {
		ssize_t n = send(c->fd, chunk + at, got - at, MSG_NOSIGNAL);
		if (n > 0) {
			at += (size_t)n;
			continue;
		}
		if (n < 0 && errno == EINTR) {
			continue;
		}
		client_close(c);
		return;
	}
	c->file_left -= (long)got;
	if (c->file_left <= 0) {
		client_done(c);
	}
}

// ---------------------------------------------------------------------------
// Being found
//
// Two ways, because neither has to carry the whole job. The DNS-SD record is
// what Android resolves by itself; the plain announcement is what anything else
// can listen for with six lines of socket code.
// ---------------------------------------------------------------------------

static int open_beacon(void) {
	int fd = socket(AF_INET, SOCK_DGRAM, 0);
	if (fd < 0) {
		return -1;
	}
	int one = 1;
	setsockopt(fd, SOL_SOCKET, SO_BROADCAST, &one, sizeof(one));
	return fd;
}

static void send_beacon(int fd, const char *ip) {
	char message[256];
	int n = snprintf(message, sizeof(message), "SONIXLINK1 %s %d %s", ip, SONIXLINK_PORT, device_name_text);
	if (n <= 0) {
		return;
	}

	struct sockaddr_in to;
	memset(&to, 0, sizeof(to));
	to.sin_family = AF_INET;
	to.sin_port = htons(BEACON_PORT);
	to.sin_addr.s_addr = htonl(INADDR_BROADCAST);
	sendto(fd, message, (size_t)n, 0, (struct sockaddr *)&to, sizeof(to));
}

// --- mDNS ---
//
// Enough of it to be found, and no more: the record set for one service, sent
// when asked for and a few times unprompted. No probing and no conflict
// resolution -- there is one of these on the network, and if there are two the
// worst case is a phone offering a choice of two players with the same name.

static int open_mdns(void) {
	int fd = socket(AF_INET, SOCK_DGRAM, 0);
	if (fd < 0) {
		return -1;
	}
	int one = 1;
	setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));

	struct sockaddr_in addr;
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_ANY);
	addr.sin_port = htons(MDNS_PORT);
	if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
		close(fd);
		return -1;
	}

	struct ip_mreq mreq;
	memset(&mreq, 0, sizeof(mreq));
	mreq.imr_multiaddr.s_addr = inet_addr(MDNS_ADDR);
	mreq.imr_interface.s_addr = htonl(INADDR_ANY);
	setsockopt(fd, IPPROTO_IP, IP_ADD_MEMBERSHIP, &mreq, sizeof(mreq));

	unsigned char ttl = 255; // what the specification asks for
	setsockopt(fd, IPPROTO_IP, IP_MULTICAST_TTL, &ttl, sizeof(ttl));
	return fd;
}

// A DNS name, written as a run of length-prefixed labels ending in a zero. No
// compression pointers are produced: the packet is small and a reader that
// handles pointers also handles their absence.
static size_t put_name(uint8_t *out, size_t at, size_t max, const char *name) {
	const char *p = name;
	while (*p) {
		const char *dot = strchr(p, '.');
		size_t len = dot ? (size_t)(dot - p) : strlen(p);
		if (len == 0 || len > 63 || at + len + 1 >= max) {
			return at;
		}
		out[at++] = (uint8_t)len;
		memcpy(out + at, p, len);
		at += len;
		p = dot ? dot + 1 : p + len;
	}
	if (at < max) {
		out[at++] = 0;
	}
	return at;
}

static size_t put_u16(uint8_t *out, size_t at, size_t max, uint16_t v) {
	if (at + 2 > max) {
		return at;
	}
	out[at++] = (uint8_t)(v >> 8);
	out[at++] = (uint8_t)(v & 0xff);
	return at;
}

static size_t put_u32be(uint8_t *out, size_t at, size_t max, uint32_t v) {
	if (at + 4 > max) {
		return at;
	}
	out[at++] = (uint8_t)(v >> 24);
	out[at++] = (uint8_t)((v >> 16) & 0xff);
	out[at++] = (uint8_t)((v >> 8) & 0xff);
	out[at++] = (uint8_t)(v & 0xff);
	return at;
}

// The whole answer: PTR for the service type, SRV and TXT for the instance, and
// A for the host. Sent as one packet so a resolver needs no second round trip.
static size_t build_mdns_answer(uint8_t *out, size_t max, const char *instance, const char *host, const char *ip) {
	size_t at = 0;
	at = put_u16(out, at, max, 0);		// id: zero in a response
	at = put_u16(out, at, max, 0x8400); // response, authoritative
	at = put_u16(out, at, max, 0);		// no questions
	at = put_u16(out, at, max, 4);		// four answers
	at = put_u16(out, at, max, 0);
	at = put_u16(out, at, max, 0);

	// PTR: the service type points at this instance.
	at = put_name(out, at, max, SERVICE_TYPE);
	at = put_u16(out, at, max, 12); // PTR
	at = put_u16(out, at, max, 1);	// IN
	at = put_u32be(out, at, max, MDNS_TTL);
	size_t len_at = at;
	at = put_u16(out, at, max, 0);
	size_t start = at;
	at = put_name(out, at, max, instance);
	put_u16(out, len_at, max, (uint16_t)(at - start));

	// SRV: where the instance actually is.
	at = put_name(out, at, max, instance);
	at = put_u16(out, at, max, 33); // SRV
	at = put_u16(out, at, max, 0x8001);
	at = put_u32be(out, at, max, MDNS_TTL);
	len_at = at;
	at = put_u16(out, at, max, 0);
	start = at;
	at = put_u16(out, at, max, 0); // priority
	at = put_u16(out, at, max, 0); // weight
	at = put_u16(out, at, max, SONIXLINK_PORT);
	at = put_name(out, at, max, host);
	put_u16(out, len_at, max, (uint16_t)(at - start));

	// TXT: one key, so the record is never empty.
	at = put_name(out, at, max, instance);
	at = put_u16(out, at, max, 16); // TXT
	at = put_u16(out, at, max, 0x8001);
	at = put_u32be(out, at, max, MDNS_TTL);
	len_at = at;
	at = put_u16(out, at, max, 0);
	start = at;
	{
		const char *txt = "api=1";
		size_t txt_len = strlen(txt);
		if (at + txt_len + 1 < max) {
			out[at++] = (uint8_t)txt_len;
			memcpy(out + at, txt, txt_len);
			at += txt_len;
		}
	}
	put_u16(out, len_at, max, (uint16_t)(at - start));

	// A: the host's address.
	at = put_name(out, at, max, host);
	at = put_u16(out, at, max, 1); // A
	at = put_u16(out, at, max, 0x8001);
	at = put_u32be(out, at, max, MDNS_TTL);
	at = put_u16(out, at, max, 4);
	struct in_addr parsed;
	if (inet_aton(ip, &parsed) && at + 4 <= max) {
		memcpy(out + at, &parsed.s_addr, 4);
		at += 4;
	}
	return at;
}

static void send_mdns(int fd, const char *instance, const char *host, const char *ip) {
	uint8_t packet[512];
	size_t len = build_mdns_answer(packet, sizeof(packet), instance, host, ip);
	if (len == 0) {
		return;
	}
	struct sockaddr_in to;
	memset(&to, 0, sizeof(to));
	to.sin_family = AF_INET;
	to.sin_port = htons(MDNS_PORT);
	to.sin_addr.s_addr = inet_addr(MDNS_ADDR);
	sendto(fd, packet, len, 0, (struct sockaddr *)&to, sizeof(to));
}

// Whether a query packet asks about this service. The question name is walked
// label by label and compared with the service type; a compression pointer in a
// question is not something a querier sends, so meeting one ends the walk.
static bool mdns_asks_for_us(const uint8_t *packet, size_t len) {
	if (len < 12) {
		return false;
	}
	if (packet[2] & 0x80) {
		return false; // a response, not a question
	}
	uint16_t questions = (uint16_t)((packet[4] << 8) | packet[5]);

	size_t at = 12;
	for (uint16_t q = 0; q < questions && at < len; q++) {
		char name[256];
		size_t n = 0;
		while (at < len && packet[at]) {
			size_t label = packet[at];
			if (label & 0xc0) {
				return false;
			}
			at++;
			if (at + label > len || n + label + 2 > sizeof(name)) {
				return false;
			}
			if (n) {
				name[n++] = '.';
			}
			memcpy(name + n, packet + at, label);
			n += label;
			at += label;
		}
		at++; // the zero that ends the name
		name[n] = '\0';
		at += 4; // type and class

		if (strcasecmp(name, SERVICE_TYPE) == 0 || strcasecmp(name, "_services._dns-sd._udp.local") == 0) {
			return true;
		}
	}
	return false;
}

// ---------------------------------------------------------------------------
// The worker
// ---------------------------------------------------------------------------

static void *sonixlink_worker(void *unused) {
	(void)unused;
	thread_be_background("sonixlink");

	int listener = -1, beacon = -1, mdns = -1;
	uint32_t last_beacon = 0, last_mdns = 0;
	char ip[64] = "";
	char instance[192] = "";
	char host[160] = "";

	for (int i = 0; i < MAX_CLIENTS; i++) {
		clients[i].fd = -1;
	}

	for (;;) {
		// Bluetooth links handed over since the last pass get a slot of their
		// own, kept until the link goes quiet.
		int links[PENDING_LINKS];
		int link_count = 0;
		pthread_mutex_lock(&lock);
		link_count = pending_link_count;
		memcpy(links, pending_links, sizeof(int) * (size_t)link_count);
		pending_link_count = 0;
		pthread_mutex_unlock(&lock);
		for (int l = 0; l < link_count; l++) {
			client_t *slot = NULL;
			for (int i = 0; i < MAX_CLIENTS && !slot; i++) {
				if (clients[i].fd < 0) {
					slot = &clients[i];
				}
			}
			if (!slot) {
				close(links[l]);
				continue;
			}
			struct timeval timeout = {.tv_sec = 5, .tv_usec = 0};
			setsockopt(links[l], SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
			slot->fd = links[l];
			slot->persistent = true;
			slot->opened_ms = now_ms();
			pthread_mutex_lock(&lock);
			snprintf(peer_text, sizeof(peer_text), "Bluetooth");
			last_seen_ms = now_ms();
			pthread_mutex_unlock(&lock);
			printf("sonixlink: a phone connected over Bluetooth\n");
		}

		if (!sonixlink_get_enabled() && !niihub_get_enabled()) {
			if (listener >= 0) {
				for (int i = 0; i < MAX_CLIENTS; i++) {
					if (clients[i].fd >= 0) {
						client_close(&clients[i]);
					}
				}
				close(listener);
				listener = -1;
				if (beacon >= 0) {
					close(beacon);
					beacon = -1;
				}
				if (mdns >= 0) {
					close(mdns);
					mdns = -1;
				}
				pthread_mutex_lock(&lock);
				address_text[0] = '\0';
				pthread_mutex_unlock(&lock);
				printf("sonixlink: off\n");
			}
			usleep(300 * 1000);
			continue;
		}

		if (listener < 0) {
			listener = listen_on(SONIXLINK_PORT);
			if (listener < 0) {
				sleep(1);
				continue;
			}
			beacon = open_beacon();
			mdns = open_mdns();
			read_device_name(device_name_text, sizeof(device_name_text));

			// The instance name is what a phone shows in its list. A dot in the
			// device's name would split the label, so it becomes a space.
			char clean[128];
			snprintf(clean, sizeof(clean), "%s", device_name_text);
			for (char *p = clean; *p; p++) {
				if (*p == '.') {
					*p = ' ';
				}
			}
			snprintf(instance, sizeof(instance), "%s.%s", clean, SERVICE_TYPE);
			snprintf(host, sizeof(host), "%s.local", clean);
			printf("sonixlink: listening on port %d as \"%s\"%s\n", SONIXLINK_PORT, device_name_text,
				   mdns >= 0 ? "" : " (without mDNS)");
			last_mdns = 0;
		}

		bool have_ip = local_address(ip, sizeof(ip));
		pthread_mutex_lock(&lock);
		if (have_ip) {
			snprintf(address_text, sizeof(address_text), "%s:%d", ip, SONIXLINK_PORT);
		} else {
			address_text[0] = '\0';
		}
		pthread_mutex_unlock(&lock);

		if (have_ip && beacon >= 0 && (uint32_t)(now_ms() - last_beacon) >= BEACON_MS) {
			last_beacon = now_ms();
			send_beacon(beacon, ip);
		}
		if (have_ip && mdns >= 0 && (uint32_t)(now_ms() - last_mdns) >= MDNS_ANNOUNCE_MS) {
			last_mdns = now_ms();
			send_mdns(mdns, instance, host, ip);
		}

		struct pollfd fds[2 + MAX_CLIENTS];
		int n = 0;
		fds[n].fd = listener;
		fds[n].events = POLLIN;
		n++;
		int mdns_slot = -1;
		if (mdns >= 0) {
			mdns_slot = n;
			fds[n].fd = mdns;
			fds[n].events = POLLIN;
			n++;
		}
		// Which client each descriptor belongs to. Kept explicitly rather than
		// worked out again afterwards: a client accepted further down this same
		// pass would shift a positional guess by one, and every client after it
		// would then be handed somebody else's events.
		int owner[MAX_CLIENTS];
		int watched = 0;
		for (int i = 0; i < MAX_CLIENTS; i++) {
			if (clients[i].fd < 0) {
				continue;
			}
			fds[n].fd = clients[i].fd;
			// A client with something to send is waiting on the socket, not on
			// the phone.
			fds[n].events = (clients[i].out.len > clients[i].sent || clients[i].file) ? POLLOUT : POLLIN;
			owner[watched++] = i;
			n++;
		}
		int first_client = n - watched;
		for (int i = 0; i < n; i++) {
			fds[i].revents = 0;
		}

		int ready = poll(fds, (nfds_t)n, TICK_MS);
		if (ready < 0 && errno != EINTR) {
			sleep(1);
			continue;
		}

		if (ready > 0) {
			if (fds[0].revents & POLLIN) {
				accept_client(listener);
			}
			if (mdns_slot >= 0 && (fds[mdns_slot].revents & POLLIN)) {
				uint8_t packet[1500];
				struct sockaddr_in from;
				socklen_t from_len = sizeof(from);
				ssize_t got = recvfrom(mdns, packet, sizeof(packet), 0, (struct sockaddr *)&from, &from_len);
				if (got > 0 && have_ip && mdns_asks_for_us(packet, (size_t)got)) {
					send_mdns(mdns, instance, host, ip);
				}
			}

			// Only the clients that were actually in the poll set, each with
			// its own events. A client accepted a moment ago is served on the
			// next pass, which is the very next tick.
			for (int w = 0; w < watched; w++) {
				client_t *c = &clients[owner[w]];
				if (c->fd < 0) {
					continue;
				}
				short revents = fds[first_client + w].revents;
				if (revents & (POLLHUP | POLLERR)) {
					client_close(c);
					continue;
				}
				if (revents & POLLIN) {
					pthread_mutex_lock(&lock);
					last_seen_ms = now_ms();
					pthread_mutex_unlock(&lock);
					if (c->persistent) {
						c->opened_ms = now_ms();
					}
					read_client(c);
				} else if (revents & POLLOUT) {
					write_client(c);
				}
			}
		}

		// A connection that arrived and then said nothing holds a slot. Ten
		// seconds is longer than any request of this protocol takes to arrive;
		// a Bluetooth link is given longer, between one request and the next.
		for (int i = 0; i < MAX_CLIENTS; i++) {
			if (clients[i].fd < 0) {
				continue;
			}
			uint32_t idle = now_ms() - clients[i].opened_ms;
			bool busy = clients[i].out.len > clients[i].sent || clients[i].file;
			if (clients[i].persistent ? (!busy && idle > PERSISTENT_IDLE_MS) : idle > 10000) {
				client_close(&clients[i]);
			}
		}
	}

	return NULL;
}

void sonixlink_init(void) {
#ifdef __EMSCRIPTEN__
	enabled = false;
	return;
#endif
	if (worker_running) {
		return;
	}
	for (int i = 0; i < MAX_CLIENTS; i++) {
		clients[i].fd = -1;
	}

	pthread_mutex_lock(&lock);
	enabled = config_get_int("wireless", "sonixlink", 0) != 0;
	nii_enabled = config_get_int("wireless", "nii_hub", 0) != 0;
	enabled_since_ms = (enabled || nii_enabled) ? now_ms() : 0;
	allow_control = config_get_int("wireless", "sonixlink_allow_control", 0) != 0;
	auth_fail_count = 0;
	auth_lockout_until_ms = 0;
	if (nii_enabled && allow_control) {
		generate_auth_code_locked();
	} else {
		auth_code[0] = '\0';
	}
	pthread_mutex_unlock(&lock);
	verbose = config_get_int("wireless", "sonixlink_log", 0) != 0;

	if (pthread_create(&worker, NULL, sonixlink_worker, NULL) != 0) {
		fprintf(stderr, "sonixlink: cannot start the thread\n");
		return;
	}
	pthread_detach(worker);
	worker_running = true;

	sonixlink_bt_init();
}
