#!/bin/bash
#
# TempoTec V3 Blaze (V3_ANALOG_2025) Sonix Player firmware packer.
#
# Combines:
#   - Official TempoTec V3 Blaze v1.3 base (stock kernel kept 100% untouched)
#   - Sonix Player binary compiled for MIPS32r2 / glibc 2.22 (320x480)
#   - Multilingual overlay (13 languages, default EN) from assets/V3_Blaze/
#   - TempoTec V3 Blaze Mod v1.2.2 core fixes:
#       * /usr/lib/libldacdec.so.1 offset 0x3b82: 0x40 -> 0x00 (LDAC fix)
#       * /etc/bluetooth/main.conf: ControllerMode = bredr, FastConnectable = false
#       * /usr/bin/mount_ubifs.sh: mount -o sync -> mount -o noatime
#       * /usr/bin/sonix_player.sh: read_ahead_kb=2048, vfs_cache_pressure=50
#   - Optional Goodix gt9xx_touch.ko multitouch patch (set SONIX_DISABLE_MULTITOUCH=1 to skip)
#
# Usage:
#   ./sonix_v3_blaze_packer.sh [path/to/v3_analog_2025.upt.stock]
#

set -euo pipefail
export COLUMNS=1

RED='\033[1;31m'
GREEN='\033[1;32m'
BLUE='\033[0;34m'
YELLOW='\033[1;33m'
NC='\033[0m'

say()  { echo -e "$@"; }
step() { echo -e "${BLUE}==>${NC} $*"; }
warn() { echo -e "${YELLOW}!!${NC}  $*"; }
die()  { echo -e "${RED}Error:${NC} $*" >&2; exit 1; }

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" >/dev/null 2>&1 && pwd)"

MODEL_NAME="TempoTec V3 Blaze"
MODEL_DIR="V3_Blaze"
EXPECTED_STOCK_SHA256="5aa1bf262e9241737086076eef0f238e54e75ae226fa0c845d126de11ac01e95"
MAX_ROOTFS_BYTES=47185920  # mtd2 = 45 MiB

PLAYER_BIN="$SCRIPT_DIR/sonix_player"
LAUNCH_BIN="$SCRIPT_DIR/sonix_launch"
ASSETS_DIR="$SCRIPT_DIR/assets/$MODEL_DIR"
OUTPUT_UPT="$SCRIPT_DIR/v3_analog_2025.upt"
OUTPUT_MD5="$SCRIPT_DIR/v3_analog_2025_md5.txt"

SOURCE_UPT="${1:-}"
if [ -z "$SOURCE_UPT" ]; then
    for cand in \
        "$SCRIPT_DIR/v3_analog_2025.upt.stock" \
        "$SCRIPT_DIR/../v3_analog_2025.upt.stock" \
        "$SCRIPT_DIR/../../v3_analog_2025.upt.stock"; do
        if [ -f "$cand" ]; then
            SOURCE_UPT="$cand"
            break
        fi
    done
fi

[ -n "$SOURCE_UPT" ] && [ -f "$SOURCE_UPT" ] || die "v3_analog_2025.upt.stock not found. Pass it as argument 1."
[ -f "$PLAYER_BIN" ] || die "sonix_player binary not found in $SCRIPT_DIR"
[ -d "$ASSETS_DIR/usr/resource/sonix" ] || die "Overlay missing at $ASSETS_DIR/usr/resource/sonix"

WORK_DIR="$SCRIPT_DIR/temp_v3"
OTA_DIR="$WORK_DIR/ota_v0"
SQUASH_DIR="$SCRIPT_DIR/squashfs-root-v3"
MERGED_SQUASHFS="$SCRIPT_DIR/rootfs_v3_orig.squashfs"
VERIFY_DIR="$SCRIPT_DIR/temp_v3_verify"

cleanup() {
    rm -rf "$WORK_DIR" "$SQUASH_DIR" "$MERGED_SQUASHFS" "$VERIFY_DIR" 2>/dev/null || true
}
trap cleanup EXIT

