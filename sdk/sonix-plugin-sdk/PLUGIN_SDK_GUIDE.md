# V3 Blade Nii — External microSD Plugin SDK Guide (ABI v1)

> Tài liệu chuẩn hóa (Tiếng Việt & English) dành cho lập trình viên **và các trợ lý AI** để tạo plugin ngoài (`.so`) chạy trực tiếp trên **TempoTec V3 Blaze** (`V3_ANALOG_2025`, Ingenic X1600E MIPS32r2, glibc 2.22, 64 MB RAM, LCD `320×480`) mà **không cần build lại firmware**.

---

## 1. Cấu trúc thư mục trên thẻ nhớ microSD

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

---

## 2. Định dạng `plugin.ini`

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
| `lazy` | Không | Mặc định `1` (chế độ **Lazy / On-demand**: không nạp vào RAM khi khởi động, chỉ `dlopen()` khi bấm Mở). Đặt `0` (hoặc `autostart = 1`) chỉ mang tính gợi ý — **cài đặt Autostart trên máy V3 luôn ưu tiên và mặc định tắt** để tiết kiệm RAM/pin. |

---

## 3. Hợp đồng C ABI (`sonix_plugin_api.h`)

Header thuần C, **không phụ thuộc LVGL**, nằm tại:
- `sdk/sonix-plugin-sdk/include/sonix_plugin_api.h`
- `sonix-player/src/system/addons/sonix_plugin_api.h`

Mỗi plugin **bắt buộc export đúng 1 hàm**:

```c
const sonix_plugin_info_t *sonix_plugin_register(void);
```

### Bảng hàm `sonix_plugin_host_t`

| Hàm / Trường | Mục đích |
|---|---|
| `abi_version` | Luôn bằng `SONIX_PLUGIN_ABI_VERSION` (`1u`). |
| `firmware_version` | Chuỗi phiên bản FW (vd. `"2.6.0"`). |
| `screen_width`, `screen_height` | Kích thước màn hình (`320`, `480` trên V3 Blaze). |
| `sd_root()` | Đường dẫn gốc thẻ nhớ microSD (vd. `"/mnt/sd_0"`). |
| `log(tag, fmt, ...)` | Ghi log vào `stderr` / log hệ thống của V3. |
| `config_get(sec, key, fallback)` | Đọc cấu hình từ `device_config.ini`. |
| `config_set(sec, key, val)` | Ghi cấu hình (dùng section riêng theo `plugin_id`). |
| `config_save()` | Lưu cấu hình an toàn xuống thẻ nhớ (`fsync`). |
| `tr(key)` | Tra chuỗi đa ngôn ngữ hiện hành của hệ thống. |
| `toast_info(msg)` / `toast_error(msg)` | Hiện thông báo popup nhanh trên màn hình. |
| `audio_get_info(&out)` | Đọc trạng thái đang phát (`playing`, `paused`, `volume`, `position_ms`, `duration_ms`, `title`, `artist`, `album`, `path`). |
| `audio_play_pause()` / `audio_next()` / `audio_prev()` | Điều khiển phát nhạc. |
| `audio_set_volume(vol)` | Chỉnh âm lượng (`0..100`). |
| `audio_play_file(path)` | Mở và phát trực tiếp 1 file âm thanh trên thẻ nhớ. |
| `screen_create()` | Tạo 1 `lv_obj_t *` màn hình mới có sẵn theme và cử chỉ vuốt quay lại. |
| `screen_switch(scr)` | Chuyển sang màn hình đó. |
| `screen_back()` | Quay về màn hình trước. |
| `gui_post(fn, user)` | Đẩy callback từ worker thread về LVGL GUI thread (bắt buộc nếu dùng thread nền). |
| `homescreen_set_subline(id, text, rgb_hex)` | Hiển thị/cập nhật/xóa dòng phụ có màu ngay dưới đồng hồ Màn hình chính (`rgb_hex == 0` dùng màu mặc định `0xC8DCFF`, `text == ""` để xóa). |
| `picture_open_file(path)` | Mở trình xem ảnh toàn màn hình có sẵn của firmware (JPEG/PNG) cho 1 file trên thẻ nhớ. |

> Binary chính được link với `-Wl,--export-dynamic`, do đó plugin biên dịch với `USE_LVGL=1` (cùng header LVGL `9.6.0`) có thể tạo widget LVGL trực tiếp bên trong `host->screen_create()`.

### Các plugin mẫu sẵn có
- **`examples/lunar-calendar/` (`lunar_calendar`)**: Âm lịch Việt Nam đầy đủ (đã tách khỏi firmware gốc), kèm công tắc bật/tắt ngày âm ngay trên Màn hình chính qua `homescreen_set_subline()` (cập nhật ngay khi khởi động và làm mới mỗi **1 giờ**). Mặc định chạy Lazy; bật **Autostart** trong **Cài đặt → Plugins → Plugin ngoài (SD)** nếu muốn hiện ngày âm ngay khi bật máy.
- **`examples/photo-gallery/` (`sd_photo_gallery`)**: Quét toàn bộ ảnh JPEG/PNG trên thẻ microSD (`/Pictures`, `/Photos`, `/DCIM`, `/bg`, `/Screenshots` và thư mục gốc) và mở toàn màn hình bằng `picture_open_file()`. *(Thay thế plugin video do phần cứng V3 Blaze không phù hợp giải mã video.)*
- **`examples/hello-plugin/` (`hello_plugin`)**: Plugin mẫu tối giản thuần ABI v1 (không cần header LVGL).

