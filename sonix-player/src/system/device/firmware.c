#include "firmware.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/reboot.h>
#include <sys/stat.h>
#include <unistd.h>

#include "src/system/audio/audio.h"
#include "src/system/audio/usbhostmode.h"
#include "src/system/audio/usbhostprobe.h"
#include "src/system/device/clock.h"
#include "src/system/device/led.h"
#include "src/system/core/config.h"
#include "src/system/streaming/qobuzcache.h"
#include "src/system/streaming/podcastcache.h"
#include "src/system/streaming/jellyfincache.h"
#include "src/system/streaming/soundcloudcache.h"
#include "src/system/streaming/tidalcache.h"
#include "src/system/remote/dlna.h"
#include "src/system/device/power.h"
#include "src/system/device/sysinfo.h"
#include "src/system/device/system.h"


// The card is scanned once and every name compared case-insensitively,
// rather than guessing at spellings: FAT is case-insensitive but exFAT and
// ext4 are not, and a file written by Windows can land as UPDATE.UPT while
// the stock player only ever looks for update.upt. One readdir covers them
// all -- and there is no cheaper way to be right about it.
static bool find_in_dir(const char *root, const char *stem, char *out, size_t out_size) {
	char wanted[80];
	snprintf(wanted, sizeof(wanted), "%s.upt", stem);

	DIR *dir = opendir(root);
	if (!dir) {
		return false;
	}

	bool found = false;
	struct dirent *de;
	while (!found && (de = readdir(dir)) != NULL) {
		if (strcasecmp(de->d_name, wanted) != 0) {
			continue;
		}
		snprintf(out, out_size, "%s/%s", root, de->d_name);

		struct stat st;
		if (stat(out, &st) == 0 && S_ISREG(st.st_mode)) {
			found = true;
		}
	}

	closedir(dir);
	if (!found) {
		out[0] = '\0';
	}
	return found;
}

const char *firmware_update_stem(void) {
	// ONLY the name of THIS model -- deliberately NOT the stock binary's
	// "update.upt" fallback.
	//
	// The recovery kernel does not check what it is given: a .upt built for
	// another HiBy model, dropped on the card under the generic name, would be
	// written to the flash exactly the same way, and the device would not come
	// back. "update.upt" is a name anyone might use for anything; "r3proii.upt"
	// is a claim about which player the file is for.
	//
	// An unrecognised player therefore gets no name at all: a fallback would
	// hand an R1 the R3 Pro II's image. The config key is the way out for
	// anyone who knows what they are doing.
	const char *name = config_get("firmware", "name", "");
	if (name && *name) {
		return name;
	}
	const sysinfo_model_t *model = sysinfo_model();
	if (!model) {
		fprintf(stderr, "firmware: device-name in system-info.json names no player this build knows"
						" ('%s'); no update file will be looked for\n",
				sysinfo_device_name());
		return NULL;
	}
	return model->update_stem;
}

bool firmware_update_file_find(char *out, size_t out_size) {
	if (!out || out_size == 0) {
		return false;
	}
	out[0] = '\0';

	const char *root = storage_sd_root();
	if (!root || !*root) {
		return false;
	}

	const char *name = firmware_update_stem();
	if (!name) {
		return false;
	}
	return find_in_dir(root, name, out, out_size);
}

static bool has_upt_ext(const char *name) {
	if (!name) return false;
	size_t len = strlen(name);
	return len > 4 && strcasecmp(name + len - 4, ".upt") == 0;
}

static void scan_upts_in_dir(const char *dir_path, const char *first_path,
							 char paths[][512], int max_items, int *count) {
	if (!dir_path || !dir_path[0] || *count >= max_items) return;
	DIR *dir = opendir(dir_path);
	if (!dir) return;
	struct dirent *de;
	while ((de = readdir(dir)) != NULL && *count < max_items) {
		if (de->d_name[0] == '.' || !has_upt_ext(de->d_name)) continue;
		char full[512];
		int n = snprintf(full, sizeof(full), "%s/%s", dir_path, de->d_name);
		if (n <= 0 || (size_t)n >= sizeof(full)) continue;
		struct stat st;
		if (stat(full, &st) != 0 || !S_ISREG(st.st_mode)) continue;
		if (first_path && first_path[0] && strcmp(full, first_path) == 0) continue;
		bool dup = false;
		for (int i = 0; i < *count; i++) {
			if (strcmp(paths[i], full) == 0) {
				dup = true;
				break;
			}
		}
		if (!dup) {
			snprintf(paths[*count], 512, "%s", full);
			(*count)++;
		}
	}
	closedir(dir);
}