STOCK_PLAYER="usr/bin/hiby_player"
STOCK_LAUNCHER="usr/bin/hiby_player.sh"
NEW_LAUNCHER="usr/bin/sonix_player.sh"
INIT_SCRIPT="etc/init.d/S92_03_start_music_player"
SYSTEM_INFO="usr/resource/sonix/components/system-info.json"
STOCK_UI_DIRS=(usr/resource/litegui usr/resource/layout usr/resource/str usr/resource/fonts)

say "${BLUE}######################################################${NC}"
say "${BLUE}###  SONIX PLAYER -- TEMPOTEC V3 BLAZE PACKER     ###${NC}"
say "${BLUE}######################################################${NC}"
say ""

step "Checking required tools"
MISSING=""
for tool in 7z unsquashfs mksquashfs split tar python3 md5sum sha256sum od awk sed; do
    command -v "$tool" >/dev/null 2>&1 || MISSING="$MISSING $tool"
done
ISO_TOOL=""
for tool in xorrisofs genisoimage mkisofs; do
    if command -v "$tool" >/dev/null 2>&1; then
        ISO_TOOL="$tool"
        break
    fi
done
[ -n "$ISO_TOOL" ] || MISSING="$MISSING xorrisofs/genisoimage/mkisofs"
[ -z "$MISSING" ] || die "Missing tools:$MISSING"

step "Checking stock firmware input"
STOCK_SHA="$(sha256sum "$SOURCE_UPT" | awk '{print $1}')"
say "    input:  $SOURCE_UPT"
say "    sha256: $STOCK_SHA"
if [ "$STOCK_SHA" != "$EXPECTED_STOCK_SHA256" ]; then
    warn "SHA-256 differs from official V3 Blaze v1.3 ($EXPECTED_STOCK_SHA256)."
    if [ "${SONIX_ALLOW_OTHER_STOCK:-0}" != "1" ]; then
        die "Refusing unexpected stock image. Set SONIX_ALLOW_OTHER_STOCK=1 to override."
    fi
fi

ELF_HEAD="$(od -An -tx1 -N20 "$PLAYER_BIN" | tr -d ' \n')"
[ "${ELF_HEAD:0:12}" = "7f454c460101" ] && [ "${ELF_HEAD:32:8}" = "02000800" ] || \
    die "sonix_player is not a 32-bit little-endian MIPS ELF binary!"

if [ -f "$LAUNCH_BIN" ]; then
    LELF="$(od -An -tx1 -N20 "$LAUNCH_BIN" | tr -d ' \n')"
    [ "${LELF:0:12}" = "7f454c460101" ] && [ "${LELF:32:8}" = "02000800" ] || \
        die "sonix_launch is not a 32-bit little-endian MIPS ELF binary!"
fi

BUILD_STAMP="${V3_BUILD_VERSION:-2.6.2}"

step "Unpacking stock UPT"
cleanup
mkdir -p "$WORK_DIR"
7z x "$SOURCE_UPT" -o"$WORK_DIR" -y >/dev/null
[ -d "$OTA_DIR" ] && [ -f "$OTA_DIR/ota_update.in" ] || die "Invalid UPT layout (missing ota_v0/ota_update.in)."

# Record stock kernel SHA-256 to guarantee byte-identical retention
ORIG_KERNEL_SHA="$(cat "$OTA_DIR"/xImage.* | sha256sum | awk '{print $1}')"
say "    stock kernel SHA-256: $ORIG_KERNEL_SHA"

( cd "$OTA_DIR" && cat rootfs.squashfs.* ) > "$MERGED_SQUASHFS"
unsquashfs -f -d "$SQUASH_DIR" "$MERGED_SQUASHFS" >/dev/null
rm -f "$MERGED_SQUASHFS"
rm -f "$OTA_DIR/ota_md5_rootfs.squashfs."* "$OTA_DIR/rootfs."*

