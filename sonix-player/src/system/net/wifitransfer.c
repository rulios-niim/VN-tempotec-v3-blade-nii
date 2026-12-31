#define _GNU_SOURCE
#include "wifitransfer.h"

#ifdef HOST_BUILD
bool wifitransfer_available(void) { return false; }
wifitransfer_result_t wifitransfer_start(uint32_t accent_rgb) {
	(void)accent_rgb;
	return WIFITRANSFER_START_FAILED;
}
bool wifitransfer_get_enabled(void) { return false; }
bool wifitransfer_running(void) { return false; }
bool wifitransfer_take_upload_complete(void) { return false; }
bool wifitransfer_get_info(wifitransfer_info_t *out) { (void)out; return false; }
void wifitransfer_release_card(void) {}
#else
#include <limits.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "mdns.h"
#include "transferhttp.h"
#include "webpage.h"
#include "wifi.h"
#include "src/system/core/lang.h"
#include "src/system/core/respath.h"
#include "src/system/device/system.h"

#define WT_NAME "sonix-transfer"
#ifndef WT_PORT
#define WT_PORT 80
#endif
#define WT_FALLBACK_PORT 4399
#define ACCENT_TOKEN "#3584e4"
#define ACCENT_PRESSED_TOKEN "#2b6fc4"

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static transfer_http_t *server;
static wifitransfer_info_t info;
static char *page;
static atomic_bool enabled;

// Render once per session, in RAM: the embedded page already contains its
// scripts, icons and styles, and no firmware web tree is needed on disk.
static bool write_text(FILE *out, const char *p, bool js) {
	for (; *p; p++) {
		const char *escaped = NULL;
		switch (*p) {
		case '&': if (!js) escaped = "&amp;"; break;
		case '<': escaped = js ? "\\u003c" : "&lt;"; break;
		case '>': if (!js) escaped = "&gt;"; break;
		case '\'': escaped = js ? "\\'" : "&#39;"; break;
		case '"': escaped = js ? "\\\"" : "&quot;"; break;
		case '\\': escaped = js ? "\\\\" : "&#92;"; break;
		case '\n': escaped = js ? "\\n" : "&#10;"; break;
		case '\r': escaped = js ? "\\r" : "&#13;"; break;
		default: break;
		}
		if ((escaped ? fputs(escaped, out) : fputc((unsigned char)*p, out)) == EOF) return false;
	}
	return true;
}

#define WT_SD_PAGE_MAX (512 * 1024)

static bool render(FILE *out, const char *tmpl, uint32_t rgb) {
	uint32_t r = ((rgb >> 16) & 255) * 4 / 5;
	uint32_t g = ((rgb >> 8) & 255) * 4 / 5;
	uint32_t b = (rgb & 255) * 4 / 5;
	char accent[8], pressed[8];
	snprintf(accent, sizeof(accent), "#%06x", (unsigned)(rgb & 0xffffff));
	snprintf(pressed, sizeof(pressed), "#%06x", (unsigned)((r << 16) | (g << 8) | b));
	const char *p = tmpl ? tmpl : WIFITRANSFER_PAGE, *run = p;
	while (*p) {
		size_t consumed = 0;
		bool js = false;
		const char *text = NULL;
		char key[256];
		if (p[0] == '{' && p[1] == '{') {
			const char *end = strstr(p + 2, "}}");
			if (end && (size_t)(end - (p + 2)) < sizeof(key)) {
				size_t len = (size_t)(end - (p + 2));
				memcpy(key, p + 2, len);
				key[len] = '\0';
				js = strncmp(key, "js|", 3) == 0;
				text = tr(key + (js ? 3 : 0));
				consumed = len + 4;
			}
		} else if (*p == '#') {
			if (!strncmp(p, ACCENT_TOKEN, 7)) text = accent;
			else if (!strncmp(p, ACCENT_PRESSED_TOKEN, 7)) text = pressed;
			if (text) consumed = 7;
		}
		if (!consumed) { p++; continue; }
		if (fwrite(run, 1, (size_t)(p - run), out) != (size_t)(p - run) || !write_text(out, text, js)) return false;
		p += consumed;
		run = p;
	}
	return fwrite(run, 1, (size_t)(p - run), out) == (size_t)(p - run);
}

static bool write_sd_template_file(const char *dst) {
	const char *rom_path = SONIX_RESOURCE_DIR "/wifitransfer_web/index.html";
	FILE *in = fopen(rom_path, "rb");
	FILE *out = fopen(dst, "wb");
	if (!out) {
		if (in) fclose(in);
		return false;
	}
	bool ok = true;
	if (in) {
		char buf[4096];
		size_t n;
		while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
			if (fwrite(buf, 1, n, out) != n) { ok = false; break; }
		}
		if (ferror(in)) ok = false;
		fclose(in);
	} else {
		size_t len = strlen(WIFITRANSFER_PAGE);
		if (fwrite(WIFITRANSFER_PAGE, 1, len, out) != len) ok = false;
	}
	if (fclose(out) != 0) ok = false;
	if (!ok) remove(dst);
	return ok;
}

static char *read_template_file(const char *file_path, size_t min_size, size_t max_size) {
	if (!file_path || !file_path[0]) return NULL;
	struct stat st;
	if (stat(file_path, &st) != 0 || !S_ISREG(st.st_mode) ||
		st.st_size <= 0 || (size_t)st.st_size < min_size || (size_t)st.st_size > max_size) {
		return NULL;
	}
	FILE *f = fopen(file_path, "rb");
	if (!f) return NULL;
	char *buf = malloc((size_t)st.st_size + 1);
	if (!buf) {
		fclose(f);
		return NULL;
	}
	size_t got = fread(buf, 1, (size_t)st.st_size, f);
	fclose(f);
	if (got != (size_t)st.st_size) {
		free(buf);
		return NULL;
	}
	buf[got] = '\0';
	return buf;
}

