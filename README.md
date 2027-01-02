<div align="center">

<img src="docs/assets/v3-blade-nii-logo.png" alt="V3 Blade Nii" width="420" />

# V3 Blade Nii 2.6.2

**Custom Open-Source Firmware exclusively for TempoTec V3 Blaze**  
*(3.2" `320×480` LCD · Dual AK4493SEQ · Ingenic X1600E MIPS32r2 · 64 MB RAM)*

[![Version](https://img.shields.io/badge/version-2.6.2-ffb000?style=flat-square)](https://github.com/rulios-niim/VN-tempotec-v3-blade-nii/releases)
[![Device](https://img.shields.io/badge/ONLY%20FOR-TempoTec%20V3%20Blaze-ef4444?style=flat-square)](https://www.tempotec.net/products/tempotec-v3-blaze)
[![UI](https://img.shields.io/badge/UI-LVGL%209.6-3584e4?style=flat-square)](https://lvgl.io/)
[![License](https://img.shields.io/badge/license-GPL--3.0-22c55e?style=flat-square)](LICENSE)

**🌐 English** · **[🇻🇳 Xem bản Tiếng Việt bên dưới ↓](#tieng-viet)**

[Warnings & Disclaimer](#en-warnings) · [Showcase](#en-showcase) · [New in this fork](#new-in-this-fork) · [Shared with Upstream](#en-shared) · [Stock Firmware](#en-stock) · [Install & OTA](#en-install) · [Build on Ubuntu](#en-build) · [Usage Guides](#en-guides) · [Plugin SDK](sdk/sonix-plugin-sdk/PLUGIN_SDK_GUIDE.md) · [Credits](#en-credits)

</div>

---

> **Tiếng Việt bên dưới:** **V3 Blade Nii 2.6.2** là bản firmware mã nguồn mở (GPL-3.0) phát triển từ [Sonix Player](https://github.com/Jepl4r/sonix-player), xây dựng và kiểm thử **DUY NHẤT cho TempoTec V3 Blaze (`V3_ANALOG_2025`, `320×480`, Dual AK4493SEQ)**. Tuyệt đối **KHÔNG** cài lên TempoTec V1, V3 thường hoặc máy khác. Không kèm sẵn file firmware gốc `.upt` hay khóa Tidal/Qobuz. **[Đọc bản Tiếng Việt đầy đủ bên dưới ↓](#tieng-viet)**

---

<a id="en-warnings"></a>

## ⚠️ Important Warnings & Disclaimer

> [!CAUTION]
> **BUILT, TESTED, AND SUPPORTED EXCLUSIVELY FOR `TempoTec V3 Blaze` (`V3_ANALOG_2025`)**  
> **DO NOT** flash this firmware onto TempoTec V1, the standard TempoTec V3, or any other DAP model — doing so may permanently brick your device.

> [!WARNING]
> **Disclaimer:**
> - This is a **personal custom firmware mod**, shared openly for the community to explore and reference, and **unexpected bugs may still occur**.
> - Before starting, **read the entire guide carefully**, and always keep a **full stock firmware backup (`v3_analog_2025.upt`)** along with a backup of important data on your microSD card.
> - Ensure battery level is **≥ 50%**, and never power off or remove the microSD card during an update.
> - You assume full responsibility for any risks involved when flashing custom firmware onto your device.

---

<a id="en-showcase"></a>

## 📸 Real Device Showcase

*All **11 real 320×480 screenshots** captured directly on **TempoTec V3 Blaze** running **V3 Blade Nii 2.6.2** — unlocking the full potential of the 3.2" display and Dual AK4493SEQ DAC, paired with streaming, retro emulators, and virtual pets.*

### 🎧 Player Themes, Lock Screen & Hi-Res Audio

<table>
  <tr>
    <td align="center" width="25%">
      <img src="tools/v1-emulator/public/showcase/en/showcase-player.jpg" width="200" alt="Now Playing Screen" /><br />
      <strong>Now Playing UI</strong><br />
      <sub>Full-bleed album art with smooth blurred bottom panel, crisp FLAC sample-rate badge, seek bar &amp; quick favourite/menu controls (13 Player Themes).</sub>
    </td>
    <td align="center" width="25%">
      <img src="tools/v1-emulator/public/showcase/en/showcase-lockscreen.jpg" width="200" alt="Home & Lock Screen" /><br />
      <strong>Home &amp; Lock Screen</strong><br />
      <sub>Custom wallpaper with clean typography, clock alignment &amp; font options, optional plugin subline &amp; synced pill mini-player.</sub>
    </td>
    <td align="center" width="25%">
      <img src="tools/v1-emulator/public/showcase/en/showcase-eq.png" width="200" alt="10-Band Equaliser & Presets" /><br />
      <strong>10-Band EQ &amp; Auto-EQ</strong><br />
      <sub>Visual 31 Hz – 16 kHz curve editor with 10 instant presets, PEQ, MSEB &amp; built-in per-output Auto-EQ with live curve locking.</sub>
    </td>
    <td align="center" width="25%">
      <img src="tools/v1-emulator/public/showcase/en/showcase-dac.png" width="200" alt="USB DAC Mode" /><br />
      <strong>Dual AK4493SEQ USB DAC</strong><br />
      <sub>Turn V3 Blaze into a Hi-Res USB sound card for PCs and phones in one tap, complete with a Low Latency toggle.</sub>
    </td>
  </tr>
</table>

### 🌐 Streaming Hub, Control Centre & System Info

<table>
  <tr>
    <td align="center" width="33%">
      <img src="tools/v1-emulator/public/showcase/en/showcase-streaming-hub.png" width="210" alt="Streaming Hub" /><br />
      <strong>All-in-One Streaming Hub</strong><br />
      <sub>SoundCloud, YouTube Music, Qobuz, Tidal, Radio &amp; Podcasts (plus Jellyfin / Subsonic) in a clean one-handed tile grid.</sub>
    </td>
    <td align="center" width="33%">
      <img src="tools/v1-emulator/public/showcase/en/showcase-control-centre.png" width="210" alt="Control Centre" /><br />
      <strong>Redesigned Control Centre</strong><br />
      <sub>3 quick toggles per page with scrolling labels, brightness slider &amp; live RAM, microSD, active source, and background/heat monitor.</sub>
    </td>
    <td align="center" width="33%">
      <img src="tools/v1-emulator/public/showcase/en/showcase-about.png" width="210" alt="System Info V3 Blade Nii" /><br />
      <strong>V3 Blade Nii 2.6.2 About Page</strong><br />
      <sub>Bold branding banner, accurate TempoTec V3 Blaze &amp; Dual AKM AK4493SEQ info, microSD usage bar &amp; Wi-Fi OTA updates.</sub>
    </td>
  </tr>
</table>

### 🎮 GBA, Java J2ME, Mini-Games & Virtual Pet

<table>
  <tr>
    <td align="center" width="25%">
      <img src="tools/v1-emulator/public/showcase/showcase-gba.png" width="200" alt="GBA Emulator Pokemon Emerald" /><br />
      <strong>GBA Emulator (gpSP)</strong><br />
      <sub>Smooth Pokémon Emerald gameplay, thumbnail Save/Load states, safe microSD SRAM saves &amp; hardware/touch key mapping.</sub>
    </td>
    <td align="center" width="25%">
      <img src="tools/v1-emulator/public/showcase/showcase-j2me.png" width="200" alt="Java J2ME Emulator" /><br />
      <strong>Java J2ME .jar / .jad</strong><br />
      <sub>Play nostalgic Nokia-era titles via the built-in nano_j2me engine — no external JVM needed, with persistent RMS saves on microSD.</sub>
    </td>
    <td align="center" width="25%">
      <img src="tools/v1-emulator/public/showcase/showcase-flappy.png" width="200" alt="Flappy Bird Mini Game" /><br />
      <strong>Built-in Mini-Games</strong><br />
      <sub>Flappy Bird, Sudoku (5 difficulties + unlimited mistakes), swipe-steered Snake, 2048 &amp; Dino built right into the firmware.</sub>
    </td>
    <td align="center" width="25%">
      <img src="tools/v1-emulator/public/showcase/showcase-pet.png" width="200" alt="Virtual Pet Kanna" /><br />
      <strong>Virtual Pet Kanna (HD/Pixel)</strong><br />
      <sub>Listen to music daily to feed your pet &amp; build streaks! Drop custom sprites and animated rooms straight into <code>/Pets/</code>.</sub>
    </td>
  </tr>
</table>

---

<a id="en-features"></a>

## ✨ Features & What's Different

**V3 Blade Nii** builds on **[Sonix Player](https://github.com/Jepl4r/sonix-player)** by **[Tartarus6](https://github.com/Tartarus6)** and **[sonix-player-tempotec-v1](https://github.com/mr-f0xx/sonix-player-tempotec-v1)** by **[mr-f0xx](https://github.com/mr-f0xx)**, engineered specifically for the **TempoTec V3 Blaze** (`3.2" 320×480`, **Dual AK4493SEQ**).

<a id="new-in-this-fork"></a>

### 🌟 New in this fork (V3 Blade Nii)

Features **newly built, expanded, or deeply upgraded** compared to upstream Sonix Player and `mr-f0xx`'s V1 fork:

- 🎧 **Native TempoTec V3 Blaze Hardware Stack (`Dual AK4493SEQ`)** — 3-level hardware Gain (`Low / Mid / High`, with dedicated `M Gain` icon & label fix), 6 AK4493SEQ digital filters, NOS, DRE, DSD Gain compensation, **accurate suspend-resume filter & DAC volume restore**, **fixed physical Prev/Next button polarity** (matches V3 Blaze hardware keys), **accurate `3500 mAh` battery capacity**, **Bluetooth Receiver direction-aware codec filtering** (prevents TX-only codecs from crashing `bluealsa -p a2dp-sink`), **Boot Logo backlight guard**, plus retained V3 Blaze Mod core fixes (`libldacdec.so.1` fix, Bluetooth BR/EDR, `mount -o noatime`, **double-tap to wake**, and **USB Mass Storage / USB DAC / Charge-only** mode switching).
- 💡 **Authentic 7-Color SGM31324 RGB LED Mapping (BGR Fix + Power-Off Charging LED)** — hardware-corrected BGR channel mapping for accurate sample-rate & charging colors on TempoTec V3 Blaze (fixes Yellow on PCM ≤ 48 kHz & Red while charging, including while powered off):
  | LED Color | Status |
  | :--- | :--- |
  | Off | Standby or LED disabled |
  | Red | Charging |
  | Light Blue | Powered on / idle |
  | Yellow | PCM ≤ 48 kHz |
  | Cyan | Hi-Res PCM 88.2 – 192 kHz |
  | Orange | PCM ≥ 352.5 kHz |
  | White | DSD decoding (DSD64 – DSD512) |
  | Deep Blue | MQA decoding |
- 🔋 **100% Full-Charge Auto-Cutoff** — stops battery charging automatically via AXP2101 upon reaching `100%` while remaining USB-powered; resumes only after unplugging + replugging or dropping to `≤ 95%` (5% hysteresis, active in both normal OS and power-off charging; respects the 80% Charge Limit).
- 🎨 **13 Synced Player Themes & 7 System Themes (New: Colorful)** — adds **Aura (Light/Dark)**, **Halo**, **CD Wave**, **Gallery**, **Punch**, **Vinyl** (smooth 30 FPS disc spin); introduces **Colorful** (macOS Multicolor-inspired multi-color tiles), refines **Dark & Light** contrast, while keeping the **classic default layered icons & centered layout** (with **Minimal Line** separated as its own built-in Icon Set under *Settings → Appearance → Icon Set*); the **About** brand logo now renders full-bleed with no white frame. Switching the Player layout syncs to the **Home mini-player (`58px`)**, **Lock Screen / Screensaver**, and **Nii Web Hub**. Includes a full **Color Picker** for accent hues.
- 🎛️ **Redesigned 3.2" Control Centre** — **3 buttons per page** (up to **27 slots / 9 pages**, zero extra RAM overhead) with **auto-scrolling looping labels**; replaces the old mini-player with a live **System, Source & Background / Heat Card** showing **RAM**, **microSD**, **active source**, built-in background services (*Wi-Fi, BT, SonixLink, Nii Web, File Transfer, AirPlay, DLNA, BT Receiver, High Gain, YT Keep-Alive*), and **currently running external SD plugins** (tapping asks for confirmation before stopping them).
- 🎚️ **10-Band EQ Quick Presets, Per-Output Auto-EQ & 2/3/4-Col Library Grid** — 10 instant presets directly on the EQ screen (*Flat, Rock, Pop, Jazz, Classical, Dance, Bass, Treble, Vocal, Acoustic*), automatic EQ switching between `3.5mm SE`, `4.4mm BAL`, Bluetooth, and USB DAC (locks manual controls while active), plus **Library Grid view with 2, 3, or 4 columns** for **Albums**, **All Tracks**, and **File Browser**.
- 🔊 **Global Volume Popup, 4-Way Rotation, Dedicated Updater & Auto-OTA (2×/day)** — volume popup across **every screen**, **`0° / 90° / 180° / 270°`** rotation, customizable one-hand swipe actions (default swipe-down for detailed EQ), **double-tap empty space on Home/Lock Screen to sleep**, a **dedicated full-screen Firmware Update page** styled to match the **active system theme** with **swipe-right back** (two centered OTA / microSD buttons, full-height scrollable release notes up to `6000` chars when a release is found, and pinned **Update / Back** buttons at the bottom), plus a **background Auto-OTA checker (every 12 h on Wi-Fi)** displaying **View / Skip (`×`)** banners on the **Home Screen** and **Control Centre** with an LED ready blink (toggleable in *Settings → System* & *Nii Web Hub*).
- 🔤 **Built-in Google Noto Sans + Pixel (VT323) & Handwritten Clock Fonts in ROM** — unconditional CJK (MiSans), Korean, Thai, Arabic & Vietnamese fallback regardless of UI language or missing SD card, plus built-in Pixel and Handwritten clock fonts.
- 🖼️ **7 Default `320×480` Wallpapers & Swipe Preview Gallery** — auto-seeded once to microSD `/bg/` (deletable), with smooth left/right swipe previews supporting Apply, Crop & Delete.
- 📅 **Vietnamese Lunar Calendar Plugin (UTC+7) & Home Personalization** — full lunar month grid, Can Chi, red/gold highlight for Tet (Eve → Day 3) and Vietnamese holidays (refreshes every **1 hour** when active); customizable clock alignment (`Left / Center / Right`), seconds (`HH:MM:SS`), Lunar date, and **custom signature / owner note**.
- 🌐 **Nii — Standalone Web Control Hub (`Wireless → SonixLink → Nii`, port `:7800`)** — packaged inside SonixLink as a clearly labeled **V3 Blade Nii Extension** (shared worker, zero extra RAM, independent from the upstream SonixLink app; all custom Web UI features live under **Nii** with its own branded icon). Redesigned in an **offline shadcn/ui (Zinc + Dynamic Accent)** theme with a responsive **216px desktop left sidebar** / mobile bottom bar, 100% client-side JS rendering (zero extra DAP overhead), **Light / Dark Web UI toggle**, VI/EN auto-sync, live **active device font (`/api/font/active`)**, **album art (`/api/art`)** & **13 Player Theme sync**; **deep device control cards** for **Battery & Charge Protection** (live charge/cutoff badge, 100% auto-cutoff, 80% limit, 500 mA USB limit, Deep Sleep, screen-off key/skip locks, power hold), **LED & Smart Visualizer Studio** (full **`1..10`** brightness, transition speed, 3 visualizer styles), **Hardware Button Remapper** (`/api/keymap` for all 5 side buttons + double-click + Reset), **Auto-check OTA (2×/day)** toggle, **USB DAC** controls (mode toggle, live PCM/DSD badge, **46ms Low Latency**), **Per-Output Auto-EQ preset binding**, **separate grid toggles (Albums / All Tracks / File Browser, 2/3/4 columns)**, **full Home Screen controls**, **YouTube Music Direct OAuth / Smart Import / Custom Invidious URL / region (incl. `VN`)**, **External SD Plugin manager**, Font & Wallpaper managers, live Logs & offline Tidal/Qobuz key extraction; **unlimited `1 MB` chunked multi-file uploads**; ROM-protected fallback + **Restore WebUI from FW** button; **random 6-char PIN** + 60s lockout after 5 wrong tries (`429`).
- 📲 **Upgraded Wi-Fi Transfer** — fixes `ERR_CONNECTION_RESET` on large FLAC overwrites, adds **`2 MB` chunked uploads with auto-retry**, plus **Library category filters** & **quick folder shortcuts** (`Music`, `Games`, `Games/GBA`, `Fonts`, `bg`, `Pets`, `Ebook` — auto-prompts to create if missing).
- ▶️ **Full YouTube Music Login, Account Integration & Multi-Fallback** — supports **Direct Google OAuth 2.0 TV Device Code QR sign-in** (on-device QR for `google.com/device`, Nii Web Hub flow, and `/ytmusic_oauth.ini` SD auto-import with automatic `refresh_token` renewal), **Smart Session Importer** (auto-parses `Copy as cURL` bash & Windows `cmd.exe`, `Copy as fetch`, `ytmusicapi` `oauth.json`, Netscape `cookies.txt`, and raw `Cookie:` headers), plus **4-tier multi-fallback playback** (LAN Relay, Built-in & **Custom Invidious URL**, Authenticated `WEB_REMIX`, Direct 4-client InnerTube). Full account views: **For You (`FEmusic_home`)**, **My Playlists (`FEmusic_liked_playlists`)**, **Listening History (`FEmusic_history`)**, **unlimited `continuation` pagination (`Load more...`, up to 240 rows)**, **Radio Mix / Up Next (`RDAMVM`)**, and **background Google Account Like/Unlike sync**; keeps domain-priority cookie deduplication, **Mini Cookie Jar** (`Set-Cookie` persistence), **Incognito** guide, and Cancel button.
- 🧩 **External microSD Plugin Loader (`dlopen` `.so` + Lazy Mode + 7-Layer Safety Shield + SDK)** — **Lazy / on-demand by default** (`0 KB RAM` until opened) with per-plugin **Autostart at boot** toggle on the V3 device (device overrides manifest default); protected against corrupt/truncated/crashing `.so` files by a **7-layer safety shield**: **optional `sha256` checksum verification** (auto-generated by SDK `Makefile` and checked on both SD and `/tmp`), **full 64-byte ELF `ET_DYN`/endianness/arch/table-bounds check** (`64 B .. 4 MB`), **isolated `fork()` pre-flight probe** (`alarm(3)` + `dlopen` + `dlsym` + ABI check so crashing constructors only kill the disposable child process), **persistent `.loading` sentinel** across Autostart, Lazy mode & `on_open()` (auto-disables offending plugins), **duplicate-`id` rejection**, `/tmp/sonix-plugins/` staging (bypasses FAT32/exFAT `noexec`, `4 MB` cap), and **`/Plugins/.disable` emergency bypass**. Build the optional pack via `./build-ubuntu.sh --plugins` (`dist/V3_Blade_Nii_Plugins_Pack.zip`) with pure C ABI v1 header, `lunar-calendar`, **`sd_photo_gallery`**, `hello-plugin`, and AI-ready guide in [`sdk/sonix-plugin-sdk/PLUGIN_SDK_GUIDE.md`](sdk/sonix-plugin-sdk/PLUGIN_SDK_GUIDE.md).
- 🕹️ **Native GBA (`gpSP`) & Built-in Java J2ME (`nano_j2me`) with Safe microSD Saves** — V3 hardware button mapping and toggleable/repositionable touch pads; FAT32/exFAT-safe `fsync` + periodic flush + direct write fallback across GBA, Gearboy, Java RMS (`/Games/J2ME/Saves/`), and `config.c`.
- 🧩 **New Mini-Games & Utilities** — **Sudoku** (5 difficulties + unlimited-mistakes heart toggle), **swipe-steered Snake**, **HD/Pixel Virtual Pet engine** (e.g., Kanna `222×240`) with custom static/animated rooms from `/Pets/bg/`, C-synthesized **Ambient / Sleep Soundscapes**, **Pomodoro / Focus Timer** with auto volume ducking, and **Analog VU Meter / Spectrum Visualizer**.
- 🛡️ **Special Operating Modes (6 modes)** — switch anytime via *Settings → Operating Modes*, *Control Centre*, or *Nii Web Hub*: **Normal** (full restore), **Pure Offline Music** (hard-blocks Wi-Fi, web servers/Nii Hub, streaming, games, LED visualizer & plugins; enables standby and 30s screen-off if disabled while **keeping Bluetooth** & Standard player), **Pure USB DAC** (Wi-Fi/BT/LED visualizer/double-tap wake off, ≤40% dim, 30s off, dedicated DAC lock screen with Exit button), **Ultra Power Saver** (Wi-Fi/BT/servers/plugins/LED/crossfade/**double-tap wake** off, ≤20% dim, 15s off, standby + 15m idle auto-off, minimal Music + Settings UI), **Focus & Sleep** (offline, LED/double-tap wake off, ≤25% dim, 20s off, standby + 15m idle auto-off, Music/EQ/Ambient/Pomodoro/Sleep Timer + BT & Standard player), and **Streaming Sleep** (keeps **Wi-Fi, Bluetooth & Streaming** on for bedtime YouTube/Podcasts/Tidal while stopping background servers/plugins/LED/crossfade/double-tap wake, dimming ≤25%, 20s off, standby + 15m idle auto-off & configurable auto-stop timer). Cleanly snapshots and restores Normal settings on return or when hopping between special modes.
- 🗂️ **Daily Auto-Rotating Logs & Stability Hardening** — **OFF by default** for normal users (**zero continuous microSD writes**, zero ROM/RAM wear); automatically enabled only when **Developer Mode** is unlocked (or toggled manually), writing lightweight daily logs at `.local/logs/sonix_YYYY-MM-DD.log` (**auto-deletes files older than 2 days**, lazy 10s sync, `2 MB`/day cap; `last_crash.log` is written once only on actual crash); preserves smooth **30 FPS spinning disc with anti-aliasing & Aura drop shadow**, replaces 48 MB `system()` forks in USB gadget sysfs handling with direct C writes, guards `FBIOPAN_DISPLAY` when the panel is off, auto-parks disconnected Wi-Fi after 90s dark to prevent roam/DHCP storms, dispatches WebUI mode switches safely onto the LVGL thread, cancels orphaned OTA downloads on screen unload, prevents queue thumbnail leaks, unlocks ALSA mutex on unpause, and serializes artwork/lyrics workers.
- 🌏 **Reordered Streaming Hub** — **SoundCloud → YouTube Music → Qobuz → Tidal** (+ Jellyfin, Subsonic, Podcasts, Radio) with **13 UI languages** (defaults to English).

<a id="en-shared"></a>

### 🤝 Shared with Sonix Player (Tartarus6) & mr-f0xx's V1 Fork

- **Music & Library:** remembered file browser, Albums / Artists / Genres / 2×2 cover grids, Playlists, Favourites, Listening Stats, Smart Mix, Gapless, equal-power Crossfade, ReplayGain (incl. Opus R128), A-B loop & sleep timer.
- **Audio & DSP:** 10-band Graphic EQ, Parametric EQ (PEQ, 2 profiles), AutoEq, MSEB (MageSound 8-Ball), Soundfield, Crossfeed, L/R Balance, Mono, DSD (DSF/DFF), ALAC, FLAC, WAV, MP3, Opus, Ogg Vorbis, APE, WavPack, AIFF, multi-file CUE sheets & external USB-C DAC support.
- **Lyrics & Core Streaming:** embedded or LRCLIB lyrics (swipe-left overlay, text size & `0.1s` offset), Tidal, Qobuz, SoundCloud, Jellyfin, Subsonic / Navidrome, Podcasts (incl. offline catcher) & Internet Radio (FLAC).
- **Audiobooks & E-Books:** Audiobook series/bookmarks/resume/speed control & EPUB reader.
- **Wireless:** Wi-Fi, Bluetooth headphones/speakers, background Bluetooth Receiver, AirPlay, DLNA casting/renderer, Listen Together, Last.fm & ListenBrainz scrobbling.
- **Tools, Games & System:** Gearboy (GB/GBC), Flappy Bird, 2048, Dino, Tape Deck, Tag Manager, Calculator, Notes, Vault (AES-256), MPEG-1 video player (`.mpg`), Custom `.ini` themes, Icon Sets, SD Card Health Benchmark, Battery Profiler & GitHub Releases OTA updates.

---

<a id="en-stock"></a>

## 🔍 Obtaining Stock Firmware (v1.3)

For copyright reasons, this repository **does not distribute any stock `.upt` firmware** and **does not bundle proprietary Tidal / Qobuz API keys**. Because TempoTec's website only posts **v1.2** directly and delivers **v1.3** over the air, follow these exact steps to obtain the official **v1.3** firmware file:

1. Visit [TempoTec's firmware download page](https://www.tempotec.net/pages/firmware-download) and download **"TempoTec V3 Blaze Firmware V1.2"** (NOT the regular `V3 V1.0`).
2. Copy the **v1.2** `v3_analog_2025.upt` to the root of your microSD card and install it via **Settings → System → Update firmware → From SD card** *(skip this step if your device is already on official stock v1.2)*.
3. Connect the V3 Blaze (running official v1.2) to Wi-Fi, then open **Settings → System → Update firmware → OTA Update**.
4. Wait for TempoTec's official OTA server to download the **official v1.3** firmware package (`v3_analog_2025.upt`) onto your microSD card.
5. **Back up the downloaded v1.3 file immediately:** copy that `v3_analog_2025.upt` (**v1.3**) from the microSD card to your PC/backup storage (pause or cancel before reboot, or copy it off the card right after download before it gets cleared), and rename your backup copy to `v3_analog_2025.upt.stock` for building or offline Tidal/Qobuz key extraction.
6. *(Recommended)* Verify its SHA-256 matches V3 Blaze v1.3:
   ```bash
   sha256sum v3_analog_2025.upt.stock
   # Expected: 5aa1bf262e9241737086076eef0f238e54e75ae226fa0c845d126de11ac01e95
   ```
7. **Tidal / Qobuz:** The packer disables stock key extraction by default (`SONIX_EMBED_STOCK_KEYS=0`) to keep public builds clean. If you build locally for personal use and want to handle your own keys, configure `streaming-keys.ini` or explicitly pass `SONIX_EMBED_STOCK_KEYS=1` when running the packer locally.

---

<a id="en-install"></a>

## 📦 Installation, OTA Updates & Stock Restore

### Coming from another custom firmware
> Flashing a `.upt` image only overwrites the **main kernel (`xImage`) and `rootfs`**. The internal user data partition (`/data`, holding old Wi-Fi/BT configs or mod scripts) and `.local/` on the microSD card persist across flashes and can cause conflicts. Returning to clean official **v1.3** (or resetting `/data`) before flashing V3 Blade Nii is recommended.

### Option 1: Flash from GitHub Releases
1. Open **[GitHub Releases](https://github.com/rulios-niim/VN-tempotec-v3-blade-nii/releases)**.
2. Download `v3_analog_2025.upt` (and verify `v3_analog_2025_md5.txt`).
3. Copy `v3_analog_2025.upt` to the **root** of your microSD card (FAT32 / exFAT).
4. Insert the card into **TempoTec V3 Blaze** (battery ≥ 50%).
5. Go to **Settings → System Update → Select .upt from microSD** and confirm. Wait ~2–3 minutes for Recovery to finish and reboot.

### Option 2: Wi-Fi OTA Updates
- Once **V3 Blade Nii** is installed, OTA is preconfigured to point to:
  `rulios-niim/VN-tempotec-v3-blade-nii` (`ota-repo` in `system-info.json` and `DEFAULT_REPO` in `src/system/device/ota.c`).
- Connect to Wi-Fi → open **Settings → System Update → OTA Update (V3 Blade Nii)**.
- **Background Auto-OTA (2×/day):** when enabled (default ON) and connected to Wi-Fi, V3 checks GitHub Releases every **12 hours** and displays a **View / Skip (`×`)** banner on both the **Home Screen** and **Control Centre** (plus a status LED ready blink). Toggle it anytime in **Settings → System** or **Nii Web Hub**.
- The device checks the latest GitHub Release, downloads `v3_analog_2025.upt`, verifies SHA-256, and reboots into Recovery.

### Going back to stock and recovery
- **Back to stock:** put the official firmware in the card root as `v3_analog_2025.upt` and install it from **Settings → System → Update firmware → From SD card**. The official v1.2 is on [TempoTec's firmware page](https://www.tempotec.net/pages/firmware-download) (**"TempoTec V3 Blaze Firmware V1.2"**, not the `V3 V1.0`); v1.3 comes over the air from there.
- **If the player does not boot:** with the player off, hold **Power + Previous track** past the TempoTec logo until the updater appears.
- **Important:** any valid `v3_analog_2025.upt` in the card root is **flashed automatically without asking**, so check which file is there first. The image **only writes the main kernel and rootfs**; the **bootloader and recovery system are never touched**.

---

<a id="en-build"></a>

## 🛠 Building from Source on Ubuntu

Requirements: **Ubuntu 22.04 / 24.04** (or Debian equivalent), ≥ 4 GB free disk space, and the `v3_analog_2025.upt.stock` file you obtained yourself.

### 1. Install Build Dependencies
```bash
git clone https://github.com/rulios-niim/VN-tempotec-v3-blade-nii.git
cd VN-tempotec-v3-blade-nii
chmod +x build-ubuntu.sh sonix-packer/*.sh
./build-ubuntu.sh --install-deps
```

### 2. Build via CLI
```bash
./build-ubuntu.sh --stock /path/to/v3_analog_2025.upt.stock
```
This builds **firmware only** (external microSD plugins are not built by default). Output files in `dist/`:
- `v3_analog_2025.upt`
- `v3_analog_2025_md5.txt`

To build the external microSD plugins pack separately (optional, after the toolchain exists):
```bash
./build-ubuntu.sh --plugins
```
Output: `dist/V3_Blade_Nii_Plugins_Pack.zip`

> Disable the `gt9xx_touch.ko` multi-touch patch to keep the stock single-touch driver:
> ```bash
> SONIX_DISABLE_MULTITOUCH=1 ./build-ubuntu.sh --stock /path/to/v3_analog_2025.upt.stock
> ```

### 3. Run Web Emulator + Browser Builder (Local / SSH)
```bash
./build-ubuntu.sh --web-emulator
```
- Runs on port **`9090`** by default (override with `PORT=8080 ./build-ubuntu.sh --web-emulator`).
- Use an SSH tunnel when running on a remote VPS/server:
  ```bash
  ssh -L 9090:127.0.0.1:9090 <user>@<server-ip>
  ```
- Open `http://localhost:9090` (shows the clean Public Demo UI by default; append **`?dev=1`** on a local server to unlock **Build Firmware V3**, **SonixLink**, and **Live Logs**).

### 4. Build Static Web Emulator (GitHub Pages)
- The workflow **[`.github/workflows/deploy-emulator.yml`](.github/workflows/deploy-emulator.yml)** automatically builds the WebAssembly bundle and deploys to GitHub Pages on pushes to `main` (or manual dispatch).
- Static GitHub Pages builds automatically enable **public demo mode** (`public-demo-mode`), hiding internal tabs (`V3 Firmware`, `Live USB`, `Video`), `SonixLink (:7800)`, and `Live Logs`.
- Or build manually on Ubuntu (requires Emscripten SDK):
  ```bash
  ./build-ubuntu.sh --web-static
  # Output: dist/pages/
  ```

---

<a id="en-guides"></a>

## 📖 Guides: Games, Virtual Pets, YouTube Music & Utilities

### 1. Nii Web Hub (iOS / Android / PC)
> *Note:* **Nii** (`Wireless → SonixLink → Nii`) is V3 Blade Nii's standalone browser control hub, **V3 Blade Nii Extension inside SonixLink (shared worker, separate from upstream SonixLink app)** (which remains for the original SonixLink companion app).
1. Connect V3 Blaze to the same Wi-Fi network as your phone or computer.
2. Open **Wireless → SonixLink → Nii** and enable **Nii Web Hub** → the screen displays its **IP address**, **QR code**, and random **6-character pairing PIN** (regenerated each session).
3. Open `http://<V3-IP>:7800` — styled with an **offline shadcn/ui (Zinc + Dynamic Accent)** layout and a responsive **216px desktop left sidebar** (on iPhone Safari, tap *Share → Add to Home Screen* for PWA mode; use **☾ / ☀** to switch Web UI Light/Dark theme).
4. Web UI defaults to **Read-Only**. To unlock deep remote controls — **Battery & Charge Protection** (incl. 100% auto-cutoff), **LED & Smart Visualizer Studio (`1..10`)**, **Hardware Button Remapper**, **Auto-OTA (2×/day)**, DAC/MSEB/EQ/PEQ, file uploads, YouTube Music, or plugins — enable **Allow Web Control** in **Wireless → SonixLink → Nii** and enter the 6-character PIN.

### 2. YouTube Music Login & Playback (OAuth QR, Smart Import & Fallbacks)
- **Option A — Direct Google OAuth 2.0 Device Code (QR, recommended):**
  1. Create a new Google Cloud project at [console.cloud.google.com/projectcreate](https://console.cloud.google.com/projectcreate) (any name, e.g. `V3-Blade-Nii` → **Create**).
  2. Enable **YouTube Data API v3** at [console.cloud.google.com/apis/library/youtube.googleapis.com](https://console.cloud.google.com/apis/library/youtube.googleapis.com) (select that project → **Enable**).
  3. Configure the OAuth Consent Screen at [console.cloud.google.com/auth/overview](https://console.cloud.google.com/auth/overview) (**External**), then add your YouTube Music Gmail under [Audience / Test users](https://console.cloud.google.com/auth/audience).
  4. Create an **OAuth Client ID** at [console.cloud.google.com/auth/clients](https://console.cloud.google.com/auth/clients) → **Create client** → choose **TVs and Limited Input devices** → **Create**.
  5. Paste your Client ID & Secret into **Nii Web Hub → YouTube Music → Direct OAuth** (or copy `/ytmusic_oauth.ini` to the root of your microSD card — zero secrets are hardcoded in firmware), start sign-in, scan the on-device **QR code** (`google.com/device`), and enter the displayed code. Tokens automatically renew via `refresh_token`.
- **Option B — Quick Session Import (cURL / fetch / `oauth.json` / Incognito `cookies.txt`):**
  1. Open an **Incognito / Private window** on your desktop (avoid exporting from your daily browser, which rotates `__Secure-1PSIDTS` every 10–20 minutes and invalidates V3's copy).
  2. Sign in at `https://music.youtube.com`, then either copy any `music.youtube.com` request via DevTools (**`Copy as cURL`** bash or Windows `cmd.exe`, or **`Copy as fetch`**), use a `ytmusicapi` **`oauth.json`**, or switch to `https://www.youtube.com/robots.txt` and export **`cookies.txt`** (Netscape format) with **Get cookies.txt LOCALLY**.
  3. Paste or upload it in **Nii Web Hub → YouTube Music → Quick Import** and save. **Close the Incognito window immediately (do NOT click Sign out)**.
- **Multi-Fallback Playback:** V3 supports 4 independent tiers — **LAN Relay**, **Built-in / Custom Invidious URL** (configurable in Nii Web Hub), **Authenticated `WEB_REMIX`**, and **Direct 4-client InnerTube** — so playback keeps working even if one method is blocked.
- On V3, tap **Verify session** to confirm device date/time and token/cookie validity. Use the **Cancel** button if a track takes too long to load.

### 3. Tidal & Qobuz Setup (Extract Keys from `v3_analog_2025.upt.stock`)
For copyright reasons, V3 Blade Nii **does not ship proprietary HiBy keys** and **does not download stock firmware from the internet**. Extract them offline directly on the player from your own stock firmware file:
1. Copy your stock firmware file **`v3_analog_2025.upt.stock`** to the **root** of your microSD card (`/v3_analog_2025.upt.stock`) or **`/stock/v3_analog_2025.upt.stock`** *(also accepted: `v3_stock.upt`, `v3_original.upt`, `v3_blaze_stock.upt`, or `v3_analog_2025.upt` inside `/stock/` or `/firmware/`)*.
2. On the V3 Blaze, open **Tidal** or **Qobuz** and tap **Set up from stock firmware** — *or* trigger it remotely from **Nii Web Hub → Settings → Tidal & Qobuz → Extract keys from microSD**.
3. The device reads `/usr/bin/hiby_player` locally offline from your `.upt.stock` file, extracts the Tidal & Qobuz keys, and saves them to `streaming-keys.ini` (ready immediately without rebooting). Afterward you can delete `v3_analog_2025.upt.stock` from the card to free ~44 MB.

### 4. Adding & Playing Games (GB / GBC / GBA / Java J2ME)
- Copy ROMs into the matching folders on your microSD card:
  - `/Games/GB/` → Game Boy (`.gb`)
  - `/Games/GBC/` → Game Boy Color (`.gbc`)
  - `/Games/GBA/` → Game Boy Advance (`.gba`)
  - `/Games/J2ME/` → Java games (`.jar`, `.jad`)
- Open the in-game menu to **Save/Load State**, toggle palettes / LCD-grid filter, **map V3 hardware buttons**, or **hide/reposition touch controls**.
- All saves flush safely (`fsync`) to `/Games/Saves/` (GB/GBC/GBA) and `/Games/J2ME/Saves/` (Java RMS).

### 5. Creating & Adding Custom Virtual Pets
1. Create `/Pets/<pet_name>/` on your microSD card (e.g., `/Pets/kanna/`).
2. Place transparent **RGBA PNG** sprites matching the animation names:
   - **Individual frames**: `idle_0.png`..`idle_3.png`, `walk_0.png`..`walk_3.png`, `happy_0.png`..`happy_3.png`, `sleep_0.png`..`sleep_3.png`.
   - **Or single image / horizontal sprite strip**: `idle.png`, `walk.png`, `happy.png`, `sleep.png` (or a simple `sprite.png`).
3. Create `pet.ini` inside that folder:
   ```ini
   name=Kanna
   mode=hd          # hd (sharp up to 280px, e.g. 222×240) | pixel | auto
   max_h=240        # max display height (64–280)
   scale=2          # optional pixel scale factor (1–6)
   ```
4. **Custom Pet Room Backgrounds**:
   - Static background: copy `.png`/`.jpg` files into `/Pets/bg/`.
   - Animated background: create `/Pets/bg/<bg_name>/` with up to 6 frames + `bg.ini` containing `fps=4` (`1`–`8`).
5. Open **Pet → Customize** on V3 to select your new pet or background (the built-in `/Pets/pikachu/` is also exported so you can recolor it).

### 6. Podcasts, Radio, Audiobooks, EPUB, Wallpapers & Fonts
- **Podcasts**: open *Streaming → Podcasts* to browse shows, add RSS feeds, download offline episodes, and set a sleep timer.
- **Custom Radio**: create `/radio.txt` at the root of your microSD card (station name & stream URL per line).
- **Audiobooks**: copy audiobook folders (MP3/M4B/M4A...) onto the card and open *Audiobooks → Scan library*.
- **EPUB**: copy `.epub` files into `/Books/`.
- **Wallpapers**: 7 built-in `320×480` wallpapers auto-seeded to `/bg/` (user-deletable); swipe left/right to preview on device or upload via SonixLink Web UI.
- **Fonts**: defaults to **Google Noto Sans** (with CJK/KR/TH/AR fallback); copy `.ttf`/`.otf` fonts into `/Fonts/` or upload via SonixLink Web UI.
- **PEQ & Themes**: copy APO `.txt` files into `/PEQ/` and custom themes/icons into `/Themes/`.

### 7. Installing & Developing External microSD Plugins (`/Plugins/`)
Load native **external `.so` plugins directly from microSD** without rebuilding firmware, neatly separated into **Built-in** and **External (SD)** tabs under **Settings → Plugins** (and **More → SD Plugins**):
- **Full SDK Guide & AI Prompt Template:** [`sdk/sonix-plugin-sdk/PLUGIN_SDK_GUIDE.md`](sdk/sonix-plugin-sdk/PLUGIN_SDK_GUIDE.md)
- **Pure C ABI v1 Header:** [`sdk/sonix-plugin-sdk/include/sonix_plugin_api.h`](sdk/sonix-plugin-sdk/include/sonix_plugin_api.h)
- **Real-world example plugins included:**
  - **Vietnamese Lunar Calendar** *(detached into an external plugin with its own Home Screen toggle and 1-hour refresh)*: [`sdk/sonix-plugin-sdk/examples/lunar-calendar/`](sdk/sonix-plugin-sdk/examples/lunar-calendar/)
  - **SD Photo Gallery** *(scans & opens JPEG/PNG photos across your microSD card; replaces video plugin)*: [`sdk/sonix-plugin-sdk/examples/photo-gallery/`](sdk/sonix-plugin-sdk/examples/photo-gallery/)
  - **Hello Plugin (minimal template)**: [`sdk/sonix-plugin-sdk/examples/hello-plugin/`](sdk/sonix-plugin-sdk/examples/hello-plugin/)
- **How to install:** unzip **`V3_Blade_Nii_Plugins_Pack.zip`** (built separately via `./build-ubuntu.sh --plugins` or downloaded from Releases) or copy `plugin.ini` + `plugin.so` into `/Plugins/<plugin_id>/` on your microSD card, then open **Settings → Plugins → External (SD) → Rescan**, toggle ON, and tap **Open**. Plugins default to **Lazy mode** (`0 KB RAM` until opened); toggle **Autostart at boot** per plugin on V3 if you want it running right after boot (device setting overrides `plugin.ini`). Running plugins also appear in **Control Centre** for quick confirmed stop.
- **Security note:** external plugins execute native code in-process without sandboxing. Only install plugins from sources you trust and keep a backup of your SD card.

---

## 🌡️ Thermal, Battery & Multi-Feature Resource Guide

The TempoTec V3 Blaze packs **Dual AKM AK4493SEQ** DACs inside a compact chassis powered by a single-core **Ingenic X1600E (64 MB RAM)**. During screen-off local playback, all UI and 30 FPS disc-spin timers automatically pause (`0% CPU`); however, certain hardware and software combinations **inherently generate more heat and use more RAM/battery** when stacked together:

| Feature / Combination | Heat / Drain | Why It Happens & Recommendation |
| :--- | :---: | :--- |
| **Dual AK4493SEQ + 4.4mm Balanced + High Gain** | 🟠 Moderate (35–42 °C) | High-output analog amplification naturally warms the body when driving demanding IEMs/headphones or playing **DSD256/512 & 352.8–384 kHz PCM**. |
| **Charging while listening / USB DAC charging ON** | 🔴 High | PMIC charging heat stacks directly on top of DAC/amp heat. Enable **100% Full-Charge Auto-Cutoff** (resumes at `≤ 95%` or replug), **80% Charge Limit**, or **USB DAC Charge-Off** (bolt icon on the DAC page). |
| **Wi-Fi + SonixLink Web UI / Transfer / AirPlay / DLNA / Streaming** *(YouTube Music, Tidal, Qobuz, SoundCloud)* | 🔴 High | Keeps the Broadcom SDIO Wi-Fi chip and background servers continuously active. Disable unused servers when listening offline. |
| **Bluetooth LDAC (660/990 kbps) / BT Receiver + Wi-Fi together** | 🔴 High | Shares the 2.4 GHz radio chip, raising both chassis temperature and interference risk. Turn off Wi-Fi while using Bluetooth audio. |
| **Heavy DSP Stacking** *(PEQ + MSEB + 10-band EQ + Soundfield + Crossfeed)* | 🟠 Moderate–High | Runs multiple software DSP stages per audio buffer on the single-core MIPS32 CPU (heavier on Hi-Res PCM). Enable only what you need. |
| **Screen-on Visuals & Emulators** *(30 FPS spinning art, VU Meter / Spectrum screensaver, GBA/GB/J2ME, MPEG-1 Video)* | 🟠 Moderate–High | Software rendering, emulators, and high backlight draw extra CPU & power. Turning the screen off pauses all UI/animation timers immediately. |
| **External microSD Plugins (`/Plugins/`) set to `Autostart`** | 🟡 Varies | Resident `.so` plugins consume part of the **64 MB RAM** and may run background ticks. Keep default **`Lazy` (on-demand)** mode unless you need a home-screen widget (e.g. Lunar Calendar). |
| **Developer Mode (`Write log to microSD`)** | 🟡 Light (SD wear) | **OFF by default** for regular users to avoid continuous SD writes. Enable only while debugging (auto-rotates daily and prunes after 2 days). |

**Quick tips to keep your V3 Blaze cool:**
- **Firmware optimizations built in:** Dark-screen standby strictly re-pauses LVGL's 30 Hz animation/refresh timers (even across track changes); the **AK4493SEQ analog output route automatically parks (`Output Port Switch = 0`)** when stopped or paused past the release timeout; connected Wi-Fi status polling slows to **8 s (screen on) / 30 s (screen off, skipping `signal_poll`)**; forgotten idle **SonixLink / Nii Web Hub** servers auto-stop after **30 min on battery**; **screen-off defaults to 30 s** on V3 Blaze (double-tap to wake); `ntpdate` runs hourly with `ipapi.co` backoff (up to 6 h on HTTP 429); and OTA checks use `HTTP/1.1` + `gzip`. A **3-tier thermal guard** monitors sysfs / **AXP2101 die temperature** every 15 s (shown live in Control Centre & `/api/system`): **52 °C** caps charging to 500 mA (clears ≤ 46 °C), **60 °C** pauses charging (≤ 50 °C), and **68 °C** dims backlight ≤ 25% and stops background network servers (≤ 58 °C). Continuous 96 kHz/24-bit playback on the **Dual AK4493SEQ** analog stage still generates mild natural warmth even with no headphones connected.
- Swipe up to **Control Centre → Background / Heat sources** to see active warm services/plugins and tap to turn them off instantly.
- Open **Settings → Operating Mode** and switch to **Pure Offline Music** (disables Wi-Fi, background servers, games & plugins while keeping Bluetooth & EQ) or **Ultra Power Saver** for the coolest, longest listening sessions.
- **Migrating from `carmine-bin/sonix-player-tempotec-v3-blaze`:** Both ports keep the stock v1.3 kernel untouched and share `/usr/data/device_config.ini`. Flashing V3 Blade Nii directly is safe for kernel/rootfs; however, if legacy settings such as `screen_off=off` or random config quirks carry over, reset settings from *Settings → System* or re-select an Operating Mode once after flashing.

---

<a id="en-sd"></a>

## 📁 microSD Card Folder Structure

```text
/
├── Music/              # Music library (FLAC, DSD, MP3, WAV, OPUS, WV, M4A...)
├── Videos/             # MPEG-1 video files (.mpg, .mpeg, .mpe, .mpv, .m1v)
├── Plugins/            # External native plugins (/Plugins/<id>/plugin.ini + plugin.so)
├── radio.txt           # Custom Radio stations (name + stream URL)
├── bg/                 # Custom wallpapers (.jpg, .png — 320×480 recommended)
├── Fonts/              # Custom fonts (.ttf, .otf — defaults in dist/SD_Card_Fonts/)
├── Pets/               # Virtual pets loaded from microSD
│   ├── <pet_name>/
│   │   ├── pet.ini     # name, mode=hd|pixel|auto, max_h=240, scale
│   │   └── *.png       # RGBA frames (idle, walk, happy, sleep)
│   └── bg/             # Static pet room (.png/.jpg) or animated folder (+ bg.ini)
├── Games/
│   ├── GB/             # Game Boy ROMs (.gb)
│   ├── GBC/            # Game Boy Color ROMs (.gbc)
│   ├── GBA/            # Game Boy Advance ROMs (.gba)
│   ├── J2ME/           # Java games (.jar, .jad)
│   │   └── Saves/      # Per-game RMS save data
│   └── Saves/          # .sav, .state1 & thumbnails for GB/GBC/GBA
├── Books/              # E-books (.epub)
├── Themes/             # Custom themes & icon packs
├── PEQ/                # Parametric EQ presets (APO .txt format)
├── Notes/              # Notes
├── Screenshots/        # On-device screenshots
├── v3_analog_2025.upt.stock # (Optional) Stock FW for Tidal/Qobuz key extraction — safe to delete after
└── SonixLink/          # Web UI assets (auto-synced on boot)
```

---

<a id="en-credits"></a>

## 🐛 Bug Reports & Contributing

- If you encounter a bug, please open a **[GitHub Issue](https://github.com/rulios-niim/VN-tempotec-v3-blade-nii/issues)** including:
  - Your firmware version & screenshots.
  - Steps to reproduce the issue.
  - Debug logs (enable **Log to microSD** in Developer Options or download them from the System tab in SonixLink).
- Pull Requests are welcome under the **GPL-3.0** license.

## 🙏 Credits & License

**V3 Blade Nii** builds on awesome open-source work from the community:

- **Original Sonix Player core:** [Jepl4r/sonix-player](https://github.com/Jepl4r/sonix-player) & [Tartarus6](https://github.com/Tartarus6)
- **Inspiration & TempoTec port:** [mr-f0xx/sonix-player-tempotec-v1](https://github.com/mr-f0xx/sonix-player-tempotec-v1) ([mr-f0xx](https://github.com/mr-f0xx))
- **TempoTec V3 Blaze core hardware fixes reference:** [carmine-bin/tempotec-v3-blaze-mod](https://github.com/carmine-bin/tempotec-v3-blaze-mod)
- **Development, V3 Blaze adaptation & Vietnamese localization:** **Seiiin.o [Niim]** — [rulios-niim/VN-tempotec-v3-blade-nii](https://github.com/rulios-niim/VN-tempotec-v3-blade-nii)
- **Embedded libraries & emulator cores:** LVGL 9.6 · gpSP (GBA) · Gearboy (GB/GBC) · nano_j2me (J2ME) · SQLite · FreeType · Opus · WavPack · stb_image

Licensed under **[GPL-3.0](LICENSE)**, same as the original project.

[⬆ Back to top / Quay lại đầu trang](#v3-blade-nii-262)

---

<a id="tieng-viet"></a>

## 🇻🇳 Phiên bản Tiếng Việt

> **V3 Blade Nii 2.6.2** — Custom Open-Source Firmware dành riêng cho **TempoTec V3 Blaze**  
> *(3.2" `320×480` LCD · Dual AK4493SEQ · Ingenic X1600E MIPS32r2 · 64 MB RAM)*

[↑ Back to English](#v3-blade-nii-262) · [Cảnh báo](#vi-warnings) · [Showcase](#vi-showcase) · [Điểm mới](#diem-moi) · [Kế thừa](#vi-shared) · [Firmware gốc](#vi-stock) · [Cài đặt & OTA](#vi-install) · [Tự Build](#vi-build) · [Hướng dẫn](#vi-guides) · [Plugin SDK](sdk/sonix-plugin-sdk/PLUGIN_SDK_GUIDE.md) · [Credits](#vi-credits)

---

<a id="vi-warnings"></a>

### ⚠️ Cảnh báo quan trọng & Miễn trừ trách nhiệm

> [!CAUTION]
> **BẢN FIRMWARE NÀY CHỈ DÀNH RIÊNG CHO `TempoTec V3 Blaze` (`V3_ANALOG_2025`)**  
> Tuyệt đối **KHÔNG** cài bản firmware này lên TempoTec V1, V3 bản thường hay bất kỳ máy nghe nhạc nào khác để tránh hỏng máy (brick).

> [!WARNING]
> **Lưu ý & Miễn trừ trách nhiệm:**
> - Đây là bản **firmware mod theo nhu cầu cá nhân**, chia sẻ mã nguồn mở để cộng đồng cùng tham khảo và trải nghiệm, nên **có thể vẫn còn lỗi phát sinh ngoài ý muốn**.
> - Trước khi cài, hãy **đọc kỹ hướng dẫn**, luôn giữ sẵn **bản sao lưu firmware gốc (`v3_analog_2025.upt`)** và **sao lưu dữ liệu quan trọng trên thẻ nhớ microSD**.
> - Đảm bảo pin còn **≥ 50%**, không tắt nguồn hoặc rút thẻ nhớ trong khi máy đang cập nhật.
> - Bạn tự chịu trách nhiệm với mọi rủi ro phát sinh khi cài firmware tùy biến lên thiết bị của mình.

---

<a id="vi-showcase"></a>

### 📸 Hình ảnh thực tế (Showcase)

*Toàn bộ **11 ảnh chụp màn hình 320×480** trực tiếp trên **TempoTec V3 Blaze** chạy **V3 Blade Nii 2.6.2** — khai thác trọn vẹn màn hình 3.2" và cụm DAC kép AK4493SEQ, kết hợp giải trí đa năng từ nhạc trực tuyến đến game cổ điển & thú cưng ảo.*

#### 🎧 Trình phát nhạc, Giao diện & Âm thanh Hi-Res

<table>
  <tr>
    <td align="center" width="25%">
      <img src="tools/v1-emulator/public/showcase/showcase-player-aura.png" width="200" alt="Aura Player Theme" /><br />
      <strong>Aura Player (Đĩa tròn xoay)</strong><br />
      <sub>Bìa album tròn xoay mượt 30 FPS trên nền mờ, sóng nhạc kép, thanh âm lượng trượt dọc &amp; nút đổi Sáng/Tối tức thì (1 trong 13 Player Themes).</sub>
    </td>
    <td align="center" width="25%">
      <img src="tools/v1-emulator/public/showcase/showcase-lockscreen.png" width="200" alt="Lock Screen OLED" /><br />
      <strong>Màn hình khóa cá nhân hóa</strong><br />
      <sub>Nền đen OLED tiết kiệm pin, phông chữ đồng hồ nghệ thuật, châm ngôn mỗi ngày &amp; mini-player đồng bộ theo giao diện đang phát.</sub>
    </td>
    <td align="center" width="25%">
      <img src="tools/v1-emulator/public/showcase/showcase-eq.png" width="200" alt="10-Band EQ & Presets" /><br />
      <strong>Equalizer 10 dải &amp; Preset nhanh</strong><br />
      <sub>Kéo chỉnh đường đáp tuyến 31 Hz – 16 kHz cùng 10 Preset một chạm ngay trên đầu trang EQ, hỗ trợ PEQ, MSEB &amp; Auto-EQ theo cổng ra.</sub>
    </td>
    <td align="center" width="25%">
      <img src="tools/v1-emulator/public/showcase/showcase-dac.png" width="200" alt="USB DAC Mode" /><br />
      <strong>USB DAC kép AK4493SEQ</strong><br />
      <sub>Biến V3 Blaze thành card âm thanh Hi-Res cho PC &amp; điện thoại chỉ bằng một chạm, kèm chế độ Độ trễ thấp (Low Latency).</sub>
    </td>
  </tr>
</table>

#### 🌐 Nhạc trực tuyến & Thông tin hệ thống

<table>
  <tr>
    <td align="center" width="33%">
      <img src="tools/v1-emulator/public/showcase/showcase-streaming-hub.png" width="210" alt="Streaming Hub" /><br />
      <strong>Kho nhạc trực tuyến đa nền tảng</strong><br />
      <sub>SoundCloud, YouTube Music, Qobuz, Tidal, Radio &amp; Podcast (cùng Jellyfin / Subsonic) trong bố cục lưới ô lớn dễ bấm bằng một tay.</sub>
    </td>
    <td align="center" width="33%">
      <img src="tools/v1-emulator/public/showcase/showcase-streaming-search.png" width="210" alt="Streaming Search Results" /><br />
      <strong>Tìm kiếm nhanh, ảnh bìa HD</strong><br />
      <sub>Hiển thị chuẩn tiếng Việt có dấu, thumbnail sắc nét cùng menu thao tác nhanh để phát ngay hoặc quản lý danh sách phát.</sub>
    </td>
    <td align="center" width="33%">
      <img src="tools/v1-emulator/public/showcase/showcase-about.png" width="210" alt="System Info V3 Blade Nii" /><br />
      <strong>Thông tin V3 Blade Nii 2.6.2</strong><br />
      <sub>Logo thương hiệu nổi bật, nhận diện chuẩn TempoTec V3 Blaze · Dual AKM AK4493SEQ, thanh dung lượng microSD &amp; cập nhật OTA.</sub>
    </td>
  </tr>
</table>

#### 🎮 Giả lập GBA, Java J2ME, Mini-Game & Thú cưng ảo

<table>
  <tr>
    <td align="center" width="25%">
      <img src="tools/v1-emulator/public/showcase/showcase-gba.png" width="200" alt="GBA Emulator Pokemon Emerald" /><br />
      <strong>Giả lập GBA (gpSP)</strong><br />
      <sub>Chạy mượt Pokémon Emerald, Save/Load State có ảnh thu nhỏ, lưu SRAM an toàn ra microSD &amp; tùy chỉnh nút cứng / phím ảo.</sub>
    </td>
    <td align="center" width="25%">
      <img src="tools/v1-emulator/public/showcase/showcase-j2me.png" width="200" alt="Java J2ME Emulator" /><br />
      <strong>Game Java .jar / .jad</strong><br />
      <sub>Sống lại ký ức Nokia 6300 (Loạn 12 Sứ Quân…) với lõi nano_j2me tích hợp sẵn — không cần JVM rời, lưu RMS trực tiếp ra thẻ nhớ.</sub>
    </td>
    <td align="center" width="25%">
      <img src="tools/v1-emulator/public/showcase/showcase-flappy.png" width="200" alt="Flappy Bird Mini Game" /><br />
      <strong>Mini-Game giải trí sẵn có</strong><br />
      <sub>Flappy Bird, Sudoku (5 độ khó + thử sai không giới hạn), Rắn săn mồi vuốt rẽ hướng, 2048 &amp; Dino siêu nhẹ ngay trên máy.</sub>
    </td>
    <td align="center" width="25%">
      <img src="tools/v1-emulator/public/showcase/showcase-pet.png" width="200" alt="Virtual Pet Kanna" /><br />
      <strong>Thú cưng ảo Kanna (HD/Pixel)</strong><br />
      <sub>Phát nhạc để nuôi pet &amp; giữ chuỗi nghe mỗi ngày! Dễ dàng thêm nhân vật và nền động tùy chỉnh từ thư mục <code>/Pets/</code>.</sub>
    </td>
  </tr>
</table>

---

### ✨ Tính năng & Điểm khác biệt

Bản fork **V3 Blade Nii** được xây dựng trên nền **[Sonix Player](https://github.com/Jepl4r/sonix-player)** của **[Tartarus6](https://github.com/Tartarus6)** và bản port **[sonix-player-tempotec-v1](https://github.com/mr-f0xx/sonix-player-tempotec-v1)** của **[mr-f0xx](https://github.com/mr-f0xx)**, tối ưu hóa toàn diện cho màn hình `3.2" 320×480` và phần cứng **Dual AK4493SEQ** của **TempoTec V3 Blaze**.

<a id="diem-moi"></a>

#### 🌟 Điểm mới trong bản fork V3 Blade Nii

Các tính năng được **làm mới, mở rộng hoặc nâng cấp sâu** so với Sonix OS gốc và bản V1 của `mr-f0xx`:

- 🎧 **Tối ưu phần cứng gốc TempoTec V3 Blaze (`Dual AK4493SEQ`)** — tích hợp sẵn Gain 3 mức (`Low / Mid / High`, đã sửa biểu tượng & nhãn **`M Gain`** chuẩn), 6 bộ lọc số AK4493SEQ, NOS, DRE, DSD Gain compensation, **khôi phục đúng bộ lọc số & âm lượng DAC khi thoát ngủ**, **sửa đúng chiều phím cứng Trước / Tiếp (Prev / Next)** trên thân máy V3 Blaze, **dung lượng pin chuẩn `3500 mAh`**, **lọc codec Bluetooth Receiver theo đúng chiều thu** (tránh codec chỉ phát làm sập `bluealsa -p a2dp-sink`), **bảo vệ đèn nền Boot Logo**, giữ nguyên bản vá **LDAC (`libldacdec.so.1`)**, Bluetooth BR/EDR, `mount -o noatime`, **chạm 2 lần sáng màn hình**, và chuyển nhanh chế độ **USB Mass Storage / USB DAC / Chỉ sạc**.
- 💡 **Mapping LED RGB SGM31324 chuẩn TempoTec V3 Blaze (sửa kênh BGR + LED sạc khi tắt nguồn)** — đảo đúng thứ tự kênh BGR phần cứng giúp báo chính xác màu Vàng (PCM ≤ 48 kHz) và màu Đỏ khi sạc (kể cả khi tắt máy cắm sạc):
  | Màu LED | Trạng thái |
  | :--- | :--- |
  | Tắt | Standby hoặc đã tắt đèn |
  | Đỏ | Đang sạc |
  | Xanh dương nhạt | Đã bật / chờ phát nhạc |
  | Vàng | PCM ≤ 48 kHz |
  | Xanh lơ (Cyan) | Hi-Res PCM 88.2 – 192 kHz |
  | Cam | PCM ≥ 352.5 kHz |
  | Trắng | Giải mã DSD (DSD64 – DSD512) |
  | Xanh dương đậm | Giải mã MQA |
- 🔋 **Tự ngắt sạc khi đầy 100%** — tự động ngưng sạc pin qua chip AXP2101 khi đạt `100%` (máy vẫn nhận nguồn USB trực tiếp); chỉ sạc lại khi rút cắm lại cáp hoặc pin tụt xuống `≤ 95%` (hysteresis 5%, hoạt động cả trong OS lẫn màn sạc khi tắt máy; tôn trọng giới hạn sạc 80%).
- 🎨 **13 Player Themes đồng bộ toàn hệ thống & 7 System Themes (mới: Colorful / Sặc sỡ)** — thêm **Aura (Sáng/Tối)**, **Halo**, **CD Wave**, **Gallery**, **Punch**, **Vinyl** (đĩa xoay 30 FPS mượt); bổ sung theme **Colorful (Sặc sỡ)** phối nhiều màu lấy cảm hứng từ macOS Multicolor, tinh chỉnh lại độ tương phản **Sáng / Tối** vẫn giữ **bố cục & bộ biểu tượng nhiều lớp mặc định** (tách riêng kiểu nét mảnh **Tối giản (Nét mảnh) / Minimal Line** thành một bộ biểu tượng có sẵn trong *Cài đặt → Giao diện → Bộ biểu tượng*); logo thương hiệu **Giới thiệu** hiển thị tràn viền không khung trắng. Đổi theme Player tự đồng bộ sang **mini-player Trang chủ (`58px`)**, **Màn hình chờ / khóa** và **Nii Web Hub**. Bổ sung **Color Picker** tự kéo chọn màu nhấn.
- 🎛️ **Trung tâm điều khiển thiết kế lại cho màn 3.2"** — bố cục **3 nút/trang** (lên tới **27 nút / 9 trang**, không tốn thêm RAM) kèm **tên nút tự cuộn ngang lặp lại** nếu dài; thay mini-player cũ bằng thẻ theo dõi **RAM**, **microSD**, **nguồn phát**, các tác vụ **chạy ngầm/gây nóng máy** (*Wi-Fi, BT, SonixLink, Nii Web, Truyền tệp, AirPlay, DLNA, Bộ thu BT, High Gain, YT Keep-Alive*) và cả **plugin ngoài đang chạy** (chạm sẽ hỏi xác nhận trước khi dừng).
- 🎚️ **EQ 10 dải có Preset nhanh & Auto-EQ theo cổng ra** — dải 10 Preset chọn ngay trên màn EQ (*Phẳng, Rock, Pop, Jazz, Cổ điển, Dance, Âm trầm, Âm cao, Giọng hát, Acoustic*) và **Per-Output Auto-EQ** tự chuyển preset khi đổi giữa `3.5mm SE`, `4.4mm BAL`, Bluetooth và USB DAC (khi bật sẽ tự khóa bảng chỉnh tay). Bổ sung **Dạng lưới Thư viện 2 / 3 / 4 cột** cho **Album**, **Tất cả bài hát** và **Duyệt tệp**.
- 🔊 **Popup âm lượng toàn cục, Tùy biến một tay, Trang cập nhật FW & Tự kiểm tra OTA (2 lần/ngày)** — popup âm lượng hiển thị trên **mọi màn hình**, xoay màn hình **4 chiều (`0° / 90° / 180° / 270°`)**, cấu hình hướng vuốt (mặc định vuốt từ trên xuống mở EQ chi tiết), **chạm 2 lần vùng trống trên màn hình chính / khóa để tắt màn**, **trang cập nhật firmware riêng toàn màn hình** theo đúng màu **theme hệ thống** (hỗ trợ **vuốt phải quay lại**, hai nút kiểm tra OTA / Thẻ SD đặt giữa, release notes lên tới `6000` ký tự cuộn dọc mượt và ghim nút **Đồng ý cập nhật / Quay lại** ở dưới), kèm **tác vụ tự kiểm tra OTA ngầm mỗi 12 giờ khi có Wi-Fi** hiển thị thanh **Xem / Bỏ qua (`×`)** trên **Màn hình chính** & **Trung tâm điều khiển** (có nháy đèn LED báo bản mới; bật/tắt trong *Cài đặt → Hệ thống* hoặc *Nii Web Hub*).
- 🔤 **Phông chữ mặc định Google Noto Sans + Pixel (VT323) & Viết tay tích hợp trong ROM** — hiển thị chuẩn tiếng Trung, Nhật, Hàn, Thái, Ả Rập, Việt ngay cả khi chọn giao diện Tiếng Việt hay không gắn thẻ nhớ; thêm 2 phông đồng hồ **Pixel (VT323)** và **Viết tay** sẵn trong FW.
- 🖼️ **7 ảnh nền mặc định `320×480` & Bộ sưu tập vuốt xem trước** — tự chép 1 lần vào `/bg/` (xóa thoải mái), vuốt trái/phải xem trước mượt mà kèm Áp dụng / Cắt / Xóa.
- 📅 **Plugin Âm lịch Việt Nam (UTC+7) & Cá nhân hóa màn hình chính** — xem lịch âm, Can Chi, nổi bật **Giao thừa → Mùng 3 Tết** nền đỏ chữ vàng cùng ngày lễ VN (tự làm mới mỗi **1 giờ** khi bật); tùy chỉnh căn lề đồng hồ (`Trái / Giữa / Phải`), hiện giây (`HH:MM:SS`), ngày Âm lịch và **dòng chữ ký / thông tin cá nhân**.
- 🌐 **Nii — Web Control Hub riêng biệt (`Không dây → SonixLink → Nii`, cổng `:7800`)** — đặt gọn bên trong **SonixLink** dưới mục **Tính năng mở rộng · V3 Blade Nii** (dùng chung worker nên không tốn thêm RAM, tách biệt rõ với app SonixLink gốc). Thiết kế lại theo phong cách **shadcn/ui (Zinc + Dynamic Accent) ngoại tuyến** với **sidebar trái 216px trên PC** / bottom bar trên điện thoại, render 100% bằng JS phía trình duyệt (nhẹ cho V3 Blaze), hỗ trợ **Sáng / Tối**, đồng bộ **VI/EN**, **phông chữ đang dùng (`/api/font/active`)**, **ảnh bìa (`/api/art`)** và **13 Player Themes**; bổ sung loạt công cụ chỉnh sâu: **Pin & Bảo vệ sạc** (nhãn trạng thái sạc/ngắt trực tiếp, tự ngắt 100%, giới hạn 80%, giới hạn USB 500 mA, Deep Sleep, khóa phím khi tắt màn, menu giữ nguồn), **LED & Smart Visualizer Studio** (độ sáng đầy đủ **`1..10`**, tốc độ chuyển, 3 kiểu visualizer), **Gán lại phím cứng** (`/api/keymap` cho cả 5 nút cạnh + bấm đúp + Đặt lại), **công tắc Tự kiểm tra OTA (2 lần/ngày)**, **USB DAC** (46ms Low Latency), **Auto-EQ theo cổng ra**, **Dạng lưới tách riêng (Album / Tất cả bài hát / Duyệt tệp, 2/3/4 cột)**, **cấu hình đầy đủ Màn hình chính**, **YouTube Music Direct OAuth / Nhập thông minh / Custom Invidious URL / vùng đề xuất (`VN`)**, **Plugin ngoài**, Phông chữ, Ảnh nền, Logs & trích xuất khóa Tidal/Qobuz ngoại tuyến; **upload chia mảnh `1 MB`/chunk không giới hạn dung lượng**; bảo vệ gốc trong ROM + **Khôi phục WebUI từ FW**; khóa **PIN 6 ký tự** + tự khóa 60s khi sai 5 lần (`429`).
- 📲 **Wi-Fi Transfer nâng cấp** — sửa triệt để lỗi `ERR_CONNECTION_RESET` khi ghi đè file FLAC lớn, bổ sung **upload chia mảnh `2 MB`/chunk** có tự động thử lại, cùng **bộ lọc loại tệp** & **lối tắt thư mục nhanh** (`Music`, `Games`, `Games/GBA`, `Fonts`, `bg`, `Pets`, `Ebook` — tự hỏi tạo nếu thiếu) đồng bộ với Nii Web Hub.
- ▶️ **YouTube Music đăng nhập trực tiếp, tích hợp tài khoản & đa dự phòng** — hỗ trợ **Đăng nhập trực tiếp Google OAuth 2.0 Device Code (mã QR)** (hiện QR `google.com/device` ngay trên V3, thao tác qua Nii Web Hub, tự nạp `/ytmusic_oauth.ini` từ thẻ nhớ và tự gia hạn qua `refresh_token`), **Nhập phiên thông minh** (tự bóc tách từ `Copy as cURL` bash & Windows `cmd.exe`, `Copy as fetch`, `oauth.json` của `ytmusicapi`, Netscape `cookies.txt` và chuỗi `Cookie:`), cùng **4 tầng dự phòng phát nhạc** (LAN Relay, Invidious sẵn / **URL Invidious tùy chỉnh**, `WEB_REMIX` đăng nhập và InnerTube 4-client trực tiếp). Đầy đủ mục tài khoản: **Đề xuất (`FEmusic_home`)**, **Playlist của tôi (`FEmusic_liked_playlists`)**, **Lịch sử nghe (`FEmusic_history`)**, **phân trang tải thêm (`continuation` / tối đa 240 mục)**, **Radio Mix (`RDAMVM`)** và **đồng bộ nút Tim về tài khoản Google**; giữ khử trùng cookie theo domain, **Mini Cookie Jar** (`Set-Cookie`), hướng dẫn **Incognito** và nút **Hủy**.
- 🧩 **Plugin ngoài trên thẻ nhớ microSD (`dlopen` `.so` + Lazy Mode + Khiên bảo vệ 7 lớp + SDK)** — mặc định nạp theo yêu cầu (**Lazy**, `0 KB RAM` khi chưa mở) và cho phép bật/tắt **Tự khởi động cùng máy** ngay trên V3 (cài đặt trên máy luôn ưu tiên hơn manifest); được bảo vệ trước file `.so` hỏng/cụt/lỗi crash nhờ **khiên bảo vệ 7 lớp**: **xác thực `sha256` tùy chọn** (được `Makefile` của SDK tự động sinh và kiểm tra cả trên thẻ lẫn `/tmp`), **kiểm tra ELF 64-byte đầy đủ (`ET_DYN`, endianness, kiến trúc, giới hạn bảng header, `64 B .. 4 MB`)**, **chạy thử cách ly bằng tiến trình con `fork()`** (`alarm(3)` + `dlopen` + `dlsym` + kiểm tra ABI — nếu `.so` lỗi/segfault chỉ tiến trình con chết, máy không bị sập), **cờ `.loading` xuyên suốt** cho cả Autostart, Lazy mode & `on_open()` (tự động tắt nếu crash), **từ chối trùng `id`**, chép qua `/tmp/sonix-plugins/` tránh giới hạn `noexec` FAT32/exFAT (`4 MB`), và **nút thoát khẩn cấp `/Plugins/.disable`**. Build gói plugin tùy chọn bằng `./build-ubuntu.sh --plugins` (`dist/V3_Blade_Nii_Plugins_Pack.zip`) gồm bộ SDK thuần C ABI v1, `lunar-calendar`, **`sd_photo_gallery`**, `hello-plugin` và hướng dẫn cho AI tại [`sdk/sonix-plugin-sdk/PLUGIN_SDK_GUIDE.md`](sdk/sonix-plugin-sdk/PLUGIN_SDK_GUIDE.md).
- 🕹️ **Giả lập GBA (`gpSP`) & Java J2ME (`nano_j2me`) tích hợp sẵn + Lưu an toàn ra thẻ nhớ** — gán phím cứng V3, tùy chỉnh ẩn/hiện/vị trí phím ảo; ghi file an toàn cho FAT32/exFAT (`fsync` + flush định kỳ + fallback trực tiếp) trên cả GBA, Gearboy, Java RMS (`/Games/J2ME/Saves/`) và `config.c`.
- 🧩 **Mini-game & Tiện ích mới** — **Sudoku** (5 độ khó + nút trái tim thử sai không giới hạn), **Rắn săn mồi vuốt để rẽ hướng**, **Thú cưng ảo (Virtual Pet)** hỗ trợ cả **Pixel Art** lẫn **HD RGBA** (vd. Kanna `222×240`) + nền phòng tĩnh/động từ `/Pets/bg/`, **Ambient / Sleep Soundscapes** (tổng hợp bằng code C), **Pomodoro / Focus Timer** tự giảm âm lượng, **Analog VU Meter / Spectrum Visualizer**.
- 🛡️ **Chế độ hoạt động đặc thù (6 mode)** — chuyển nhanh tại *Cài đặt → Chế độ hoạt động đặc thù*, *Trung tâm điều khiển* hoặc *Nii Web Hub*: **Bình thường** (khôi phục toàn bộ), **Chỉ nghe nhạc Offline** (khóa cứng Wi-Fi, server ngầm/Nii Hub, streaming, game, LED nháy nhạc & plugin; bật standby & tắt màn 30s nếu đang tắt nhưng **giữ Bluetooth** & theme Standard), **Chỉ USB DAC** (tắt Wi-Fi/BT/LED nháy nhạc/chạm 2 lần, sáng ≤40%, tắt màn 30s, giao diện chuyên DAC kèm nút thoát), **Siêu tiết kiệm pin** (tắt Wi-Fi/BT/server/plugin/LED/crossfade/**chạm 2 lần mở màn**, sáng ≤20%, tắt màn 15s, standby + tự tắt 15p, giao diện gọn chỉ Nhạc & Cài đặt), **Tập trung & Ngủ** (offline, tắt LED/chạm 2 lần, sáng ≤25%, tắt màn 20s, standby + tự tắt 15p, Nhạc/EQ/Ambient/Pomodoro/Hẹn giờ + BT & Standard) và **Ngủ kèm Streaming** (giữ **Wi-Fi, Bluetooth & Streaming** cho YouTube/Podcast/Tidal khi ngủ, tắt server ngầm/plugin/LED/crossfade/chạm 2 lần, sáng ≤25%, tắt màn 20s, standby + tự tắt 15p kèm hẹn giờ tự tắt tùy chỉnh). Tự lưu & khôi phục cấu hình cũ khi quay về Bình thường hoặc chuyển chéo giữa các mode.
- 🗂️ **Log xoay vòng theo ngày & Gia cố độ ổn định** — mặc định **TẮT hoàn toàn** cho người dùng thường (**không ghi liên tục lên thẻ nhớ microSD**, không hại ROM/RAM); chỉ tự động bật log gọn theo ngày tại `.local/logs/sonix_YYYY-MM-DD.log` khi mở **Chế độ nhà phát triển** (hoặc tự bật tay; **tự xóa file cũ quá 2 ngày**, đồng bộ chậm 10s, giới hạn `2 MB`/ngày, riêng `last_crash.log` chỉ ghi 1 lần khi thực sự crash); giữ nguyên **đĩa xoay 30 FPS mượt mà kèm khử răng cưa & bóng đổ Aura**, loại bỏ `system()` fork 48 MB ở USB gadget sysfs, chặn `FBIOPAN_DISPLAY` khi màn hình đang tắt, tự park Wi-Fi mất kết nối sau 90s màn hình tối tránh bão roam/DHCP, xếp hàng đổi chế độ từ WebUI về luồng LVGL chính, hủy OTA khi rời màn hình đột ngột, giải phóng đúng ảnh bìa hàng chờ, mở khóa ALSA mutex khi unpause và tuần tự hóa luồng vẽ lời/bìa nhạc.
- 🌏 **Sắp xếp lại Streaming** — theo thứ tự ưu tiên **SoundCloud → YouTube Music → Qobuz → Tidal** (+ Jellyfin, Subsonic, Podcasts, Radio), hỗ trợ **13 ngôn ngữ** (mặc định Tiếng Anh).

<a id="vi-shared"></a>

#### 🤝 Kế thừa từ Sonix Player (Tartarus6) & bản V1 (mr-f0xx)

- **Nhạc & Thư viện:** duyệt thư mục nhớ vị trí, Album / Nghệ sĩ / Thể loại / Lưới bìa 2×2, Playlist, Yêu thích, Thống kê nghe nhạc, Smart Mix, Gapless, Crossfade mượt đồng đều âm lượng, ReplayGain (gồm Opus R128), vòng lặp A-B, hẹn giờ ngủ.
- **Âm thanh & DSP:** 10-band Graphic EQ, Parametric EQ (PEQ, 2 profile), AutoEq, MSEB (MageSound 8-Ball), Soundfield, Crossfeed, Balance L/R, Mono, DSD (DSF/DFF), ALAC, FLAC, WAV, MP3, Opus, Ogg Vorbis, APE, WavPack, AIFF, CUE nhiều tệp & USB-C DAC ngoài.
- **Lời bài hát & Streaming nền:** lời nhúng hoặc LRCLIB (overlay vuốt trái, chỉnh cỡ chữ & offset `0.1s`), Tidal, Qobuz, SoundCloud, Jellyfin, Subsonic / Navidrome, Podcasts (kèm offline catcher), Internet Radio (FLAC).
- **Sách nói & E-Book:** quản lý Audiobook (nhớ vị trí, bookmark, tốc độ phát) và trình đọc sách `.epub`.
- **Không dây:** Wi-Fi, tai nghe/loa Bluetooth, Bluetooth Receiver chạy nền, AirPlay, DLNA casting/renderer, Listen Together, Last.fm & ListenBrainz scrobbling.
- **Tiện ích, Game & Bảo mật:** Gearboy (GB/GBC), Flappy Bird, 2048, Dino, Tape Deck, Tag Manager, Calculator, Notes, Vault (AES-256), xem video MPEG-1 (`.mpg`), Custom Theme `.ini`, Icon Sets, SD Card Health Benchmark, Battery Profiler & cập nhật OTA từ GitHub Releases.

---

<a id="vi-stock"></a>

### 🔍 Tự tìm & chuẩn bị Firmware gốc (v1.3)

Vì lý do bản quyền, kho mã nguồn này **không cung cấp file firmware gốc `.upt`** và **không tự ghép sẵn khóa API Tidal / Qobuz**. Hiện trang chủ TempoTec chỉ đăng trực tiếp bản **v1.2** và phát bản **v1.3** qua OTA, nên để lấy đúng file firmware gốc **v1.3**, hãy làm lần lượt theo các bước sau:

1. Truy cập [trang tải firmware chính thức của TempoTec](https://www.tempotec.net/pages/firmware-download) và tải đúng **"TempoTec V3 Blaze Firmware V1.2"** (KHÔNG chọn bản `V3 V1.0` thường).
2. Chép file `v3_analog_2025.upt` (bản **v1.2**) vào thư mục gốc thẻ nhớ microSD, rồi cài lên máy qua **Cài đặt → Hệ thống → Cập nhật firmware → Từ thẻ SD** *(bỏ qua bước này nếu máy của bạn đang ở sẵn firmware gốc v1.2)*.
3. Kết nối Wi-Fi cho **TempoTec V3 Blaze** (đang chạy firmware gốc v1.2), sau đó vào **Cài đặt → Hệ thống → Cập nhật firmware → Cập nhật OTA**.
4. Chờ máy chủ OTA của TempoTec trả về và tải gói firmware gốc **v1.3** (`v3_analog_2025.upt`) xuống thẻ nhớ microSD.
5. **Lưu giữ lại file v1.3 ngay lập tức:** chép file `v3_analog_2025.upt` (**v1.3**) vừa tải từ thẻ nhớ sang máy tính/nơi lưu trữ dự phòng (hãy hủy/tạm dừng trước khi máy tự khởi động lại, hoặc rút thẻ chép ra ngay sau khi tải xong trước khi file bị xóa) và đổi tên bản sao thành `v3_analog_2025.upt.stock` để dùng khi tự build hoặc trích xuất khóa Tidal/Qobuz ngoại tuyến.
6. *(Khuyên dùng)* Kiểm tra mã SHA-256 phải khớp với bản V3 Blaze v1.3:
   ```bash
   sha256sum v3_analog_2025.upt.stock
   # Kỳ vọng: 5aa1bf262e9241737086076eef0f238e54e75ae226fa0c845d126de11ac01e95
   ```
7. **Tidal / Qobuz:** Trình đóng gói mặc định **TẮT** trích xuất khóa gốc (`SONIX_EMBED_STOCK_KEYS=0`) để bản public luôn sạch. Nếu bạn tự build cho mục đích cá nhân và muốn tự xử lý khóa riêng, hãy tự cấu hình `streaming-keys.ini` hoặc chủ động truyền biến môi trường `SONIX_EMBED_STOCK_KEYS=1` khi chạy packer trên máy cá nhân.

---

<a id="vi-install"></a>

### 📦 Cài đặt, OTA & Khôi phục Firmware

> **Chuyển từ firmware mod khác sang:** Khuyên bạn nên quay về firmware gốc **v1.3** sạch (hoặc đặt lại phân vùng `/data` / dọn `.local/` cũ trên thẻ nhớ) trước khi flash V3 Blade Nii. File `.upt` chỉ ghi đè **kernel chính (`xImage`) và `rootfs`**, còn phân vùng dữ liệu người dùng `/data` (cấu hình Wi-Fi/BT/script cũ) và `.local/` trên thẻ nhớ vẫn được giữ lại nên có thể gây xung đột.

#### Cách 1: Tải bản build sẵn từ GitHub Releases
1. Mở mục **[GitHub Releases](https://github.com/rulios-niim/VN-tempotec-v3-blade-nii/releases)**.
2. Tải `v3_analog_2025.upt` (và đối chiếu `v3_analog_2025_md5.txt`).
3. Chép `v3_analog_2025.upt` vào **thư mục gốc** thẻ nhớ microSD (FAT32 / exFAT).
4. Cắm thẻ vào **TempoTec V3 Blaze** (pin ≥ 50%).
5. Vào **Cài đặt → Cập nhật hệ thống → Chọn file .upt trên thẻ nhớ** và xác nhận. Chờ máy tự cài đặt và khởi động lại (~2–3 phút).

#### Cách 2: Cập nhật OTA trực tiếp qua Wi-Fi
- Từ phiên bản đã cài **V3 Blade Nii**, máy được cấu hình sẵn nguồn OTA trỏ tới:
  `rulios-niim/VN-tempotec-v3-blade-nii` (`ota-repo` trong `system-info.json` và `DEFAULT_REPO` trong `src/system/device/ota.c`).
- Kết nối Wi-Fi → vào **Cài đặt → Cập nhật hệ thống → Cập nhật OTA (V3 Blade Nii)**.
- **Tự kiểm tra OTA ngầm (2 lần/ngày):** khi bật (mặc định BẬT) và có Wi-Fi, máy tự kiểm tra GitHub Releases mỗi **12 giờ** rồi hiện thanh thông báo **Xem / Bỏ qua (`×`)** trên **Màn hình chính** & **Trung tâm điều khiển** (kèm nháy LED báo bản mới). Có thể tắt/bật trong **Cài đặt → Hệ thống** hoặc **Nii Web Hub**.
- Máy sẽ tự kiểm tra release mới nhất trên GitHub Releases, tải `v3_analog_2025.upt`, kiểm tra SHA-256 rồi khởi động lại vào Recovery.

#### Khôi phục về Firmware gốc & Cứu máy (Recovery)
- **Quay về firmware gốc:** chép file firmware gốc vào **thư mục gốc thẻ nhớ** với tên `v3_analog_2025.upt` rồi vào **Cài đặt → Hệ thống → Cập nhật firmware → Từ thẻ SD**. Bản chính thức **v1.2** có tại [trang firmware TempoTec](https://www.tempotec.net/pages/firmware-download) (chọn đúng *"TempoTec V3 Blaze Firmware V1.2"*, không phải `V3 V1.0`); bản **v1.3** được cập nhật qua OTA từ đó.
- **Nếu máy không khởi động được (Recovery cứng):** tắt hẳn máy, giữ đồng thời **Nút Nguồn (`Power`) + Nút Bài trước (`Previous track`)** qua khỏi logo TempoTec cho đến khi màn hình cập nhật (updater) xuất hiện.
- **Lưu ý quan trọng:** bất kỳ file `v3_analog_2025.upt` hợp lệ nào nằm ở thư mục gốc thẻ nhớ sẽ được **tự động flash ngay mà không hỏi lại**, vì vậy hãy kiểm tra kỹ file trước khi vào Recovery. Gói `.upt` **chỉ ghi phân vùng kernel chính và rootfs**; **bootloader và phân vùng recovery không bao giờ bị động tới**.

---

<a id="vi-build"></a>

### 🛠 Hướng dẫn tự Build trên Ubuntu

Yêu cầu: **Ubuntu 22.04 / 24.04** (hoặc Debian tương đương), trống ≥ 4 GB và file `v3_analog_2025.upt.stock` bạn đã tự chuẩn bị.

#### 1. Cài công cụ build
```bash
git clone https://github.com/rulios-niim/VN-tempotec-v3-blade-nii.git
cd VN-tempotec-v3-blade-nii
chmod +x build-ubuntu.sh sonix-packer/*.sh
./build-ubuntu.sh --install-deps
```

#### 2. Build bằng dòng lệnh (CLI)
```bash
./build-ubuntu.sh --stock /duong/dan/toi/v3_analog_2025.upt.stock
```
Lệnh trên **chỉ build firmware** (không tự động build plugin ngoài). Kết quả nằm trong `dist/`:
- `v3_analog_2025.upt`
- `v3_analog_2025_md5.txt`

Để build riêng gói plugin ngoài microSD (tùy chọn, sau khi đã có toolchain từ bước trên):
```bash
./build-ubuntu.sh --plugins
```
Kết quả: `dist/V3_Blade_Nii_Plugins_Pack.zip`

> Tắt bản vá cảm ứng đa điểm `gt9xx_touch.ko` nếu muốn giữ driver 1 ngón gốc:
> ```bash
> SONIX_DISABLE_MULTITOUCH=1 ./build-ubuntu.sh --stock /duong/dan/toi/v3_analog_2025.upt.stock
> ```

#### 3. Chạy Web Emulator + Build trực tiếp trên trình duyệt (Local / SSH)
```bash
./build-ubuntu.sh --web-emulator
```
- Mặc định chạy tại cổng **`9090`** (đổi cổng bằng `PORT=8080 ./build-ubuntu.sh --web-emulator`).
- Mở SSH tunnel từ máy tính cá nhân nếu build trên VPS/server:
  ```bash
  ssh -L 9090:127.0.0.1:9090 <user>@<server-ip>
  ```
- Truy cập `http://localhost:9090` (mặc định hiển thị giao diện Demo công khai gọn sạch; thêm **`?dev=1`** trên server local để mở bảng **Build Firmware V3**, **SonixLink** và **Live Logs**).

#### 4. Build bản Web Emulator tĩnh (GitHub Pages)
- Đã có sẵn workflow **[`.github/workflows/deploy-emulator.yml`](.github/workflows/deploy-emulator.yml)** tự động build WebAssembly và deploy lên GitHub Pages khi push lên nhánh `main` (hoặc chạy thủ công).
- Bản tĩnh trên GitHub Pages tự động bật **chế độ Demo công khai** (`public-demo-mode`): ẩn các tab nội bộ (`Firmware V3`, `Live USB`, `Video`), ẩn nút `SonixLink (:7800)` và bảng `Live Logs`, chỉ giữ lại trải nghiệm giao diện, phần cứng mô phỏng, thẻ nhớ ảo, phím tắt và tab **Thông tin & Nguồn**.
- Hoặc build thủ công trên Ubuntu (yêu cầu cài sẵn Emscripten SDK):
  ```bash
  ./build-ubuntu.sh --web-static
  # Xuất tại: dist/pages/
  ```

---

<a id="vi-guides"></a>

### 📖 Hướng dẫn thêm Game, Pet, YouTube Music & Tiện ích

#### 1. Kết nối Nii Web Hub (điện thoại iOS / Android / PC)
> *Lưu ý:* **Nii** (`Không dây → SonixLink → Nii`) là giao diện Web Hub mở rộng riêng của V3 Blade Nii, **tách biệt với SonixLink** (dùng để kết nối ứng dụng SonixLink gốc trên điện thoại).
1. Kết nối V3 Blaze cùng mạng Wi-Fi với điện thoại hoặc máy tính.
2. Vào **Không dây → SonixLink → Nii** và bật **Nii Web Hub** → màn hình hiện **IP**, **mã QR** và **mã PIN 6 ký tự** (ngẫu nhiên mỗi lần bật).
3. Truy cập `http://<IP-V3>:7800` — giao diện **shadcn/ui (Zinc + Dynamic Accent) ngoại tuyến** kèm **sidebar trái 216px trên PC** (trên iPhone Safari có thể chọn *Chia sẻ → Thêm vào màn hình chính* để dùng như app; có nút **☾ / ☀** đổi giao diện Sáng / Tối).
4. Mặc định Web UI ở chế độ **Chỉ xem**; muốn chỉnh sâu — **Pin & Bảo vệ sạc** (gồm tự ngắt 100%), **LED & Smart Visualizer Studio (`1..10`)**, **Gán lại phím cứng**, **Tự kiểm tra OTA (2 lần/ngày)**, DAC/MSEB/EQ/PEQ, quản lý tệp, YouTube Music, bật tắt plugin — hãy bật **Cho phép điều khiển qua Web** trong **Không dây → SonixLink → Nii** và nhập mã 6 ký tự.

#### 2. Đăng nhập & dùng YouTube Music (OAuth QR, Nhập thông minh & Đa dự phòng)
- **Cách A — Đăng nhập trực tiếp Google OAuth 2.0 Device Code (mã QR, khuyên dùng):**
  1. Tạo Project mới tại [console.cloud.google.com/projectcreate](https://console.cloud.google.com/projectcreate) (đặt tên bất kỳ, ví dụ `V3-Blade-Nii` → nhấn **Create**).
  2. Bật **YouTube Data API v3** tại [console.cloud.google.com/apis/library/youtube.googleapis.com](https://console.cloud.google.com/apis/library/youtube.googleapis.com) (chọn đúng project vừa tạo → nhấn **Enable**).
  3. Thiết lập màn hình đồng ý (OAuth Consent) tại [console.cloud.google.com/auth/overview](https://console.cloud.google.com/auth/overview) (chọn **External**), rồi vào [Audience / Test users](https://console.cloud.google.com/auth/audience) thêm Gmail dùng YouTube Music.
  4. Tạo **OAuth Client ID** tại [console.cloud.google.com/auth/clients](https://console.cloud.google.com/auth/clients) → **Create client** → chọn loại **TVs and Limited Input devices** → **Create**.
  5. Dán Client ID & Secret vào **Nii Web Hub → YouTube Music → Direct OAuth** (hoặc chép `/ytmusic_oauth.ini` vào gốc thẻ microSD — firmware không gán cứng secret nào), bắt đầu đăng nhập, quét **mã QR** (`google.com/device`) và nhập mã hiển thị trên màn hình. Token tự động gia hạn qua `refresh_token`.
- **Cách B — Nhập phiên thông minh (cURL / fetch / `oauth.json` / `cookies.txt` ẩn danh):**
  1. Mở **Cửa sổ Ẩn danh (Incognito / Private)** trên máy tính (tránh dùng trình duyệt chính vì PC tự xoay `__Secure-1PSIDTS` làm V3 hết phiên sau 10–20 phút).
  2. Đăng nhập `https://music.youtube.com`, sau đó sao chép bất kỳ request `music.youtube.com` nào qua DevTools (**`Copy as cURL`** bash hoặc Windows `cmd.exe`, hay **`Copy as fetch`**), dùng file **`oauth.json`** của `ytmusicapi`, hoặc mở `https://www.youtube.com/robots.txt` và xuất **`cookies.txt`** (Netscape) bằng **Get cookies.txt LOCALLY**.
  3. Dán hoặc tải lên tại **Nii Web Hub → YouTube Music → Quick Import** rồi lưu. **Đóng ngay cửa sổ ẩn danh (KHÔNG bấm Đăng xuất / Sign out)**.
- **Đa tầng dự phòng khi phát nhạc:** V3 hỗ trợ song song 4 tầng độc lập — **LAN Relay**, **Invidious sẵn / URL Invidious tùy chỉnh** (chỉnh trong Nii Web Hub), **`WEB_REMIX` đăng nhập** và **InnerTube 4-client trực tiếp** — đảm bảo nếu một cách bị chặn vẫn có cách khác dùng ngay.
- Trên V3, bấm **Kiểm tra phiên đăng nhập** để xác nhận đồng hồ hệ thống và token/cookie hợp lệ. Dùng nút **Hủy** nếu bài tải lâu.

#### 3. Thiết lập Tidal & Qobuz (Trích xuất khóa từ `v3_analog_2025.upt.stock`)
Vì lý do bản quyền, V3 Blade Nii **không phát tán khóa độc quyền** của HiBy và **không tải firmware gốc từ internet**. Bạn tự trích xuất ngoại tuyến ngay trên máy từ chính tệp firmware gốc của bạn:
1. Chép tệp firmware gốc **`v3_analog_2025.upt.stock`** vào **thư mục gốc** thẻ nhớ microSD (`/v3_analog_2025.upt.stock`) hoặc vào **`/stock/v3_analog_2025.upt.stock`** *(cũng hỗ trợ tên `v3_stock.upt`, `v3_original.upt`, `v3_blaze_stock.upt`, hoặc `v3_analog_2025.upt` nằm trong `/stock/` / `/firmware/`)*.
2. Trên V3 Blaze, mở **Tidal** hoặc **Qobuz** rồi bấm **Thiết lập từ firmware gốc** — *hoặc* thao tác từ xa tại **Nii Web Hub → Cài đặt → Tidal & Qobuz → Trích xuất khóa từ thẻ microSD**.
3. Máy sẽ tự đọc `/usr/bin/hiby_player` trực tiếp ngoại tuyến từ tệp `.upt.stock` trên thẻ nhớ, tách cặp khóa Tidal & Qobuz và lưu vào `streaming-keys.ini` (dùng được ngay, không cần khởi động lại). Sau khi xong, bạn có thể xóa tệp `v3_analog_2025.upt.stock` trên thẻ để tiết kiệm ~44 MB.

#### 4. Thêm & chơi Game (GB / GBC / GBA / Java J2ME)
- Chép ROM đúng thư mục trên thẻ nhớ:
  - `/Games/GB/` → Game Boy (`.gb`)
  - `/Games/GBC/` → Game Boy Color (`.gbc`)
  - `/Games/GBA/` → Game Boy Advance (`.gba`)
  - `/Games/J2ME/` → Game Java (`.jar`, `.jad`)
- Trong game, mở menu để **Save/Load State**, chọn bảng màu / lọc LCD-grid, **gán nút cứng V3** hoặc **ẩn/hiện & di chuyển phím ảo**.
- Dữ liệu lưu tự ghi an toàn (`fsync`) vào `/Games/Saves/` (GB/GBC/GBA) và `/Games/J2ME/Saves/` (RMS Java).

#### 5. Tạo & thêm Thú cưng ảo (Virtual Pet) mới
1. Tạo thư mục `/Pets/<ten_pet>/` trên microSD (ví dụ `/Pets/kanna/`).
2. Đặt ảnh **PNG nền trong suốt (RGBA)** theo tên hoạt ảnh:
   - **Nhiều frame rời**: `idle_0.png`..`idle_3.png`, `walk_0.png`..`walk_3.png`, `happy_0.png`..`happy_3.png`, `sleep_0.png`..`sleep_3.png`.
   - **Hoặc 1 ảnh / sprite strip ngang**: `idle.png`, `walk.png`, `happy.png`, `sleep.png` (hoặc `sprite.png`).
3. Tạo file `pet.ini` trong thư mục pet:
   ```ini
   name=Kanna
   mode=hd          # hd (sắc nét tới 280px, VD 222×240) | pixel | auto
   max_h=240        # chiều cao tối đa hiển thị (64–280)
   scale=2          # tùy chọn hệ số phóng to pixel (1–6)
   ```
4. **Đổi nền phòng Pet tùy chỉnh**:
   - Nền tĩnh: chép ảnh `.png`/`.jpg` vào `/Pets/bg/`.
   - Nền động: tạo thư mục `/Pets/bg/<ten_nen>/` gồm tối đa 6 ảnh + file `bg.ini` chứa `fps=4` (từ `1` đến `8`).
5. Mở app **Pet → Tùy chỉnh** trên V3 để chọn pet hoặc nền mới (có sẵn `/Pets/pikachu/` để bạn tự chỉnh màu).

#### 6. Podcasts, Radio, Sách nói (Audiobooks), EPUB, Ảnh nền & Font
- **Podcasts**: vào *Nhạc trực tuyến → Podcasts* để duyệt show, thêm RSS feed, tải offline và đặt hẹn giờ ngủ.
- **Radio tùy chỉnh**: tạo file `/radio.txt` trên gốc thẻ nhớ (mỗi dòng gồm tên đài & URL stream).
- **Sách nói (Audiobooks)**: chép thư mục sách nói (MP3/M4B/M4A…) vào thẻ nhớ rồi vào *Sách nói → Quét thư viện*.
- **EPUB**: chép `.epub` vào `/Books/`.
- **Ảnh nền**: sẵn 7 ảnh nền `320×480` tự chép vào `/bg/` (xóa thoải mái), vuốt trái/phải xem trước trong *Cài đặt → Ảnh nền* hoặc tải lên qua SonixLink Web UI.
- **Phông chữ**: mặc định **Google Noto Sans** (kèm fallback Trung/Nhật/Hàn/Thái/Ả Rập); chép `.ttf`/`.otf` vào `/Fonts/` hoặc tải lên qua SonixLink Web UI.
- **PEQ & Theme**: chép file APO `.txt` vào `/PEQ/` và theme/icon vào `/Themes/`.

#### 7. Cài & Tự phát triển Plugin ngoài trên thẻ nhớ (`/Plugins/`)
Hệ thống hỗ trợ nạp **plugin mở rộng (`.so`) trực tiếp từ thẻ nhớ microSD** mà không cần build lại firmware, phân tách rõ 2 tab **Mặc định** và **Ngoài (SD)** trong **Cài đặt → Plugin** (cũng có lối tắt tại **Thêm → Plugin thẻ nhớ**):
- **Tài liệu SDK đầy đủ (kèm prompt mẫu gửi cho AI):** [`sdk/sonix-plugin-sdk/PLUGIN_SDK_GUIDE.md`](sdk/sonix-plugin-sdk/PLUGIN_SDK_GUIDE.md)
- **Header C ABI v1:** [`sdk/sonix-plugin-sdk/include/sonix_plugin_api.h`](sdk/sonix-plugin-sdk/include/sonix_plugin_api.h)
- **Các plugin mẫu thực tế sẵn sàng biên dịch:**
  - **Âm lịch Việt Nam** *(đã tách thành plugin ngoài, tự tích hợp công tắc hiện ngày âm trên màn hình chính và làm mới mỗi 1 giờ)*: [`sdk/sonix-plugin-sdk/examples/lunar-calendar/`](sdk/sonix-plugin-sdk/examples/lunar-calendar/)
  - **Thư viện Ảnh thẻ nhớ (`SD Photo Gallery`)** *(quét & xem toàn bộ ảnh JPEG/PNG trên thẻ microSD; thay thế plugin video)*: [`sdk/sonix-plugin-sdk/examples/photo-gallery/`](sdk/sonix-plugin-sdk/examples/photo-gallery/)
  - **Hello Plugin (tối giản)**: [`sdk/sonix-plugin-sdk/examples/hello-plugin/`](sdk/sonix-plugin-sdk/examples/hello-plugin/)
- **Cách cài:** giải nén gói **`V3_Blade_Nii_Plugins_Pack.zip`** (build riêng bằng `./build-ubuntu.sh --plugins` hoặc tải từ Releases) hoặc chép `plugin.ini` + `plugin.so` vào `/Plugins/<ten_plugin>/` trên thẻ microSD, sau đó vào **Cài đặt → Plugin → Ngoài (SD) → Quét lại**, bật công tắc và nhấn **Mở**. Mặc định plugin chạy chế độ **Lazy** (`0 KB RAM` khi chưa mở); có thể bật **Tự khởi động cùng máy** cho từng plugin ngay trên V3 (ưu tiên hơn thiết lập trong `plugin.ini`). Plugin đang chạy cũng hiện trong **Trung tâm điều khiển** để dừng nhanh (có hộp thoại xác nhận).
- **Lưu ý bảo mật:** plugin ngoài chạy mã gốc (`.so`) trực tiếp trong tiến trình máy nghe nhạc. Chỉ cài plugin từ nguồn tin cậy và luôn giữ bản sao lưu thẻ nhớ.

---

### 🌡️ Nhiệt độ, Pin & Lưu ý khi dùng nhiều tính năng cùng lúc

TempoTec V3 Blaze sử dụng chip DAC đôi **AK4493SEQ** trong thân máy nhỏ gọn cùng CPU đơn nhân **Ingenic X1600E (64 MB RAM)**. Khi nghe nhạc cục bộ với màn hình tắt, các tác vụ đồ họa/UI và hoạt ảnh xoay đĩa 30 FPS đều tự tạm dừng (`0% CPU`); tuy nhiên một số tính năng **vốn dĩ tiêu tốn nhiều tài nguyên hơn** và sẽ làm máy ấm lên nhanh hơn nếu bật đồng thời:

| Nhóm tính năng / Tổ hợp | Mức nhiệt / Pin | Giải thích & Lưu ý |
| :--- | :---: | :--- |
| **Dual AK4493SEQ + 4.4mm Balanced + High Gain** | 🟠 Ấm vừa (35–42 °C) | Mạch khuếch đại analog công suất cao tự sinh nhiệt tự nhiên khi kéo tai nghe/IEM khó kéo hoặc phát **DSD256/512, PCM 352.8–384 kHz**. |
| **Vừa sạc pin vừa nghe nhạc / USB DAC đang sạc** | 🔴 Nóng hơn rõ rệt | Nhiệt sạc từ mạch nguồn (PMIC) cộng dồn với nhiệt tầng DAC/Amp. Nên bật **Tự ngắt sạc khi đầy 100%** (sạc lại ở `≤ 95%` hoặc rút cắm lại), **Giới hạn sạc 80%**, hoặc **Ngắt sạc khi làm USB DAC** (biểu tượng tia sét trong trang DAC). |
| **Wi-Fi + SonixLink Web UI / Truyền tệp / AirPlay / DLNA / Streaming** *(YouTube Music, Tidal, Qobuz, SoundCloud)* | 🔴 Cao | Chip Wi-Fi SDIO phải hoạt động liên tục để nhận/phát dữ liệu và duy trì server nền. Tắt bớt dịch vụ không dùng khi nghe offline. |
| **Bluetooth LDAC (660/990 kbps) / BT Receiver + Wi-Fi bật cùng lúc** | 🔴 Cao | Hai chuẩn dùng chung chip vô tuyến 2.4 GHz nên vừa nóng hơn vừa dễ nhiễu/rớt kết nối. Nên tắt Wi-Fi khi chỉ nghe Bluetooth. |
| **Cộng dồn nhiều bộ lọc DSP** *(PEQ + MSEB + EQ 10 dải + Soundfield + Crossfeed)* | 🟠 Trung bình – Cao | Mỗi buffer âm thanh phải đi qua nhiều thuật toán xử lý trên CPU đơn nhân, đặc biệt nặng với file Hi-Res. Chỉ nên bật các bộ lọc thực sự cần. |
| **Bật sáng màn hình với hoạt ảnh / Giả lập** *(đĩa xoay 30 FPS Aura/Vinyl/Halo, VU Meter/Spectrum, GBA/GB/J2ME, Video MPEG-1)* | 🟠 Trung bình – Cao | Render đồ họa phần mềm và giả lập ăn nhiều CPU + đèn nền. Tắt màn hình là máy tự dừng hoàn toàn các timer đồ họa này. |
| **Plugin ngoài (`/Plugins/`) đặt chế độ `Autostart`** | 🟡 Tùy plugin | Plugin tự khởi động sẽ chiếm một phần trong **64 MB RAM** và có thể chạy tác vụ nền. Nên để mặc định **`Lazy` (mở mới chạy)** trừ khi cần hiển thị tiện ích ngoài màn hình chính (như Âm lịch). |
| **Chế độ nhà phát triển (`Ghi log ra microSD`)** | 🟡 Nhẹ (ghi thẻ nhớ) | Đã **tắt mặc định** cho người dùng thường để tránh ghi thẻ liên tục. Chỉ bật khi cần bắt lỗi (tự chia file theo ngày và xóa log cũ hơn 2 ngày). |

**Mẹo giúp máy luôn mát & tối ưu pin:**
- **Tối ưu sẵn trong firmware:** Khi màn hình tắt, hệ thống cưỡng chế tạm dừng timer đồ họa/hoạt ảnh 30 Hz của LVGL (ngay cả khi tự chuyển bài); **tầng analog AK4493SEQ tự ngắt tuyến (`Output Port Switch = 0`)** khi tạm dừng lâu hoặc dừng hẳn; poll trạng thái Wi-Fi đã kết nối giãn lên **8 giây (sáng màn) / 30 giây (tắt màn, bỏ qua `signal_poll`)**; **SonixLink / Nii Web Hub** tự tắt sau **30 phút không dùng khi chạy pin**; **mặc định tắt màn hình 30 giây** trên V3 Blaze (chạm đúp để đánh thức); `ntpdate` giãn 1 giờ kèm backoff `ipapi.co` tối đa 6 giờ (HTTP 429); OTA dùng `HTTP/1.1` + `gzip`. Cơ chế **bảo vệ nhiệt 3 tầng** đọc nhiệt độ sysfs / **ADC chip AXP2101** mỗi 15 giây (hiện trong Trung tâm điều khiển & `/api/system`): **52 °C** hạ dòng sạc 500 mA (nhả ở ≤ 46 °C), **60 °C** tạm ngưng sạc (≤ 50 °C), **68 °C** hạ độ sáng ≤ 25% và dừng các server mạng nền (≤ 58 °C). Lưu ý tầng analog **Dual AK4493SEQ** vẫn ấm nhẹ tự nhiên khi phát Hi-Res 96 kHz/24-bit liên tục dù chưa cắm tai nghe.
- Vuốt từ cạnh dưới mở **Trung tâm điều khiển → Chạy ngầm / Nguồn gây nóng** để xem nhanh các dịch vụ/plugin đang chạy và nhấn tắt trực tiếp.
- Vào **Cài đặt → Chế độ hoạt động** và chọn **Chỉ nghe nhạc offline** (ngắt Wi-Fi/dịch vụ/game/plugin nhưng vẫn giữ Bluetooth & EQ) hoặc **Siêu tiết kiệm pin** cho những buổi nghe dài.
- **Chuyển từ `carmine-bin/sonix-player-tempotec-v3-blaze`:** Cả hai bản đều giữ nguyên kernel gốc v1.3 và dùng chung `/usr/data/device_config.ini`. Cài đè V3 Blade Nii hoàn toàn an toàn cho kernel/rootfs; tuy nhiên nếu còn cài đặt cũ (như `screen_off=off`), bạn nên đặt lại cài đặt trong *Cài đặt → Hệ thống* hoặc chọn lại một Chế độ hoạt động sau khi flash.

---

### 📁 Cấu trúc thẻ nhớ microSD

```text
/
├── Music/              # Nhạc (FLAC, DSD, MP3, WAV, OPUS, WV, M4A...)
├── Videos/             # Video MPEG-1 (.mpg, .mpeg, .mpe, .mpv, .m1v)
├── Plugins/            # Plugin mở rộng ngoài (/Plugins/<id>/plugin.ini + plugin.so)
├── radio.txt           # Danh sách đài Radio tùy chỉnh (tên + URL stream)
├── bg/                 # Ảnh nền tùy chỉnh (.jpg, .png — khuyên dùng 320×480)
├── Fonts/              # Phông chữ tùy chỉnh (.ttf, .otf — gói sẵn tại dist/SD_Card_Fonts/)
├── Pets/               # Thú cưng ảo tải từ thẻ nhớ
│   ├── <ten_pet>/
│   │   ├── pet.ini     # Cấu hình name, mode=hd|pixel|auto, max_h=240, scale
│   │   └── *.png       # Frame RGBA (idle, walk, happy, sleep)
│   └── bg/             # Nền phòng Pet tĩnh (.png/.jpg) hoặc thư mục ảnh động (+ bg.ini)
├── Games/
│   ├── GB/             # ROM Game Boy (.gb)
│   ├── GBC/            # ROM Game Boy Color (.gbc)
│   ├── GBA/            # ROM Game Boy Advance (.gba)
│   ├── J2ME/           # Game Java (.jar, .jad)
│   │   └── Saves/      # Dữ liệu lưu RMS riêng từng game Java
│   └── Saves/          # File lưu .sav, .state1 & ảnh thu nhỏ GB/GBC/GBA
├── Books/              # Sách điện tử (.epub)
├── Themes/             # Theme & bộ icon tùy chỉnh
├── PEQ/                # Preset Parametric EQ (.txt định dạng APO)
├── Notes/              # Ghi chú
├── Screenshots/        # Ảnh chụp màn hình trên thiết bị
├── v3_analog_2025.upt.stock # (Tùy chọn) FW gốc để trích xuất khóa Tidal/Qobuz — xóa sau khi xong
└── SonixLink/          # Giao diện Web UI (tự đồng bộ khi khởi động)
```

---

### 🐛 Báo lỗi & Đóng góp

- Khi gặp lỗi, hãy mở **[GitHub Issues](https://github.com/rulios-niim/VN-tempotec-v3-blade-nii/issues)** kèm:
  - Phiên bản firmware đang dùng & ảnh chụp màn hình.
  - Các bước tái hiện lỗi.
  - Tệp nhật ký lỗi (bật **Ghi log ra microSD** trong tùy chọn nhà phát triển hoặc tải từ tab Hệ thống trong SonixLink).
- Mọi Pull Request cải tiến đều được chào đón theo giấy phép **GPL-3.0**.

---

<a id="vi-credits"></a>

### 🙏 Credits & Giấy phép

Dự án **V3 Blade Nii** tồn tại nhờ nền tảng mã nguồn mở tuyệt vời từ cộng đồng:

- **Lõi gốc Sonix Player:** [Jepl4r/sonix-player](https://github.com/Jepl4r/sonix-player) & [Tartarus6](https://github.com/Tartarus6)
- **Cảm hứng & Port TempoTec:** [mr-f0xx/sonix-player-tempotec-v1](https://github.com/mr-f0xx/sonix-player-tempotec-v1) ([mr-f0xx](https://github.com/mr-f0xx))
- **Tham khảo bản vá lõi TempoTec V3 Blaze:** [carmine-bin/tempotec-v3-blaze-mod](https://github.com/carmine-bin/tempotec-v3-blaze-mod)
- **Phát triển, tùy biến V3 Blaze & Việt hoá:** **Seiiin.o [Niim]** — [rulios-niim/VN-tempotec-v3-blade-nii](https://github.com/rulios-niim/VN-tempotec-v3-blade-nii)
- **Thư viện & Lõi giả lập tích hợp:** LVGL 9.6 · gpSP (GBA) · Gearboy (GB/GBC) · nano_j2me (J2ME) · SQLite · FreeType · Opus · WavPack · stb_image

Phát hành theo giấy phép **[GPL-3.0](LICENSE)** giống như dự án gốc.