[ -f "$SQUASH_DIR/$STOCK_LAUNCHER" ] || die "Missing $STOCK_LAUNCHER in stock rootfs."
[ -f "$SQUASH_DIR/$INIT_SCRIPT" ] || die "Missing $INIT_SCRIPT in stock rootfs."

BASE_BUILD="$(python3 "$SCRIPT_DIR/extract_base_build.py" "$SQUASH_DIR/usr/resource/config_2025.json" 2>/dev/null || echo "1.3")"
[ -n "$BASE_BUILD" ] || BASE_BUILD="1.3"
say "    base version: $BASE_BUILD"

# Optional: extract HiBy stock Qobuz & Tidal credentials from hiby_player before removing it.
# Default 0 for clean public open-source builds; set SONIX_EMBED_STOCK_KEYS=1 for personal builds only.
EXTRACTED_KEYS_INI=""
EXTRACTED_KEYS_BIN=""
if [ "${SONIX_EMBED_STOCK_KEYS:-0}" = "1" ]; then
    step "Checking stock Qobuz & Tidal streaming keys"
    EXTRACT_TOOL="$SCRIPT_DIR/../sonix-player/tools/extract_streamkeys.py"
    if [ -f "$EXTRACT_TOOL" ] && [ -f "$SQUASH_DIR/$STOCK_PLAYER" ]; then
        SEAL_KEY=""
        for candidate in "${STREAMKEYS_KEY:-}" "$SCRIPT_DIR/streaming-keys.key" \
                         "$SCRIPT_DIR/../sonix-player/streaming-keys.key"; do
            if [ -n "$candidate" ] && [ -f "$candidate" ]; then
                SEAL_KEY="$candidate"
                break
            fi
        done
        if [ -n "$SEAL_KEY" ]; then
            if python3 "$EXTRACT_TOOL" "$SQUASH_DIR/$STOCK_PLAYER" -o "$WORK_DIR/streaming-keys.ini" \
                --seal --key "$SEAL_KEY" --bin-out "$WORK_DIR/streaming-keys.bin"; then
                EXTRACTED_KEYS_BIN="$WORK_DIR/streaming-keys.bin"
                say "    extracted & sealed streaming-keys.bin from stock hiby_player"
            else
                warn "could not extract/seal stock Qobuz/Tidal keys; continuing without embedded keys."
            fi
        elif python3 "$EXTRACT_TOOL" "$SQUASH_DIR/$STOCK_PLAYER" -o "$WORK_DIR/streaming-keys.ini"; then
            EXTRACTED_KEYS_INI="$WORK_DIR/streaming-keys.ini"
            warn "no streaming-keys.key found: embedding plain streaming-keys.ini (personal build only — set SONIX_EMBED_STOCK_KEYS=0 before publishing!)."
        else
            warn "could not extract stock Qobuz/Tidal keys; continuing without embedded keys."
        fi
    else
        warn "extract_streamkeys.py or stock $STOCK_PLAYER not found; skipping key extraction."
    fi
fi

step "Replacing hiby_player with sonix_player"
rm -f "$SQUASH_DIR/$STOCK_PLAYER"
cp -f "$PLAYER_BIN" "$SQUASH_DIR/usr/bin/sonix_player"
chmod 755 "$SQUASH_DIR/usr/bin/sonix_player"

mv "$SQUASH_DIR/$STOCK_LAUNCHER" "$SQUASH_DIR/$NEW_LAUNCHER"
sed -E 's/hiby_player/sonix_player/g' "$SQUASH_DIR/$NEW_LAUNCHER" > "$SQUASH_DIR/$NEW_LAUNCHER.tmp"
mv "$SQUASH_DIR/$NEW_LAUNCHER.tmp" "$SQUASH_DIR/$NEW_LAUNCHER"
! grep -q "hiby_player" "$SQUASH_DIR/$NEW_LAUNCHER" || die "$NEW_LAUNCHER still references hiby_player"