int firmware_list_sd_upts(char paths[][512], int max_items) {
	if (!paths || max_items <= 0) return 0;
	const char *root = storage_sd_root();
	if (!root || !root[0]) return 0;
	int count = 0;
	char exact[512] = "";
	if (firmware_update_file_find(exact, sizeof(exact)) && exact[0]) {
		snprintf(paths[count++], 512, "%s", exact);
	}
	scan_upts_in_dir(root, exact, paths, max_items, &count);
	char sub[512];
	if (snprintf(sub, sizeof(sub), "%s/Updates", root) < (int)sizeof(sub)) {
		scan_upts_in_dir(sub, exact, paths, max_items, &count);
	}
	if (snprintf(sub, sizeof(sub), "%s/Firmware", root) < (int)sizeof(sub)) {
		scan_upts_in_dir(sub, exact, paths, max_items, &count);
	}
	return count;
}

bool firmware_stage_sd_upt(const char *src_path) {
	if (!src_path || !src_path[0]) return false;
#ifdef HOST_BUILD
	printf("firmware: (host build) would stage %s\n", src_path);
	return true;
#else
	const char *root = storage_sd_root();
	const char *stem = firmware_update_stem();
	if (!root || !root[0] || !stem || !stem[0]) return false;
	char dst[512], part[528], existing[512];
	if (snprintf(dst, sizeof(dst), "%s/%s.upt", root, stem) >= (int)sizeof(dst) ||
		snprintf(part, sizeof(part), "%s.part", dst) >= (int)sizeof(part)) {
		return false;
	}
	if (firmware_update_file_find(existing, sizeof(existing)) && strcmp(existing, src_path) == 0) {
		return true;
	}
	FILE *in = fopen(src_path, "rb");
	if (!in) return false;
	FILE *out = fopen(part, "wb");
	if (!out) {
		fclose(in);
		return false;
	}
	char buf[16384];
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
	if (fflush(out) != 0) ok = false;
	if (fclose(out) != 0) ok = false;
	if (!ok || rename(part, dst) != 0) {
		remove(part);
		return false;
	}
	sync();
	return true;
#endif
}

void firmware_update_start(void) {
#ifdef HOST_BUILD
	printf("firmware: (host build) would arm recovery and reboot\n");
#else
	// Recovery or another firmware may not know how to clear our host
	// override. Never hand control to it while restoration is outstanding, and
	// clear the setting: it describes a port the new firmware will not know it
	// inherited.
	if (!usbhostmode_release(true)) {
		fprintf(stderr, "firmware: USB role could not be restored; update refused\n");
		return;
	}
	printf("firmware: arming recovery\n");

	// The screen fades out the way the power key puts it out, first: what
	// follows holds this thread for seconds, and a frozen page reads as a
	// device that has hung. A dark one reads as a device that is restarting.
	power_screen_off();
	// And the status LED with it, faded out like every other exit path -- without
	// this it stayed lit through the whole recovery reboot.
	led_shutdown();

	// Playback down first: the card is about to be handed to the recovery
	// kernel, and the decoder still has it open.
	audio_stop();

	// The streaming caches (tracks and covers) survive no power cycle, the
	// update's included.
	qobuzcache_clear_on_exit();
	tidalcache_clear_on_exit();
	soundcloudcache_clear_on_exit();
	jellyfincache_clear_on_exit();
	podcastcache_clear_on_exit();
	dlna_clear_on_exit();

	// The clock goes into the RTC on the way out, like every other exit path
	// -- recovery reboots the device a second time when it is done, and the
	// time would otherwise be whatever the RTC last knew.
	clock_shutdown();

	// The recovery kernel reads the update off the card: it finds it clean.
	storage_release_for_shutdown();
	sync();
	sleep(1);

	// Two commands: erase the first block of /dev/mtd5, write "ota:kernel2"
	// into it. That is the whole of the stock firmware's bootmode.sh, and it
	// is what U-Boot reads to decide which kernel to start.
	int rc = system("/usr/bin/bootmode.sh Recovery");
	if (rc != 0) {
		printf("firmware: bootmode.sh Recovery failed (rc=%d)\n", rc);
	}

	sync();
	sleep(1);

	rc = system("reboot");
	(void)rc;

	// Spins here rather than returning, as the stock binary does: with recovery
	// already armed there is nothing sensible left to do, and going back to the
	// settings page would leave the device one power-cycle away from an update
	// the user is no longer expecting.
	sleep(10);
	reboot(RB_AUTOBOOT);
	for (;;) {
		sleep(1);
	}
#endif
}
