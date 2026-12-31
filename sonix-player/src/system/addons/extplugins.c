#include "extplugins.h"
#include "src/system/device/opmode.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

#ifndef __EMSCRIPTEN__
#include <dlfcn.h>
#include <sys/wait.h>
#endif

#include "src/system/core/config.h"
#include "src/system/core/sha256.h"

#define EXTPLUGINS_TMP_DIR "/tmp/sonix-plugins"
#define EXTPLUGINS_SENTINEL ".loading"
#define EXTPLUGINS_DISABLE_FILE ".disable"
#define EXTPLUGINS_MAX_SO_BYTES (4u * 1024u * 1024u)

typedef struct {
	extplugin_entry_t entry;
	void *dl_handle;
	const sonix_plugin_info_t *info;
	char tmp_path[192];
	bool duplicate;
} extplugin_slot_t;

static extplugin_slot_t g_slots[EXTPLUGINS_MAX];
static int g_count = 0;
static const sonix_plugin_host_t *g_host = NULL;

static void trim_inplace(char *s) {
	if (!s) return;
	char *start = s;
	while (*start && isspace((unsigned char)*start)) start++;
	if (start != s) memmove(s, start, strlen(start) + 1);
	size_t len = strlen(s);
	while (len > 0 && isspace((unsigned char)s[len - 1])) {
		s[--len] = '\0';
	}
}

static bool valid_id(const char *id) {
	if (!id || !id[0] || strlen(id) >= 48) return false;
	for (const unsigned char *p = (const unsigned char *)id; *p; p++) {
		if (!isalnum(*p) && *p != '-' && *p != '_') return false;
	}
	return true;
}

static bool parse_manifest(const char *path, extplugin_entry_t *entry, const char *fallback_id) {
	FILE *fp = fopen(path, "r");
	if (!fp) return false;
	memset(entry, 0, sizeof(*entry));
	snprintf(entry->id, sizeof(entry->id), "%s", fallback_id);
	snprintf(entry->name, sizeof(entry->name), "%s", fallback_id);
	snprintf(entry->version, sizeof(entry->version), "1.0.0");
	snprintf(entry->entry_file, sizeof(entry->entry_file), "plugin.so");
	entry->min_abi = SONIX_PLUGIN_ABI_VERSION;
	entry->manifest_lazy = true;

	char line[320];
	while (fgets(line, sizeof(line), fp)) {
		trim_inplace(line);
		if (!line[0] || line[0] == '#' || line[0] == ';' || line[0] == '[') continue;
		char *eq = strchr(line, '=');
		if (!eq) continue;
		*eq = '\0';
		char *k = line;
		char *v = eq + 1;
		trim_inplace(k);
		trim_inplace(v);
		if (strcmp(k, "id") == 0 && valid_id(v)) {
			snprintf(entry->id, sizeof(entry->id), "%s", v);
		} else if (strcmp(k, "name") == 0 && v[0]) {
			snprintf(entry->name, sizeof(entry->name), "%s", v);
		} else if (strcmp(k, "version") == 0 && v[0]) {
			snprintf(entry->version, sizeof(entry->version), "%s", v);
		} else if (strcmp(k, "author") == 0 && v[0]) {
			snprintf(entry->author, sizeof(entry->author), "%s", v);
		} else if (strcmp(k, "description") == 0 && v[0]) {
			snprintf(entry->description, sizeof(entry->description), "%s", v);
		} else if (strcmp(k, "entry") == 0 && v[0]) {
			/* Reject path traversal inside manifest entry name */
			if (!strchr(v, '/') && !strchr(v, '\\') && strcmp(v, "..") != 0) {
				snprintf(entry->entry_file, sizeof(entry->entry_file), "%s", v);
			}
		} else if (strcmp(k, "min_abi") == 0 && v[0]) {
			entry->min_abi = (unsigned int)strtoul(v, NULL, 10);
		} else if (strcmp(k, "lazy") == 0 && v[0]) {
			entry->manifest_lazy = !(strcmp(v, "0") == 0 || strcasecmp(v, "false") == 0 || strcasecmp(v, "no") == 0);
		} else if (strcmp(k, "autostart") == 0 && v[0]) {
			bool want_auto = (strcmp(v, "1") == 0 || strcasecmp(v, "true") == 0 || strcasecmp(v, "yes") == 0);
			entry->manifest_lazy = !want_auto;
		} else if (strcmp(k, "sha256") == 0 && v[0]) {
			size_t vlen = strlen(v);
			bool hex_ok = (vlen == SHA256_HEX_LEN - 1);
			for (size_t i = 0; hex_ok && i < vlen; i++) {
				if (!isxdigit((unsigned char)v[i])) hex_ok = false;
			}
			if (hex_ok) {
				for (size_t i = 0; i < vlen; i++) {
					entry->sha256[i] = (char)tolower((unsigned char)v[i]);
				}
				entry->sha256[vlen] = '\0';
				entry->sha256_invalid = false;
			} else {
				entry->sha256[0] = '\0';
				entry->sha256_invalid = true;
			}
		}
	}
	fclose(fp);
	return valid_id(entry->id);
}