# Inject V3 Blaze Mod v1.2.2 I/O tuning (guarded paths) into launcher
if ! grep -q "read_ahead_kb" "$SQUASH_DIR/$NEW_LAUNCHER"; then
    python3 - "$SQUASH_DIR/$NEW_LAUNCHER" <<'PY'
import sys, pathlib
p = pathlib.Path(sys.argv[1])
txt = p.read_text(encoding='utf-8')
tuning = (
    "\n# V3 Blaze I/O tuning (balanced for 64 MB RAM to avoid seek OOM spikes)\n"
    "[ -w /sys/block/mmcblk0/queue/read_ahead_kb ] && echo 256 > /sys/block/mmcblk0/queue/read_ahead_kb\n"
    "[ -w /proc/sys/vm/vfs_cache_pressure ] && echo 100 > /proc/sys/vm/vfs_cache_pressure\n\n"
)
needle = "/usr/bin/sonix_player\n"
if needle in txt:
    txt = txt.replace(needle, tuning + needle, 1)
else:
    txt = txt.replace("/usr/bin/sonix_player", tuning + "/usr/bin/sonix_player", 1)
p.write_bytes(txt.replace('\r\n', '\n').encode('utf-8'))
PY
fi

if [ -f "$LAUNCH_BIN" ]; then
    cp -f "$LAUNCH_BIN" "$SQUASH_DIR/usr/bin/sonix_launch"
    chmod 755 "$SQUASH_DIR/usr/bin/sonix_launch"
    if ! grep -q "sonix_launch" "$SQUASH_DIR/$NEW_LAUNCHER"; then
        awk '$0 == "/usr/bin/sonix_player" { print "[ -x /usr/bin/sonix_launch ] && exec /usr/bin/sonix_launch /usr/bin/sonix_player" } { print }' \
            "$SQUASH_DIR/$NEW_LAUNCHER" > "$SQUASH_DIR/$NEW_LAUNCHER.tmp"
        mv "$SQUASH_DIR/$NEW_LAUNCHER.tmp" "$SQUASH_DIR/$NEW_LAUNCHER"
    fi
fi

sed -E 's/hiby_player/sonix_player/g' "$SQUASH_DIR/$INIT_SCRIPT" > "$SQUASH_DIR/$INIT_SCRIPT.tmp"
mv "$SQUASH_DIR/$INIT_SCRIPT.tmp" "$SQUASH_DIR/$INIT_SCRIPT"
! grep -q "hiby_player" "$SQUASH_DIR/$INIT_SCRIPT" || die "$INIT_SCRIPT still references hiby_player"

step "Applying V3 Blaze Mod v1.2.2 core fixes"
# 1. LDAC decoder 1-byte fix: usr/lib/libldacdec.so.1 offset 0x3b82: 0x40 -> 0x00
python3 - "$SQUASH_DIR/usr/lib/libldacdec.so.1" <<'PY'
import sys, pathlib
p = pathlib.Path(sys.argv[1])
assert p.is_file(), f"Missing {p}"
data = bytearray(p.read_bytes())
off = 0x3b82
assert off < len(data), f"Offset 0x{off:x} out of range ({len(data)})"
if data[off] == 0x40:
    data[off] = 0x00
    p.write_bytes(data)
    print(f"    libldacdec.so.1: patched 0x{off:x}: 0x40 -> 0x00")
elif data[off] == 0x00:
    print(f"    libldacdec.so.1: already patched at 0x{off:x}")
else:
    raise SystemExit(f"ERROR: unexpected byte 0x{data[off]:02x} at 0x{off:x} in libldacdec.so.1")
PY