Build nhanh cả 3 plugin cùng lúc (và tự động đóng gói thành `dist/V3_Blade_Nii_Plugins_Pack.zip` khi chạy `./build-ubuntu.sh --stock ...`):
```bash
cd sdk/sonix-plugin-sdk
make target    # Xuất sẵn vào dist/Plugins/<id>/{plugin.ini,plugin.so}
```

---

## 4. Cách biên dịch (`Makefile`)

### Cho TempoTec V3 Blaze (MIPS32r2 / glibc 2.22)
```bash
cd sdk/sonix-plugin-sdk/examples/hello-plugin
make target
# Hoặc có giao diện LVGL tùy chỉnh:
make target USE_LVGL=1
```

### Cho trình giả lập Linux Host (x86_64 / arm64)
```bash
make host
```

> Lưu ý: Bản **WebAssembly (GitHub Pages)** không hỗ trợ `dlopen()` file `.so` gốc nên sẽ chỉ liệt kê manifest kèm nhãn không hỗ trợ.

---

## 5. Quy tắc an toàn phần cứng V3 Blaze (64 MB RAM)

1. **Tiết kiệm RAM**: Tránh cấp phát buffer lớn liên tục (> 2 MB); giải phóng toàn bộ bộ nhớ và xóa `lv_obj_t` trong `on_deinit()`.
2. **Thread safety**: KHÔNG bao giờ gọi hàm LVGL trực tiếp từ `pthread` nền; luôn đi qua `host->gui_post()`.
3. **Tương thích glibc 2.22**: Dùng cross-compiler Rockbox MIPS32r2 (`-march=mips32r2 -mno-madd4 -fPIC -shared`) đi kèm repo.
4. **Không khóa UI**: Các tác vụ mạng/I/O nặng nên chạy trong `pthread` tách biệt (`pthread_detach`).
5. **Bố cục `320×480`**: Màn hình cảm ứng nhỏ, ưu tiên nút bấm tối thiểu `36–44 px`, `LV_LABEL_LONG_WRAP` hoặc `LV_LABEL_LONG_DOT`, và luôn có nút Quay lại / cử chỉ vuốt phải.
6. **Ghi file thẻ nhớ an toàn**: Dùng `fflush()` + `fsync()` + `fclose()` sau khi ghi file trên FAT32/exFAT; không giữ file mở ghi liên tục.
7. **Cảnh báo bảo mật & ổn định (`dlopen`)**: Plugin `.so` chạy **trực tiếp trong tiến trình firmware (không có sandbox)** — một lỗi con trỏ hay rò rỉ bộ nhớ sẽ làm sập cả trình phát nhạc. Chỉ cài plugin từ nguồn tin cậy, luôn giữ bản sao lưu thẻ nhớ, và nếu nâng cấp LVGL hoặc toolchain ở bản FW lớn thì cần biên dịch lại các plugin có dùng `USE_LVGL=1`.

---

## 6. Prompt mẫu gửi cho AI (Copy & Paste)

Bạn có thể gửi trực tiếp file `sonix_plugin_api.h` và `PLUGIN_SDK_GUIDE.md` kèm đoạn prompt sau cho bất kỳ AI nào:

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

Plugin goal: <MÔ TẢ TÍNH NĂNG BẠN MUỐN TẠO Ở ĐÂY>
```

---

## English Quick Summary

Drop compiled plugins into `<SD>/Plugins/<id>/` with `plugin.ini` and `plugin.so`, then open **More → SD Plugins** (or **Settings → Plugins → SD Plugins**) to enable, rescan, or launch them.

- **Lazy / On-demand by default**: plugins start in `READY` state (0 KB RAM, 0% CPU) until the user taps **Open**. Per-plugin **Autostart at boot** can be toggled on the V3 device (device setting overrides manifest `lazy` default). Running plugins also appear in the **Control Centre** where tapping asks for confirmation before stopping them.
- **FAT32/exFAT safe**: firmware copies `plugin.so` to `/tmp/sonix-plugins/<id>.so` (`0755`) before `dlopen()`, bypassing `noexec` mounts.
- **Crash-loop protection & 7-layer safety shield (`v2.6.0+`)**: validates file size (`64 B .. 4 MB`), full 64-byte ELF `ET_DYN`/endianness/header bounds, rejects duplicate `id`s, verifies optional `sha256` checksums (auto-populated by `Makefile`), runs an isolated `fork()` pre-flight probe (`alarm(3)` + `dlopen` + `dlsym` + ABI check) so corrupt/crashing `.so` constructors only kill the disposable child process, wraps `on_init()` **and** `on_open()` with a persistent `.loading` sentinel across both Autostart and Lazy modes, and honors `<SD>/Plugins/.disable` as a one-file emergency bypass.
- **Pure C ABI v1** (`sonix_plugin_api.h`): storage, logging, config persistence, translations, toasts, playback snapshot/control, screen creation/switching, `gui_post()`, `homescreen_set_subline()`, and `picture_open_file()`.
- **Full LVGL access**: firmware links with `-Wl,--export-dynamic`, so `USE_LVGL=1` plugins can build rich native 320×480 screens.
- **`V3_Blade_Nii_Plugins_Pack.zip`**: automatically built and zipped alongside firmware releases by `./build-ubuntu.sh --stock ...`.
- See `examples/hello-plugin/`, `examples/lunar-calendar/`, and `examples/photo-gallery/` for working references.
