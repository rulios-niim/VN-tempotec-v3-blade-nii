<div align="center">

<img src="docs/assets/v3-blade-nii-logo.png" alt="V3 Blade Nii" width="420" />

# V3 Blade Nii 2.5.0

**Custom Open-Source Firmware dành riêng cho TempoTec V3 Blaze**  
*(3.2" `320×480` LCD · Dual AK4493SEQ · Ingenic X1600E MIPS32r2 · 64 MB RAM)*

[![Version](https://img.shields.io/badge/version-2.5.0-ffb000?style=flat-square)](https://github.com/rulios-niim/VN-tempotec-v3-blade-nii/releases)
[![Device](https://img.shields.io/badge/ONLY%20FOR-TempoTec%20V3%20Blaze-ef4444?style=flat-square)](https://www.tempotec.net/products/tempotec-v3-blaze)
[![UI](https://img.shields.io/badge/UI-LVGL%209.6-3584e4?style=flat-square)](https://lvgl.io/)
[![License](https://img.shields.io/badge/license-GPL--3.0-22c55e?style=flat-square)](LICENSE)

**🇻🇳 Tiếng Việt** · **[🌐 English Version Below ↓](#english-version)**

[Cảnh báo](#-cảnh-báo-quan-trọng--miễn-trừ-trách-nhiệm) · [Showcase](#-hình-ảnh-thực-tế-showcase) · [Tính năng](#-tính-năng-nổi-bật) · [Firmware gốc](#-tự-tìm--chuẩn-bị-firmware-gốc) · [Cài đặt & OTA](#-cài-đặt-ota--khôi-phục-firmware) · [Tự Build](#-hướng-dẫn-tự-build-trên-ubuntu) · [Hướng dẫn thêm nội dung](#-hướng-dẫn-thêm-game-pet-youtube-music--tiện-ích) · [Thẻ nhớ](#-cấu-trúc-thẻ-nhớ-microsd) · [Credits](#-credits--giấy-phép)

</div>

---

> **English below:** **V3 Blade Nii 2.5.0** is a personal GPL-3.0 firmware fork of [Sonix Player](https://github.com/Jepl4r/sonix-player) built, tested, and verified **EXCLUSIVELY for the TempoTec V3 Blaze (`V3_ANALOG_2025`, `320×480`, Dual AK4493SEQ)**. **Do not flash onto TempoTec V1, standard V3, or any other model.** No stock firmware `.upt` or proprietary Tidal/Qobuz keys are distributed in this repo. Always keep a full stock backup before flashing. **[Read the full English README below ↓](#english-version)**

---

## ⚠️ Cảnh báo quan trọng & Miễn trừ trách nhiệm

> [!CAUTION]
> **CHỈ XÂY DỰNG, KIỂM THỬ VÀ HỖ TRỢ DUY NHẤT MODEL `TempoTec V3 Blaze` (`V3_ANALOG_2025`)**  
> Tuyệt đối **KHÔNG** flash bản firmware này lên TempoTec V1, TempoTec V3 bản thường hoặc bất kỳ máy nghe nhạc nào khác để tránh nguy cơ hỏng máy (brick).

> [!WARNING]
> **Tuyên bố miễn trừ trách nhiệm (Disclaimer):**
> - Đây là phiên bản **firmware mod lại theo nhu cầu cá nhân**, được chia sẻ mở để cộng đồng cùng tham khảo và trải nghiệm, do đó **có thể vẫn phát sinh lỗi ngoài ý muốn**.
> - Trước khi bắt đầu, hãy **đọc kỹ toàn bộ hướng dẫn**, luôn chuẩn bị sẵn **bản sao lưu firmware gốc (`v3_analog_2025.upt`)** và **sao lưu dữ liệu quan trọng trên thẻ nhớ microSD**.
> - Đảm bảo pin thiết bị **≥ 50%** và tuyệt đối không tắt nguồn hoặc rút thẻ nhớ trong lúc cập nhật.
> - Người dùng hoàn toàn tự chịu trách nhiệm với mọi rủi ro phát sinh khi flash firmware tùy biến lên thiết bị của mình.

---

## 📸 Hình ảnh thực tế (Showcase)

*Toàn bộ **11 ảnh chụp màn hình 320×480** trực tiếp trên **TempoTec V3 Blaze** chạy **V3 Blade Nii 2.5.0** — khai thác trọn vẹn màn hình 3.2" và cụm DAC kép AK4493SEQ, kết hợp giải trí đa năng từ nhạc trực tuyến đến game cổ điển & thú cưng ảo.*

### 🎧 Trình phát nhạc, Giao diện & Âm thanh Hi-Res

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

### 🌐 Nhạc trực tuyến & Thông tin hệ thống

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
      <strong>Thông tin V3 Blade Nii 2.5.0</strong><br />
      <sub>Logo thương hiệu nổi bật, nhận diện chuẩn TempoTec V3 Blaze · Dual AKM AK4493SEQ, thanh dung lượng microSD &amp; cập nhật OTA.</sub>
    </td>
  </tr>
</table>

### 🎮 Giả lập GBA, Java J2ME, Mini-Game & Thú cưng ảo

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

## ✨ Tính năng nổi bật

### 🎧 Âm thanh & Phần cứng TempoTec V3 Blaze
- **Dual AK4493SEQ DAC**: chỉnh Gain (Low / Mid / High), 6 Digital Filter, NOS Mode, DRE, DoP (DSD over PCM), Line-Out, Volume Limit, Gapless, Crossfade, ReplayGain.
- **MSEB (MageSound 8-Ball)**: tinh chỉnh chất âm theo cảm giác nghe (Độ ấm/lạnh, Độ sâu trầm, Kết cấu trầm, Độ dày nốt, Giọng hát, Độ thoáng nhạc cụ...).
- **Equalizer 10 dải có Preset nhanh ngay trên màn EQ** (Phẳng, Rock, Pop, Jazz, Cổ điển, Dance, Âm trầm, Âm cao, Giọng hát, Acoustic) + **Parametric EQ (PEQ)** + **Auto-EQ tự đổi preset theo cổng ra** (`3.5mm SE`, `4.4mm BAL`, Bluetooth, USB DAC).
- **DSP**: Soundfield (rộng sân khấu), Crossfeed (giả lập loa ngoài), Balance L/R, Mono.
- **Ambient / Sleep Soundscapes**: tổng hợp tiếng ồn trắng/hồng/nâu, mưa, lửa trại trực tiếp bằng code C (không tốn dung lượng thẻ nhớ).
- **Đèn LED RGB SGM31324 chuẩn TempoTec V3 Blaze**:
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
- **Popup âm lượng toàn cục**: hiển thị trên **mọi màn hình**.
- **Giữ nguyên bản vá lõi phần cứng V3 Blaze Mod**: fix `libldacdec.so.1`, cấu hình Bluetooth BR/EDR, `mount -o noatime`, tinh chỉnh I/O cân bằng cho RAM 64 MB, hỗ trợ **chạm 2 lần để sáng màn hình** và chuyển đổi chế độ **USB Mass Storage / USB DAC / Chỉ sạc**.

### 🎨 Giao diện, Trang chủ & Trung tâm điều khiển
- **13 giao diện trình phát (Player Themes)**: Standard, Waveform, Studio, Immersive, Poster, Album Art Max, Vinyl (đĩa xoay 30 FPS), Sticker, Aura (Sáng/Tối), Halo, CD Wave, Gallery, Punch — chuyển đổi trực tiếp ngay trong Player.
- **Đồng bộ Player toàn hệ thống**: đổi theme Player tự động đồng bộ sang **mini-player Trang chủ** (`58px` có ảnh bìa, tên/nghệ sĩ tự cuộn, nút Play/Pause) và **Màn hình chờ**.
- **6 giao diện hệ thống**: Dark, Light, Tokyo Night, Amber on Black, OLED True Black, Transparent.
- **13 ngôn ngữ** (gồm Tiếng Việt & Tiếng Anh, mặc định Tiếng Anh), hỗ trợ **Color Picker** tự kéo chọn màu nhấn.
- **Trung tâm điều khiển thiết kế lại cho màn 3.2"**:
  - **3 nút mỗi trang** (6 trang, tối đa 18 slot) kèm **tên nút bên dưới tự động cuộn ngang lặp lại** nếu dài.
  - **Thẻ Hệ thống, Nguồn phát & Chạy ngầm / Nguồn nhiệt** (thay cho mini-player cũ): theo dõi **RAM**, **bộ nhớ microSD**, **nguồn nhạc đang phát**, và danh sách các tiến trình đang chạy ngầm (**Wi-Fi, Bluetooth, SonixLink, Truyền tệp, AirPlay, DLNA, Bộ thu BT, High Gain**) — chạm để tắt nhanh ngay tại chỗ hoặc nhấn giữ để mở trang cài đặt.
- **Tùy biến một tay & màn hình chính / khóa**: cấu hình hướng vuốt mở Player/Điều khiển (mặc định vuốt trên xuống mở EQ chi tiết), xoay màn hình `0° / 90° / 180° / 270°`, căn lề đồng hồ (Trái/Giữa/Phải), hiển thị giây (`HH:MM:SS`), hiển thị **Âm lịch Việt Nam**, thêm **dòng chữ ký / thông tin cá nhân**, Analog VU Meter / Spectrum Visualizer, ảnh bìa dự phòng.
- **Bộ 7 ảnh nền mặc định & Bộ sưu tập vuốt xem trước**: 7 ảnh nền `320×480` đóng gói sẵn, tự chép 1 lần vào `/bg/` trên thẻ nhớ (xóa thoải mái), giao diện chọn ảnh nền dạng vuốt trái/phải xem trước mượt mà kèm áp dụng, cắt ảnh và xóa.
- **Plugin Âm lịch Việt Nam (Ho Ngoc Duc UTC+7)**: lịch âm tháng/ngày đầy đủ, Can Chi năm/tháng/ngày, nổi bật **Giao thừa → Mùng 3 Tết** nền đỏ chữ vàng cùng các ngày lễ Việt Nam, hỗ trợ đa ngôn ngữ và đồng bộ ra màn hình chính.
- **Phông chữ mặc định Google Noto Sans + Pixel (VT323) & Viết tay tích hợp sẵn trong ROM**: tự động fallback Trung (MiSans CJK), Nhật, Hàn, Thái, Ả Rập dù chọn giao diện Tiếng Việt hay ngôn ngữ khác; phông đồng hồ Pixel và Viết tay hoạt động cả khi thẻ nhớ trống/không gắn thẻ.

### 🌐 Streaming & SonixLink Web Control Hub
- **Dịch vụ trực tuyến** (theo thứ tự): **SoundCloud**, **YouTube Music**, **Qobuz**, **Tidal**, **Jellyfin**, **Subsonic / Navidrome**, **Podcasts**, **Radio**.
- **YouTube Music**: nạp cookie nhanh qua trình duyệt máy tính (`cookies.txt` hoặc chuỗi `Cookie:`), kiểm tra phiên thực tế, nút Hủy khi tải lâu, hỗ trợ client `ANDROID_VR` & tùy chọn LAN Relay có mật khẩu bảo vệ.
- **SonixLink Web UI** (`http://<IP-V3>:7800`, lưu tại `/SonixLink/` trên thẻ nhớ):
  - Hiển thị IP & mã QR ngay trên V3, tương thích Safari iPhone (*Add to Home Screen*).
  - **Giao diện Đang phát đồng bộ 13 Player Themes & Ảnh bìa bài hát**: tự lấy ảnh bìa nhúng (`/api/art` với nền mờ ambient) và đồng bộ trực tiếp cả 13 kiểu giao diện trình phát (gồm Vinyl/CD/Aura xoay đĩa, Aura Sáng/Tối).
  - **Quản lý Phông chữ, Ảnh nền & Màn hình chính**: tải lên `.ttf/.otf` và chọn phông giao diện / đồng hồ trực tiếp, xem lưới thumbnail ảnh nền `/bg/` (tải lên/áp dụng/xóa), chỉnh căn lề đồng hồ, hiển thị giây, Âm lịch & dòng chữ ký cá nhân.
  - **Responsive Desktop/Mobile, đa ngôn ngữ & đồng bộ phông máy**: tự đổi giao diện thanh bên (PC) / thanh dưới (điện thoại), hỗ trợ VI/EN tự đồng bộ từ thiết bị và nạp trực tiếp phông chữ đang dùng (`/api/font/active`).
  - **Bảo vệ trong Firmware ROM + khôi phục 1 chạm**: nếu lỡ xóa `/SonixLink/` hoặc xóa trắng thẻ nhớ, máy vẫn tự phục vụ WebUI từ ROM và có nút **Khôi phục WebUI từ FW** ngay trên máy & trên WebUI.
  - **Bộ lọc Thư viện & Lối tắt thư mục nhanh**: lọc theo *Nhạc & Sách* (mặc định), *Chỉ âm thanh*, *Chỉ ảnh*, *Sách / Ebook*, *Phông chữ*, *Khác / Game*, *Tất cả*, kèm nút nhảy nhanh tới `Music`, `Games`, `Games/GBA`, `Fonts`, `bg`, `Pets`, `Ebook` (hỗ trợ tải tệp tới `8 MB`).
  - Điều khiển trực tiếp **DAC Gain, bộ lọc số (Digital Filter), bù âm lượng DSD (DSD Gain)**, **xoay màn hình, vị trí đồng hồ, % pin, màn hình chờ** đồng bộ tức thì lên V3, quản lý **MSEB / EQ 10 dải / DSP**, Plugin, tệp, nhật ký và **trích xuất khóa Tidal/Qobuz ngoại tuyến 1 chạm** từ thẻ microSD.
  - **Bảo mật nhiều lớp cho Wi-Fi công cộng**: công tắc **Cho phép điều khiển qua Web** (mặc định TẮT — chỉ xem), mã ghép nối 6 ký tự ngẫu nhiên mỗi lần bật, tự khóa 60 giây nếu sai 5 lần (`429`).

### 📚 Sách nói (Audiobooks), Podcasts & Sách điện tử (EPUB)
- **Sách nói (Audiobooks)**: quét thư viện từ thẻ nhớ, gom theo tác giả/bộ truyện (series), **tự nhớ vị trí đang nghe**, đánh dấu mốc (bookmark), xem tóm tắt sách & hẹn giờ ngủ riêng.
- **Podcasts & Radio**: duyệt bảng xếp hạng hoặc đăng ký nguồn RSS feed, tải tập nghe offline, nhớ tiến độ, tua nhanh & nghe đài từ danh sách `/radio.txt`.
- **Sách điện tử (EPUB)**: đọc `.epub` trong `/Books/`, có mục lục, đánh dấu trang & tùy chọn phông chữ trên màn 3.2".

### 🎮 Giả lập, Trò chơi & Tiện ích (Lưu an toàn ra thẻ nhớ)
- **Game Boy / Game Boy Color** (`Gearboy`): Save-State có ảnh thu nhỏ (`fsync`), tự động flush `.sav` khi tạm dừng/thoát/save state, chuỗi đường dẫn lưu dự phòng an toàn trên microSD, bộ lọc LCD-grid & bảng màu GB.
- **Game Boy Advance** (`gpSP`): gán nút cứng V3, tùy chỉnh ẩn/hiện/vị trí phím ảo & kích thước màn hình, ghi file an toàn cho FAT32/exFAT (`fsync` + fallback ghi trực tiếp + tự flush SRAM định kỳ + snapshot `.sram` đi kèm state).
- **Java J2ME `.jar` / `.jad`** (`nano_j2me` tích hợp sẵn): chơi ngay không cần cài JVM rời, mapping nút cứng & phím ảo, lưu dữ liệu game (RMS) trực tiếp vào `/Games/J2ME/Saves/<ten_game>/` trên microSD có `fsync`.
- **Cài đặt & ứng dụng khác**: `config.c` (`device_config.ini` / `ebook_config.ini`) dùng `fflush` + `fsync` + `rename` an toàn trên FAT32/exFAT.
- **Mini games**: **Sudoku** (5 độ khó + nút trái tim cho phép thử sai không giới hạn), **Rắn săn mồi** (vuốt để rẽ hướng), **2048**, **Dino**.
- **Thú cưng ảo (Virtual Pet)**: hỗ trợ cả **Pixel Art** truyền thống và **HD RGBA** (ví dụ Kanna `222×240`) với nhiều hoạt ảnh (`idle`, `walk`, `happy`, `sleep`), nền phòng tĩnh/động tùy chỉnh từ `/Pets/bg/`, tải trực tiếp từ `/Pets/` để tiết kiệm ROM/RAM.
- **Tiện ích khác**: **Pomodoro / Focus Timer** tự giảm âm lượng khi hết phiên, xem video **MPEG-1 `.mpg`**, Ghi chú & Vault.

---

## 🔍 Tự tìm & chuẩn bị Firmware gốc

Vì lý do bản quyền, kho mã nguồn này **không cung cấp file firmware gốc `.upt`** và **không tự ghép sẵn khóa API Tidal / Qobuz**:

1. Truy cập trang hỗ trợ chính thức của TempoTec:
   - https://www.tempotec.net/products/tempotec-v3-blaze (hoặc mục **Support / Firmware Download** của TempoTec).
2. Tải gói firmware gốc dành riêng cho **TempoTec V3 Blaze** (phiên bản nền **v1.3**, file `v3_analog_2025.upt`).
3. Đổi tên file tải về thành `v3_analog_2025.upt.stock` để phân biệt với file build đầu ra.
4. *(Khuyên dùng)* Kiểm tra mã SHA-256 phải khớp với bản V3 Blaze v1.3:
   ```bash
   sha256sum v3_analog_2025.upt.stock
   # Kỳ vọng: 5aa1bf262e9241737086076eef0f238e54e75ae226fa0c845d126de11ac01e95
   ```
5. **Tidal / Qobuz:** Trình đóng gói mặc định **TẮT** trích xuất khóa gốc (`SONIX_EMBED_STOCK_KEYS=0`) để bản public luôn sạch. Nếu bạn tự build cho mục đích cá nhân và muốn tự xử lý khóa riêng, hãy tự cấu hình `streaming-keys.ini` hoặc chủ động truyền biến môi trường `SONIX_EMBED_STOCK_KEYS=1` khi chạy packer trên máy cá nhân.

---

## 📦 Cài đặt, OTA & Khôi phục Firmware

### Cách 1: Tải bản build sẵn từ GitHub Releases
1. Mở mục **[GitHub Releases](https://github.com/rulios-niim/VN-tempotec-v3-blade-nii/releases)**.
2. Tải `v3_analog_2025.upt` (và đối chiếu `v3_analog_2025_md5.txt`).
3. Chép `v3_analog_2025.upt` vào **thư mục gốc** thẻ nhớ microSD (FAT32 / exFAT).
4. Cắm thẻ vào **TempoTec V3 Blaze** (pin ≥ 50%).
5. Vào **Cài đặt → Cập nhật hệ thống → Chọn file .upt trên thẻ nhớ** và xác nhận. Chờ máy tự cài đặt và khởi động lại (~2–3 phút).

### Cách 2: Cập nhật OTA trực tiếp qua Wi-Fi
- Từ phiên bản đã cài **V3 Blade Nii**, máy được cấu hình sẵn nguồn OTA trỏ tới:
  `rulios-niim/VN-tempotec-v3-blade-nii` (`ota-repo` trong `system-info.json` và `DEFAULT_REPO` trong `src/system/device/ota.c`).
- Kết nối Wi-Fi → vào **Cài đặt → Cập nhật hệ thống → Cập nhật OTA (V3 Blade Nii)**.
- Máy sẽ tự kiểm tra release mới nhất trên GitHub Releases, tải `v3_analog_2025.upt`, kiểm tra SHA-256 rồi khởi động lại vào Recovery.

### Khôi phục về Firmware gốc
- Đổi tên file sao lưu gốc của bạn thành `v3_analog_2025.upt`, chép vào gốc thẻ nhớ microSD và thực hiện lại bước cập nhật qua Recovery.

---

## 🛠 Hướng dẫn tự Build trên Ubuntu

Yêu cầu: **Ubuntu 22.04 / 24.04** (hoặc Debian tương đương), trống ≥ 4 GB và file `v3_analog_2025.upt.stock` bạn đã tự chuẩn bị.

### 1. Cài công cụ build
```bash
git clone https://github.com/rulios-niim/VN-tempotec-v3-blade-nii.git
cd VN-tempotec-v3-blade-nii
chmod +x build-ubuntu.sh sonix-packer/*.sh
./build-ubuntu.sh --install-deps
```

### 2. Build bằng dòng lệnh (CLI)
```bash
./build-ubuntu.sh --stock /duong/dan/toi/v3_analog_2025.upt.stock
```
Kết quả nằm trong `dist/`:
- `v3_analog_2025.upt`
- `v3_analog_2025_md5.txt`

> Tắt bản vá cảm ứng đa điểm `gt9xx_touch.ko` nếu muốn giữ driver 1 ngón gốc:
> ```bash
> SONIX_DISABLE_MULTITOUCH=1 ./build-ubuntu.sh --stock /duong/dan/toi/v3_analog_2025.upt.stock
> ```

### 3. Chạy Web Emulator + Build trực tiếp trên trình duyệt (Local / SSH)
```bash
./build-ubuntu.sh --web-emulator
```
- Mặc định chạy tại cổng **`9090`** (đổi cổng bằng `PORT=8080 ./build-ubuntu.sh --web-emulator`).
- Mở SSH tunnel từ máy tính cá nhân nếu build trên VPS/server:
  ```bash
  ssh -L 9090:127.0.0.1:9090 <user>@<server-ip>
  ```
- Truy cập `http://localhost:9090` (mặc định hiển thị giao diện Demo công khai gọn sạch; thêm **`?dev=1`** trên server local để mở bảng **Build Firmware V3**, **SonixLink** và **Live Logs**).

### 4. Build bản Web Emulator tĩnh (GitHub Pages)
- Đã có sẵn workflow **[`.github/workflows/deploy-emulator.yml`](.github/workflows/deploy-emulator.yml)** tự động build WebAssembly và deploy lên GitHub Pages khi push lên nhánh `main` (hoặc chạy thủ công).
- Bản tĩnh trên GitHub Pages tự động bật **chế độ Demo công khai** (`public-demo-mode`): ẩn các tab nội bộ (`Firmware V3`, `Live USB`, `Video`), ẩn nút `SonixLink (:7800)` và bảng `Live Logs`, chỉ giữ lại trải nghiệm giao diện, phần cứng mô phỏng, thẻ nhớ ảo, phím tắt và tab **Thông tin & Nguồn**.
- Hoặc build thủ công trên Ubuntu (yêu cầu cài sẵn Emscripten SDK):
  ```bash
  ./build-ubuntu.sh --web-static
  # Xuất tại: dist/pages/
  ```

---

## 📖 Hướng dẫn thêm Game, Pet, YouTube Music & Tiện ích

### 1. Kết nối SonixLink qua Web UI (điện thoại iOS / Android / PC)
1. Kết nối V3 Blaze cùng mạng Wi-Fi với điện thoại hoặc máy tính.
2. Bật **SonixLink** trên V3 → màn hình hiện **IP**, **mã QR** và **mã PIN 6 ký tự** (ngẫu nhiên mỗi lần bật).
3. Truy cập `http://<IP-V3>:7800` (trên iPhone Safari có thể chọn *Chia sẻ → Thêm vào màn hình chính* để dùng như app).
4. Mặc định Web UI ở chế độ **Chỉ xem**; muốn chỉnh DAC/MSEB/EQ/PEQ, quản lý tệp, bật tắt plugin hãy bật **Cho phép điều khiển qua Web** trên V3 và nhập mã 6 ký tự.

### 2. Đăng nhập & dùng YouTube Music
1. Đăng nhập `https://music.youtube.com` trên trình duyệt máy tính và xuất `cookies.txt` (định dạng Netscape) hoặc sao chép chuỗi header `Cookie:`.
2. Mở **SonixLink Web UI → YouTube Music**, dán nội dung cookie và lưu lại.
3. Trên V3, bấm **Kiểm tra phiên đăng nhập** để xác nhận đồng hồ hệ thống và cookie hợp lệ. Dùng nút **Hủy** nếu bài tải lâu.

### 3. Thiết lập Tidal & Qobuz (Trích xuất khóa từ `v3_analog_2025.upt.stock`)
Vì lý do bản quyền, V3 Blade Nii **không phát tán khóa độc quyền** của HiBy và **không tải firmware gốc từ internet**. Bạn tự trích xuất ngoại tuyến ngay trên máy từ chính tệp firmware gốc của bạn:
1. Chép tệp firmware gốc **`v3_analog_2025.upt.stock`** vào **thư mục gốc** thẻ nhớ microSD (`/v3_analog_2025.upt.stock`) hoặc vào **`/stock/v3_analog_2025.upt.stock`** *(cũng hỗ trợ tên `v3_stock.upt`, `v3_original.upt`, `v3_blaze_stock.upt`, hoặc `v3_analog_2025.upt` nằm trong `/stock/` / `/firmware/`)*.
2. Trên V3 Blaze, mở **Tidal** hoặc **Qobuz** rồi bấm **Thiết lập từ firmware gốc** — *hoặc* thao tác từ xa tại **SonixLink Web UI → Cài đặt → Tidal & Qobuz → Trích xuất khóa từ thẻ microSD**.
3. Máy sẽ tự đọc `/usr/bin/hiby_player` trực tiếp ngoại tuyến từ tệp `.upt.stock` trên thẻ nhớ, tách cặp khóa Tidal & Qobuz và lưu vào `streaming-keys.ini` (dùng được ngay, không cần khởi động lại). Sau khi xong, bạn có thể xóa tệp `v3_analog_2025.upt.stock` trên thẻ để tiết kiệm ~44 MB.

### 4. Thêm & chơi Game (GB / GBC / GBA / Java J2ME)
- Chép ROM đúng thư mục trên thẻ nhớ:
  - `/Games/GB/` → Game Boy (`.gb`)
  - `/Games/GBC/` → Game Boy Color (`.gbc`)
  - `/Games/GBA/` → Game Boy Advance (`.gba`)
  - `/Games/J2ME/` → Game Java (`.jar`, `.jad`)
- Trong game, mở menu để **Save/Load State**, chọn bảng màu / lọc LCD-grid, **gán nút cứng V3** hoặc **ẩn/hiện & di chuyển phím ảo**.
- Dữ liệu lưu tự ghi an toàn (`fsync`) vào `/Games/Saves/` (GB/GBC/GBA) và `/Games/J2ME/Saves/` (RMS Java).

### 5. Tạo & thêm Thú cưng ảo (Virtual Pet) mới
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

### 6. Podcasts, Radio, Sách nói (Audiobooks), EPUB, Ảnh nền & Font
- **Podcasts**: vào *Nhạc trực tuyến → Podcasts* để duyệt show, thêm RSS feed, tải offline và đặt hẹn giờ ngủ.
- **Radio tùy chỉnh**: tạo file `/radio.txt` trên gốc thẻ nhớ (mỗi dòng gồm tên đài & URL stream).
- **Sách nói (Audiobooks)**: chép thư mục sách nói (MP3/M4B/M4A…) vào thẻ nhớ rồi vào *Sách nói → Quét thư viện*.
- **EPUB**: chép `.epub` vào `/Books/`.
- **Ảnh nền**: sẵn 7 ảnh nền `320×480` tự chép vào `/bg/` (xóa thoải mái), vuốt trái/phải xem trước trong *Cài đặt → Ảnh nền* hoặc tải lên qua SonixLink Web UI.
- **Phông chữ**: mặc định **Google Noto Sans** (kèm fallback Trung/Nhật/Hàn/Thái/Ả Rập); chép `.ttf`/`.otf` vào `/Fonts/` hoặc tải lên qua SonixLink Web UI.
- **PEQ & Theme**: chép file APO `.txt` vào `/PEQ/` và theme/icon vào `/Themes/`.

---

## 📁 Cấu trúc thẻ nhớ microSD

```text
/
├── Music/              # Nhạc (FLAC, DSD, MP3, WAV, OPUS, WV, M4A...)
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

## 🐛 Báo lỗi & Đóng góp

- Khi gặp lỗi, hãy mở **[GitHub Issues](https://github.com/rulios-niim/VN-tempotec-v3-blade-nii/issues)** kèm:
  - Phiên bản firmware đang dùng & ảnh chụp màn hình.
  - Các bước tái hiện lỗi.
  - Tệp nhật ký lỗi (bật **Ghi log ra microSD** trong tùy chọn nhà phát triển hoặc tải từ tab Hệ thống trong SonixLink).
- Mọi Pull Request cải tiến đều được chào đón theo giấy phép **GPL-3.0**.

---

## 🙏 Credits & Giấy phép

Dự án **V3 Blade Nii** tồn tại nhờ nền tảng mã nguồn mở tuyệt vời từ cộng đồng:

- **Lõi gốc Sonix Player:** [Jepl4r/sonix-player](https://github.com/Jepl4r/sonix-player) & [Tartarus6](https://github.com/Tartarus6)
- **Cảm hứng & Port TempoTec:** [mr-f0xx/sonix-player-tempotec-v1](https://github.com/mr-f0xx/sonix-player-tempotec-v1) ([mr-f0xx](https://github.com/mr-f0xx))
- **Tham khảo bản vá lõi TempoTec V3 Blaze:** [carmine-bin/tempotec-v3-blaze-mod](https://github.com/carmine-bin/tempotec-v3-blaze-mod)
- **Phát triển, tùy biến V3 Blaze & Việt hoá:** **Seiiin.o [Niim]** — [rulios-niim/VN-tempotec-v3-blade-nii](https://github.com/rulios-niim/VN-tempotec-v3-blade-nii)
- **Thư viện & Lõi giả lập tích hợp:** LVGL 9.6 · gpSP (GBA) · Gearboy (GB/GBC) · nano_j2me (J2ME) · SQLite · FreeType · Opus · WavPack · stb_image

Phát hành theo giấy phép **[GPL-3.0](LICENSE)** giống như dự án gốc.

---

<a id="english-version"></a>

## 🌐 English Version

> **V3 Blade Nii 2.5.0** — Custom Open-Source Firmware exclusively for **TempoTec V3 Blaze**  
> *(3.2" `320×480` LCD · Dual AK4493SEQ · Ingenic X1600E MIPS32r2 · 64 MB RAM)*

[Warnings & Disclaimer](#en-warnings) · [Showcase](#en-showcase) · [Features](#en-features) · [Stock Firmware](#en-stock) · [Install & OTA](#en-install) · [Build on Ubuntu](#en-build) · [Usage Guides](#en-guides) · [microSD Layout](#en-sd) · [Credits & License](#en-credits)

---

<a id="en-warnings"></a>

### ⚠️ Important Warnings & Disclaimer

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

### 📸 Real Device Showcase

*All **11 real 320×480 screenshots** captured directly on **TempoTec V3 Blaze** running **V3 Blade Nii 2.5.0** — unlocking the full potential of the 3.2" display and Dual AK4493SEQ DAC, paired with streaming, retro emulators, and virtual pets.*

#### 🎧 Player Themes, Lock Screen & Hi-Res Audio

<table>
  <tr>
    <td align="center" width="25%">
      <img src="tools/v1-emulator/public/showcase/showcase-player-aura.png" width="200" alt="Aura Player Theme" /><br />
      <strong>Aura Player (Spinning Disc)</strong><br />
      <sub>30 FPS spinning circular cover art over a blurred backdrop, dual waveforms, left vertical volume rail &amp; instant Light/Dark toggle (1 of 13 Player Themes).</sub>
    </td>
    <td align="center" width="25%">
      <img src="tools/v1-emulator/public/showcase/showcase-lockscreen.png" width="200" alt="Lock Screen OLED" /><br />
      <strong>OLED Lock Screen</strong><br />
      <sub>Battery-saving true-black layout, custom clock typography, daily quote &amp; a pill mini-player synced with the active Player theme.</sub>
    </td>
    <td align="center" width="25%">
      <img src="tools/v1-emulator/public/showcase/showcase-eq.png" width="200" alt="10-Band EQ & Presets" /><br />
      <strong>10-Band EQ &amp; Quick Presets</strong><br />
      <sub>Visual 31 Hz – 16 kHz curve editor with 10 instant presets right on screen, plus PEQ, MSEB &amp; per-output Auto-EQ.</sub>
    </td>
    <td align="center" width="25%">
      <img src="tools/v1-emulator/public/showcase/showcase-dac.png" width="200" alt="USB DAC Mode" /><br />
      <strong>Dual AK4493SEQ USB DAC</strong><br />
      <sub>Turn V3 Blaze into a Hi-Res USB sound card for PCs and phones in one tap, complete with a Low Latency toggle.</sub>
    </td>
  </tr>
</table>

#### 🌐 Streaming Hub & System Info

<table>
  <tr>
    <td align="center" width="33%">
      <img src="tools/v1-emulator/public/showcase/showcase-streaming-hub.png" width="210" alt="Streaming Hub" /><br />
      <strong>All-in-One Streaming Hub</strong><br />
      <sub>SoundCloud, YouTube Music, Qobuz, Tidal, Radio &amp; Podcasts (plus Jellyfin / Subsonic) in a clean one-handed tile grid.</sub>
    </td>
    <td align="center" width="33%">
      <img src="tools/v1-emulator/public/showcase/showcase-streaming-search.png" width="210" alt="Streaming Search Results" /><br />
      <strong>Fast Search &amp; HD Covers</strong><br />
      <sub>Crisp Unicode typography, sharp album thumbnails &amp; quick three-dot menus for instant playback and queue control.</sub>
    </td>
    <td align="center" width="33%">
      <img src="tools/v1-emulator/public/showcase/showcase-about.png" width="210" alt="System Info V3 Blade Nii" /><br />
      <strong>V3 Blade Nii 2.5.0 About Page</strong><br />
      <sub>Bold branding banner, accurate TempoTec V3 Blaze &amp; Dual AKM AK4493SEQ info, microSD usage bar &amp; Wi-Fi OTA updates.</sub>
    </td>
  </tr>
</table>

#### 🎮 GBA, Java J2ME, Mini-Games & Virtual Pet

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

### ✨ Key Features

#### 🎧 Audio & TempoTec V3 Blaze Hardware
- **Dual AK4493SEQ DAC**: Gain (Low / Mid / High), 6 Digital Filters, NOS Mode, DRE, DoP (DSD over PCM), Line-Out, Volume Limit, Gapless, Crossfade, ReplayGain.
- **MSEB (MageSound 8-Ball)**: perceptual sound shaping (warmth/brightness, bass depth, bass texture, note thickness, vocals, airiness...).
- **10-band Equalizer with quick Presets directly on the EQ screen** (Flat, Rock, Pop, Jazz, Classical, Dance, Bass, Treble, Vocal, Acoustic) + **Parametric EQ (PEQ)** + **Per-output Auto-EQ** (`3.5mm SE`, `4.4mm BAL`, Bluetooth, USB DAC).
- **DSP**: Soundfield (stage width), Crossfeed (speaker-like imaging), L/R Balance, Mono.
- **Ambient / Sleep Soundscapes**: C-synthesized white/pink/brown noise, rain, and campfire (no extra audio files needed on microSD).
- **TempoTec V3 Blaze SGM31324 RGB LED Mapping**:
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
- **Global volume popup**: appears across **every screen**.
- **Retains V3 Blaze Mod core hardware fixes**: `libldacdec.so.1` fix, Bluetooth BR/EDR config, `mount -o noatime`, balanced I/O tuning for 64 MB RAM, **double-tap to wake**, and **USB Mass Storage / USB DAC / Charge-only** mode switching.

#### 🎨 Interface, Home Screen & Control Centre
- **13 Player Themes**: Standard, Waveform, Studio, Immersive, Poster, Album Art Max, Vinyl (30 FPS spinning disc), Sticker, Aura (Light/Dark), Halo, CD Wave, Gallery, Punch — switchable directly inside the Player.
- **System-wide Player Sync**: switching the Player theme automatically syncs to the **Home mini-player** (`58px` with cover art, auto-scrolling title/artist, Play/Pause) and the **Lock Screen / Screensaver**.
- **6 System Themes**: Dark, Light, Tokyo Night, Amber on Black, OLED True Black, Transparent.
- **13 Languages** (including English & Vietnamese; defaults to English), plus an interactive **Color Picker** for accent colors.
- **Redesigned Control Centre for 3.2" Display**:
  - **3 buttons per page** (6 pages, up to 18 slots) with **auto-scrolling looping labels** underneath long names.
  - **System, Active Source & Background / Heat Card** (replaces old mini-player): live **RAM**, **microSD storage**, **active playback source**, and running background services (**Wi-Fi, Bluetooth, SonixLink, File Transfer, AirPlay, DLNA, BT Receiver, High Gain**) — tap to turn off immediately or long-press to open its settings page.
- **One-hand, Home Screen & Lock Screen customization**: configurable swipe gestures (defaults to swipe-down for detailed EQ), `0° / 90° / 180° / 270°` screen rotation, clock alignment (Left/Center/Right), seconds display (`HH:MM:SS`), **Vietnamese Lunar date**, **custom signature / owner note**, Analog VU Meter / Spectrum Visualizer, fallback cover art.
- **7 Built-in Wallpapers & Swipe Preview Gallery**: 7 crisp `320×480` wallpapers auto-seeded once to microSD `/bg/` (user-deletable), paired with a swipeable preview gallery supporting Apply, Crop & Delete.
- **Vietnamese Lunar Calendar Plugin (Ho Ngoc Duc UTC+7)**: full lunar grid with Can Chi, red/gold highlight for Tet (Eve → Day 3) and Vietnamese holidays, fully localized across all 13 languages and synced to the Home Screen.
- **Built-in Google Noto Sans + Pixel (VT323) & Handwritten Clock Fonts**: unconditional multi-script fallback (MiSans CJK, Korean, Thai, Arabic) for track titles regardless of UI language, plus built-in Pixel & Handwritten clock fonts that work even on a blank or missing microSD card.

#### 🌐 Streaming & SonixLink Web Control Hub
- **8 Online Services** (in order): **SoundCloud**, **YouTube Music**, **Qobuz**, **Tidal**, **Jellyfin**, **Subsonic / Navidrome**, **Podcasts**, **Radio**.
- **YouTube Music**: quick desktop cookie import (`cookies.txt` or `Cookie:` header), live session verification, Cancel button for slow loads, `ANDROID_VR` client support & optional password-protected LAN Relay.
- **SonixLink Web UI** (`http://<V3-IP>:7800`, stored in `/SonixLink/` on microSD):
  - Displays IP address & QR code on the V3, optimized for iPhone Safari (*Add to Home Screen* PWA).
  - **Now Playing Cover Art & Live 13 Player Theme Sync**: loads embedded album art (`/api/art` with blurred ambient background) and mirrors all 13 Player layouts (including spinning Vinyl/CD/Aura & Aura Light/Dark).
  - **Font, Wallpaper & Home Screen Managers**: upload `.ttf/.otf` fonts & switch UI/clock font live, visual `/bg/` wallpaper thumbnail grid (upload/apply/delete), and Home Screen align/seconds/lunar/signature controls.
  - **Responsive Desktop/Mobile, Multi-Language & ROM-Protected**: sidebar layout on desktop, bottom bar on phone, VI/EN auto-sync + device active font (`/api/font/active`), automatic ROM fallback when `/SonixLink/` or the SD card is wiped, and one-tap **Restore WebUI from FW**.
  - **Library Category Filters & Quick-Jump Shortcuts**: filter by *Media* (default), *Audio*, *Images*, *Books*, *Fonts*, *Other / Games*, *All*, plus 1-tap shortcuts to `Music`, `Games`, `Games/GBA`, `Fonts`, `bg`, `Pets`, `Ebook` (`8 MB` upload limit).
  - Live controls for **DAC Gain, Digital Filter, DSD Gain**, **screen rotation, clock position, battery %, screensaver** applied instantly on the V3, plus **MSEB / 10-band EQ / DSP**, plugins, files, logs, and **one-click offline Tidal/Qobuz key extraction** from microSD.
  - **Multi-layer public Wi-Fi security**: **Allow Web Control** toggle (defaults OFF — read-only mode), random 6-character pairing PIN regenerated every launch, automatic 60-second lockout after 5 wrong attempts (`429`).

#### 📚 Audiobooks, Podcasts & E-Books (EPUB)
- **Audiobooks**: microSD library scanner with author/series grouping, **automatic resume position**, bookmarks, book summaries & dedicated sleep timer.
- **Podcasts & Radio**: browse charts or subscribe to RSS feeds, download offline episodes, resume progress, skip intervals & custom stations via `/radio.txt`.
- **EPUB E-Books**: read `.epub` files from `/Books/` with table of contents, bookmarks & font switching on the 3.2" display.

#### 🎮 Emulators, Games & Utilities (Safe microSD Saves)
- **Game Boy / Game Boy Color** (`Gearboy`): thumbnail save-states (`fsync`), automatic `.sav` flush on pause/exit/save-state, safe microSD fallback save paths, LCD-grid filter & GB color palettes.
- **Game Boy Advance** (`gpSP`): V3 hardware button mapping, toggleable/repositionable/resizable touch controls, FAT32/exFAT-safe writes (`fsync` + direct write fallback + periodic SRAM flush + paired `.sram` state snapshots).
- **Java J2ME `.jar` / `.jad`** (built-in `nano_j2me`): play directly without an external JVM, hardware & touch key mapping, per-game RMS saves in `/Games/J2ME/Saves/<game_name>/` with `fsync`.
- **Settings & other apps**: `config.c` (`device_config.ini` / `ebook_config.ini`) uses safe `fflush` + `fsync` + `rename` writes on FAT32/exFAT.
- **Mini-Games**: **Sudoku** (5 difficulty levels + unlimited-mistakes heart toggle), **Snake** (swipe steering), **2048**, **Dino**.
- **Virtual Pet**: supports both classic **Pixel Art** and **HD RGBA** sprites (e.g., Kanna `222×240`) with multiple animations (`idle`, `walk`, `happy`, `sleep`) and custom static/animated backgrounds from `/Pets/bg/`, loaded directly from `/Pets/` to save ROM/RAM.
- **Utilities**: **Pomodoro / Focus Timer** (auto volume ducking when a session ends), **MPEG-1 `.mpg`** video playback, Notes & Vault.

---

<a id="en-stock"></a>

### 🔍 Obtaining Stock Firmware

For copyright reasons, this repository **does not distribute any stock `.upt` firmware** and **does not bundle proprietary Tidal / Qobuz API keys**:

1. Visit TempoTec's official support page:
   - https://www.tempotec.net/products/tempotec-v3-blaze (or TempoTec's **Support / Firmware Download** section).
2. Download the official stock firmware specifically for **TempoTec V3 Blaze** (base version **v1.3**, file `v3_analog_2025.upt`).
3. Rename the downloaded file to `v3_analog_2025.upt.stock` to distinguish it from build output.
4. *(Recommended)* Verify its SHA-256 matches V3 Blaze v1.3:
   ```bash
   sha256sum v3_analog_2025.upt.stock
   # Expected: 5aa1bf262e9241737086076eef0f238e54e75ae226fa0c845d126de11ac01e95
   ```
5. **Tidal / Qobuz:** The packer disables stock key extraction by default (`SONIX_EMBED_STOCK_KEYS=0`) to keep public builds clean. If you build locally for personal use and want to handle your own keys, configure `streaming-keys.ini` or explicitly pass `SONIX_EMBED_STOCK_KEYS=1` when running the packer locally.

---

<a id="en-install"></a>

### 📦 Installation, OTA Updates & Stock Restore

#### Option 1: Flash from GitHub Releases
1. Open **[GitHub Releases](https://github.com/rulios-niim/VN-tempotec-v3-blade-nii/releases)**.
2. Download `v3_analog_2025.upt` (and verify `v3_analog_2025_md5.txt`).
3. Copy `v3_analog_2025.upt` to the **root** of your microSD card (FAT32 / exFAT).
4. Insert the card into **TempoTec V3 Blaze** (battery ≥ 50%).
5. Go to **Settings → System Update → Select .upt from microSD** and confirm. Wait ~2–3 minutes for Recovery to finish and reboot.

#### Option 2: Wi-Fi OTA Updates
- Once **V3 Blade Nii** is installed, OTA is preconfigured to point to:
  `rulios-niim/VN-tempotec-v3-blade-nii` (`ota-repo` in `system-info.json` and `DEFAULT_REPO` in `src/system/device/ota.c`).
- Connect to Wi-Fi → open **Settings → System Update → OTA Update (V3 Blade Nii)**.
- The device checks the latest GitHub Release, downloads `v3_analog_2025.upt`, verifies SHA-256, and reboots into Recovery.

#### Restoring Stock Firmware
- Rename your stock backup back to `v3_analog_2025.upt`, copy it to the root of the microSD card, and run System Update via Recovery.

---

<a id="en-build"></a>

### 🛠 Building from Source on Ubuntu

Requirements: **Ubuntu 22.04 / 24.04** (or Debian equivalent), ≥ 4 GB free disk space, and the `v3_analog_2025.upt.stock` file you obtained yourself.

#### 1. Install Build Dependencies
```bash
git clone https://github.com/rulios-niim/VN-tempotec-v3-blade-nii.git
cd VN-tempotec-v3-blade-nii
chmod +x build-ubuntu.sh sonix-packer/*.sh
./build-ubuntu.sh --install-deps
```

#### 2. Build via CLI
```bash
./build-ubuntu.sh --stock /path/to/v3_analog_2025.upt.stock
```
Output files in `dist/`:
- `v3_analog_2025.upt`
- `v3_analog_2025_md5.txt`

> Disable the `gt9xx_touch.ko` multi-touch patch to keep the stock single-touch driver:
> ```bash
> SONIX_DISABLE_MULTITOUCH=1 ./build-ubuntu.sh --stock /path/to/v3_analog_2025.upt.stock
> ```

#### 3. Run Web Emulator + Browser Builder (Local / SSH)
```bash
./build-ubuntu.sh --web-emulator
```
- Runs on port **`9090`** by default (override with `PORT=8080 ./build-ubuntu.sh --web-emulator`).
- Use an SSH tunnel when running on a remote VPS/server:
  ```bash
  ssh -L 9090:127.0.0.1:9090 <user>@<server-ip>
  ```
- Open `http://localhost:9090` (shows the clean Public Demo UI by default; append **`?dev=1`** on a local server to unlock **Build Firmware V3**, **SonixLink**, and **Live Logs**).

#### 4. Build Static Web Emulator (GitHub Pages)
- The workflow **[`.github/workflows/deploy-emulator.yml`](.github/workflows/deploy-emulator.yml)** automatically builds the WebAssembly bundle and deploys to GitHub Pages on pushes to `main` (or manual dispatch).
- Static GitHub Pages builds automatically enable **public demo mode** (`public-demo-mode`), hiding internal tabs (`V3 Firmware`, `Live USB`, `Video`), `SonixLink (:7800)`, and `Live Logs`.
- Or build manually on Ubuntu (requires Emscripten SDK):
  ```bash
  ./build-ubuntu.sh --web-static
  # Output: dist/pages/
  ```

---

<a id="en-guides"></a>

### 📖 Guides: Games, Virtual Pets, YouTube Music & Utilities

#### 1. SonixLink Web UI (iOS / Android / PC)
1. Connect V3 Blaze to the same Wi-Fi network as your phone or computer.
2. Enable **SonixLink** on V3 → the screen displays its **IP address**, **QR code**, and random **6-character pairing PIN** (regenerated each session).
3. Open `http://<V3-IP>:7800` (on iPhone Safari, tap *Share → Add to Home Screen* for PWA mode).
4. Web UI defaults to **Read-Only**. To control DAC/MSEB/EQ/PEQ, manage files, or toggle plugins, enable **Allow Web Control** on V3 and enter the 6-character PIN.

#### 2. YouTube Music Login & Playback
1. Sign in at `https://music.youtube.com` on a desktop browser and export `cookies.txt` (Netscape format) or copy the `Cookie:` header string.
2. Open **SonixLink Web UI → YouTube Music**, paste the cookie data, and save it.
3. On V3, tap **Verify session** to confirm device date/time and cookie validity. Use the **Cancel** button if a track takes too long to load.

#### 3. Tidal & Qobuz Setup (Extract Keys from `v3_analog_2025.upt.stock`)
For copyright reasons, V3 Blade Nii **does not ship proprietary HiBy keys** and **does not download stock firmware from the internet**. Extract them offline directly on the player from your own stock firmware file:
1. Copy your stock firmware file **`v3_analog_2025.upt.stock`** to the **root** of your microSD card (`/v3_analog_2025.upt.stock`) or **`/stock/v3_analog_2025.upt.stock`** *(also accepted: `v3_stock.upt`, `v3_original.upt`, `v3_blaze_stock.upt`, or `v3_analog_2025.upt` inside `/stock/` or `/firmware/`)*.
2. On the V3 Blaze, open **Tidal** or **Qobuz** and tap **Set up from stock firmware** — *or* trigger it remotely from **SonixLink Web UI → Settings → Tidal & Qobuz → Extract keys from microSD**.
3. The device reads `/usr/bin/hiby_player` locally offline from your `.upt.stock` file, extracts the Tidal & Qobuz keys, and saves them to `streaming-keys.ini` (ready immediately without rebooting). Afterward you can delete `v3_analog_2025.upt.stock` from the card to free ~44 MB.

#### 4. Adding & Playing Games (GB / GBC / GBA / Java J2ME)
- Copy ROMs into the matching folders on your microSD card:
  - `/Games/GB/` → Game Boy (`.gb`)
  - `/Games/GBC/` → Game Boy Color (`.gbc`)
  - `/Games/GBA/` → Game Boy Advance (`.gba`)
  - `/Games/J2ME/` → Java games (`.jar`, `.jad`)
- Open the in-game menu to **Save/Load State**, toggle palettes / LCD-grid filter, **map V3 hardware buttons**, or **hide/reposition touch controls**.
- All saves flush safely (`fsync`) to `/Games/Saves/` (GB/GBC/GBA) and `/Games/J2ME/Saves/` (Java RMS).

#### 5. Creating & Adding Custom Virtual Pets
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

#### 6. Podcasts, Radio, Audiobooks, EPUB, Wallpapers & Fonts
- **Podcasts**: open *Streaming → Podcasts* to browse shows, add RSS feeds, download offline episodes, and set a sleep timer.
- **Custom Radio**: create `/radio.txt` at the root of your microSD card (station name & stream URL per line).
- **Audiobooks**: copy audiobook folders (MP3/M4B/M4A...) onto the card and open *Audiobooks → Scan library*.
- **EPUB**: copy `.epub` files into `/Books/`.
- **Wallpapers**: 7 built-in `320×480` wallpapers auto-seeded to `/bg/` (user-deletable); swipe left/right to preview on device or upload via SonixLink Web UI.
- **Fonts**: defaults to **Google Noto Sans** (with CJK/KR/TH/AR fallback); copy `.ttf`/`.otf` fonts into `/Fonts/` or upload via SonixLink Web UI.
- **PEQ & Themes**: copy APO `.txt` files into `/PEQ/` and custom themes/icons into `/Themes/`.

---

<a id="en-sd"></a>

### 📁 microSD Card Folder Structure

```text
/
├── Music/              # Music library (FLAC, DSD, MP3, WAV, OPUS, WV, M4A...)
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

### 🐛 Bug Reports & Contributing

- If you encounter a bug, please open a **[GitHub Issue](https://github.com/rulios-niim/VN-tempotec-v3-blade-nii/issues)** including:
  - Your firmware version & screenshots.
  - Steps to reproduce the issue.
  - Debug logs (enable **Log to microSD** in Developer Options or download them from the System tab in SonixLink).
- Pull Requests are welcome under the **GPL-3.0** license.

### 🙏 Credits & License

**V3 Blade Nii** builds on awesome open-source work from the community:

- **Original Sonix Player core:** [Jepl4r/sonix-player](https://github.com/Jepl4r/sonix-player) & [Tartarus6](https://github.com/Tartarus6)
- **Inspiration & TempoTec port:** [mr-f0xx/sonix-player-tempotec-v1](https://github.com/mr-f0xx/sonix-player-tempotec-v1) ([mr-f0xx](https://github.com/mr-f0xx))
- **TempoTec V3 Blaze core hardware fixes reference:** [carmine-bin/tempotec-v3-blaze-mod](https://github.com/carmine-bin/tempotec-v3-blaze-mod)
- **Development, V3 Blaze adaptation & Vietnamese localization:** **Seiiin.o [Niim]** — [rulios-niim/VN-tempotec-v3-blade-nii](https://github.com/rulios-niim/VN-tempotec-v3-blade-nii)
- **Embedded libraries & emulator cores:** LVGL 9.6 · gpSP (GBA) · Gearboy (GB/GBC) · nano_j2me (J2ME) · SQLite · FreeType · Opus · WavPack · stb_image

Licensed under **[GPL-3.0](LICENSE)**, same as the original project.

[⬆ Back to top / Quay lại đầu trang](#v3-blade-nii-241)