# 2. Bluetooth main.conf airtime fix
python3 - "$SQUASH_DIR/etc/bluetooth/main.conf" <<'PY'
import sys, pathlib
p = pathlib.Path(sys.argv[1])
assert p.is_file(), f"Missing {p}"
txt = p.read_text(encoding='utf-8')
for old, new in [
    ("ControllerMode = dual", "ControllerMode = bredr"),
    ("FastConnectable = true", "FastConnectable = false"),
]:
    if new in txt and old not in txt:
        print(f"    main.conf: already has '{new}'")
    else:
        assert txt.count(old) == 1, f"main.conf: expected '{old}' once, got {txt.count(old)}"
        txt = txt.replace(old, new, 1)
        print(f"    main.conf: '{old}' -> '{new}'")
p.write_bytes(txt.replace('\r\n', '\n').encode('utf-8'))
PY

# 3. UBIFS sync -> noatime fix
python3 - "$SQUASH_DIR/usr/bin/mount_ubifs.sh" <<'PY'
import sys, pathlib
p = pathlib.Path(sys.argv[1])
assert p.is_file(), f"Missing {p}"
txt = p.read_text(encoding='utf-8')
old = "mount -o sync -t ubifs /dev/${ubi_name}_0 $mount_path"
new = "mount -o noatime -t ubifs /dev/${ubi_name}_0 $mount_path"
if new in txt and old not in txt:
    print("    mount_ubifs.sh: already uses noatime")
else:
    assert txt.count(old) == 1, f"mount_ubifs.sh: expected exact sync line once, got {txt.count(old)}"
    txt = txt.replace(old, new, 1)
    p.write_bytes(txt.replace('\r\n', '\n').encode('utf-8'))
    print("    mount_ubifs.sh: sync -> noatime")
PY

step "Copying overlay ($MODEL_DIR)"
( cd "$ASSETS_DIR" && tar cf - . ) | ( cd "$SQUASH_DIR" && tar xf - )

# Expose webcgi hidden-file listing endpoint if thttpd cgi-bin exists
if [ -d "$SQUASH_DIR/usr/www/cgi-bin" ]; then
    ln -sf /usr/bin/sonix_player "$SQUASH_DIR/usr/www/cgi-bin/sonix-list"
    say "    linked /usr/www/cgi-bin/sonix-list -> /usr/bin/sonix_player"
fi

step "Removing stock HiBy UI resources"
for dir in "${STOCK_UI_DIRS[@]}"; do
    rm -rf "$SQUASH_DIR/$dir"
done

# Install extracted streaming keys AFTER overlay copy so assets cannot overwrite them.
COMPONENTS_DIR="$SQUASH_DIR/usr/resource/sonix/components"
if [ -n "$EXTRACTED_KEYS_BIN" ] && [ -f "$EXTRACTED_KEYS_BIN" ]; then
    mkdir -p "$COMPONENTS_DIR"
    cp -f "$EXTRACTED_KEYS_BIN" "$COMPONENTS_DIR/streaming-keys.bin"
    chmod 644 "$COMPONENTS_DIR/streaming-keys.bin"
    say "    installed streaming-keys.bin into rootfs"
elif [ -n "$EXTRACTED_KEYS_INI" ] && [ -f "$EXTRACTED_KEYS_INI" ]; then
    mkdir -p "$COMPONENTS_DIR"
    cp -f "$EXTRACTED_KEYS_INI" "$COMPONENTS_DIR/streaming-keys.ini"
    chmod 644 "$COMPONENTS_DIR/streaming-keys.ini"
    say "    installed streaming-keys.ini into rootfs"
fi

step "Disabling stock SGM31324 LED driver (Sonix drives it directly)"
if [ -e "$SQUASH_DIR/module_driver/leds_sgm31324_add.sh" ]; then
    printf '#!/bin/sh\n# Disabled: Sonix Player drives SGM31324 directly.\nexit 0\n' > "$SQUASH_DIR/module_driver/leds_sgm31324_add.sh"
    chmod 755 "$SQUASH_DIR/module_driver/leds_sgm31324_add.sh"
fi
rm -f "$SQUASH_DIR/module_driver/leds_sgm31324_add.ko"

step "Checking Goodix gt9xx_touch.ko multitouch patch"
if [ "${SONIX_DISABLE_MULTITOUCH:-0}" = "1" ]; then
    say "    skipped (SONIX_DISABLE_MULTITOUCH=1)"