static uint16_t read_le16(const unsigned char *p) {
	return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static uint32_t read_le32(const unsigned char *p) {
	return ((uint32_t)p[0]) |
	       ((uint32_t)p[1] << 8) |
	       ((uint32_t)p[2] << 16) |
	       ((uint32_t)p[3] << 24);
}

static uint64_t read_le64(const unsigned char *p) {
	return (uint64_t)read_le32(p) | ((uint64_t)read_le32(p + 4) << 32);
}

static bool table_in_bounds(uint64_t offset, uint16_t entsize, uint16_t count, uint64_t file_size) {
	if (count == 0) return true;
	if (entsize == 0 || offset == 0 || offset > file_size) return false;
	return (uint64_t)entsize * (uint64_t)count <= (file_size - offset);
}

static bool verify_file_sha256(const char *path, const extplugin_entry_t *e, char *err, size_t err_sz) {
	if (!e) return false;
	if (e->sha256_invalid) {
		snprintf(err, err_sz, "invalid sha256 in plugin.ini");
		return false;
	}
	if (!e->sha256[0]) {
		return true; /* Optional checksum for backwards compatibility */
	}
	FILE *fp = fopen(path, "rb");
	if (!fp) {
		snprintf(err, err_sz, "cannot open .so for checksum");
		return false;
	}
	sha256_ctx ctx;
	sha256_init(&ctx);
	unsigned char buf[4096];
	size_t n;
	while ((n = fread(buf, 1, sizeof(buf), fp)) > 0) {
		sha256_update(&ctx, buf, n);
	}
	bool read_err = ferror(fp) != 0;
	fclose(fp);
	if (read_err) {
		snprintf(err, err_sz, "SHA-256 read error");
		return false;
	}
	char digest[SHA256_HEX_LEN];
	sha256_final_hex(&ctx, digest);
	if (strcmp(digest, e->sha256) != 0) {
		snprintf(err, err_sz, "SHA-256 mismatch (corrupt .so)");
		return false;
	}
	return true;
}

static bool validate_elf_arch(const char *path, char *err, size_t err_sz) {
	struct stat st;
	if (stat(path, &st) != 0 || !S_ISREG(st.st_mode)) {
		snprintf(err, err_sz, "missing .so file");
		return false;
	}
	if (st.st_size < 64) {
		snprintf(err, err_sz, "truncated .so file");
		return false;
	}
	if ((uint64_t)st.st_size > EXTPLUGINS_MAX_SO_BYTES) {
		snprintf(err, err_sz, "plugin binary too large (>4 MB)");
		return false;
	}
	uint64_t fsize = (uint64_t)st.st_size;

	FILE *fp = fopen(path, "rb");
	if (!fp) {
		snprintf(err, err_sz, "missing .so file");
		return false;
	}
	unsigned char ehdr[64];
	size_t got = fread(ehdr, 1, sizeof(ehdr), fp);
	fclose(fp);
	if (got < sizeof(ehdr)) {
		snprintf(err, err_sz, "invalid ELF header");
		return false;
	}
	if (ehdr[0] != 0x7f || ehdr[1] != 'E' || ehdr[2] != 'L' || ehdr[3] != 'F') {
		snprintf(err, err_sz, "not an ELF shared library");
		return false;
	}
	unsigned char ei_class = ehdr[4]; /* 1 = 32-bit, 2 = 64-bit */
	unsigned char ei_data = ehdr[5];  /* 1 = little-endian, 2 = big-endian */
	if (ei_data != 1) {
		snprintf(err, err_sz, "unsupported ELF endianness (%u)", ei_data);
		return false;
	}
	uint16_t e_type = read_le16(ehdr + 16);
	uint16_t e_machine = read_le16(ehdr + 18);
	if (e_type != 3) { /* ET_DYN */
		snprintf(err, err_sz, "ELF is not a shared object (type=%u)", e_type);
		return false;
	}

	uint64_t e_phoff = 0, e_shoff = 0;
	uint16_t e_ehsize = 0, e_phentsize = 0, e_phnum = 0, e_shentsize = 0, e_shnum = 0;
	if (ei_class == 1) {
		e_phoff = read_le32(ehdr + 28);
		e_shoff = read_le32(ehdr + 32);
		e_ehsize = read_le16(ehdr + 40);
		e_phentsize = read_le16(ehdr + 42);
		e_phnum = read_le16(ehdr + 44);
		e_shentsize = read_le16(ehdr + 46);
		e_shnum = read_le16(ehdr + 48);
		if (e_ehsize < 52) {
			snprintf(err, err_sz, "invalid ELF32 header size");
			return false;
		}
	} else if (ei_class == 2) {
		e_phoff = read_le64(ehdr + 32);
		e_shoff = read_le64(ehdr + 40);
		e_ehsize = read_le16(ehdr + 52);
		e_phentsize = read_le16(ehdr + 54);
		e_phnum = read_le16(ehdr + 56);
		e_shentsize = read_le16(ehdr + 58);
		e_shnum = read_le16(ehdr + 60);
		if (e_ehsize < 64) {
			snprintf(err, err_sz, "invalid ELF64 header size");
			return false;
		}
	} else {
		snprintf(err, err_sz, "invalid ELF class (%u)", ei_class);
		return false;
	}

	if (e_phnum == 0 || !table_in_bounds(e_phoff, e_phentsize, e_phnum, fsize)) {
		snprintf(err, err_sz, "corrupt/truncated ELF program headers");
		return false;
	}
	if (e_shoff != 0 && e_shnum != 0 && !table_in_bounds(e_shoff, e_shentsize, e_shnum, fsize)) {
		snprintf(err, err_sz, "corrupt/truncated ELF section headers");
		return false;
	}

#if defined(__mips__)
	if (ei_class != 1 || e_machine != 8) { /* ELFCLASS32, EM_MIPS */
		snprintf(err, err_sz, "expected MIPS32 ELF (got cls=%u mach=%u)", ei_class, e_machine);
		return false;
	}
#elif defined(__x86_64__)
	if (ei_class != 2 || e_machine != 62) { /* ELFCLASS64, EM_X86_64 */
		snprintf(err, err_sz, "expected x86_64 ELF (got cls=%u mach=%u)", ei_class, e_machine);
		return false;
	}
#elif defined(__aarch64__)
	if (ei_class != 2 || e_machine != 183) { /* ELFCLASS64, EM_AARCH64 */
		snprintf(err, err_sz, "expected arm64 ELF (got cls=%u mach=%u)", ei_class, e_machine);
		return false;
	}
#elif defined(__arm__)
	if (ei_class != 1 || e_machine != 40) { /* ELFCLASS32, EM_ARM */
		snprintf(err, err_sz, "expected ARM32 ELF (got cls=%u mach=%u)", ei_class, e_machine);
		return false;
	}
#endif
	(void)e_machine;
	return true;
}

#ifndef __EMSCRIPTEN__
static bool copy_to_tmp(const char *src, const char *dst, char *err, size_t err_sz) {
	if (mkdir(EXTPLUGINS_TMP_DIR, 0755) != 0 && errno != EEXIST) {
		snprintf(err, err_sz, "mkdir tmp failed (%d)", errno);
		return false;
	}
	int in_fd = open(src, O_RDONLY);
	if (in_fd < 0) {
		snprintf(err, err_sz, "cannot open plugin binary");
		return false;
	}
	(void)unlink(dst);
	int out_fd = open(dst, O_WRONLY | O_CREAT | O_TRUNC, 0755);
	if (out_fd < 0) {
		close(in_fd);
		snprintf(err, err_sz, "cannot stage plugin in /tmp");
		return false;
	}
	unsigned char buf[8192];
	ssize_t n;
	size_t total = 0;
	bool ok = true;
	bool too_large = false;
	while ((n = read(in_fd, buf, sizeof(buf))) > 0) {
		if (total + (size_t)n > EXTPLUGINS_MAX_SO_BYTES) {
			too_large = true;
			ok = false;
			break;
		}
		total += (size_t)n;
		ssize_t off = 0;
		while (off < n) {
			ssize_t w = write(out_fd, buf + off, (size_t)(n - off));
			if (w <= 0) {
				ok = false;
				break;
			}
			off += w;
		}
		if (!ok) break;
	}
	if (n < 0) ok = false;
	close(in_fd);
	close(out_fd);
	if (!ok) {
		(void)unlink(dst);
		snprintf(err, err_sz, "%s", too_large ? "plugin binary too large (>4 MB)" : "copy to /tmp failed");
		return false;
	}
	(void)chmod(dst, 0755);
	return true;
}

/* Pre-flight dlopen + symbol + ABI probe in a disposable child process so a
 * corrupt .so or crashing constructor cannot take down sonix_player. */
static bool probe_plugin_fork(const char *tmp_path, char *err, size_t err_sz, bool *crashed) {
	*crashed = false;
	pid_t pid = fork();
	if (pid < 0) {
		/* Under extreme memory pressure fall back to sentinel-guarded load. */
		return true;
	}
	if (pid == 0) {
		alarm(3);
		dlerror();
		void *h = dlopen(tmp_path, RTLD_NOW | RTLD_LOCAL);
		if (!h) _exit(10);
		dlerror();
		sonix_plugin_register_fn reg = (sonix_plugin_register_fn)dlsym(h, SONIX_PLUGIN_ENTRY_SYMBOL);
		if (!reg) {
			dlclose(h);
			_exit(11);
		}
		const sonix_plugin_info_t *info = reg();
		if (!info || info->abi_version != SONIX_PLUGIN_ABI_VERSION) {
			dlclose(h);
			_exit(12);
		}
		dlclose(h);
		_exit(0);
	}
	int status = 0;
	while (waitpid(pid, &status, 0) < 0) {
		if (errno != EINTR) {
			snprintf(err, err_sz, "probe wait failed (%d)", errno);
			return false;
		}
	}
	if (WIFSIGNALED(status)) {
		*crashed = true;
		snprintf(err, err_sz, "plugin crashed in probe (sig %d)", WTERMSIG(status));
		return false;
	}
	if (WIFEXITED(status)) {
		int code = WEXITSTATUS(status);
		if (code == 0) return true;
		if (code == 10) {
			snprintf(err, err_sz, "dlopen failed (corrupt or missing symbol)");
		} else if (code == 11) {
			snprintf(err, err_sz, "missing entry symbol");
		} else if (code == 12) {
			snprintf(err, err_sz, "ABI version mismatch");
		} else {
			snprintf(err, err_sz, "probe failed (code %d)", code);
		}
		return false;
	}
	snprintf(err, err_sz, "probe terminated abnormally");
	return false;
}
#endif

static void sentinel_path(const extplugin_entry_t *e, char *out, size_t out_sz) {
	snprintf(out, out_sz, "%s/%s", e->dir_path, EXTPLUGINS_SENTINEL);
}

static bool write_sentinel(const extplugin_entry_t *e) {
	char path[384];
	sentinel_path(e, path, sizeof(path));
	FILE *fp = fopen(path, "w");
	if (!fp) return false;
	fputs("loading\n", fp);
	fflush(fp);
	int fd = fileno(fp);
	if (fd >= 0) (void)fsync(fd);
	fclose(fp);
	return true;
}

static void clear_sentinel(const extplugin_entry_t *e) {
	char path[384];
	sentinel_path(e, path, sizeof(path));
	(void)unlink(path);
}

static bool sentinel_exists(const extplugin_entry_t *e) {
	char path[384];
	sentinel_path(e, path, sizeof(path));
	struct stat st;
	return stat(path, &st) == 0;
}

static void unload_slot(extplugin_slot_t *slot) {
	if (!slot) return;
#ifndef __EMSCRIPTEN__
	if (slot->info && slot->info->on_deinit) {
		slot->info->on_deinit();
	}
	slot->info = NULL;
	if (slot->dl_handle) {
		dlclose(slot->dl_handle);
		slot->dl_handle = NULL;
	}
	if (slot->tmp_path[0]) {
		(void)unlink(slot->tmp_path);
		slot->tmp_path[0] = '\0';
	}
#endif
	slot->entry.has_open = false;
	if (slot->entry.state == EXTPLUGIN_LOADED) {
		slot->entry.state = EXTPLUGIN_DISABLED;
	}
}

static bool load_slot(extplugin_slot_t *slot, bool skip_sentinel_check) {
	if (!slot) return false;
	extplugin_entry_t *e = &slot->entry;
	e->error[0] = '\0';
	e->has_open = false;

	if (!e->enabled) {
		e->state = EXTPLUGIN_DISABLED;
		return false;
	}
	if (e->min_abi > SONIX_PLUGIN_ABI_VERSION) {
		e->state = EXTPLUGIN_ERROR;
		snprintf(e->error, sizeof(e->error), "ABI mismatch (needs v%u)", e->min_abi);
		return false;
	}

#ifdef __EMSCRIPTEN__
	e->state = EXTPLUGIN_UNSUPPORTED;
	snprintf(e->error, sizeof(e->error), "sd_plugins_wasm_unsupported");
	return false;
#else
	if (!skip_sentinel_check && sentinel_exists(e)) {
		clear_sentinel(e);
		e->enabled = false;
		e->state = EXTPLUGIN_CRASHED;
		snprintf(e->error, sizeof(e->error), "previous load crashed; auto-disabled");
		config_set_bool("extplugins", e->id, false);
		config_save();
		fprintf(stderr, "extplugins: %s crashed on previous load, auto-disabled\n", e->id);
		return false;
	}

	char so_path[400];
	snprintf(so_path, sizeof(so_path), "%s/%s", e->dir_path, e->entry_file);
	if (!validate_elf_arch(so_path, e->error, sizeof(e->error))) {
		e->state = EXTPLUGIN_ERROR;
		return false;
	}

	/* Copy off FAT32/exFAT microSD (often mounted noexec) into /tmp before dlopen. */
	snprintf(slot->tmp_path, sizeof(slot->tmp_path), "%s/%s.so", EXTPLUGINS_TMP_DIR, e->id);
	if (!copy_to_tmp(so_path, slot->tmp_path, e->error, sizeof(e->error))) {
		slot->tmp_path[0] = '\0';
		e->state = EXTPLUGIN_ERROR;
		return false;
	}

	/* Verify optional SHA-256 on the staged /tmp copy (guards both card corruption & read errors). */
	if (!verify_file_sha256(slot->tmp_path, e, e->error, sizeof(e->error))) {
		(void)unlink(slot->tmp_path);
		slot->tmp_path[0] = '\0';
		e->state = EXTPLUGIN_ERROR;
		return false;
	}

	/* Isolated fork() pre-flight probe: catches corrupt .so or crashing constructors
	 * inside a disposable child process without bringing down sonix_player. */
	bool probe_crashed = false;
	if (!probe_plugin_fork(slot->tmp_path, e->error, sizeof(e->error), &probe_crashed)) {
		(void)unlink(slot->tmp_path);
		slot->tmp_path[0] = '\0';
		if (probe_crashed) {
			e->enabled = false;
			e->state = EXTPLUGIN_CRASHED;
			config_set_bool("extplugins", e->id, false);
			config_save();
			fprintf(stderr, "extplugins: %s crashed in pre-flight probe (%s), auto-disabled\n", e->id, e->error);
		} else {
			e->state = EXTPLUGIN_ERROR;
		}
		return false;
	}

	(void)write_sentinel(e);
	dlerror();
	void *handle = dlopen(slot->tmp_path, RTLD_NOW | RTLD_LOCAL);
	if (!handle) {
		const char *msg = dlerror();
		clear_sentinel(e);
		(void)unlink(slot->tmp_path);
		slot->tmp_path[0] = '\0';
		e->state = EXTPLUGIN_ERROR;
		snprintf(e->error, sizeof(e->error), "%s", msg ? msg : "dlopen failed");
		return false;
	}

	dlerror();
	sonix_plugin_register_fn reg = (sonix_plugin_register_fn)dlsym(handle, SONIX_PLUGIN_ENTRY_SYMBOL);
	if (!reg) {
		const char *msg = dlerror();
		dlclose(handle);
		clear_sentinel(e);
		(void)unlink(slot->tmp_path);
		slot->tmp_path[0] = '\0';
		e->state = EXTPLUGIN_ERROR;
		snprintf(e->error, sizeof(e->error), "%s", msg ? msg : "missing entry symbol");
		return false;
	}

	const sonix_plugin_info_t *info = reg();
	if (!info || info->abi_version != SONIX_PLUGIN_ABI_VERSION) {
		dlclose(handle);
		clear_sentinel(e);
		(void)unlink(slot->tmp_path);
		slot->tmp_path[0] = '\0';
		e->state = EXTPLUGIN_ERROR;
		snprintf(e->error, sizeof(e->error), "ABI version mismatch");
		return false;
	}

	if (info->on_init && !info->on_init(g_host)) {
		dlclose(handle);
		clear_sentinel(e);
		(void)unlink(slot->tmp_path);
		slot->tmp_path[0] = '\0';
		e->state = EXTPLUGIN_ERROR;
		snprintf(e->error, sizeof(e->error), "on_init returned false");
		return false;
	}

	clear_sentinel(e);
	slot->dl_handle = handle;
	slot->info = info;
	e->has_open = (info->on_open != NULL);
	e->state = EXTPLUGIN_LOADED;
	fprintf(stderr, "extplugins: loaded %s v%s\n", e->id, e->version);
	return true;
#endif
}

static bool validate_ready_slot(extplugin_slot_t *slot) {
	if (!slot) return false;
	extplugin_entry_t *e = &slot->entry;
	e->error[0] = '\0';
	e->has_open = false;

	if (!e->enabled) {
		e->state = EXTPLUGIN_DISABLED;
		return false;
	}
	if (e->min_abi > SONIX_PLUGIN_ABI_VERSION) {
		e->state = EXTPLUGIN_ERROR;
		snprintf(e->error, sizeof(e->error), "ABI mismatch (needs v%u)", e->min_abi);
		return false;
	}
#ifdef __EMSCRIPTEN__
	e->state = EXTPLUGIN_UNSUPPORTED;
	snprintf(e->error, sizeof(e->error), "sd_plugins_wasm_unsupported");
	return false;
#else
	if (sentinel_exists(e)) {
		clear_sentinel(e);
		e->enabled = false;
		e->state = EXTPLUGIN_CRASHED;
		snprintf(e->error, sizeof(e->error), "previous load/open crashed; auto-disabled");
		config_set_bool("extplugins", e->id, false);
		config_save();
		fprintf(stderr, "extplugins: %s crashed previously (lazy mode), auto-disabled\n", e->id);
		return false;
	}
	char so_path[400];
	snprintf(so_path, sizeof(so_path), "%s/%s", e->dir_path, e->entry_file);
	if (!validate_elf_arch(so_path, e->error, sizeof(e->error))) {
		e->state = EXTPLUGIN_ERROR;
		return false;
	}
	if (!verify_file_sha256(so_path, e, e->error, sizeof(e->error))) {
		e->state = EXTPLUGIN_ERROR;
		return false;
	}
	e->has_open = true;
	e->state = EXTPLUGIN_READY;
	return true;
#endif
}

static void scan_all(void) {
	g_count = 0;
	if (!opmode_allows_extplugins()) {
		return;
	}
	if (!g_host || !g_host->sd_root) return;
	const char *root = g_host->sd_root();
	if (!root || !root[0]) return;

	char plugins_dir[320];
	snprintf(plugins_dir, sizeof(plugins_dir), "%s/Plugins", root);

	/* Emergency bypass: creating <SD>/Plugins/.disable skips all external plugins. */
	char disable_flag[360];
	struct stat dst;
	snprintf(disable_flag, sizeof(disable_flag), "%s/%s", plugins_dir, EXTPLUGINS_DISABLE_FILE);
	if (stat(disable_flag, &dst) == 0) {
		fprintf(stderr, "extplugins: emergency bypass (%s present), skipping all SD plugins\n", disable_flag);
		return;
	}

	DIR *dir = opendir(plugins_dir);
	if (!dir) return;

	struct dirent *de;
	while ((de = readdir(dir)) != NULL && g_count < EXTPLUGINS_MAX) {
		if (de->d_name[0] == '.') continue;
		char sub[384];
		snprintf(sub, sizeof(sub), "%s/%s", plugins_dir, de->d_name);
		struct stat st;
		if (stat(sub, &st) != 0 || !S_ISDIR(st.st_mode)) continue;

		char manifest[420];
		snprintf(manifest, sizeof(manifest), "%s/plugin.ini", sub);
		if (stat(manifest, &st) != 0 || !S_ISREG(st.st_mode)) continue;

		extplugin_slot_t *slot = &g_slots[g_count];
		memset(slot, 0, sizeof(*slot));
		if (!parse_manifest(manifest, &slot->entry, de->d_name)) continue;
		snprintf(slot->entry.dir_path, sizeof(slot->entry.dir_path), "%s", sub);

		/* Reject duplicate plugin IDs so config entries and /tmp/<id>.so never collide. */
		bool dup = false;
		for (int j = 0; j < g_count; j++) {
			if (!g_slots[j].duplicate && strcmp(g_slots[j].entry.id, slot->entry.id) == 0) {
				dup = true;
				break;
			}
		}
		if (dup) {
			slot->duplicate = true;
			slot->entry.enabled = false;
			slot->entry.state = EXTPLUGIN_ERROR;
			snprintf(slot->entry.error, sizeof(slot->entry.error), "duplicate plugin id");
			fprintf(stderr, "extplugins: rejecting duplicate id '%s' in %s\n", slot->entry.id, sub);
			g_count++;
			continue;
		}

		slot->entry.enabled = config_get_bool("extplugins", slot->entry.id, false);
		/* Device setting takes priority and defaults to lazy (autostart=false). */
		slot->entry.autostart = config_get_bool("extplugins_autostart", slot->entry.id, false);
		if (slot->entry.enabled) {
			if (slot->entry.autostart) {
				(void)load_slot(slot, false);
			} else {
				(void)validate_ready_slot(slot);
			}
		} else {
			slot->entry.state = EXTPLUGIN_DISABLED;
		}
		g_count++;
	}
	closedir(dir);
}

void extplugins_init(const sonix_plugin_host_t *host) {
	g_host = host;
	scan_all();
}

void extplugins_shutdown(void) {
	for (int i = 0; i < g_count; i++) {
		unload_slot(&g_slots[i]);
	}
}

void extplugins_rescan(void) {
	extplugins_shutdown();
	scan_all();
}

int extplugins_count(void) {
	return g_count;
}

const extplugin_entry_t *extplugins_at(int index) {
	if (index < 0 || index >= g_count) return NULL;
	return &g_slots[index].entry;
}

bool extplugins_set_enabled(const char *id, bool enabled) {
	if (!id || !id[0]) return false;
	for (int i = 0; i < g_count; i++) {
		if (g_slots[i].duplicate || strcmp(g_slots[i].entry.id, id) != 0) continue;
		g_slots[i].entry.enabled = enabled;
		config_set_bool("extplugins", id, enabled);
		config_save();
		if (enabled) {
			clear_sentinel(&g_slots[i].entry);
			if (g_slots[i].entry.autostart) {
				return load_slot(&g_slots[i], true);
			}
			return validate_ready_slot(&g_slots[i]);
		} else {
			unload_slot(&g_slots[i]);
			g_slots[i].entry.error[0] = '\0';
			g_slots[i].entry.state = EXTPLUGIN_DISABLED;
			return true;
		}
	}
	return false;
}

bool extplugins_set_autostart(const char *id, bool autostart) {
	if (!id || !id[0]) return false;
	for (int i = 0; i < g_count; i++) {
		if (g_slots[i].duplicate || strcmp(g_slots[i].entry.id, id) != 0) continue;
		g_slots[i].entry.autostart = autostart;
		config_set_bool("extplugins_autostart", id, autostart);
		config_save();
		if (autostart && g_slots[i].entry.enabled && g_slots[i].entry.state == EXTPLUGIN_READY) {
			clear_sentinel(&g_slots[i].entry);
			return load_slot(&g_slots[i], true);
		}
		return true;
	}
	return false;
}

bool extplugins_stop(const char *id) {
	if (!id || !id[0]) return false;
	for (int i = 0; i < g_count; i++) {
		if (g_slots[i].duplicate || strcmp(g_slots[i].entry.id, id) != 0) continue;
		if (g_slots[i].entry.state != EXTPLUGIN_LOADED) return false;
		unload_slot(&g_slots[i]);
		g_slots[i].entry.error[0] = '\0';
		if (g_slots[i].entry.enabled) {
			g_slots[i].entry.state = EXTPLUGIN_READY;
			g_slots[i].entry.has_open = true;
		} else {
			g_slots[i].entry.state = EXTPLUGIN_DISABLED;
			g_slots[i].entry.has_open = false;
		}
		fprintf(stderr, "extplugins: stopped %s\n", id);
		return true;
	}
	return false;
}

bool extplugins_open(const char *id) {
	if (!id || !id[0]) return false;
	for (int i = 0; i < g_count; i++) {
		if (g_slots[i].duplicate || strcmp(g_slots[i].entry.id, id) != 0) continue;
#ifndef __EMSCRIPTEN__
		if (g_slots[i].entry.enabled && g_slots[i].entry.state == EXTPLUGIN_READY) {
			if (!load_slot(&g_slots[i], true)) {
				return false;
			}
		}
		if (g_slots[i].entry.state == EXTPLUGIN_LOADED && g_slots[i].info && g_slots[i].info->on_open) {
			(void)write_sentinel(&g_slots[i].entry);
			g_slots[i].info->on_open();
			clear_sentinel(&g_slots[i].entry);
			return true;
		}
#endif
		return false;
	}
	return false;
}