// Auto-export the customizable template to /WifiTransfer/index.html once per
// version marker, and load it if present (falling back to the ROM template,
// then the built-in compiled page).
static char *export_and_load_sd_page(const char *root) {
	const char *rom_path = SONIX_RESOURCE_DIR "/wifitransfer_web/index.html";
	if (root && root[0]) {
		char dir[PATH_MAX], page_path[PATH_MAX], marker[PATH_MAX];
		if (snprintf(dir, sizeof(dir), "%s/WifiTransfer", root) < (int)sizeof(dir) &&
			snprintf(page_path, sizeof(page_path), "%s/index.html", dir) < (int)sizeof(page_path) &&
			snprintf(marker, sizeof(marker), "%s/.wifitransfer_web_v2", dir) < (int)sizeof(marker)) {
			mkdir(dir, 0755);
			if (access(marker, F_OK) != 0) {
				if (write_sd_template_file(page_path)) {
					FILE *mf = fopen(marker, "wb");
					if (mf) {
						fputs("ok\n", mf);
						fclose(mf);
					}
				}
			}
			char *sd_buf = read_template_file(page_path, 512, WT_SD_PAGE_MAX);
			if (sd_buf) return sd_buf;
		}
	}
	return read_template_file(rom_path, 512, WT_SD_PAGE_MAX);
}

static void format_url(char out[WIFITRANSFER_URL_SIZE], const char *name, uint16_t port) {
	if (port == 80) snprintf(out, WIFITRANSFER_URL_SIZE, "http://%s", name);
	else snprintf(out, WIFITRANSFER_URL_SIZE, "http://%s:%u", name, (unsigned)port);
}

bool wifitransfer_available(void) { return true; }
// Keep the power and playback guards active until the card has been released.
bool wifitransfer_get_enabled(void) { return atomic_load(&enabled); }
bool wifitransfer_running(void) { return wifitransfer_get_enabled(); }

bool wifitransfer_get_info(wifitransfer_info_t *out) {
	pthread_mutex_lock(&lock);
	bool live = transfer_http_running(server);
	if (live) *out = info;
	pthread_mutex_unlock(&lock);
	return live;
}

bool wifitransfer_take_upload_complete(void) {
	pthread_mutex_lock(&lock);
	bool complete = transfer_http_take_upload_complete(server);
	pthread_mutex_unlock(&lock);
	return complete;
}

static void stop_locked(void) {
	if (!server) return;
	transfer_http_stop(server);
	server = NULL;
	mdns_stop();
	free(page);
	page = NULL;
	memset(&info, 0, sizeof(info));
	atomic_store(&enabled, false);
}

wifitransfer_result_t wifitransfer_start(uint32_t rgb) {
	wifi_status_t status;
	wifi_get_status(&status);
	char ip[sizeof(info.ip)];
	if (status.state == WIFI_STATE_OFF || !wifi_interface_address(ip, sizeof(ip))) return WIFITRANSFER_NO_WIFI;

	// The storage lock spans opening the card, loading any custom SD template,
	// and publishing the server. USB and hotplug can never miss a start while
	// trying to release the card. Lock order here and on removal is storage,
	// then transfer.
	int card = storage_card_file_job_begin(false);
	if (card < 0) {
		return WIFITRANSFER_NO_CARD;
	}

	char *sd_tmpl = export_and_load_sd_page(storage_sd_root());
	char *html = NULL;
	size_t size = 0;
	FILE *out = open_memstream(&html, &size);
	if (!out) {
		free(sd_tmpl);
		close(card);
		storage_card_file_job_end();
		return WIFITRANSFER_START_FAILED;
	}
	bool rendered = render(out, sd_tmpl, rgb);
	free(sd_tmpl);
	if (fclose(out) != 0 || !rendered) {
		free(html);
		close(card);
		storage_card_file_job_end();
		return WIFITRANSFER_START_FAILED;
	}
	pthread_mutex_lock(&lock);
	if (!server) {
		server = transfer_http_start(card, ip, WT_PORT, WT_NAME ".local", html, size);
		if (!server) server = transfer_http_start(card, ip, WT_FALLBACK_PORT, WT_NAME ".local", html, size);
		if (server) {
			page = html;
			html = NULL;
			uint16_t port = transfer_http_port(server);
			format_url(info.address, ip, port);
			snprintf(info.ip, sizeof(info.ip), "%s", ip);
			snprintf(info.code, sizeof(info.code), "%s", transfer_http_code(server));
			if (mdns_start(WT_NAME, ip)) format_url(info.name, WT_NAME ".local", port);
			atomic_store(&enabled, true);
			printf("wifitransfer: listening at %s\n", info.address);
		}
	}
	bool live = transfer_http_running(server);
	if (!live) stop_locked();
	close(card);
	pthread_mutex_unlock(&lock);
	storage_card_file_job_end();
	free(html);
	return live ? WIFITRANSFER_OK : WIFITRANSFER_START_FAILED;
}

void wifitransfer_release_card(void) {
	pthread_mutex_lock(&lock);
	stop_locked();
	pthread_mutex_unlock(&lock);
}
#endif /* HOST_BUILD */