elif [ -f "$SQUASH_DIR/module_driver/gt9xx_touch.ko" ]; then
    MT_TOOL="$SCRIPT_DIR/../sonix-player/tools/gt9xx_multitouch_patch.py"
    if [ -f "$MT_TOOL" ]; then
        MT_RC=0
        python3 "$MT_TOOL" "$SQUASH_DIR/module_driver" || MT_RC=$?
        rm -f "$SQUASH_DIR/module_driver/"*.orig
        if [ "$MT_RC" != "0" ]; then
            warn "gt9xx multitouch patch did not apply cleanly (rc=$MT_RC); keeping stock 1-finger driver."
        fi
    fi
fi

step "Ensuring boot scripts are executable"
for rel in "$NEW_LAUNCHER" "$INIT_SCRIPT" etc/init.d/S80_bt_init usr/bin/bluealsa usr/bin/shairport_on.sh usr/bin/mount_ubifs.sh; do
    [ -f "$SQUASH_DIR/$rel" ] && chmod 755 "$SQUASH_DIR/$rel"
done
[ -x "$SQUASH_DIR/$NEW_LAUNCHER" ] && [ -x "$SQUASH_DIR/$INIT_SCRIPT" ] || \
    die "Launcher or init script is not executable!"

step "Stamping system-info.json"
python3 - "$SQUASH_DIR/$SYSTEM_INFO" "$MODEL_NAME" "$BUILD_STAMP" "$BASE_BUILD" <<'PY'
import json, sys, pathlib
p = pathlib.Path(sys.argv[1])
model, stamp, base = sys.argv[2], sys.argv[3], sys.argv[4]
data = json.loads(p.read_text(encoding='utf-8'))
assert data.get("device-name") == model, f"Unexpected device-name: {data.get('device-name')}"
data["OS_version"] = "V3 Blade Nii 2.6.2"
data["build_version"] = stamp
data["base_build_version"] = base
p.write_bytes((json.dumps(data, indent=4, ensure_ascii=False) + "\n").encode('utf-8'))
print(f"    device-name={model} build_version={stamp} base={base}")
PY

step "Patching S11jpeg_display_shell for custom boot logos"
BOOT_SCRIPT="$SQUASH_DIR/etc/init.d/S11jpeg_display_shell"
if [ -f "$BOOT_SCRIPT" ] && ! grep -q "sonix boot screen choice" "$BOOT_SCRIPT"; then
    python3 - "$BOOT_SCRIPT" <<'PY'
