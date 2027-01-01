# V3 Blade Nii — External microSD Plugin SDK Guide (ABI v1)

**🌐 English** · **[🇻🇳 Xem bản Tiếng Việt bên dưới ↓](#tieng-viet)**

> Standardized developer guide (English & Vietnamese) for humans **and AI coding assistants** to build external microSD plugins (`.so`) running natively on **TempoTec V3 Blaze** (`V3_ANALOG_2025`, Ingenic X1600E MIPS32r2, glibc 2.22, 64 MB RAM, `320×480` LCD) **without rebuilding the firmware**.

---

## 1. microSD Directory Layout

Place each plugin inside its own folder under `<SD_ROOT>/Plugins/`:

```text
<SD_ROOT>/Plugins/
  └── my_plugin/
      ├── plugin.ini     # Required manifest
      ├── plugin.so      # Compiled shared library (MIPS32r2 for V3 Blaze)
      └── assets/        # (Optional) plugin-specific data files
```

### FAT32 / exFAT & 7-Layer Safety Shield (`v2.6.0+`)

Because microSD cards are typically mounted `noexec`, the firmware automatically stages `plugin.so` into `/tmp/sonix-plugins/<id>.so` (`chmod 0755`, capped at `4 MB`) before calling `dlopen()`. Every external plugin is protected by a **7-layer safety shield**:

1. **Emergency bypass (`/Plugins/.disable`)**: create an empty `.disable` file inside `<SD_ROOT>/Plugins/` to skip loading all external plugins on boot.
2. **Duplicate ID & path-traversal rejection**: two folders sharing the same `id` are flagged `EXTPLUGIN_ERROR` (`duplicate plugin id`) and blocked so configs and `/tmp/<id>.so` never collide; `/` and `..` in `entry` are rejected.
3. **Full 64-byte ELF header & size bounds check**: verifies file size (`64 B .. 4 MB`), magic `\x7fELF`, little-endian (`ei_data == 1`), `ET_DYN`, target architecture (`MIPS32` on V3 Blaze), and overflow-safe program/section header table bounds inside the file size (immediately rejecting truncated or corrupt `.so` binaries).
4. **Optional SHA-256 verification**: `sdk/sonix-plugin-sdk/Makefile` automatically appends `sha256 = <64 hex>` to `dist/Plugins/<id>/plugin.ini`; the firmware verifies it on the microSD card (Lazy mode) **and** on the staged `/tmp/<id>.so` copy before loading.
5. **Isolated `fork()` pre-flight probe**: before calling `dlopen()` inside `sonix_player`, the firmware probes `dlopen` + `dlsym` + `abi_version` in a disposable child process with `alarm(3)`. If a `.so` is corrupt or its constructor segfaults/hangs, **only the child dies** — the player stays alive and auto-disables the offending plugin (`Crashed`).
6. **Persistent `.loading` sentinel (Autostart, Lazy & `on_open()`)**: written with `fsync()` before loading **and** before invoking `on_open()`, then cleared on success. If a crash happens mid-load or mid-open, the plugin is automatically disabled on the next scan.
7. **Staging size cap (`4 MB`)**: prevents oversized/corrupt binaries from filling `/tmp` RAMFS.

---

## 2. Manifest Format (`plugin.ini`)

```ini
[plugin]
id = my_plugin
name = My Awesome Plugin
version = 1.0.0
author = Your Name
description = Short single-line summary shown in SD Plugins manager.
entry = plugin.so
min_abi = 1
```

| Field | Required | Description |
|---|---|---|
| `id` | Yes | Characters `a-z A-Z 0-9 _ -` only, max 47 chars. Used as the config key under `[extplugins]`. |
| `name` | Yes | Display name shown in the `SD Plugins` manager. |
| `version` | No | Defaults to `1.0.0`. |
| `author` | No | Author name. |
| `description` | No | Short one-line description. |
| `entry` | No | `.so` filename (no `/` or `..`). Defaults to `plugin.so`. |
| `min_abi` | No | Minimum ABI version required (currently `1`). |
| `sha256` | No | 64-character hex SHA-256 checksum of `plugin.so`. Auto-written by `sdk/sonix-plugin-sdk/Makefile` into `dist/Plugins/<id>/plugin.ini`; invalid format or mismatch blocks loading. |
| `lazy` | No | Defaults to `1` (**Lazy / On-demand**: 0 KB RAM at boot, `dlopen()` only when tapped **Open**). Setting `0` (or `autostart = 1`) is only a hint — **the device Autostart toggle on V3 always takes priority and defaults to off**. |

---

## 3. Pure C ABI Contract (`sonix_plugin_api.h`)

A pure C header with **zero LVGL dependency**, available at:
- `sdk/sonix-plugin-sdk/include/sonix_plugin_api.h`
- `sonix-player/src/system/addons/sonix_plugin_api.h`

Every plugin **must export exactly one entry symbol**:

```c
const sonix_plugin_info_t *sonix_plugin_register(void);
```

### `sonix_plugin_host_t` Function Table

| Field / Function | Purpose |
|---|---|
| `abi_version` | Always `SONIX_PLUGIN_ABI_VERSION` (`1u`). |
| `firmware_version` | Running firmware version string (e.g. `"2.6.0"`). |
| `screen_width`, `screen_height` | Display dimensions (`320`, `480` on V3 Blaze). |
| `sd_root()` | microSD card root path (e.g. `"/mnt/sd_0"`). |
| `log(tag, fmt, ...)` | Writes to `stderr` / V3 system log. |
| `config_get(sec, key, fallback)` | Reads a setting from `device_config.ini`. |
| `config_set(sec, key, val)` | Writes a setting (use a dedicated section matching your `id`). |
| `config_save()` | Atomically persists config to storage (`fsync`). |
| `tr(key)` | Looks up a localized string for the active system language. |
| `toast_info(msg)` / `toast_error(msg)` | Shows a brief toast notification on screen. |
| `audio_get_info(&out)` | Reads playback snapshot (`playing`, `paused`, `volume`, `position_ms`, `duration_ms`, `title`, `artist`, `album`, `path`). |
| `audio_play_pause()` / `audio_next()` / `audio_prev()` | Transport controls. |
| `audio_set_volume(vol)` | Sets output volume (`0..100`). |
| `audio_play_file(path)` | Opens and plays an audio file from microSD. |
| `screen_create()` | Creates a themed `lv_obj_t *` screen with swipe-back gesture attached. |
| `screen_switch(scr)` | Switches to that screen. |
| `screen_back()` | Navigates back to the previous screen. |
| `gui_post(fn, user)` | Marshals a callback from a worker thread onto the LVGL GUI thread (mandatory when using background threads). |
| `homescreen_set_subline(id, text, rgb_hex)` | Sets/updates/clears a colored text subline beneath the Home Screen clock (`rgb_hex == 0` uses default `0xC8DCFF`, `text == ""` clears it). |
| `picture_open_file(path)` | Launches the firmware's native full-screen JPEG/PNG image viewer for a file on microSD. |

> The main firmware binary is linked with `-Wl,--export-dynamic`, so plugins compiled with `USE_LVGL=1` (matching LVGL `9.6.0` headers) can construct native LVGL widgets directly inside `host->screen_create()`.

### Included Reference Examples
- **`examples/lunar-calendar/` (`lunar_calendar`)**: Full Vietnamese Lunar Calendar (UTC+7), with an optional Home Screen subline toggle via `homescreen_set_subline()` (updates on boot and every **1 hour**). Runs Lazy by default; enable **Autostart** in **Settings → Plugins → SD Plugins** if you want the lunar date shown right after boot.
- **`examples/photo-gallery/` (`sd_photo_gallery`)**: Scans JPEG/PNG images across microSD (`/Pictures`, `/Photos`, `/DCIM`, `/bg`, `/Screenshots`, and root) and opens them full-screen via `picture_open_file()`. *(Replaces a video plugin because V3 Blaze hardware is not suited for software video decoding.)*
- **`examples/hello-plugin/` (`hello_plugin`)**: Minimal ABI v1 reference plugin (no LVGL headers required).

Build all 3 example plugins together (and optionally pack `dist/V3_Blade_Nii_Plugins_Pack.zip` via `./build-ubuntu.sh --plugins`):
```bash
cd sdk/sonix-plugin-sdk
make target    # Outputs dist/Plugins/<id>/{plugin.ini,plugin.so} with auto-computed sha256
```

---

## 4. Building Plugins (`Makefile`)

### For TempoTec V3 Blaze (MIPS32r2 / glibc 2.22)
```bash
cd sdk/sonix-plugin-sdk/examples/hello-plugin
make target
# Or with custom LVGL widgets:
make target USE_LVGL=1
```

### For Linux Host Emulator (`x86_64` / `arm64`)
```bash
make host
```

> Note: The **WebAssembly browser emulator (GitHub Pages)** cannot `dlopen()` native `.so` libraries; it lists discovered manifests marked as unsupported.

---

## 5. V3 Blaze Hardware Safety Rules (64 MB RAM)

1. **Conserve RAM**: Avoid holding large buffers (`> 2 MB`); free all allocations and delete created `lv_obj_t` screens inside `on_deinit()`.
2. **Thread safety**: NEVER call LVGL APIs directly from a background `pthread`; always dispatch through `host->gui_post()`.
3. **glibc 2.22 compatibility**: Use the bundled Rockbox MIPS32r2 cross-compiler (`-march=mips32r2 -mno-madd4 -fPIC -shared`).
4. **Never block the UI thread**: Run heavy network/disk I/O on a detached `pthread` (`pthread_detach`).
5. **`320×480` touch layout**: Use `36–44 px` minimum touch targets, `LV_LABEL_LONG_WRAP` or `LV_LABEL_LONG_DOT`, and always provide a Back button / swipe-right gesture.
6. **Safe microSD writes**: Use `fflush()` + `fsync()` + `fclose()` after writing to FAT32/exFAT; never keep files open for writing continuously.
7. **Security & stability reminder (`dlopen`)**: Once verified and opened, `.so` plugins execute **in-process (no OS sandbox)**. Only install plugins from trusted sources, keep microSD backups, and recompile `USE_LVGL=1` plugins after major LVGL or toolchain upgrades.

---

## 6. Copy-Paste Prompt for AI Assistants

Attach `sonix_plugin_api.h` and this file along with the prompt below:

```text
You are writing an external microSD C plugin (.so) for V3 Blade Nii firmware
on the TempoTec V3 Blaze (320x480 LCD, Ingenic X1600E MIPS32r2, glibc 2.22,
64 MB RAM).

Strictly follow Sonix Plugin ABI v1 (`sonix_plugin_api.h`):
- Export `const sonix_plugin_info_t *sonix_plugin_register(void);`
- Return `abi_version = SONIX_PLUGIN_ABI_VERSION` (1).
- Use `host->config_get/set/save` under a dedicated section matching `id`.
- Keep RAM usage under 1-2 MB, never touch LVGL from worker threads (use
  `host->gui_post`), and release all resources + delete created screens in
  `on_deinit()`.
- Design any LVGL 9.6.0 UI cleanly for 320x480 touch (min 36-44 px buttons,
  proper wrapping, Back button calling `host->screen_back()`).
- Use pure LF line endings.

Deliver:
1. `plugin.ini`
2. `<plugin_id>.c`
3. `Makefile` (supporting `make target` MIPS32r2 and `make host`)

Plugin goal: <DESCRIBE YOUR PLUGIN FEATURE HERE>
```

---

<a id="tieng-viet"></a>

## 🇻🇳 Hướng dẫn Tiếng Việt

[↑ Back to English](#v3-blade-nii--external-microsd-plugin-sdk-guide-abi-v1)

> Tài liệu chuẩn hóa dành cho lập trình viên **và các trợ lý AI** để tạo plugin ngoài (`.so`) chạy trực tiếp trên **TempoTec V3 Blaze** (`V3_ANALOG_2025`, Ingenic X1600E MIPS32r2, glibc 2.22, 64 MB RAM, LCD `320×480`) mà **không cần build lại firmware**.

### 1. Cấu trúc thư mục trên thẻ nhớ microSD

Mỗi plugin đặt trong một thư mục riêng dưới `/Plugins/`:

```text
<SD_ROOT>/Plugins/
  └── my_plugin/
      ├── plugin.ini     # Manifest bắt buộc
      ├── plugin.so      # Thư viện động đã biên dịch (MIPS32r2 cho V3 Blaze)
      └── assets/        # (Tùy chọn) dữ liệu riêng của plugin
```

> **Lưu ý FAT32 / exFAT (`noexec`)**: Firmware tự động sao chép `plugin.so` sang `/tmp/sonix-plugins/<id>.so` kèm `chmod 0755` (giới hạn tối đa `4 MB`) trước khi gọi `dlopen()`.
> **Khiên bảo vệ 7 lớp chống hỏng/crash hệ thống (`v2.6.0+`)**:
> 1. **Nút thoát khẩn cấp (`/Plugins/.disable`)**: chỉ cần tạo file rỗng `.disable` trong thư mục `<SD>/Plugins/` để bỏ qua toàn bộ plugin ngoài khi khởi động.
> 2. **Từ chối trùng `id` & chặn path traversal**: hai thư mục trùng `id` sẽ báo lỗi `duplicate plugin id` để không ghi đè cấu hình hay `/tmp/<id>.so`.
> 3. **Kiểm tra header ELF đầy đủ (`64 byte`) & kích thước file**: kiểm tra magic `\x7fELF`, endianness little-endian, `ET_DYN`, kiến trúc (`MIPS32` trên V3), kích thước `64 B .. 4 MB` và giới hạn bảng program/section header nằm gọn trong kích thước file để loại bỏ ngay file `.so` cụt/lỗi.
> 4. **Xác thực SHA-256 tùy chọn**: `Makefile` tự ghi trường `sha256 = <64 hex>` vào `dist/Plugins/<id>/plugin.ini`; firmware kiểm tra lại mã băm trên thẻ nhớ (khi ở chế độ Lazy) **và** trên bản sao `/tmp/<id>.so` trước khi nạp.
> 5. **Chạy thử cách ly bằng tiến trình con (`fork()` pre-flight probe)**: trước khi gọi `dlopen()` trong tiến trình chính, firmware mở thử `dlopen` + `dlsym` + kiểm tra `abi_version` trong 1 tiến trình con có `alarm(3)`. Nếu `.so` bị hỏng hoặc constructor segfault/treo, **chỉ tiến trình con chết** — máy V3 không bị sập, plugin tự động bị tắt và báo `Crashed`.
> 6. **Cờ `.loading` xuyên suốt (gồm Lazy mode & `on_open()`)**: cờ `.loading` được ghi xuống thẻ nhớ (kèm `fsync`) trước khi nạp **và** trước khi gọi `on_open()`. Ở chế độ Lazy lẫn Autostart, nếu lần trước bị crash giữa chừng, plugin sẽ tự động bị **tắt (auto-disabled)** ở lần quét sau.
> 7. **Giới hạn dung lượng staging `/tmp` (`4 MB`)**: ngăn file rác/lỗi làm tràn RAMFS `/tmp`.

### 2. Định dạng `plugin.ini`

| Trường | Bắt buộc | Mô tả |
|---|---|---|
| `id` | Có | Chỉ gồm `a-z A-Z 0-9 _ -`, tối đa 47 ký tự. Dùng làm key lưu trạng thái bật/tắt trong `[extplugins]`. |
| `name` | Có | Tên hiển thị trên màn hình `SD Plugins`. |
| `version` | Không | Mặc định `1.0.0`. |
| `author` | Không | Tên tác giả. |
| `description` | Không | Mô tả ngắn gọn. |
| `entry` | Không | Tên file `.so` (không chứa `/` hoặc `..`). Mặc định `plugin.so`. |
| `min_abi` | Không | Phiên bản ABI tối thiểu (hiện tại là `1`). |
| `sha256` | Không | Mã băm SHA-256 (64 ký tự hex) của `plugin.so`. Được `sdk/sonix-plugin-sdk/Makefile` tự động ghi vào `dist/Plugins/<id>/plugin.ini`; nếu sai định dạng hoặc không khớp, firmware sẽ từ chối nạp. |
| `lazy` | Không | Mặc định `1` (**Lazy / On-demand**: không nạp vào RAM khi khởi động, chỉ `dlopen()` khi bấm Mở). Đặt `0` (hoặc `autostart = 1`) chỉ mang tính gợi ý — **cài đặt Autostart trên máy V3 luôn ưu tiên và mặc định tắt**. |

### 3. Hợp đồng C ABI (`sonix_plugin_api.h`)

Mỗi plugin **bắt buộc export đúng 1 hàm**: `const sonix_plugin_info_t *sonix_plugin_register(void);`. Các hàm trong `sonix_plugin_host_t` tương ứng y hệt bảng tiếng Anh phía trên (`sd_root`, `log`, `config_get/set/save`, `tr`, `toast_info/error`, `audio_*`, `screen_create/switch/back`, `gui_post`, `homescreen_set_subline`, `picture_open_file`).

Build nhanh cả 3 plugin mẫu (và đóng gói tùy chọn bằng `./build-ubuntu.sh --plugins`):
```bash
cd sdk/sonix-plugin-sdk
make target    # Xuất sẵn vào dist/Plugins/<id>/{plugin.ini,plugin.so} kèm sha256
```

### 4. Quy tắc an toàn phần cứng V3 Blaze (64 MB RAM)

1. **Tiết kiệm RAM**: Tránh cấp phát buffer lớn (`> 2 MB`); giải phóng toàn bộ bộ nhớ và xóa `lv_obj_t` trong `on_deinit()`.
2. **Thread safety**: KHÔNG bao giờ gọi hàm LVGL trực tiếp từ `pthread` nền; luôn đi qua `host->gui_post()`.
3. **Tương thích glibc 2.22**: Dùng cross-compiler Rockbox MIPS32r2 (`-march=mips32r2 -mno-madd4 -fPIC -shared`) đi kèm repo.
4. **Không khóa UI**: Các tác vụ mạng/I/O nặng chạy trong `pthread` tách biệt (`pthread_detach`).
5. **Bố cục `320×480`**: Nút bấm tối thiểu `36–44 px`, `LV_LABEL_LONG_WRAP` hoặc `LV_LABEL_LONG_DOT`, luôn có nút Quay lại / cử chỉ vuốt phải.
6. **Ghi file thẻ nhớ an toàn**: Dùng `fflush()` + `fsync()` + `fclose()` sau khi ghi file trên FAT32/exFAT.
7. **Cảnh báo bảo mật (`dlopen`)**: Plugin `.so` sau khi qua kiểm tra vẫn chạy **trực tiếp trong tiến trình firmware (không có sandbox)**. Chỉ cài plugin từ nguồn tin cậy, luôn giữ bản sao lưu thẻ nhớ, và biên dịch lại plugin có dùng `USE_LVGL=1` sau các bản nâng cấp LVGL lớn.