import sys, pathlib
p = pathlib.Path(sys.argv[1])
txt = p.read_text(encoding='utf-8')
anchor = 'theme=$(nanddump'
block = '''# --- sonix boot screen choice (added by the firmware packer) ---
boot_raw=$(nanddump -q -s 0x20000 -l 24 /dev/mtd5 -a 2>/dev/null)
boot_sel=${boot_raw#* }
boot_sel=${boot_sel%% *}
boot_light=${boot_raw##*light:}
boot_light=${boot_light%%[!0-9]*}
case "$boot_light" in ''|*[!0-9]*) boot_light= ;; esac
[ -n "$boot_light" ] && [ "$boot_light" -gt 100 ] && boot_light=100
sonix_boot_light() {
    [ -n "$boot_light" ] || return 0
    sonix_bl_node=/sys/class/backlight/backlight_pwm0/brightness
    [ -w "$sonix_bl_node" ] || return 0
    sonix_bl_max=$(cat "${sonix_bl_node%/brightness}/max_brightness" 2>/dev/null)
    case "$sonix_bl_max" in ''|*[!0-9]*) sonix_bl_max=101 ;; esac
    [ "$sonix_bl_max" -gt 1 ] || sonix_bl_max=2
    sonix_bl_lim=$(( sonix_bl_max - 1 ))
    sonix_bl_val=$(( sonix_bl_lim * boot_light / 100 ))
    [ "$sonix_bl_val" -lt 1 ] && sonix_bl_val=1
    printf '%s' "$sonix_bl_val" > "$sonix_bl_node" 2>/dev/null
}
trap 'sonix_boot_light' EXIT
echo "sel=$boot_sel light=$boot_light raw=$boot_raw" > /tmp/.bootlogo_trace 2>/dev/null
if [ "$boot_sel" = "logo:2" ] && [ -f /etc/logo_space.jpeg ]; then
    cmd_jpeg_display /etc/logo_space.jpeg && { echo "drawn=space" >> /tmp/.bootlogo_trace; boot_drawn=1; cmd_jpeg_display() { :; }; }
fi
if [ "$boot_sel" = "logo:3" ] && [ -f /etc/logo_travelling.jpeg ]; then
    cmd_jpeg_display /etc/logo_travelling.jpeg && { echo "drawn=travelling" >> /tmp/.bootlogo_trace; boot_drawn=1; cmd_jpeg_display() { :; }; }
fi
if [ "$boot_sel" = "logo:4" ]; then
    w=0; while [ $w -lt 60 ] && [ ! -f /usr/data/bootlogo_custom.jpeg ]; do w=$((w+1)); sleep 0.1; done
    if [ -f /usr/data/bootlogo_custom.jpeg ]; then
        cmd_jpeg_display /usr/data/bootlogo_custom.jpeg && { echo "drawn=custom" >> /tmp/.bootlogo_trace; boot_drawn=1; cmd_jpeg_display() { :; }; }
    else
        echo "drawn=custom-missing" >> /tmp/.bootlogo_trace 2>/dev/null
    fi
fi
[ -n "$boot_drawn" ] || echo "drawn=stock-chain" >> /tmp/.bootlogo_trace 2>/dev/null
# --- end sonix boot screen choice ---
'''
if anchor in txt:
    txt = txt.replace(anchor, block + '    ' + anchor, 1)
    p.write_bytes(txt.replace('\r\n', '\n').encode('utf-8'))
    print("    S11jpeg_display_shell: custom boot logo hook installed")
PY
    chmod 755 "$BOOT_SCRIPT"
fi

step "Packing SquashFS 4.0 LZO (matching V3 Blaze parameters)"
find "$SQUASH_DIR" -name '.DS_Store' -o -name '._*' -o -name '*.packer.tmp' | xargs -r rm -f
ROOTFS_NEW="$OTA_DIR/rootfs.squashfs"
MKSQ_HELP="$(mksquashfs -help 2>&1 || true)"
MKSQ_COMP_OPTS=()
printf '%s\n' "$MKSQ_HELP" | grep -Eq '(^|[[:space:]])-Xalgorithm([[:space:]]|$)' && \
    MKSQ_COMP_OPTS+=(-Xalgorithm lzo1x_999 -Xcompression-level 8)
MKSQ_EXTRA=()
printf '%s\n' "$MKSQ_HELP" | grep -Eq '(^|[[:space:]])-exports([[:space:]]|$)' && \
    MKSQ_EXTRA+=(-exports)
printf '%s\n' "$MKSQ_HELP" | grep -Eq '(^|[[:space:]])-no-tailends([[:space:]]|$)' && \
    MKSQ_EXTRA+=(-no-tailends)
mksquashfs "$SQUASH_DIR" "$ROOTFS_NEW" \
    -comp lzo ${MKSQ_COMP_OPTS[@]+"${MKSQ_COMP_OPTS[@]}"} \
    -b 131072 ${MKSQ_EXTRA[@]+"${MKSQ_EXTRA[@]}"} -all-root -noappend >/dev/null

SIZE="$(stat -c%s "$ROOTFS_NEW")"
ROOTFS_MD5="$(md5sum "$ROOTFS_NEW" | awk '{print $1}')"
say "    rootfs.squashfs: $SIZE bytes (max $MAX_ROOTFS_BYTES), md5 $ROOTFS_MD5"
[ "$SIZE" -le "$MAX_ROOTFS_BYTES" ] || die "rootfs exceeds mtd2 45 MiB partition limit!"

step "Updating ota_update.in and building MD5 chunk chain"
UPDATE_IN="$OTA_DIR/ota_update.in"
awk -v size="$SIZE" -v md5="$ROOTFS_MD5" '
    {
        line = $0
        cr = sub(/\r$/, "", line) ? "\r" : ""
        eq = index(line, "=")
        key = eq ? substr(line, 1, eq - 1) : line
        if (key == "img_name") rootfs = (substr(line, eq + 1) == "rootfs.squashfs")
        if (rootfs && key == "img_size") { print "img_size=" size cr; sizes++; next }
        if (rootfs && key == "img_md5") { print "img_md5=" md5 cr; sums++; next }
        print
    }
    END { if (sizes != 1 || sums != 1) exit 3 }
' "$UPDATE_IN" > "$UPDATE_IN.tmp" || die "Failed to update ota_update.in"
mv "$UPDATE_IN.tmp" "$UPDATE_IN"

split -b 524288 -a 4 "$ROOTFS_NEW" "$OTA_DIR/temp_chunk_"
rm -f "$ROOTFS_NEW"

MD5_FILE="$OTA_DIR/ota_md5_rootfs.squashfs.$ROOTFS_MD5"
: > "$MD5_FILE"
count=0
CURRENT_SUM="$ROOTFS_MD5"
for f in "$OTA_DIR/temp_chunk_"*; do
    [ -e "$f" ] || continue
    suffix="$(printf "%04d" "$count")"
    NEW_NAME="$OTA_DIR/rootfs.squashfs.$suffix.$CURRENT_SUM"
    mv "$f" "$NEW_NAME"
    CURRENT_SUM="$(md5sum "$NEW_NAME" | awk '{print $1}')"
    echo "$CURRENT_SUM" >> "$MD5_FILE"
    count=$((count + 1))
done
say "    $count chunks written"

step "Writing $(basename "$OUTPUT_UPT")"
rm -f "$OUTPUT_UPT"
"$ISO_TOOL" -o "$OUTPUT_UPT" -J -r "$WORK_DIR" >/dev/null 2>&1
[ -f "$OUTPUT_UPT" ] || die "Failed to create ISO/UPT image."

UPT_MD5="$(md5sum "$OUTPUT_UPT" | awk '{print $1}')"
UPT_SHA256="$(sha256sum "$OUTPUT_UPT" | awk '{print $1}')"
printf '%s  v3_analog_2025.upt\n' "$UPT_MD5" > "$OUTPUT_MD5"

step "Post-pack self-verification"
mkdir -p "$VERIFY_DIR"
7z x "$OUTPUT_UPT" -o"$VERIFY_DIR/iso" -y >/dev/null
NEW_KERNEL_SHA="$(cat "$VERIFY_DIR/iso/ota_v0"/xImage.* | sha256sum | awk '{print $1}')"
[ "$NEW_KERNEL_SHA" = "$ORIG_KERNEL_SHA" ] || die "Kernel SHA-256 mismatch after repack!"
( cd "$VERIFY_DIR/iso/ota_v0" && cat rootfs.squashfs.* ) | md5sum | awk '{print $1}' | grep -qx "$ROOTFS_MD5" || \
    die "Re-joined rootfs MD5 mismatch!"

say ""
say "${GREEN}######################################################${NC}"
say "${GREEN}###  DONE: TempoTec V3 Blaze firmware ready!      ###${NC}"
say "${GREEN}######################################################${NC}"
say "  Output: $OUTPUT_UPT ($(stat -c%s "$OUTPUT_UPT") bytes)"
say "  MD5:    $UPT_MD5"
say "  SHA256: $UPT_SHA256"
say "  Kernel: $NEW_KERNEL_SHA (100% stock v1.3 untouched)"
say ""
