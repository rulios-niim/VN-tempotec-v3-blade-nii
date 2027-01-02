(() => {
  "use strict";

  const $ = (id) => document.getElementById(id);
  const el = {
    dot: $("conn-dot"),
    devName: $("dev-name"),
    batTxt: $("battery-txt"),
    banner: $("offline-banner"),
    viewNow: $("view-now"),
    coverImg: $("cover-img"),
    coverFallback: $("cover-fallback"),
    fmtPill: $("format-pill"),
    title: $("track-title"),
    artist: $("track-artist"),
    album: $("track-album"),
    seek: $("seek-slider"),
    posTxt: $("pos-txt"),
    durTxt: $("dur-txt"),
    qPosTxt: $("queue-pos-txt"),
    btnMode: $("btn-mode"),
    btnPrev: $("btn-prev"),
    btnPlay: $("btn-play"),
    playSvg: $("play-svg"),
    btnNext: $("btn-next"),
    btnFav: $("btn-fav"),
    btnVolDown: $("btn-vol-down"),
    btnVolUp: $("btn-vol-up"),
    volSlider: $("vol-slider"),
    volTxt: $("vol-txt"),
    // Library & Files
    paneFiles: $("pane-files"),
    quickDirs: $("quick-dirs"),
    fileFilters: $("file-filters"),
    fileSearch: $("file-search"),
    fileUpload: $("file-upload"),
    btnMkdir: $("btn-mkdir"),
    btnFileRefresh: $("btn-file-refresh"),
    fCrumb: $("folder-crumb"),
    fPath: $("folder-path"),
    btnFolderUp: $("btn-folder-up"),
    uploadProg: $("upload-prog"),
    uploadProgName: $("upload-prog-name"),
    uploadProgPct: $("upload-prog-pct"),
    uploadProgFill: $("upload-prog-fill"),
    btnUploadCancel: $("btn-upload-cancel"),
    libFolders: $("lib-folders"),
    qList: $("queue-list"),
    hList: $("history-list"),
    libFavs: $("lib-favs"),
    libPlaylists: $("lib-playlists"),
    // Audio
    dacJackBadge: $("dac-jack-badge"),
    audGain: $("aud-gain"),
    audFilter: $("aud-filter"),
    audDsdGain: $("aud-dsdgain"),
    rowAudNos: $("row-aud-nos"),
    rowAudDre: $("row-aud-dre"),
    audNos: $("aud-nos"),
    audDre: $("aud-dre"),
    audLineout: $("aud-lineout"),
    audVollimit: $("aud-vollimit"),
    audGapless: $("aud-gapless"),
    audUsbdacMode: $("aud-usbdac-mode"),
    audUsbdacStatus: $("aud-usbdac-status"),
    audUsbdacLl: $("aud-usbdac-ll"),
    audAutoeq: $("aud-autoeq"),
    autoeqBindingsBox: $("autoeq-bindings-box"),
    eqAutoeqLockNote: $("eq-autoeq-lock-note"),
    aeqSlots: [$("aeq-slot-0"), $("aeq-slot-1"), $("aeq-slot-2"), $("aeq-slot-3")],
    aeqLabels: [$("aeq-lbl-0"), $("aeq-lbl-1"), $("aeq-lbl-2"), $("aeq-lbl-3")],
    audMsebEn: $("aud-mseb-en"),
    btnMsebReset: $("btn-mseb-reset"),
    msebSliders: $("mseb-sliders"),
    audEqEn: $("aud-eq-en"),
    audEqAuto: $("aud-eq-auto"),
    audEqPreset: $("aud-eq-preset"),
    btnEqPreset: $("btn-eq-preset"),
    btnEqReset: $("btn-eq-reset"),
    eqSliders: $("eq-sliders"),
    audSfEn: $("aud-sf-en"),
    audSfVal: $("aud-sf-val"),
    audSfTxt: $("aud-sf-txt"),
    audCfEn: $("aud-cf-en"),
    audCfVal: $("aud-cf-val"),
    audCfTxt: $("aud-cf-txt"),
    audBalEn: $("aud-bal-en"),
    audBalVal: $("aud-bal-val"),
    audBalTxt: $("aud-bal-txt"),
    audMonoEn: $("aud-mono-en"),
    // Control
    setBrightness: $("set-brightness"),
    setBrightnessTxt: $("set-brightness-txt"),
    setScreenoff: $("set-screenoff"),
    setAutooff: $("set-autooff"),
    setTheme: $("set-theme"),
    setLayout: $("set-layout"),
    setAuraLight: $("set-aura-light"),
    setDtap: $("set-dtap"),
    rowDtap: $("row-dtap"),
    setUsbMode: $("set-usb-mode"),
    setGridCols: $("set-grid-cols"),
    setOpmode: $("set-opmode"),
    logAutoDaily: $("log-auto-daily"),
    setAccent: $("set-accent"),
    btnAccentApply: $("btn-accent-apply"),
    ledEn: $("led-en"),
    ledStealth: $("led-stealth"),
    ledIdleoff: $("led-idleoff"),
    ledBright: $("led-bright"),
    ledBrightTxt: $("led-bright-txt"),
    addonsList: $("addons-list"),
    extpluginsList: $("extplugins-list"),
    btnExtpRescan: $("btn-extp-rescan"),
    // Fonts Manager
    fontUiSel: $("font-ui-sel"),
    fontClockSel: $("font-clock-sel"),
    fontUploadInp: $("font-upload-inp"),
    fontApplyNow: $("font-apply-now"),
    btnFontsRefresh: $("btn-fonts-refresh"),
    fontMsg: $("font-msg"),
    // Wallpaper Manager
    wpGrid: $("wp-grid"),
    wpUploadInp: $("wp-upload-inp"),
    wpApplyNow: $("wp-apply-now"),
    btnWpReset: $("btn-wp-reset"),
    btnWpRefresh: $("btn-wp-refresh"),
    wpMsg: $("wp-msg"),
    // Home Screen settings
    hsAlign: $("hs-align"),
    hsSeconds: $("hs-seconds"),
    hsLunar: $("hs-lunar"),
    hsLunarNote: $("hs-lunar-note"),
    hsCustomText: $("hs-custom-text"),
    btnHsTextSave: $("btn-hs-text-save"),
    // YT Music
    btnJumpYt: $("btn-jump-yt"),
    ytCard: $("yt-card"),
    ytBadge: $("yt-badge"),
    ytFile: $("yt-file"),
    ytFilename: $("yt-filename"),
    ytCookie: $("yt-cookie"),
    btnYtSave: $("btn-yt-save"),
    btnYtVerify: $("btn-yt-verify"),
    btnYtLogout: $("btn-yt-logout"),
    ytKeepalive: $("yt-keepalive"),
    ytPaneOauth: $("yt-pane-oauth"),
    ytPaneCookie: $("yt-pane-cookie"),
    btnYtOauthStart: $("btn-yt-oauth-start"),
    btnYtOauthCancel: $("btn-yt-oauth-cancel"),
    ytOauthBox: $("yt-oauth-box"),
    ytOauthCode: $("yt-oauth-code"),
    btnYtOauthCopy: $("btn-yt-oauth-copy"),
    ytOauthLink: $("yt-oauth-link"),
    ytOauthStatus: $("yt-oauth-status"),
    ytOauthSetup: $("yt-oauth-setup"),
    ytOauthCid: $("yt-oauth-cid"),
    ytOauthCsec: $("yt-oauth-csec"),
    btnYtOauthSave: $("btn-yt-oauth-save"),
    // Power & Charge Protection
    setChargeBadge: $("set-charge-badge"),
    setFullCutoff: $("set-full-cutoff"),
    setCharge80: $("set-charge-80"),
    setCharge500ma: $("set-charge-500ma"),
    setStandbyMem: $("set-standby-mem"),
    setLockKeys: $("set-lock-keys"),
    setLockSkip: $("set-lock-skip"),
    setHoldMenu: $("set-hold-menu"),
    // LED Studio
    ledFxBadge: $("led-fx-badge"),
    ledVisEn: $("led-vis-en"),
    ledVisStyle: $("led-vis-style"),
    ledTransMs: $("led-trans-ms"),
    ledTransTxt: $("led-trans-txt"),
    // Hardware Button Remapper
    kmPrev: $("km-prev"),
    kmPlay: $("km-play"),
    kmNext: $("km-next"),
    kmVolUp: $("km-vol-up"),
    kmVolDown: $("km-vol-down"),
    kmDblBtn: $("km-dbl-btn"),
    kmDblAct: $("km-dbl-act"),
    btnKmReset: $("btn-km-reset"),
    ytMsg: $("yt-msg"),
    ytSource: $("yt-source"),
    ytCustomInstWrap: $("yt-custom-inst-wrap"),
    ytCustomInst: $("yt-custom-inst"),
    ytRelay: $("yt-relay"),
    ytRelayToken: $("yt-relay-token"),
    ytRelayTokenState: $("yt-relay-token-state"),
    ytRelayTokenClear: $("yt-relay-token-clear"),
    ytApiKey: $("yt-apikey"),
    btnYtCfg: $("btn-yt-cfg"),
    ytCfgMsg: $("yt-cfg-msg"),
    // Stock keys (Tidal / Qobuz)
    skSdBadge: $("sk-sd-badge"),
    skTidalBadge: $("sk-tidal-badge"),
    skQobuzBadge: $("sk-qobuz-badge"),
    btnSkExtract: $("btn-sk-extract"),
    btnSkRefresh: $("btn-sk-refresh"),
    skMsg: $("sk-msg"),
    // System & Logs
    infoOs: $("info-os"),
    infoModel: $("info-model"),
    viewonlyBanner: $("viewonly-banner"),
    setLang: $("set-lang"),
    setRotation: $("set-rotation"),
    setTopSwipe: $("set-top-swipe"),
    setClockPos: $("set-clock-pos"),
    setReplaygain: $("set-replaygain"),
    setBatPct: $("set-bat-pct"),
    setScreensaver: $("set-screensaver"),
    setFade: $("set-fade"),
    setAbLoop: $("set-ab-loop"),
    setRemTrack: $("set-rem-track"),
    setRemVol: $("set-rem-vol"),
    setNpBoot: $("set-np-boot"),
    setLibCovers: $("set-lib-covers"),
    setAlbumGrid: $("set-album-grid"),
    setTracksGrid: $("set-tracks-grid"),
    setLibGrid: $("set-lib-grid"),
    btnUiTheme: $("btn-ui-theme"),
    hsEnabled: $("hs-enabled"),
    hsMode: $("hs-mode"),
    hsStyle: $("hs-style"),
    hsPos: $("hs-pos"),
    hsSize: $("hs-size"),
    ytRegion: $("yt-region"),
    btnOtaCheck: $("btn-ota-check"),
    otaMsg: $("ota-msg"),
    infoTracks: $("info-tracks"),
    infoBat: $("info-bat"),
    infoTemp: $("info-temp"),
    infoMode: $("info-mode"),
    infoUptime: $("info-uptime"),
    infoSd: $("info-sd"),
    infoWebuiSrc: $("info-webui-src"),
    infoRam: $("info-ram"),
    ramFill: $("ram-fill"),
    btnScreenToggle: $("btn-screen-toggle"),
    btnScreenshot: $("btn-screenshot"),
    btnRescan: $("btn-rescan"),
    btnRestoreWebui: $("btn-restore-webui"),
    setShotEn: $("set-shot-en"),
    setAutoOta: $("set-auto-ota"),
    btnReboot: $("btn-reboot"),
    btnPoweroff: $("btn-poweroff"),
    logPathTxt: $("log-path-txt"),
    logFilter: $("log-filter"),
    btnLogRefresh: $("btn-log-refresh"),
    btnLogCopy: $("btn-log-copy"),
    logAuto: $("log-auto"),
    logTosd: $("log-tosd"),
    logView: $("log-view"),
    // Modal & Toast
    previewModal: $("preview-modal"),
    previewTitle: $("preview-title"),
    previewBody: $("preview-body"),
    btnPreviewClose: $("btn-preview-close"),
    btnLangPill: $("btn-lang-pill"),
    btnAuthPill: $("btn-auth-pill"),
    authModal: $("auth-modal"),
    authCodeInput: $("auth-code-input"),
    authErr: $("auth-err"),
    btnAuthSubmit: $("btn-auth-submit"),
    btnAuthCancel: $("btn-auth-cancel"),
    toast: $("toast"),
  };

  const I18N = {
    vi: {
      auth_viewonly: "Chỉ xem", auth_unlocked: "Đã mở khóa", auth_locked: "Đang khóa",
      auth_pill_title: "Trạng thái bảo mật Web UI",
      offline_banner: "Đang kết nối lại tới V3 Blade Nii...",
      viewonly_banner: "Chế độ chỉ xem — Điều khiển từ xa đang tắt trên V3 Blade Nii (bật trong Không dây → SonixLink → Nii trên máy nếu cần).",
      fmt_idle: "CHỜ", fmt_playing: "ĐANG PHÁT", fmt_paused: "TẠM DỪNG",
      no_track_title: "Chưa phát nhạc", no_track_artist: "Chọn bài trên V3 Blade Nii hoặc tab Thư viện",
      play_mode: "Chế độ phát", prev_track: "Bài trước", play_pause: "Phát / Tạm dừng",
      next_track: "Bài tiếp", favourite: "Yêu thích",
      mode_normal: "Tuần tự", mode_repeat_all: "Lặp tất cả", mode_repeat_one: "Lặp 1 bài",
      mode_shuffle: "Ngẫu nhiên", mode_shuffle_repeat: "Vô tận",
      ltab_files: "Tệp", ltab_queue: "Hàng đợi", ltab_history: "Lịch sử", ltab_favs: "Yêu thích", ltab_playlists: "Playlist",
      qdir_music: "🎵 Nhạc", qdir_fonts: "🔤 Phông chữ", qdir_bg: "🖼 Ảnh nền", qdir_pets: "🐾 Thú cưng", qdir_ebook: "📚 Sách",
      flt_media: "Nhạc & Sách", flt_audio: "Chỉ âm thanh", flt_image: "Chỉ ảnh", flt_book: "Sách / Ebook",
      flt_font: "Phông chữ", flt_other: "Khác / Game", flt_all: "Tất cả",
      file_search_ph: "Tìm nhanh trong thư mục...", btn_upload: "+ Tải lên", upload_hint: "Tải tệp lên thẻ nhớ (hỗ trợ tệp lớn không giới hạn)",
      btn_cancel: "Hủy",
      btn_mkdir: "+ Thư mục", refresh: "Làm mới", btn_up: "← Lên",
      aud_dac_title: "DAC & Phần cứng (V3 Blaze)", aud_gain_lbl: "Mức khuếch đại (Gain)",
      aud_filter_lbl: "Bộ lọc số (Digital Filter)", aud_dsd_lbl: "Bù âm lượng DSD (DSD Gain)",
      aud_nos: "Chế độ NOS (Không lấy mẫu dư)", aud_dre: "DRE (Mở rộng dải động)",
      aud_lineout: "Ngõ ra Line-Out (cố định mức)", aud_vollimit: "Giới hạn âm lượng bảo vệ tai",
      aud_gapless: "Phát liền mạch (Gapless)", aud_autoeq: "Tự đổi EQ theo cổng ra (Auto-EQ)",
      aud_usbdac_mode: "Chế độ USB DAC", aud_usbdac_ll: "USB DAC độ trễ thấp (46ms)",
      aud_autoeq_map: "Gán preset EQ theo từng cổng ra",
      aud_eq_locked_note: "Auto-EQ đang bật — bảng chỉnh tay đã khóa và tự đổi theo cổng ra.",
      set_grid_cols: "Số cột lưới Thư viện", grid_2: "2 cột", grid_3: "3 cột", grid_4: "4 cột",
      set_opmode: "Chế độ hoạt động đặc thù",
      opmode_0: "Bình thường (Đầy đủ)", opmode_1: "Chỉ nghe nhạc Offline (Tắt Wi-Fi, giữ BT)",
      opmode_2: "Chỉ USB DAC", opmode_3: "Siêu tiết kiệm pin", opmode_4: "Tập trung & Ngủ",
      opmode_5: "Ngủ kèm Streaming (Wi-Fi/BT bật)",
      log_auto_daily: "Log xoay vòng theo ngày (tự xóa sau 2 ngày)",
      opmode_warn_off: "Chuyển sang chế độ này sẽ tắt Wi-Fi và ngắt kết nối Nii Web Hub. Tiếp tục?",
      extp_title: "Plugin ngoài (microSD /Plugins/)", extp_rescan: "Quét lại",
      extp_desc: "Mặc định chạy chế độ Lazy (0 KB RAM khi chưa mở). Bật Tự khởi động nếu muốn plugin chạy ngay khi mở máy.",
      extp_autostart: "Tự chạy khi bật máy", extp_stop: "Dừng",
      extp_st_loaded: "Đang chạy", extp_st_ready: "Sẵn sàng (Lazy)", extp_st_disabled: "Đang tắt",
      extp_st_error: "Lỗi", extp_st_crashed: "Crash (Đã tắt)", extp_st_unsupported: "Không hỗ trợ",
      extp_empty: "Chưa có plugin nào trong /Plugins/ trên thẻ nhớ microSD.",
      extp_stop_confirm: "Bạn có chắc muốn dừng plugin này?",
      aud_dsp_title: "DSP (Không gian âm thanh)", aud_sf: "Soundfield (Độ rộng sân khấu)",
      aud_width: "Độ rộng", aud_cf: "Crossfeed (Giả lập loa ngoài)", aud_level: "Mức độ",
      aud_bal: "Cân bằng kênh L / R (Balance)", aud_lr: "Trái / Phải", aud_mono: "Âm thanh đơn kênh (Mono)",
      btn_reset: "Đặt lại", aud_eq_title: "Equalizer 10 dải", btn_apply: "Áp dụng",
      aud_eq_auto: "Tự động cân mức (Auto-Level)",
      set_disp_title: "Hiển thị & Giao diện", set_bright: "Độ sáng", set_screenoff: "Tự tắt màn hình",
      set_autooff: "Tự tắt nguồn khi nghỉ", opt_never: "Không bao giờ", opt_off: "Tắt",
      set_theme: "Giao diện hệ thống (Theme)", theme_colorful: "Colorful (Sặc sỡ)", set_layout: "Giao diện Player (13 kiểu)",
      set_lang: "Ngôn ngữ giao diện", set_rot: "Xoay màn hình", set_topswipe: "Thao tác vuốt từ trên xuống",
      swipe_eq: "EQ chi tiết", swipe_cc: "Trung tâm điều khiển",
      set_clockpos: "Vị trí đồng hồ thanh trạng thái", align_left: "Lề trái", align_center: "Căn giữa", align_right: "Lề phải",
      set_rg: "Chuẩn hóa âm lượng (ReplayGain)", rg_track: "Theo bài (Track)", rg_album: "Theo album (Album)", rg_shuffle: "Theo bài khi trộn",
      set_usb: "Chế độ USB (Type-C)", usb_storage: "Bộ nhớ USB (Mass Storage)", usb_charge: "Chỉ sạc",
      tog_aura_light: "Chế độ Aura Sáng (Light)", tog_dtap: "Chạm 2 lần sáng màn hình",
      tog_bat_pct: "Hiện % pin trên thanh trạng thái", tog_screensaver: "Màn hình chờ / khóa (Screensaver)",
      tog_fade: "Chuyển bài mượt (Crossfade)", tog_ab: "Lặp đoạn A-B",
      tog_rem_track: "Nhớ bài khi khởi động", tog_rem_vol: "Nhớ âm lượng khi tắt máy",
      tog_np_boot: "Mở thẳng Player khi boot", tog_lib_covers: "Ảnh bìa trong Thư viện", tog_lib_grid: "Dạng lưới trong Thư viện",
      tog_album_grid: "Dạng lưới Album", tog_tracks_grid: "Dạng lưới Tất cả bài hát", tog_browse_grid: "Dạng lưới Duyệt tệp",
      set_accent: "Màu nhấn (Accent)", btn_apply_color: "Đổi màu",
      font_mgr_title: "Phông chữ (Font Manager)",
      font_mgr_desc: "Có sẵn Google Noto Sans (fallback Trung, Nhật, Hàn, Thái, Ả Rập, Việt), Pixel (VT323) và Viết tay trong firmware. Hoạt động cả khi không có thẻ nhớ.",
      font_ui_lbl: "Phông giao diện chính", font_clk_lbl: "Phông đồng hồ màn hình chính",
      font_upload_btn: "Tải lên phông (.ttf / .otf)", chk_apply_now: "Áp dụng ngay",
      hs_title: "Màn hình chính / Khóa", hs_enable: "Bật màn hình chính",
      hs_mode_lbl: "Chế độ nền", hs_mode_wp: "Hình nền", hs_mode_art: "Ảnh bìa", hs_mode_black: "Đen thuần",
      hs_style_lbl: "Kiểu đồng hồ", hs_pos_lbl: "Vị trí dọc", pos_top: "Trên", pos_center: "Giữa", pos_bottom: "Dưới",
      hs_size_lbl: "Cỡ chữ đồng hồ", size_sm: "Nhỏ", size_md: "Vừa", size_lg: "Lớn",
      hs_align_lbl: "Căn lề đồng hồ",
      hs_sec: "Hiển thị giây (HH:MM:SS)", hs_lunar: "Hiển thị ngày Âm lịch Việt Nam",
      hs_sig_lbl: "Chữ ký / thông tin cá nhân", hs_sig_ph: "Ví dụ: Liên hệ 09xx... nếu nhặt được", btn_save: "Lưu",
      wp_title: "Ảnh nền (Wallpaper Manager)", btn_default: "Mặc định", wp_upload_btn: "Tải ảnh nền (.jpg / .png)",
      led_title: "Đèn LED & Smart Visualizer", led_en: "Bật đèn LED báo tần số mẫu",
      led_stealth: "Chế độ tàng hình (Tắt cả khi sạc)", led_idle: "Tắt LED khi màn hình nghỉ", led_bright: "Độ sáng LED",
      sk_title: "Tidal & Qobuz (Khóa FW gốc)",
      sk_desc: "Chép tệp v3_analog_2025.upt.stock vào gốc thẻ microSD (hoặc /stock/) rồi bấm trích xuất ngoại tuyến.",
      sk_extract_btn: "Trích xuất từ microSD", btn_recheck: "Kiểm tra lại",
      addons_title: "Plugins & Tính năng", addons_restart: "Đổi xong cần khởi động lại",
      yt_desc: "Đăng nhập trực tiếp bằng mã Google OAuth (tự động làm mới token) hoặc nạp nhanh cURL / fetch / cookies.txt / oauth.json.",
      yt_pick_file: "Chọn file cookies.txt / oauth.json", yt_paste_lbl: "Dán tự động: Copy as cURL, Copy as fetch, cookies.txt, oauth.json hoặc Cookie:",
      yt_save_btn: "Lưu & Kích hoạt phiên", yt_verify_btn: "Kiểm tra phiên", yt_logout_btn: "Đăng xuất",
      yt_guide_sum: "Hướng dẫn lấy Cookie / cURL nhanh", yt_adv_sum: "Tùy chọn nâng cao: Nguồn phát & LAN Relay",
      yt_region_lbl: "Quốc gia đề xuất (Recommendations)", yt_src_lbl: "Nguồn phát ưu tiên", btn_clear: "Xoá",
      pwr_title: "Pin & Bảo vệ sạc",
      pwr_full_cutoff: "Tự ngắt sạc khi đầy 100%",
      pwr_full_cutoff_note: "Tạm dừng sạc ở 100%; chỉ sạc lại khi rút cắm lại cáp hoặc tụt về ≤ 95%.",
      pwr_limit_80: "Giới hạn sạc 80% (tăng tuổi thọ pin)",
      pwr_500ma: "Giới hạn dòng sạc USB 500 mA",
      pwr_standby: "Ngủ sâu (Suspend-to-RAM)",
      pwr_lock_keys: "Khóa phím cứng khi tắt màn hình",
      pwr_lock_skip: "Khóa phím chuyển bài khi tắt màn hình",
      pwr_hold_menu: "Giữ nút nguồn mở menu (thay vì tắt ngay)",
      pwr_st_charging: "Đang sạc", pwr_st_held: "Đã ngắt sạc (giữ)", pwr_st_idle: "Đang dùng pin",
      led_vis: "Smart LED Visualizer (theo nhạc)", led_vis_style: "Kiểu hiệu ứng Smart LED",
      led_st_bass: "Bass Pulse", led_st_energy: "Energy Glow", led_st_rainbow: "Rainbow Breath",
      led_trans: "Tốc độ chuyển màu",
      km_title: "Ánh xạ phím cứng (Button Remapper)",
      km_desc: "Tùy chỉnh trực tiếp chức năng 5 nút vật lý và thao tác nhấn đúp trên TempoTec V3 Blaze.",
      km_prev: "Nút Bài trước (Prev)", km_play: "Nút Phát / Dừng (Play)", km_next: "Nút Bài tiếp (Next)",
      km_vup: "Âm lượng + (Vol+)", km_vdn: "Âm lượng − (Vol−)",
      km_dbl_btn: "Phím nhấn đúp", km_dbl_act: "Hành động nhấn đúp",
      yt_keepalive_lbl: "Tự động làm mới phiên ngầm (Keep-Alive khi có Wi-Fi)",
      yt_tab_oauth: "Đăng nhập trực tiếp (OAuth / Mã)",
      yt_tab_cookie: "Nạp nhanh (cURL / fetch / Cookie)",
      yt_oauth_desc: "Đăng nhập trực tiếp trên V3 Blade Nii hoặc trình duyệt qua google.com/device — không cần trích xuất cookie thủ công. Chỉ cần nhập Google TV OAuth Client ID/Secret một lần.",
      yt_oauth_start_btn: "Bắt đầu đăng nhập Google",
      yt_oauth_code_lbl: "Nhập mã này tại google.com/device",
      yt_oauth_open_btn: "Mở google.com/device ↗",
      yt_oauth_waiting: "Đang chờ xác nhận trên Google...",
      yt_oauth_setup_sum: "Thiết lập Google TV OAuth Client (1 lần)",
      yt_oauth_steps_html: `<li>Tạo Project mới tại <a href="https://console.cloud.google.com/projectcreate" target="_blank" rel="noopener">Google Cloud &rarr; New Project</a> (đặt tên bất kỳ, ví dụ <code>V3-Blade-Nii</code> &rarr; nhấn <strong>Create</strong>).</li><li>Mở <a href="https://console.cloud.google.com/apis/library/youtube.googleapis.com" target="_blank" rel="noopener">YouTube Data API v3</a>, chọn đúng project vừa tạo &rarr; nhấn <strong>Enable</strong>.</li><li>Thiết lập màn hình đồng ý (OAuth Consent) tại <a href="https://console.cloud.google.com/auth/overview" target="_blank" rel="noopener">Google Auth &rarr; Overview</a> (chọn <strong>External</strong>), rồi vào <a href="https://console.cloud.google.com/auth/audience" target="_blank" rel="noopener">Audience / Test users</a> thêm Gmail dùng YouTube Music.</li><li>Mở <a href="https://console.cloud.google.com/auth/clients" target="_blank" rel="noopener">Google Auth &rarr; Clients</a> &rarr; <strong>Create client</strong> &rarr; chọn loại <strong>TVs and Limited Input devices</strong> &rarr; nhấn <strong>Create</strong>.</li><li>Dán <strong>Client ID</strong> và <strong>Client Secret</strong> vào bên dưới rồi nhấn <strong>Lưu</strong> (không bao giờ chia sẻ secret công khai).</li>`,
      sys_health_title: "Sức khỏe thiết bị", sys_ver: "Phiên bản", sys_hw: "Phần cứng",
      sys_tracks: "Bài hát đã quét", sys_bat: "Pin", sys_temp: "Nhiệt độ", temp_throttled: "Đang hạ nhiệt", sys_mode: "Chế độ phát",
      sys_uptime: "Thời gian hoạt động", sys_sd: "Thẻ nhớ microSD", sys_webui_src: "Nguồn giao diện WebUI",
      sys_ram: "RAM khả dụng", sys_actions_title: "Thao tác nhanh",
      btn_screen_toggle: "Bật/Tắt màn hình", btn_screenshot: "Chụp màn hình", btn_rescan: "Quét lại thẻ nhớ",
      btn_restore_webui: "Khôi phục WebUI từ FW", btn_ota_check: "Kiểm tra cập nhật OTA", tog_shot: "Cho phép phím tắt chụp màn hình",
      tog_auto_ota: "Tự động kiểm tra OTA (2 lần/ngày)",
      yt_src_custom: "URL máy chủ Invidious tùy chỉnh",
      yt_custom_inst_lbl: "URL máy chủ Invidious tùy chỉnh",
      btn_reboot: "Khởi động lại V3", btn_poweroff: "Tắt nguồn",
      sys_hint: "Giao diện Nii Web Hub luôn có bản gốc bảo vệ trong Firmware ROM. Nếu lỡ xóa /NiiHub/ hoặc /SonixLink/ trên thẻ nhớ, máy vẫn tự phục vụ từ ROM hoặc bấm \"Khôi phục WebUI từ FW\".",
      log_title: "Nhật ký hệ thống trực tiếp", log_filter_ph: "Lọc log (vd: error, ytmusic, audio)...",
      btn_copy: "Sao chép", btn_dl_log: "Tải .txt", log_auto: "Tự cập nhật (2s)", log_tosd: "Ghi log ra microSD",
      tab_now: "Đang phát", tab_lib: "Thư viện", tab_audio: "Âm thanh", tab_ctrl: "Cài đặt", tab_sys: "Hệ thống",
      btn_close: "Đóng", auth_modal_title: "Xác thực điều khiển V3 Blade Nii",
      auth_modal_desc: "Nhập mã 6 ký tự đang hiển thị trên màn hình Không dây → SonixLink → Nii của V3 Blade Nii (hoặc quét lại mã QR) để mở khóa các mục nhạy cảm.",
      btn_unlock: "Mở khóa",
      webui_rom: "Firmware ROM (An toàn)", webui_sd: "microSD (/NiiHub/)",
      sd_rw: "Ghi được (R/W)", sd_ro: "Chỉ đọc / Không có thẻ",
      webui_restored_sd: "Đã khôi phục Nii Web Hub từ Firmware ROM ra thẻ nhớ!",
      webui_restored_rom: "Không có thẻ microSD ghi được — đang chạy trực tiếp từ Firmware ROM.",
    },
    en: {
      auth_viewonly: "View-only", auth_unlocked: "Unlocked", auth_locked: "Locked",
      auth_pill_title: "Web UI security status",
      offline_banner: "Reconnecting to V3 Blade Nii...",
      viewonly_banner: "View-only mode — Remote control is disabled on V3 Blade Nii (enable it in Wireless → SonixLink → Nii on the device).",
      fmt_idle: "IDLE", fmt_playing: "PLAYING", fmt_paused: "PAUSED",
      no_track_title: "Nothing playing", no_track_artist: "Select a track on V3 Blade Nii or in Library",
      play_mode: "Playback mode", prev_track: "Previous", play_pause: "Play / Pause",
      next_track: "Next", favourite: "Favourite",
      mode_normal: "Normal", mode_repeat_all: "Repeat all", mode_repeat_one: "Repeat one",
      mode_shuffle: "Shuffle", mode_shuffle_repeat: "Shuffle loop",
      ltab_files: "Files", ltab_queue: "Queue", ltab_history: "History", ltab_favs: "Favourites", ltab_playlists: "Playlists",
      qdir_music: "🎵 Music", qdir_fonts: "🔤 Fonts", qdir_bg: "🖼 Wallpapers", qdir_pets: "🐾 Pets", qdir_ebook: "📚 Books",
      flt_media: "Media & Books", flt_audio: "Audio only", flt_image: "Images only", flt_book: "Books / Ebook",
      flt_font: "Fonts", flt_other: "Other / Games", flt_all: "All files",
      file_search_ph: "Search in folder...", btn_upload: "+ Upload", upload_hint: "Upload files to microSD (unlimited size, chunked)",
      btn_cancel: "Cancel",
      btn_mkdir: "+ Folder", refresh: "Refresh", btn_up: "← Up",
      aud_dac_title: "DAC & Hardware (V3 Blaze)", aud_gain_lbl: "Gain level",
      aud_filter_lbl: "Digital Filter", aud_dsd_lbl: "DSD Gain Compensation",
      aud_nos: "NOS mode (Non-oversampling)", aud_dre: "DRE (Dynamic Range Enhancement)",
      aud_lineout: "Line-Out (Fixed level)", aud_vollimit: "Hearing protection volume limit",
      aud_gapless: "Gapless playback", aud_autoeq: "Auto-EQ per output",
      aud_usbdac_mode: "USB DAC mode", aud_usbdac_ll: "USB DAC low latency (46ms)",
      aud_autoeq_map: "Preset binding per output",
      aud_eq_locked_note: "Auto-EQ is active — manual EQ is locked and follows the active output.",
      set_grid_cols: "Library grid columns", grid_2: "2 columns", grid_3: "3 columns", grid_4: "4 columns",
      set_opmode: "Special Operating Mode",
      opmode_0: "Normal (Full)", opmode_1: "Pure Offline Music (Wi-Fi off, BT allowed)",
      opmode_2: "Pure USB DAC", opmode_3: "Ultra Power Saver", opmode_4: "Focus & Sleep",
      opmode_5: "Streaming Sleep (Wi-Fi/BT on)",
      log_auto_daily: "Daily auto-rotating log (auto-delete after 2 days)",
      opmode_warn_off: "Switching to this mode turns off Wi-Fi and disconnects Nii Web Hub. Continue?",
      extp_title: "External Plugins (microSD /Plugins/)", extp_rescan: "Rescan",
      extp_desc: "Lazy mode is enabled by default (0 KB RAM until opened). Turn on Autostart to load a plugin at boot.",
      extp_autostart: "Autostart at boot", extp_stop: "Stop",
      extp_st_loaded: "Running", extp_st_ready: "Ready (Lazy)", extp_st_disabled: "Disabled",
      extp_st_error: "Error", extp_st_crashed: "Crashed (Disabled)", extp_st_unsupported: "Unsupported",
      extp_empty: "No external plugins found in /Plugins/ on your microSD card.",
      extp_stop_confirm: "Stop this running plugin?",
      aud_dsp_title: "DSP (Sound Processing)", aud_sf: "Soundfield (Soundstage width)",
      aud_width: "Width", aud_cf: "Crossfeed (Speaker simulation)", aud_level: "Level",
      aud_bal: "L / R Balance", aud_lr: "Left / Right", aud_mono: "Mono audio",
      btn_reset: "Reset", aud_eq_title: "10-Band Equalizer", btn_apply: "Apply",
      aud_eq_auto: "Auto-Level",
      set_disp_title: "Display & Appearance", set_bright: "Brightness", set_screenoff: "Screen-off timeout",
      set_autooff: "Auto power-off", opt_never: "Never", opt_off: "Off",
      set_theme: "System theme", theme_colorful: "Colorful", set_layout: "Player layout (13 styles)",
      set_lang: "Device language", set_rot: "Screen rotation", set_topswipe: "Top swipe action",
      swipe_eq: "Detailed EQ", swipe_cc: "Control centre",
      set_clockpos: "Status bar clock position", align_left: "Left", align_center: "Center", align_right: "Right",
      set_rg: "ReplayGain", rg_track: "Track", rg_album: "Album", rg_shuffle: "Track when shuffled",
      set_usb: "USB mode (Type-C)", usb_storage: "USB Mass Storage", usb_charge: "Charge only",
      tog_aura_light: "Aura Light Mode", tog_dtap: "Double-tap to wake",
      tog_bat_pct: "Show battery percentage", tog_screensaver: "Lock screen / Screensaver",
      tog_fade: "Crossfade", tog_ab: "A-B loop",
      tog_rem_track: "Remember last track", tog_rem_vol: "Remember volume",
      tog_np_boot: "Open Player at boot", tog_lib_covers: "Library cover art", tog_lib_grid: "Library grid view",
      tog_album_grid: "Album grid view", tog_tracks_grid: "All tracks grid view", tog_browse_grid: "File browser grid view",
      set_accent: "Accent color", btn_apply_color: "Apply",
      font_mgr_title: "Font Manager",
      font_mgr_desc: "Built-in Google Noto Sans (with CJK/KR/TH/AR/VI fallback), Pixel (VT323) and Handwritten fonts work even without a microSD card.",
      font_ui_lbl: "Main UI font", font_clk_lbl: "Home screen clock font",
      font_upload_btn: "Upload font (.ttf / .otf)", chk_apply_now: "Apply now",
      hs_title: "Home Screen / Lock Screen", hs_enable: "Enable home screen",
      hs_mode_lbl: "Background mode", hs_mode_wp: "Wallpaper", hs_mode_art: "Album art", hs_mode_black: "Pure black",
      hs_style_lbl: "Clock style", hs_pos_lbl: "Vertical position", pos_top: "Top", pos_center: "Center", pos_bottom: "Bottom",
      hs_size_lbl: "Clock size", size_sm: "Small", size_md: "Medium", size_lg: "Large",
      hs_align_lbl: "Clock alignment",
      hs_sec: "Show seconds (HH:MM:SS)", hs_lunar: "Show Vietnamese Lunar date",
      hs_sig_lbl: "Custom signature / owner note", hs_sig_ph: "e.g. Owner name or phone number", btn_save: "Save",
      wp_title: "Wallpaper Manager", btn_default: "Default", wp_upload_btn: "Upload wallpaper (.jpg / .png)",
      led_title: "Status LED & Smart Visualizer", led_en: "Enable sample-rate LED",
      led_stealth: "Stealth mode (off even while charging)", led_idle: "Turn off LED when screen sleeps", led_bright: "LED brightness",
      sk_title: "Tidal & Qobuz (Stock FW Keys)",
      sk_desc: "Copy v3_analog_2025.upt.stock to your microSD root (or /stock/) and extract offline.",
      sk_extract_btn: "Extract from microSD", btn_recheck: "Recheck",
      addons_title: "Plugins & Features", addons_restart: "Restart required after changes",
      yt_desc: "Sign in directly with Google OAuth device code (auto-refresh) or quick-import cURL / fetch / cookies.txt / oauth.json.",
      yt_pick_file: "Choose cookies.txt / oauth.json", yt_paste_lbl: "Auto-import: Copy as cURL, Copy as fetch, cookies.txt, oauth.json, or Cookie:",
      yt_save_btn: "Save & Activate Session", yt_verify_btn: "Verify session", yt_logout_btn: "Sign out",
      yt_guide_sum: "Quick guide to export Cookie / cURL", yt_adv_sum: "Advanced: Playback source & LAN Relay",
      yt_region_lbl: "Recommendations region", yt_src_lbl: "Preferred source", btn_clear: "Clear",
      pwr_title: "Battery & Charge Protection",
      pwr_full_cutoff: "Auto-cutoff at 100% charge",
      pwr_full_cutoff_note: "Pauses charging at 100%; resumes only after unplugging/replugging or dropping to ≤ 95%.",
      pwr_limit_80: "80% charge limit (battery health)",
      pwr_500ma: "Limit USB charge current to 500 mA",
      pwr_standby: "Deep Sleep (Suspend-to-RAM)",
      pwr_lock_keys: "Lock side buttons when screen is off",
      pwr_lock_skip: "Lock skip buttons when screen is off",
      pwr_hold_menu: "Hold Power button for menu (instead of instant off)",
      pwr_st_charging: "Charging", pwr_st_held: "Cutoff / Held", pwr_st_idle: "Discharging",
      led_vis: "Smart LED Visualizer (music reactive)", led_vis_style: "Smart LED effect style",
      led_st_bass: "Bass Pulse", led_st_energy: "Energy Glow", led_st_rainbow: "Rainbow Breath",
      led_trans: "Color fade speed",
      km_title: "Hardware Button Remapper",
      km_desc: "Remap all 5 physical buttons and the double-click action on TempoTec V3 Blaze.",
      km_prev: "Previous button (Prev)", km_play: "Play / Pause button", km_next: "Next button (Next)",
      km_vup: "Volume + (Vol+)", km_vdn: "Volume − (Vol−)",
      km_dbl_btn: "Double-click button", km_dbl_act: "Double-click action",
      yt_keepalive_lbl: "Background session Keep-Alive (when on Wi-Fi)",
      yt_tab_oauth: "Direct Sign-In (OAuth / Code)",
      yt_tab_cookie: "Quick Import (cURL / fetch / Cookie)",
      yt_oauth_desc: "Sign in directly on V3 Blade Nii or in your browser via google.com/device — no manual cookie export. Enter a Google TV OAuth Client ID/Secret once.",
      yt_oauth_start_btn: "Start Google Sign-In",
      yt_oauth_code_lbl: "Enter this code at google.com/device",
      yt_oauth_open_btn: "Open google.com/device ↗",
      yt_oauth_waiting: "Waiting for Google approval...",
      yt_oauth_setup_sum: "One-time Google TV OAuth Client Setup",
      yt_oauth_steps_html: `<li>Create a new project at <a href="https://console.cloud.google.com/projectcreate" target="_blank" rel="noopener">Google Cloud &rarr; New Project</a> (any name, e.g. <code>V3-Blade-Nii</code> &rarr; click <strong>Create</strong>).</li><li>Open <a href="https://console.cloud.google.com/apis/library/youtube.googleapis.com" target="_blank" rel="noopener">YouTube Data API v3</a>, select that project &rarr; click <strong>Enable</strong>.</li><li>Configure the OAuth Consent Screen at <a href="https://console.cloud.google.com/auth/overview" target="_blank" rel="noopener">Google Auth &rarr; Overview</a> (choose <strong>External</strong>), then open <a href="https://console.cloud.google.com/auth/audience" target="_blank" rel="noopener">Audience / Test users</a> and add your YouTube Music Gmail address.</li><li>Open <a href="https://console.cloud.google.com/auth/clients" target="_blank" rel="noopener">Google Auth &rarr; Clients</a> &rarr; <strong>Create client</strong> &rarr; select <strong>TVs and Limited Input devices</strong> &rarr; click <strong>Create</strong>.</li><li>Paste your <strong>Client ID</strong> and <strong>Client Secret</strong> below and click <strong>Save</strong> (never share secrets publicly).</li>`,
      sys_health_title: "Device Health", sys_ver: "Version", sys_hw: "Hardware",
      sys_tracks: "Indexed tracks", sys_bat: "Battery", sys_temp: "Temperature", temp_throttled: "Thermal guard", sys_mode: "Playback mode",
      sys_uptime: "Uptime", sys_sd: "microSD Card", sys_webui_src: "WebUI Source",
      sys_ram: "Available RAM", sys_actions_title: "Quick Actions",
      btn_screen_toggle: "Toggle screen", btn_screenshot: "Screenshot", btn_rescan: "Rescan microSD",
      btn_restore_webui: "Restore WebUI from FW", btn_ota_check: "Check OTA updates", tog_shot: "Allow screenshot shortcut",
      tog_auto_ota: "Auto-check OTA (2x/day)",
      yt_src_custom: "Custom Invidious URL",
      yt_custom_inst_lbl: "Custom Invidious URL",
      btn_reboot: "Reboot V3", btn_poweroff: "Power off",
      sys_hint: "Nii Web Hub is always protected inside Firmware ROM. If /NiiHub/ or /SonixLink/ is deleted from microSD, the player falls back to ROM or restores it via \"Restore WebUI from FW\".",
      log_title: "Live System Logs", log_filter_ph: "Filter logs (e.g. error, ytmusic, audio)...",
      btn_copy: "Copy", btn_dl_log: "Download .txt", log_auto: "Auto refresh (2s)", log_tosd: "Save logs to microSD",
      tab_now: "Now Playing", tab_lib: "Library", tab_audio: "Audio", tab_ctrl: "Settings", tab_sys: "System",
      btn_close: "Close", auth_modal_title: "Authenticate V3 Blade Nii Control",
      auth_modal_desc: "Enter the 6-character code shown on the Wireless → SonixLink → Nii screen of V3 Blade Nii (or re-scan the QR code) to unlock protected settings.",
      btn_unlock: "Unlock",
      webui_rom: "Firmware ROM (Protected)", webui_sd: "microSD (/NiiHub/)",
      sd_rw: "Writable (R/W)", sd_ro: "Read-only / No card",
      webui_restored_sd: "Restored Nii Web Hub from Firmware ROM to microSD!",
      webui_restored_rom: "No writable microSD card — running directly from Firmware ROM.",
    },
  };

  let uiLang = "en";
  try {
    const saved = localStorage.getItem("sonix_ui_lang");
    if (saved === "vi" || saved === "en") uiLang = saved;
  } catch { /* ignore */ }
  let manualLang = false;
  try { manualLang = !!localStorage.getItem("sonix_ui_lang"); } catch { /* ignore */ }
  let lastDeviceFont = "";
  let lastDeviceLang = "";
  let webuiSource = "rom";

  function t(key) {
    return (I18N[uiLang] && I18N[uiLang][key]) || I18N.vi[key] || key;
  }

  function applyLang(lang, isManual = false) {
    uiLang = lang === "en" ? "en" : "vi";
    if (isManual) {
      manualLang = true;
      try { localStorage.setItem("sonix_ui_lang", uiLang); } catch { /* ignore */ }
    }
    document.documentElement.lang = uiLang;
    if (el.btnLangPill) el.btnLangPill.textContent = uiLang.toUpperCase();
    document.querySelectorAll("[data-i18n]").forEach((node) => {
      const k = node.getAttribute("data-i18n");
      if (k && I18N[uiLang][k]) node.textContent = I18N[uiLang][k];
    });
    document.querySelectorAll("[data-i18n-html]").forEach((node) => {
      const k = node.getAttribute("data-i18n-html");
      if (k && I18N[uiLang][k]) node.innerHTML = I18N[uiLang][k];
    });
    document.querySelectorAll("[data-i18n-placeholder]").forEach((node) => {
      const k = node.getAttribute("data-i18n-placeholder");
      if (k && I18N[uiLang][k]) node.setAttribute("placeholder", I18N[uiLang][k]);
    });
    document.querySelectorAll("[data-i18n-title]").forEach((node) => {
      const k = node.getAttribute("data-i18n-title");
      if (k && I18N[uiLang][k]) node.setAttribute("title", I18N[uiLang][k]);
    });
    if (el.infoWebuiSrc) el.infoWebuiSrc.textContent = webuiSource === "sd" ? t("webui_sd") : t("webui_rom");
    if (typeof populateKeymapSelects === "function" && el.kmPrev && el.kmPrev.options.length > 0) {
      populateKeymapSelects();
    }
    setAuthUI(isAuthed, allowControl);
  }

  if (el.btnLangPill) {
    el.btnLangPill.onclick = () => applyLang(uiLang === "vi" ? "en" : "vi", true);
  }

  let uiTheme = "dark";
  try {
    const savedTheme = localStorage.getItem("nii_ui_theme");
    if (savedTheme === "light" || savedTheme === "dark") uiTheme = savedTheme;
  } catch { /* ignore */ }
  function applyUiTheme(mode, save = false) {
    uiTheme = mode === "light" ? "light" : "dark";
    const isLight = uiTheme === "light";
    document.documentElement.classList.toggle("ui-light", isLight);
    if (el.btnUiTheme) {
      el.btnUiTheme.textContent = isLight ? "☀" : "☾";
      el.btnUiTheme.title = isLight ? "Light theme (switch to dark)" : "Dark theme (switch to light)";
    }
    const meta = document.querySelector('meta[name="theme-color"]');
    if (meta) meta.setAttribute("content", isLight ? "#f3f5fa" : "#090b10");
    if (save) {
      try { localStorage.setItem("nii_ui_theme", uiTheme); } catch { /* ignore */ }
    }
  }
  if (el.btnUiTheme) {
    el.btnUiTheme.onclick = () => applyUiTheme(uiTheme === "light" ? "dark" : "light", true);
  }
  applyUiTheme(uiTheme, false);

  async function loadActiveFont(fontId, forceReload = false) {
    const id = fontId || "notosans";
    if (!forceReload && id === lastDeviceFont) return;
    lastDeviceFont = id;
    const url = `/api/font/active?f=${encodeURIComponent(id)}&t=${Date.now()}`;
    try {
      if (typeof FontFace === "function" && document.fonts) {
        const ff = new FontFace("SonixDeviceFont", `url("${url}")`);
        const loaded = await ff.load();
        document.fonts.add(loaded);
        return;
      }
    } catch {
      // fall through to <style> injection
    }
    let st = document.getElementById("sonix-dyn-font");
    if (!st) {
      st = document.createElement("style");
      st.id = "sonix-dyn-font";
      document.head.appendChild(st);
    }
    st.textContent = `@font-face{font-family:"SonixDeviceFont";src:url("${url}");font-display:swap;}`;
  }

  const MODES = ["normal", "repeat_all", "repeat_one", "shuffle", "shuffle_repeat"];
  const MODE_LABELS = {
    normal: "Tuần tự",
    repeat_all: "Lặp tất cả",
    repeat_one: "Lặp 1 bài",
    shuffle: "Ngẫu nhiên",
    shuffle_repeat: "Ngẫu nhiên vô tận",
  };
  const AK4493_FILTERS = [
    "Sharp Roll-Off (Sắc nét)",
    "Slow Roll-Off (Mềm mại)",
    "Short Delay Sharp (Độ trễ thấp - Sắc)",
    "Short Delay Slow (Độ trễ thấp - Mềm)",
    "Super Slow Roll-Off (Siêu chậm / NOS-like)",
    "Low Dispersion Short (Tán sắc thấp)",
  ];
  const STD_FILTERS = [
    "Fast Roll-Off (Nhanh)",
    "Slow Roll-Off (Chậm)",
    "Short Delay Fast (Độ trễ thấp - Nhanh)",
    "Short Delay Slow (Độ trễ thấp - Chậm)",
  ];
  const MSEB_VI = {
    eq_temperature: ["Nhiệt độ âm", "Lạnh / sáng ← → Ấm / dày"],
    eq_extended_bass: ["Độ sâu âm trầm", "Gọn nhẹ ← → Sâu lắng"],
    eq_bass_texture: ["Kết cấu âm trầm", "Mềm mượt ← → Chắc khỏe"],
    eq_note_thickness: ["Độ dày nốt nhạc", "Thanh mảnh ← → Dày dặn"],
    eq_vocals: ["Vị trí giọng hát", "Lùi xa ← → Tiến gần"],
    eq_female_overtones: ["Âm bội giọng nữ", "Dịu nhẹ ← → Bay bổng"],
    eq_male_vocal: ["Giọng nam", "Gọn ← → Ấm dày"],
    eq_female_vocal: ["Giọng nữ", "Êm ← → Rõ nét"],
    eq_instruments: ["Độ chi tiết nhạc cụ", "Hòa quyện ← → Tách bạch"],
    eq_air: ["Độ thoáng (Air)", "Kín ← → Thoáng đãng"],
  };
  const EQ_PRESET_VI = {
    eq_flat: "Phẳng (Flat)",
    eq_bass: "Tăng trầm (Bass Boost)",
    eq_bass_boost: "Tăng trầm (Bass Boost)",
    eq_vocal: "Giọng hát (Vocal)",
    eq_treble: "Tăng cao (Treble)",
    eq_pop: "Pop",
    eq_rock: "Rock",
    eq_jazz: "Jazz",
    eq_classical: "Cổ điển (Classical)",
    eq_electronic: "Điện tử (Electronic)",
    eq_dance: "Dance / EDM",
    eq_hiphop: "Hip-Hop",
    eq_rnb: "R&B",
    eq_metal: "Metal",
    eq_acoustic: "Acoustic",
    eq_blues: "Blues",
    eq_v_shape: "Chữ V (V-Shape)",
    eq_warm: "Ấm áp (Warm)",
    eq_bright: "Sáng rõ (Bright)",
    eq_custom: "Tùy chỉnh",
  };
  const ADDON_SECTION_VI = {
    PLUGINS_SECTION_SERVICES: "Dịch vụ nghe nhạc trực tuyến",
    PLUGINS_SECTION_EARBUDS: "Tai nghe không dây",
    PLUGINS_SECTION_LIBRARY: "Thư viện & Đọc sách",
    PLUGINS_SECTION_PLAYER: "Giao diện trình phát",
    PLUGINS_SECTION_FEATURES: "Tính năng âm thanh & Tiện ích",
    PLUGINS_SECTION_TOOLS: "Công cụ & Tiện ích",
    plugins_section_tools: "Công cụ & Tiện ích",
    PLUGINS_SECTION_GAMES: "Trò chơi & Giả lập",
  };
  const ADDON_LABEL_VI = {
    tidal: "Tidal",
    qobuz: "Qobuz",
    ytmusic: "YouTube Music",
    podcasts: "Podcasts",
    podcast_catcher: "Theo dõi Podcast",
    radio: "Radio trực tuyến",
    subsonic: "Subsonic / Navidrome",
    jellyfin: "Jellyfin",
    soundcloud: "SoundCloud",
    airpods: "AirPods (Pin & Popup)",
    books: "Đọc sách EPUB",
    cover_flow: "Cover Flow (Lướt bìa đĩa)",
    addon_lyrics_label: "Lời bài hát đồng bộ (LRC)",
    equaliser: "Equalizer 10 dải",
    peq: "Parametric EQ (PEQ)",
    mseb: "MSEB (MageSound 8-Ball)",
    addon_autoeq_label: "Auto-EQ theo tai nghe / cổng ra",
    musicsettings_mono_audio: "Âm thanh đơn kênh (Mono)",
    musicsettings_soundfield: "Soundfield (Rộng sân khấu)",
    musicsettings_crossfeed: "Crossfeed (Giả lập loa)",
    musicsettings_channel_balance: "Cân bằng kênh L/R",
    musicsettings_volume_limit: "Giới hạn âm lượng",
    musicsettings_gapless: "Phát liền mạch (Gapless)",
    musicsettings_fade: "Chuyển bài mượt (Crossfade)",
    gearboy: "Giả lập Game Boy (GB/GBC)",
    gba: "Giả lập Game Boy Advance",
    j2me: "Giả lập Java J2ME (.jar)",
    pet: "Thú cưng ảo (Pet)",
    sudoku: "Trò chơi Sudoku",
    snake: "Rắn săn mồi",
    flappybird: "Flappy Bird",
    ambient: "Âm thanh thư giãn (Ambient)",
    pomodoro: "Đồng hồ Pomodoro",
    lunar: "Âm lịch Việt Nam",
    lunar_calendar: "Âm lịch Việt Nam",
  };
  const ADDON_NOTE_VI = {
    addon_lunar_note: "Xem lịch âm Việt Nam, Can Chi & ngày lễ Tết trên máy và màn hình chính",
    addon_tidal_note: "Phát nhạc lossless từ Tidal (cần khóa thiết bị/đăng nhập)",
    addon_qobuz_note: "Phát nhạc Hi-Res từ tài khoản Qobuz",
    addon_ytmusic_note: "Tìm & nghe nhạc trực tiếp từ YouTube Music",
    addon_podcasts_note: "Nghe các kênh podcast qua RSS",
    addon_podcastcatcher_note: "Tự động tải tập podcast mới",
    addon_radio_note: "Nghe đài radio internet",
    addon_subsonic_note: "Kết nối máy chủ nhạc Subsonic / Navidrome tại nhà",
    addon_jellyfin_note: "Kết nối máy chủ nhạc Jellyfin",
    addon_soundcloud_note: "Tìm và phát nhạc từ SoundCloud",
    addon_airpods_note: "Hiển thị pin hộp sạc & tai nghe AirPods",
    addon_ebook_note: "Đọc sách điện tử định dạng EPUB",
    addon_cover_flow_note: "Duyệt album theo hiệu ứng bìa đĩa xoay",
    addon_lyrics_note: "Hiển thị lời bài hát .lrc chạy theo nhạc",
    addon_eq_note: "Bộ cân bằng âm sắc 10 băng tần đồ họa",
    addon_peq_note: "Bộ cân bằng tham số chuyên sâu",
    addon_mseb_note: "Tinh chỉnh chất âm theo cảm giác nghe (ấm, dày, giọng, thoáng)",
    addon_autoeq_note: "Tự đổi preset EQ khi cắm 3.5mm, 4.4mm hay Bluetooth",
    addon_mono_note: "Gộp tín hiệu trái/phải thành 1 kênh",
    addon_soundfield_note: "Mở rộng không gian sân khấu stereo",
    addon_crossfeed_note: "Giảm mỏi tai khi nghe bằng tai nghe trong thời gian dài",
    addon_channel_balance_note: "Điều chỉnh độ lệch âm lượng giữa tai trái và phải",
    addon_volume_limit_note: "Khóa mức âm lượng tối đa để bảo vệ thính giác",
    addon_gapless_note: "Loại bỏ khoảng lặng giữa các bài liền mạch",
    addon_fade_note: "Giảm dần và tăng dần âm lượng khi đổi bài",
  };
  function niceMseb(b) {
    const entry = MSEB_VI[b.key || b.name];
    if (entry) return { title: entry[0], desc: entry[1] };
    const nm = b.name && !String(b.name).startsWith("eq_") ? b.name : (b.key || b.name || "");
    return { title: nm, desc: "" };
  }
  function niceEqPreset(key, label) {
    if (EQ_PRESET_VI[key]) return EQ_PRESET_VI[key];
    if (label && !String(label).startsWith("eq_")) return label;
    return String(key || "").replace(/^eq_/, "").replace(/_/g, " ");
  }
  function niceAddonSection(a) {
    return ADDON_SECTION_VI[a.section_key] || ADDON_SECTION_VI[a.section] || (a.section && !a.section.startsWith("PLUGINS_") ? a.section : "Tiện ích & Tính năng");
  }
  function niceAddonLabel(a) {
    return ADDON_LABEL_VI[a.label_key] || ADDON_LABEL_VI[a.id] || (a.label && !a.label.includes("_") ? a.label : a.id);
  }
  function niceAddonNote(a) {
    return ADDON_NOTE_VI[a.note_key] || (a.note && !a.note.startsWith("addon_") ? a.note : "Bật/tắt tính năng trên V3 Blade Nii");
  }
  const AUDIO_EXT = new Set(["flac", "mp3", "wav", "ogg", "opus", "m4a", "aac", "alac", "aiff", "dsf", "dff", "wv", "ape"]);
  const IMG_EXT = new Set(["jpg", "jpeg", "png", "gif", "webp", "svg", "bmp"]);
  const BOOK_EXT = new Set(["epub", "pdf", "txt", "mobi", "azw3", "fb2", "m4b"]);
  const FONT_EXT = new Set(["ttf", "otf", "ttc", "woff", "woff2"]);
  const TXT_EXT = new Set(["txt", "log", "ini", "cfg", "lrc", "json", "xml", "css", "js", "html", "htm", "csv", "md", "conf"]);

  let curState = {};
  let seeking = false;
  let volDragging = false;
  let lastArtPath = null;
  let artReqId = 0;
  let artObjectUrl = null;
  let artRetryTimer = null;
  let activeView = "view-now";
  let activeLTab = "files";
  let activeFileFilter = "media";
  let curFolder = "";
  let folderRoot = "";
  let folderParent = "";
  let folderEntries = [];
  let lastQueueRev = -1;
  let lastHistRev = -1;
  let rawLogText = "";
  let logTimer = null;
  let toastTimer = null;
  let allowControl = false;
  let isAuthed = false;
  let lockoutSec = 0;
  let lockoutTimer = null;
  let authWaiters = [];

  function renderLockGates() {
    const canEdit = allowControl && isAuthed;
    document.body.classList.toggle("is-viewonly", !allowControl);
    if (el.viewonlyBanner) el.viewonlyBanner.classList.toggle("hidden", allowControl);
    ["view-audio", "view-ctrl", "view-sys"].forEach((id) => {
      const sec = $(id);
      if (sec) sec.classList.toggle("is-locked", !canEdit);
    });
    document.querySelectorAll("[data-lock-gate]").forEach((box) => {
      if (canEdit) {
        box.classList.add("hidden");
        box.innerHTML = "";
        return;
      }
      box.classList.remove("hidden");
      if (!allowControl) {
        box.innerHTML = uiLang === "en"
          ? `<div class="lock-gate-card">
          <div class="lock-gate-icon"><svg viewBox="0 0 24 24" width="24" height="24" fill="none" stroke="currentColor" stroke-width="2"><path d="M1 12s4-8 11-8 11 8 11 8-4 8-11 8-11-8-11-8z"/><circle cx="12" cy="12" r="3"/></svg></div>
          <h3>View-only mode</h3>
          <p>Remote Web control is <strong>OFF</strong> on V3 Blade Nii to protect your device on public Wi-Fi.<br>Enable <strong>Allow Web Control</strong> in <strong>Wireless → SonixLink → Nii</strong> on the device to unlock settings.</p>
        </div>`
          : `<div class="lock-gate-card">
          <div class="lock-gate-icon"><svg viewBox="0 0 24 24" width="24" height="24" fill="none" stroke="currentColor" stroke-width="2"><path d="M1 12s4-8 11-8 11 8 11 8-4 8-11 8-11-8-11-8z"/><circle cx="12" cy="12" r="3"/></svg></div>
          <h3>Chế độ chỉ xem</h3>
          <p>Điều khiển nâng cao qua Web UI đang <strong>TẮT</strong> trên V3 Blade Nii để bảo vệ thiết bị khi dùng Wi-Fi công cộng.<br>Dù có mã đúng vẫn chỉ xem được thông tin phát nhạc.</p>
          <p style="margin-bottom:0;font-size:11.5px">Hãy vào mục <strong>Không dây → SonixLink → Nii</strong> trên máy và bật <strong>Cho phép điều khiển qua Web</strong> nếu bạn muốn chỉnh cài đặt.</p>
        </div>`;
      } else {
        const lockNote = lockoutSec > 0
          ? `<div class="yt-msg err">${uiLang === "en" ? `Too many wrong attempts. Try again in <strong>${lockoutSec}s</strong>.` : `Nhập sai quá nhiều lần. Vui lòng thử lại sau <strong>${lockoutSec}s</strong>.`}</div>`
          : `<div class="yt-msg err hidden" data-gate-err></div>`;
        box.innerHTML = `<div class="lock-gate-card">
          <div class="lock-gate-icon"><svg viewBox="0 0 24 24" width="24" height="24" fill="none" stroke="currentColor" stroke-width="2"><rect x="3" y="11" width="18" height="11" rx="2"/><path d="M7 11V7a5 5 0 0 1 10 0v4"/></svg></div>
          <h3>${uiLang === "en" ? "Protected area" : "Khu vực được bảo vệ"}</h3>
          <p>${uiLang === "en" ? "Enter the 6-character code displayed on the <strong>Wireless → SonixLink → Nii</strong> screen of V3 Blade Nii to unlock audio, settings, plugins, files and logs." : "Nhập mã 6 ký tự đang hiển thị trên màn hình <strong>Không dây → SonixLink → Nii</strong> của V3 Blade Nii để mở khóa âm thanh, cài đặt, plugin, tệp và nhật ký."}</p>
          <input type="text" class="auth-input" data-gate-input maxlength="6" autocomplete="off" autocapitalize="characters" spellcheck="false" placeholder="A2B3C4" ${lockoutSec > 0 ? "disabled" : ""}>
          ${lockNote}
          <div class="yt-actions">
            <button class="action-btn" data-gate-submit type="button" ${lockoutSec > 0 ? "disabled" : ""}>${t("btn_unlock")}</button>
          </div>
        </div>`;
        const inp = box.querySelector("[data-gate-input]");
        const btn = box.querySelector("[data-gate-submit]");
        const err = box.querySelector("[data-gate-err]");
        const go = async () => {
          const ok = await loginWithCode(inp.value, false, err);
          if (ok) {
            onUnlockedRefresh();
          }
        };
        if (btn) btn.onclick = go;
        if (inp) inp.addEventListener("keydown", (e) => { if (e.key === "Enter") go(); });
      }
    });
  }

  function startLockoutCountdown(sec) {
    lockoutSec = Math.max(0, Math.floor(sec || 0));
    clearInterval(lockoutTimer);
    renderLockGates();
    if (lockoutSec <= 0) return;
    lockoutTimer = setInterval(() => {
      lockoutSec--;
      if (lockoutSec <= 0) {
        lockoutSec = 0;
        clearInterval(lockoutTimer);
      }
      renderLockGates();
    }, 1000);
  }

  function setAuthUI(authed, allow = allowControl) {
    allowControl = !!allow;
    isAuthed = allowControl && !!authed;
    if (el.btnAuthPill) {
      el.btnAuthPill.classList.remove("unlocked", "locked", "viewonly");
      if (!allowControl) {
        el.btnAuthPill.textContent = t("auth_viewonly");
        el.btnAuthPill.classList.add("viewonly");
      } else if (isAuthed) {
        el.btnAuthPill.textContent = t("auth_unlocked");
        el.btnAuthPill.classList.add("unlocked");
      } else {
        el.btnAuthPill.textContent = t("auth_locked");
        el.btnAuthPill.classList.add("locked");
      }
    }
    renderLockGates();
  }

  function onUnlockedRefresh() {
    if (!allowControl || !isAuthed) return;
    if (activeView === "view-audio") loadAudio();
    else if (activeView === "view-ctrl") { loadSettings(); loadAddons(); loadFonts(); loadWallpapers(); loadYtStatus(); loadStockkeysStatus(); }
    else if (activeView === "view-sys") { loadSettings(); loadLogs(); }
    else if (activeView === "view-lib" && activeLTab === "files") loadFolder(curFolder);
  }

  function showAuthErr(msg) {
    if (!el.authErr) return;
    el.authErr.textContent = msg || "";
    el.authErr.classList.toggle("hidden", !msg);
  }

  function openAuthModal() {
    if (!el.authModal) return Promise.resolve(false);
    showAuthErr("");
    el.authModal.classList.remove("hidden");
    setTimeout(() => el.authCodeInput && el.authCodeInput.focus(), 60);
    return new Promise((resolve) => authWaiters.push(resolve));
  }

  function closeAuthModal(ok) {
    if (el.authModal) el.authModal.classList.add("hidden");
    const waiters = authWaiters.splice(0, authWaiters.length);
    for (const fn of waiters) fn(!!ok);
  }

  function setErr(node, msg) {
    if (node) {
      node.textContent = msg || "";
      node.classList.toggle("hidden", !msg);
    }
    showAuthErr(msg);
  }

  async function loginWithCode(code, silent = false, errNode = null) {
    if (!allowControl) {
      const msg = "Điều khiển qua Web đang TẮT trên V3 Blade Nii (Chế độ chỉ xem).";
      if (!silent) setErr(errNode, msg);
      return false;
    }
    const clean = String(code || "").replace(/[^a-zA-Z0-9]/g, "").toUpperCase();
    if (clean.length !== 6) {
      if (!silent) setErr(errNode, "Mã đăng nhập gồm đúng 6 ký tự trên màn hình Không dây → SonixLink → Nii.");
      return false;
    }
    try {
      const r = await fetch("/api/auth/login", {
        method: "POST",
        headers: { "Content-Type": "application/x-www-form-urlencoded", "X-Sonix-Code": clean },
        body: `code=${encodeURIComponent(clean)}`,
      });
      const data = await r.json().catch(() => ({}));
      if (r.ok && data.ok) {
        lockoutSec = 0;
        clearInterval(lockoutTimer);
        setAuthUI(true, true);
        if (el.authCodeInput) el.authCodeInput.value = "";
        showAuthErr("");
        closeAuthModal(true);
        toast("Đã mở khóa điều khiển V3 Blade Nii!", true);
        return true;
      }
      if (r.status === 403 || data.error === "remote_control_disabled") {
        setAuthUI(false, false);
        if (!silent) setErr(errNode, "Điều khiển qua Web đang tắt trên máy.");
        return false;
      }
      if (r.status === 429 || data.error === "too_many_attempts") {
        const wait = Number(data.retry_after || 60);
        startLockoutCountdown(wait);
        if (!silent) setErr(errNode, `Nhập sai quá nhiều lần. Thử lại sau ${wait}s.`);
        return false;
      }
      setAuthUI(false, allowControl);
      if (!silent) setErr(errNode, "Mã không đúng. Hãy kiểm tra lại mã trên màn hình V3 Blade Nii.");
      return false;
    } catch {
      if (!silent) setErr(errNode, "Mất kết nối tới V3 Blade Nii.");
      return false;
    }
  }

  async function checkAuthStatus() {
    try {
      const r = await fetch("/api/auth/status", { cache: "no-store" });
      const st = await r.json();
      const allow = st.allow_control !== false;
      setAuthUI(!!st.authenticated, allow);
      if (st.retry_after > 0) startLockoutCountdown(st.retry_after);
    } catch {
      setAuthUI(false, false);
    }
  }

  if (el.btnAuthPill) {
    el.btnAuthPill.onclick = async () => {
      if (!allowControl) {
        toast("Hãy bật 'Cho phép điều khiển qua Web' trong Không dây → SonixLink → Nii trên V3 Blade Nii.", false);
        return;
      }
      if (isAuthed) {
        if (!confirm("Khóa phiên điều khiển hiện tại? (Lần sau cần nhập lại mã trên V3 Blade Nii)")) return;
        await fetch("/api/auth/logout", { method: "POST" }).catch(() => {});
        setAuthUI(false, true);
        toast("Đã khóa phiên điều khiển", true);
      } else {
        openAuthModal();
      }
    };
  }
  if (el.btnAuthCancel) el.btnAuthCancel.onclick = () => closeAuthModal(false);
  if (el.btnAuthSubmit) el.btnAuthSubmit.onclick = () => loginWithCode(el.authCodeInput.value, false);
  if (el.authCodeInput) {
    el.authCodeInput.addEventListener("keydown", (e) => {
      if (e.key === "Enter") loginWithCode(el.authCodeInput.value, false);
    });
  }
  if (el.authModal) {
    el.authModal.addEventListener("click", (e) => {
      if (e.target === el.authModal) closeAuthModal(false);
    });
  }

  function toast(msg, ok = true) {
    if (!el.toast) return;
    el.toast.textContent = msg;
    el.toast.classList.remove("hidden", "ok", "err");
    el.toast.classList.add(ok ? "ok" : "err");
    clearTimeout(toastTimer);
    toastTimer = setTimeout(() => el.toast.classList.add("hidden"), 2600);
  }

  function fmtTime(sec) {
    sec = Math.max(0, Math.floor(sec || 0));
    const m = Math.floor(sec / 60);
    const s = sec % 60;
    return `${m}:${String(s).padStart(2, "0")}`;
  }

  function fmtUptime(sec) {
    sec = Math.max(0, Math.floor(sec || 0));
    const h = Math.floor(sec / 3600);
    const m = Math.floor((sec % 3600) / 60);
    const s = sec % 60;
    return h > 0 ? `${h}g ${m}p ${s}s` : `${m}p ${s}s`;
  }

  function fmtSize(bytes) {
    bytes = Number(bytes || 0);
    if (bytes < 1024) return `${bytes} B`;
    if (bytes < 1024 * 1024) return `${(bytes / 1024).toFixed(1)} KB`;
    if (bytes < 1024 * 1024 * 1024) return `${(bytes / (1024 * 1024)).toFixed(2)} MB`;
    return `${(bytes / (1024 * 1024 * 1024)).toFixed(2)} GB`;
  }

  function extOf(name) {
    const i = String(name || "").lastIndexOf(".");
    return i >= 0 ? name.slice(i + 1).toLowerCase() : "";
  }

  function esc(s) {
    return String(s ?? "")
      .replace(/&/g, "&amp;")
      .replace(/</g, "&lt;")
      .replace(/>/g, "&gt;")
      .replace(/"/g, "&quot;");
  }

  function debounce(fn, ms) {
    let t = null;
    return (...args) => {
      clearTimeout(t);
      t = setTimeout(() => fn(...args), ms);
    };
  }

  async function fetchAuthAware(url, opts = {}, retry = true) {
    const r = await fetch(url, opts);
    if (r.status === 403 && !String(url).startsWith("/api/auth/")) {
      setAuthUI(false, false);
      return r;
    }
    if (r.status === 401 && retry && !String(url).startsWith("/api/auth/")) {
      setAuthUI(false, allowControl);
      const ok = await openAuthModal();
      if (ok) return fetch(url, opts);
    }
    return r;
  }

  async function apiGet(url) {
    const r = await fetchAuthAware(url, { cache: "no-store" });
    if (!r.ok) {
      const err = new Error(`HTTP ${r.status}`);
      err.status = r.status;
      throw err;
    }
    return r.json();
  }

  async function apiPostForm(url, params) {
    const body = Object.entries(params)
      .map(([k, v]) => `${encodeURIComponent(k)}=${encodeURIComponent(String(v))}`)
      .join("&");
    const r = await fetchAuthAware(url, {
      method: "POST",
      headers: { "Content-Type": "application/x-www-form-urlencoded" },
      body,
    });
    const data = await r.json().catch(() => ({}));
    if (!r.ok) throw new Error(data.error || `HTTP ${r.status}`);
    return data;
  }

  async function sendCmd(query, body) {
    if (!allowControl) {
      toast("Chế độ chỉ xem — Bật điều khiển qua Web trong Không dây → SonixLink → Nii trên máy.", false);
      return false;
    }
    const opts = { method: "POST" };
    if (body) opts.body = body;
    const r = await fetch(`/api/command?${query}`, opts);
    if (r.status === 403) {
      setAuthUI(false, false);
      toast("Chế độ chỉ xem — Điều khiển từ xa đã bị tắt trên V3 Blade Nii.", false);
      return false;
    }
    if (r.ok) setTimeout(pollState, 120);
    return r.ok;
  }

  function setPlayIcon(playing) {
    el.playSvg.innerHTML = playing
      ? '<rect x="6" y="5" width="4" height="14" rx="1"/><rect x="14" y="5" width="4" height="14" rx="1"/>'
      : '<path d="M8 5v14l11-7z"/>';
  }

  function clearCoverArt() {
    clearTimeout(artRetryTimer);
    artRetryTimer = null;
    if (artObjectUrl) {
      URL.revokeObjectURL(artObjectUrl);
      artObjectUrl = null;
    }
    el.coverImg.removeAttribute("src");
    el.coverImg.classList.add("hidden");
    el.coverFallback.classList.remove("hidden");
    if (el.viewNow) el.viewNow.style.setProperty("--cover-bg", "none");
  }

  function applyCoverUrl(url, isBlob = false) {
    if (artObjectUrl && artObjectUrl !== url) {
      URL.revokeObjectURL(artObjectUrl);
      artObjectUrl = null;
    }
    if (isBlob) artObjectUrl = url;
    el.coverImg.src = url;
    el.coverImg.classList.remove("hidden");
    el.coverFallback.classList.add("hidden");
    if (el.viewNow) el.viewNow.style.setProperty("--cover-bg", `url("${url.replace(/"/g, "%22")}")`);
  }

  async function loadCoverArt(trackPath, attempt = 0, reqId = ++artReqId) {
    if (reqId !== artReqId) return;
    if (!trackPath) {
      clearCoverArt();
      return;
    }
    try {
      const r = await fetch(`/api/art?path=${encodeURIComponent(trackPath)}&max=360`, { cache: "no-store" });
      if (reqId !== artReqId) return;
      if (r.status === 200) {
        const blob = await r.blob();
        if (reqId !== artReqId) return;
        if (blob && blob.size > 0) {
          applyCoverUrl(URL.createObjectURL(blob), true);
          return;
        }
      } else if (r.status === 202 && attempt < 6) {
        artRetryTimer = setTimeout(() => loadCoverArt(trackPath, attempt + 1, reqId), 450);
        return;
      }
    } catch {
      // fall through to /api/cover fallback
    }
    if (reqId !== artReqId) return;
    try {
      const r2 = await fetch(`/api/cover?path=${encodeURIComponent(trackPath)}`, { cache: "no-store" });
      if (reqId !== artReqId) return;
      if (r2.ok) {
        const blob2 = await r2.blob();
        if (reqId !== artReqId) return;
        if (blob2 && blob2.size > 0) {
          applyCoverUrl(URL.createObjectURL(blob2), true);
          return;
        }
      }
    } catch {
      // no cover available
    }
    if (reqId === artReqId) clearCoverArt();
  }

  function syncPlayerTheme(s) {
    const layout = Number(s.player_layout ?? 0);
    const auraLight = !!s.aura_light;
    if (el.viewNow) {
      el.viewNow.dataset.playerLayout = String(layout);
      el.viewNow.dataset.auraLight = auraLight ? "1" : "0";
      el.viewNow.classList.toggle("is-playing", s.state === 1);
    }
    document.body.classList.toggle("now-aura-light", activeView === "view-now" && layout === 8 && auraLight);
  }

  function updateUI(s) {
    curState = s;
    if (s.accent) {
      document.documentElement.style.setProperty("--accent", s.accent);
    }
    if (s.language && s.language !== lastDeviceLang) {
      lastDeviceLang = s.language;
      if (!manualLang) applyLang(s.language === "Vietnamese" ? "vi" : "en", false);
    }
    if (s.active_font && s.active_font !== lastDeviceFont) {
      loadActiveFont(s.active_font);
    }
    syncPlayerTheme(s);
    el.dot.classList.add("ok");
    el.banner.classList.add("hidden");

    const batStr = `${s.battery ?? "--"}%${s.charging ? " +" : ""}`;
    el.batTxt.textContent = batStr;
    el.infoBat.textContent = batStr;
    el.infoTracks.textContent = s.scanning ? `Đang quét (${s.scan_count || 0})...` : String(s.track_count ?? s.tracks ?? 0);
    el.infoMode.textContent = MODE_LABELS[s.mode] || s.mode || "Normal";

    el.title.textContent = s.title || (s.path ? s.path.split("/").pop() : "Chưa phát nhạc");
    el.artist.textContent = s.artist || "";
    el.album.textContent = s.album || "";

    if (s.sample_rate > 0) {
      const khz = (s.sample_rate / 1000).toFixed(s.sample_rate % 1000 === 0 ? 0 : 1);
      const kbps = s.bitrate ? `${Math.round(s.bitrate / 1000)} kbps` : "";
      const tag = s.lossless ? "LOSSLESS" : "LOSSY";
      el.fmtPill.textContent = `${tag} · ${s.bits ? s.bits + "b/" : ""}${khz}kHz${kbps ? " · " + kbps : ""}`;
    } else {
      el.fmtPill.textContent = s.state === 1 ? "ĐANG PHÁT" : s.state === 2 ? "TẠM DỪNG" : "CHỜ";
    }

    setPlayIcon(s.state === 1);
    el.btnFav.classList.toggle("fav-on", !!s.favourite);
    el.btnMode.classList.toggle("active", s.mode && s.mode !== "normal");

    document.querySelectorAll(".mode-pill").forEach((b) => {
      b.classList.toggle("active", b.dataset.mode === s.mode);
    });

    if (!seeking) {
      const dur = Math.max(0, s.duration || 0);
      const pos = Math.min(dur, Math.max(0, s.position || 0));
      el.seek.max = dur > 0 ? dur : 100;
      el.seek.value = dur > 0 ? pos : 0;
      el.posTxt.textContent = fmtTime(pos);
      el.durTxt.textContent = fmtTime(dur);
    }

    if (s.display_count > 1 && s.display_position > 0) {
      el.qPosTxt.textContent = `${s.display_position} / ${s.display_count}`;
    } else {
      el.qPosTxt.textContent = "";
    }

    if (!volDragging && typeof s.volume === "number") {
      el.volSlider.value = s.volume;
      el.volTxt.textContent = String(s.volume);
    }

    const artPath = s.path || "";
    if (artPath !== lastArtPath) {
      lastArtPath = artPath;
      clearTimeout(artRetryTimer);
      artRetryTimer = null;
      if (artPath) loadCoverArt(artPath, 0, ++artReqId);
      else clearCoverArt();
    }

    if (activeView === "view-lib") {
      if (activeLTab === "queue" && s.queue_rev !== lastQueueRev) {
        lastQueueRev = s.queue_rev;
        loadQueue();
      } else if (activeLTab === "history" && s.history_rev !== lastHistRev) {
        lastHistRev = s.history_rev;
        loadHistory();
      }
    }
  }

  el.coverImg.onload = () => {
    el.coverImg.classList.remove("hidden");
    el.coverFallback.classList.add("hidden");
  };
  el.coverImg.onerror = () => {
    el.coverImg.classList.add("hidden");
    el.coverFallback.classList.remove("hidden");
  };

  let lastUserActMs = Date.now();
  let pollIdleSkip = 0;
  ["pointerdown", "keydown", "touchstart", "wheel"].forEach((ev) => {
    window.addEventListener(ev, () => { lastUserActMs = Date.now(); pollIdleSkip = 0; }, { passive: true });
  });

  async function pollState(force = false) {
    if (!force && document.hidden) return;
    if (!force && curState.state !== 1) {
      const idle = Date.now() - lastUserActMs;
      if (idle > 25 * 60 * 1000) return;
      if (idle > 5 * 60 * 1000) {
        pollIdleSkip = (pollIdleSkip + 1) % 10;
        if (pollIdleSkip !== 0) return;
      }
    }
    try {
      const s = await apiGet("/api/state");
      updateUI(s);
    } catch {
      el.dot.classList.remove("ok");
      el.banner.classList.remove("hidden");
    }
  }

  async function loadInfo() {
    try {
      const info = await apiGet("/api/info");
      el.devName.textContent = info.brand || "V3 Blade Nii";
      if (el.infoOs) el.infoOs.textContent = info.os_version || info.firmware || "V3 Blade Nii 2.6.2";
      el.infoModel.textContent = info.model || "TempoTec V3 Blaze";
      if (info.webui_source) {
        webuiSource = info.webui_source;
        if (el.infoWebuiSrc) el.infoWebuiSrc.textContent = webuiSource === "sd" ? t("webui_sd") : t("webui_rom");
      }
      if (info.language && !manualLang) {
        lastDeviceLang = info.language;
        applyLang(info.language === "Vietnamese" ? "vi" : "en", false);
      }
      if (info.active_font) loadActiveFont(info.active_font);
    } catch {
      // ignore
    }
  }

  // Transport controls
  el.btnPlay.onclick = () => sendCmd(curState.state === 1 ? "do=pause" : "do=play");
  el.btnPrev.onclick = () => sendCmd("do=prev");
  el.btnNext.onclick = () => sendCmd("do=next");
  el.btnFav.onclick = () => {
    if (!curState.path) return;
    sendCmd(`do=favourite&value=${curState.favourite ? 0 : 1}&path=${encodeURIComponent(curState.path)}`);
  };
  el.btnMode.onclick = () => {
    const idx = Math.max(0, MODES.indexOf(curState.mode || "normal"));
    const next = MODES[(idx + 1) % MODES.length];
    sendCmd(`do=mode&value=${next}`);
  };
  el.seek.addEventListener("input", () => {
    seeking = true;
    el.posTxt.textContent = fmtTime(Number(el.seek.value));
  });
  el.seek.addEventListener("change", () => {
    const val = Math.floor(Number(el.seek.value));
    seeking = false;
    sendCmd(`do=seek&value=${val}`);
  });
  el.volSlider.addEventListener("input", () => {
    volDragging = true;
    el.volTxt.textContent = String(el.volSlider.value);
  });
  el.volSlider.addEventListener("change", () => {
    const v = Math.floor(Number(el.volSlider.value));
    volDragging = false;
    sendCmd(`do=volume&value=${v}`);
  });
  el.btnVolDown.onclick = () => {
    const v = Math.max(0, Number(el.volSlider.value) - 5);
    el.volSlider.value = v;
    el.volTxt.textContent = String(v);
    sendCmd(`do=volume&value=${v}`);
  };
  el.btnVolUp.onclick = () => {
    const v = Math.min(100, Number(el.volSlider.value) + 5);
    el.volSlider.value = v;
    el.volTxt.textContent = String(v);
    sendCmd(`do=volume&value=${v}`);
  };
  document.querySelectorAll(".mode-pill").forEach((btn) => {
    btn.onclick = () => sendCmd(`do=mode&value=${btn.dataset.mode}`);
  });

  // Preview Modal
  function openPreview(name, path) {
    const ext = extOf(name);
    const url = `/api/file?path=${encodeURIComponent(path)}`;
    el.previewTitle.textContent = name;
    el.previewBody.innerHTML = '<div class="empty small">Đang tải...</div>';
    el.previewModal.classList.remove("hidden");
    if (IMG_EXT.has(ext)) {
      el.previewBody.innerHTML = `<img src="${url}" alt="${esc(name)}">`;
    } else {
      fetchAuthAware(url, { cache: "no-store" })
        .then((r) => {
          if (!r.ok) throw new Error(`HTTP ${r.status}`);
          return r.text();
        })
        .then((txt) => {
          const pre = document.createElement("pre");
          pre.textContent = txt.slice(0, 65536);
          el.previewBody.innerHTML = "";
          el.previewBody.appendChild(pre);
        })
        .catch(() => {
          el.previewBody.innerHTML = '<div class="empty small">Không đọc được nội dung tệp.</div>';
        });
    }
  }
  el.btnPreviewClose.onclick = () => el.previewModal.classList.add("hidden");
  el.previewModal.addEventListener("click", (e) => {
    if (e.target === el.previewModal) el.previewModal.classList.add("hidden");
  });

  // Queue / History / Favs / Playlists
  function rowArtHtml(path) {
    if (!path) {
      return '<div class="row-art"><span>♪</span></div>';
    }
    const src = `/api/art?max=128&path=${encodeURIComponent(path)}`;
    return `<div class="row-art"><span>♪</span><img loading="lazy" src="${src}" alt="" onerror="this.style.display='none'"></div>`;
  }

  async function loadQueue() {
    el.qList.innerHTML = '<div class="empty">Đang tải hàng đợi...</div>';
    try {
      const q = await apiGet("/api/queue");
      let items = [];
      if (Array.isArray(q.paths) && q.paths.length) {
        const first = typeof q.first === "number" ? q.first : 0;
        items = q.paths.map((p, i) => ({
          index: first + i,
          path: p,
          title: p ? p.split("/").pop().replace(/\.[^.]+$/, "") : "Track",
        }));
      } else if (Array.isArray(q.items)) {
        items = q.items;
      }
      if (!items.length) {
        el.qList.innerHTML = '<div class="empty">Hàng đợi trống</div>';
        return;
      }
      el.qList.innerHTML = items
        .map((it) => {
          const name = it.title || (it.path ? it.path.split("/").pop() : "Track");
          const cur = it.index === q.position;
          return `<div class="row ${cur ? "current" : ""}">
            ${rowArtHtml(it.path)}
            <div class="row-main" data-qidx="${it.index}">
              <div class="row-title">${esc(name)}</div>
              <div class="row-sub">${cur ? "Đang phát · " : ""}#${it.index + 1}</div>
            </div>
          </div>`;
        })
        .join("");
      el.qList.querySelectorAll("[data-qidx]").forEach((node) => {
        node.onclick = () => sendCmd(`do=queue_index&value=${node.dataset.qidx}`);
      });
    } catch {
      el.qList.innerHTML = '<div class="empty">Không đọc được hàng đợi</div>';
    }
  }

  async function loadHistory() {
    el.hList.innerHTML = '<div class="empty">Đang tải lịch sử...</div>';
    try {
      const h = await apiGet("/api/history?limit=60");
      const items = h.items || [];
      if (!items.length) {
        el.hList.innerHTML = '<div class="empty">Chưa có lịch sử phát</div>';
        return;
      }
      el.hList.innerHTML = items
        .map((it) => {
          const name = it.title || (it.path ? it.path.split("/").pop() : "Track");
          return `<div class="row">
            ${rowArtHtml(it.path)}
            <div class="row-main" data-hid="${it.id}">
              <div class="row-title">${esc(name)}</div>
              <div class="row-sub">${esc(it.artist || "")}</div>
            </div>
          </div>`;
        })
        .join("");
      el.hList.querySelectorAll("[data-hid]").forEach((node) => {
        node.onclick = () => sendCmd(`do=history_play&value=${node.dataset.hid}`);
      });
    } catch {
      el.hList.innerHTML = '<div class="empty">Không đọc được lịch sử</div>';
    }
  }

  function renderFolders() {
    const q = (el.fileSearch.value || "").trim().toLowerCase();
    const list = q ? folderEntries.filter((e) => (e.name || "").toLowerCase().includes(q)) : folderEntries;
    if (!list.length) {
      el.libFolders.innerHTML = '<div class="empty">Không có mục nào</div>';
      return;
    }
    el.libFolders.innerHTML = list
      .map((entry, idx) => {
        const ext = extOf(entry.name);
        const icon = entry.dir ? "📁" : AUDIO_EXT.has(ext) ? "🎵" : IMG_EXT.has(ext) ? "🖼" : FONT_EXT.has(ext) ? "🔤" : BOOK_EXT.has(ext) ? "📚" : TXT_EXT.has(ext) ? "📄" : "📦";
        const sub = entry.dir ? "Thư mục" : fmtSize(entry.size);
        const canPreview = !entry.dir && (IMG_EXT.has(ext) || TXT_EXT.has(ext));
        const dlUrl = `/api/file?path=${encodeURIComponent(entry.path)}&download=1`;
        return `<div class="row">
          <div class="row-icon">${icon}</div>
          <div class="row-main" data-fidx="${idx}">
            <div class="row-title">${esc(entry.name)}</div>
            <div class="row-sub">${esc(sub)}</div>
          </div>
          <div class="row-actions">
            ${canPreview ? `<button type="button" class="mini-btn" data-prev="${idx}" title="Xem trước">Xem</button>` : ""}
            ${!entry.dir ? `<a class="mini-btn" href="${dlUrl}" download="${esc(entry.name)}" title="Tải xuống">↓</a>` : ""}
            <button type="button" class="mini-btn" data-ren="${idx}" title="Đổi tên">✎</button>
            <button type="button" class="mini-btn danger-lite" data-del="${idx}" title="Xóa">✕</button>
          </div>
        </div>`;
      })
      .join("");

    el.libFolders.querySelectorAll("[data-fidx]").forEach((node) => {
      node.onclick = () => {
        const entry = list[Number(node.dataset.fidx)];
        if (entry.dir) loadFolder(entry.path);
        else if (AUDIO_EXT.has(extOf(entry.name))) {
          sendCmd(`do=play_path&list=folder&path=${encodeURIComponent(entry.path)}`);
          toast(`Đang phát: ${entry.name}`, true);
        } else if (IMG_EXT.has(extOf(entry.name)) || TXT_EXT.has(extOf(entry.name))) {
          openPreview(entry.name, entry.path);
        }
      };
    });
    el.libFolders.querySelectorAll("[data-prev]").forEach((node) => {
      node.onclick = (ev) => {
        ev.stopPropagation();
        const entry = list[Number(node.dataset.prev)];
        openPreview(entry.name, entry.path);
      };
    });
    el.libFolders.querySelectorAll("[data-ren]").forEach((node) => {
      node.onclick = async (ev) => {
        ev.stopPropagation();
        const entry = list[Number(node.dataset.ren)];
        const name = prompt("Tên mới:", entry.name);
        if (!name || name === entry.name) return;
        try {
          await apiPostForm("/api/file/rename", { path: entry.path, name });
          toast("Đã đổi tên!", true);
          loadFolder(curFolder);
        } catch (err) {
          toast(`Lỗi đổi tên: ${err.message}`, false);
        }
      };
    });
    el.libFolders.querySelectorAll("[data-del]").forEach((node) => {
      node.onclick = async (ev) => {
        ev.stopPropagation();
        const entry = list[Number(node.dataset.del)];
        if (!confirm(`Xóa "${entry.name}" khỏi thẻ nhớ microSD?`)) return;
        try {
          await apiPostForm("/api/file/delete", { path: entry.path });
          toast("Đã xóa!", true);
          loadFolder(curFolder);
        } catch (err) {
          toast(`Lỗi xóa: ${err.message}`, false);
        }
      };
    });
  }

  async function loadFolder(path = "", opts = {}) {
    el.libFolders.innerHTML = '<div class="empty">Đang đọc thẻ nhớ...</div>';
    try {
      const f = encodeURIComponent(activeFileFilter || "media");
      const url = path
        ? `/api/browse?path=${encodeURIComponent(path)}&filter=${f}`
        : `/api/browse?filter=${f}`;
      const data = await apiGet(url);
      folderRoot = data.root || folderRoot;
      curFolder = data.path || "";
      folderParent = data.parent || "";
      folderEntries = data.entries || [];
      el.fPath.textContent = curFolder || "/";
      el.btnFolderUp.classList.toggle("hidden", !folderParent);
      renderFolders();
    } catch (err) {
      if (err && err.status === 404 && opts.quickRel && allowControl && isAuthed) {
        if (confirm(`Thư mục "/${opts.quickRel}" chưa có trên thẻ nhớ. Tạo ngay?`)) {
          try {
            const parts = opts.quickRel.split("/").filter(Boolean);
            let parent = folderRoot || "";
            for (const seg of parts) {
              await apiPostForm("/api/file/mkdir", { path: parent, name: seg }).catch(() => {});
              parent = parent ? `${parent.replace(/\/+$/, "")}/${seg}` : `/${seg}`;
            }
            toast(`Đã tạo thư mục /${opts.quickRel}!`, true);
            return loadFolder(parent);
          } catch (e2) {
            toast(`Không thể tạo thư mục: ${e2.message}`, false);
          }
        }
      }
      el.libFolders.innerHTML = '<div class="empty">Không thể đọc thư mục thẻ nhớ</div>';
    }
  }

  if (el.fileFilters) {
    el.fileFilters.querySelectorAll("[data-filter]").forEach((btn) => {
      btn.onclick = () => {
        activeFileFilter = btn.dataset.filter || "media";
        el.fileFilters.querySelectorAll("[data-filter]").forEach((b) => b.classList.toggle("active", b === btn));
        loadFolder(curFolder);
      };
    });
  }

  if (el.quickDirs) {
    el.quickDirs.querySelectorAll("[data-qdir]").forEach((btn) => {
      btn.onclick = async () => {
        const rel = btn.dataset.qdir || "";
        if (!folderRoot) {
          try {
            const rootData = await apiGet("/api/browse?filter=all");
            folderRoot = rootData.root || "";
          } catch {
            // ignore
          }
        }
        const target = folderRoot ? `${folderRoot.replace(/\/+$/, "")}/${rel}` : rel;
        if (rel === "Fonts") activeFileFilter = "font";
        else if (rel === "bg" || rel === "Pets") activeFileFilter = "image";
        else if (rel === "Ebook") activeFileFilter = "book";
        else if (rel.startsWith("Games")) activeFileFilter = "other";
        else activeFileFilter = "media";
        if (el.fileFilters) {
          el.fileFilters.querySelectorAll("[data-filter]").forEach((b) => b.classList.toggle("active", b.dataset.filter === activeFileFilter));
        }
        loadFolder(target, { quickRel: rel });
      };
    });
  }

  el.btnFolderUp.onclick = () => loadFolder(folderParent);
  el.btnFileRefresh.onclick = () => loadFolder(curFolder);
  el.fileSearch.addEventListener("input", renderFolders);
  el.btnMkdir.onclick = async () => {
    const name = prompt("Tên thư mục mới:");
    if (!name || !name.trim()) return;
    try {
      await apiPostForm("/api/file/mkdir", { path: curFolder || folderRoot, name: name.trim() });
      toast("Đã tạo thư mục!", true);
      loadFolder(curFolder);
    } catch (err) {
      toast(`Tạo thất bại: ${err.message}`, false);
    }
  };
  let activeUploadCancel = null;

  async function uploadFileChunked(baseUrl, file, onProgress, cancelState) {
    const CHUNK_SIZE = 1024 * 1024;
    const MAX_RETRIES = 3;
    const sleep = (ms) => new Promise((resolve) => setTimeout(resolve, ms));

    async function postOnce(url, body) {
      let attempt = 0;
      for (;;) {
        if (cancelState && cancelState.cancelled) throw new Error(uiLang === "en" ? "Cancelled" : "Đã hủy");
        try {
          const r = await fetchAuthAware(url, { method: "POST", body });
          const data = await r.json().catch(() => ({}));
          if (r.ok && data.ok) return data;
          if ((r.status === 408 || r.status === 500) && attempt < MAX_RETRIES && !(cancelState && cancelState.cancelled)) {
            attempt++;
            await sleep(500 * attempt);
            continue;
          }
          const err = new Error(data.error || `HTTP ${r.status}`);
          err.status = r.status;
          throw err;
        } catch (err) {
          if (err && (err.status === 400 || err.status === 401 || err.status === 403 || err.status === 409)) throw err;
          if (attempt < MAX_RETRIES && !(cancelState && cancelState.cancelled)) {
            attempt++;
            await sleep(500 * attempt);
            continue;
          }
          throw err;
        }
      }
    }

    if (file.size <= CHUNK_SIZE) {
      const data = await postOnce(baseUrl, file);
      if (onProgress) onProgress(file.size, file.size);
      return data;
    }

    const sep = baseUrl.includes("?") ? "&" : "?";
    let offset = 0;
    let lastData = null;
    while (offset < file.size) {
      if (cancelState && cancelState.cancelled) throw new Error(uiLang === "en" ? "Cancelled" : "Đã hủy");
      const end = Math.min(offset + CHUNK_SIZE, file.size);
      const isFinal = end >= file.size;
      const url = `${baseUrl}${sep}offset=${offset}&final=${isFinal ? 1 : 0}`;
      lastData = await postOnce(url, file.slice(offset, end));
      offset = end;
      if (onProgress) onProgress(offset, file.size);
    }
    return lastData || { ok: true, size: file.size };
  }

  if (el.btnUploadCancel) {
    el.btnUploadCancel.onclick = () => {
      if (activeUploadCancel) activeUploadCancel.cancelled = true;
    };
  }

  el.fileUpload.addEventListener("change", async () => {
    const files = el.fileUpload.files ? Array.from(el.fileUpload.files) : [];
    if (!files.length) return;
    const targetDir = curFolder || folderRoot;
    const cancelState = { cancelled: false };
    activeUploadCancel = cancelState;
    if (el.uploadProg) el.uploadProg.classList.remove("hidden");
    let okCount = 0;
    try {
      for (let i = 0; i < files.length; i++) {
        if (cancelState.cancelled) break;
        const f = files[i];
        const prefix = files.length > 1 ? `(${i + 1}/${files.length}) ` : "";
        const showProg = (sent, total) => {
          const pct = total > 0 ? Math.min(100, Math.round((sent / total) * 100)) : 100;
          if (el.uploadProgName) el.uploadProgName.textContent = `${prefix}${f.name}`;
          if (el.uploadProgPct) el.uploadProgPct.textContent = `${pct}% (${fmtSize(sent)} / ${fmtSize(total)})`;
          if (el.uploadProgFill) el.uploadProgFill.style.width = `${pct}%`;
        };
        showProg(0, f.size);
        const url = `/api/file/upload?dir=${encodeURIComponent(targetDir)}&name=${encodeURIComponent(f.name)}`;
        const data = await uploadFileChunked(url, f, showProg, cancelState);
        okCount++;
        toast(`Đã tải lên ${f.name} (${fmtSize(data.size || f.size)})`, true);
      }
      if (cancelState.cancelled) {
        toast(uiLang === "en" ? "Upload cancelled" : "Đã hủy tải lên", false);
      } else if (okCount > 1) {
        toast(uiLang === "en" ? `Uploaded ${okCount} files!` : `Đã tải lên ${okCount} tệp!`, true);
      }
      loadFolder(curFolder);
    } catch (err) {
      if (cancelState.cancelled) {
        toast(uiLang === "en" ? "Upload cancelled" : "Đã hủy tải lên", false);
      } else {
        toast(`Upload lỗi: ${err.message}`, false);
      }
      if (okCount > 0) loadFolder(curFolder);
    } finally {
      activeUploadCancel = null;
      if (el.uploadProg) el.uploadProg.classList.add("hidden");
      if (el.uploadProgFill) el.uploadProgFill.style.width = "0%";
      el.fileUpload.value = "";
    }
  });

  async function loadFavs() {
    el.libFavs.innerHTML = '<div class="empty">Đang tải...</div>';
    try {
      const data = await apiGet("/api/favourites");
      const items = data.items || data.paths || [];
      if (!items.length) {
        el.libFavs.innerHTML = '<div class="empty">Chưa có bài yêu thích</div>';
        return;
      }
      el.libFavs.innerHTML = items
        .map((it) => {
          const p = typeof it === "string" ? it : it.path;
          const t = typeof it === "string" ? p.split("/").pop() : it.title || p.split("/").pop();
          const a = typeof it === "string" ? "" : it.artist || "";
          return `<div class="row"><div class="row-main" data-favp="${esc(p)}"><div class="row-title">${esc(t)}</div><div class="row-sub">${esc(a)}</div></div></div>`;
        })
        .join("");
      el.libFavs.querySelectorAll("[data-favp]").forEach((n) => {
        n.onclick = () => sendCmd(`do=play_path&list=favourites&path=${encodeURIComponent(n.dataset.favp)}`);
      });
    } catch {
      el.libFavs.innerHTML = '<div class="empty">Không tải được danh sách yêu thích</div>';
    }
  }

  async function loadPlaylists() {
    el.libPlaylists.innerHTML = '<div class="empty">Đang tải...</div>';
    try {
      const data = await apiGet("/api/playlists");
      const items = data.playlists || data.items || [];
      if (!items.length) {
        el.libPlaylists.innerHTML = '<div class="empty">Chưa có playlist</div>';
        return;
      }
      el.libPlaylists.innerHTML = items
        .map((pl) => {
          const name = typeof pl === "string" ? pl : pl.name;
          return `<div class="row"><div class="row-main" data-pl="${esc(name)}"><div class="row-title">${esc(name)}</div></div></div>`;
        })
        .join("");
      el.libPlaylists.querySelectorAll("[data-pl]").forEach((n) => {
        n.onclick = () => sendCmd(`do=play_all&list=playlist&value=${encodeURIComponent(n.dataset.pl)}`);
      });
    } catch {
      el.libPlaylists.innerHTML = '<div class="empty">Không tải được playlist</div>';
    }
  }

  // Audio / DAC / MSEB / EQ / DSP
  async function postAudio(params, quiet = true) {
    try {
      const data = await apiPostForm("/api/audio", params);
      if (!quiet) toast("Đã cập nhật âm thanh!", true);
      return data;
    } catch (err) {
      toast(`Lỗi Audio API: ${err.message}`, false);
      return null;
    }
  }

  const debouncedAudioBand = debounce((params) => postAudio(params, true), 120);

  function fillSelect(sel, options, selected) {
    if (!sel) return;
    sel.innerHTML = options.map((o) => `<option value="${esc(o.value)}">${esc(o.label)}</option>`).join("");
    if (!options.length) return;
    const want = selected !== undefined && selected !== null ? String(selected) : String(options[0].value);
    const has = options.some((o) => String(o.value) === want);
    sel.value = has ? want : String(options[0].value);
  }

  function renderAudio(data) {
    if (!data) return;
    const d = data.dac || {};
    const jackTxt = d.jack === 2 ? "4.4mm BAL" : d.jack === 1 ? "3.5mm SE" : "Chưa cắm tai nghe";
    el.dacJackBadge.textContent = `${d.is_ak4493 ? "Dual AK4493SEQ" : "DAC"} · ${jackTxt}`;

    const gains = d.gain_count === 3
      ? [{ value: 0, label: "Thấp (Low Gain)" }, { value: 1, label: "Trung bình (Mid Gain)" }, { value: 2, label: "Cao (High Gain)" }]
      : [{ value: 0, label: "Thấp (Low Gain)" }, { value: 1, label: "Cao (High Gain)" }];
    fillSelect(el.audGain, gains, d.gain);

    const filterNames = d.is_ak4493 ? AK4493_FILTERS : STD_FILTERS;
    const filters = filterNames.slice(0, d.filter_count || filterNames.length).map((label, i) => ({ value: i, label }));
    fillSelect(el.audFilter, filters, d.filter);

    if (el.audDsdGain) el.audDsdGain.value = String(d.dsd_gain ?? 0);
    if (el.rowAudNos) el.rowAudNos.classList.toggle("hidden", d.nos_supported === false);
    if (el.rowAudDre) el.rowAudDre.classList.toggle("hidden", d.dre_supported === false);
    el.audNos.checked = !!d.nos;
    el.audDre.checked = !!d.dre;
    el.audLineout.checked = !!d.lineout;
    el.audVollimit.checked = !!d.volume_limit;
    el.audGapless.checked = !!d.gapless;
    el.audAutoeq.checked = !!d.autoeq_out;

    if (el.audUsbdacMode) el.audUsbdacMode.checked = !!(d.usbdac_active || d.usbdac_starting);
    if (el.audUsbdacLl) el.audUsbdacLl.checked = !!d.usbdac_low_latency;
    if (el.audUsbdacStatus) {
      let dacTxt = "Standby";
      let isLive = false;
      if (d.usbdac_starting) dacTxt = uiLang === "vi" ? "Đang bật..." : "Starting...";
      else if (d.usbdac_active && d.usbdac_streaming) {
        isLive = true;
        dacTxt = d.usbdac_dsd ? "DSD Live" : (d.usbdac_sample_rate ? `PCM ${(d.usbdac_sample_rate / 1000).toFixed(d.usbdac_sample_rate % 1000 ? 1 : 0)} kHz` : "Live");
      } else if (d.usbdac_active) {
        dacTxt = uiLang === "vi" ? "Đang chờ host" : "Waiting host";
      }
      el.audUsbdacStatus.textContent = dacTxt;
      el.audUsbdacStatus.classList.toggle("is-live", isLive);
    }

    // MSEB
    const m = data.mseb || {};
    el.audMsebEn.checked = !!m.enabled;
    el.msebSliders.innerHTML = (m.bands || [])
      .map((b) => {
        const info = niceMseb(b);
        return `<div class="slider-row mseb-row">
          <div class="mseb-label-wrap">
            <span>${esc(info.title)}</span>
            ${info.desc ? `<small class="mseb-desc">${esc(info.desc)}</small>` : ""}
          </div>
          <input type="range" min="-100" max="100" step="1" value="${b.value}" data-mseb="${b.index}">
          <strong id="mseb-v-${b.index}">${b.value > 0 ? "+" : ""}${b.value}</strong>
        </div>`;
      })
      .join("");
    el.msebSliders.querySelectorAll("[data-mseb]").forEach((inp) => {
      const idx = inp.dataset.mseb;
      inp.addEventListener("input", () => {
        const v = Number(inp.value);
        $(`mseb-v-${idx}`).textContent = `${v > 0 ? "+" : ""}${v}`;
        debouncedAudioBand({ mseb_band: idx, mseb_val: v });
      });
    });

    // EQ
    const eq = data.eq || {};
    el.audEqEn.checked = !!eq.enabled;
    el.audEqAuto.checked = !!eq.auto_level;
    const plabels = eq.preset_labels || [];
    const presets = (eq.presets || []).map((n, i) => ({ value: n, label: niceEqPreset(n, plabels[i]) }));
    fillSelect(el.audEqPreset, presets.length ? presets : [{ value: "", label: "(Chưa có preset)" }]);

    // Per-output Auto-EQ bindings
    const eqLocked = !!d.autoeq_out;
    if (el.eqAutoeqLockNote) el.eqAutoeqLockNote.classList.toggle("hidden", !eqLocked);
    if (el.eqSliders) el.eqSliders.classList.toggle("eq-locked", eqLocked);
    if (el.audEqPreset) el.audEqPreset.disabled = eqLocked;
    if (el.btnEqPreset) el.btnEqPreset.disabled = eqLocked;
    if (el.audEqEn) el.audEqEn.disabled = eqLocked;
    if (el.audEqAuto) el.audEqAuto.disabled = eqLocked;
    if (el.btnEqReset) el.btnEqReset.disabled = eqLocked;

    const aeqNames = ["3.5mm SE", "4.4mm BAL", "Bluetooth", "USB DAC"];
    const aeqCur = Number(d.autoeq_current ?? -1);
    const aeqBinds = Array.isArray(d.autoeq_bindings) ? d.autoeq_bindings : [];
    const defCount = plabels.length;
    const bindOpts = [
      { value: "", label: uiLang === "vi" ? "(Không đổi)" : "(Unchanged)" },
      { value: "flat", label: "Flat (Off)" },
      ...(eq.presets || []).map((n, i) => ({
        value: i < defCount ? `def:${n}` : `geq:${n}`,
        label: niceEqPreset(n, plabels[i]),
      })),
    ];
    for (let s = 0; s < 4; s++) {
      const sel = el.aeqSlots && el.aeqSlots[s];
      const lbl = el.aeqLabels && el.aeqLabels[s];
      if (lbl) {
        lbl.textContent = s === aeqCur ? `${aeqNames[s]} ●` : aeqNames[s];
        lbl.classList.toggle("autoeq-active-lbl", s === aeqCur);
      }
      if (sel) {
        const curVal = aeqBinds[s] || "";
        const opts = bindOpts.slice();
        if (curVal && !opts.some((o) => o.value === curVal)) {
          opts.push({ value: curVal, label: curVal });
        }
        fillSelect(sel, opts, curVal);
      }
    }
    const bands = (eq.bands || []).slice();
    const eqState = bands.map((b) => Number(b.tenths || 0));
    const shortFreq = (f) => (f >= 1000 ? `${f / 1000}k` : `${f}`);
    const fmtDb = (t) => {
      if (t === 0) return "0";
      const s = t > 0 ? "+" : "";
      return t % 10 === 0 ? `${s}${t / 10}` : `${s}${(t / 10).toFixed(1)}`;
    };

    const drawEqCurve = () => {
      const svg = el.eqSliders.querySelector(".eq-curve-svg");
      if (!svg || !bands.length) return;
      const W = 1000, H = 180, padY = 10, usable = H - padY * 2;
      const pts = eqState.map((v, i) => ({
        x: ((i + 0.5) / bands.length) * W,
        y: padY + ((120 - v) / 240) * usable,
      }));
      let d = `M ${pts[0].x.toFixed(1)} ${pts[0].y.toFixed(1)}`;
      for (let i = 0; i < pts.length - 1; i++) {
        const p0 = pts[i - 1] || pts[i];
        const p1 = pts[i];
        const p2 = pts[i + 1];
        const p3 = pts[i + 2] || p2;
        const c1x = p1.x + (p2.x - p0.x) / 6;
        const c1y = Math.max(padY, Math.min(H - padY, p1.y + (p2.y - p0.y) / 6));
        const c2x = p2.x - (p3.x - p1.x) / 6;
        const c2y = Math.max(padY, Math.min(H - padY, p2.y - (p3.y - p1.y) / 6));
        d += ` C ${c1x.toFixed(1)} ${c1y.toFixed(1)}, ${c2x.toFixed(1)} ${c2y.toFixed(1)}, ${p2.x.toFixed(1)} ${p2.y.toFixed(1)}`;
      }
      const midY = (H / 2).toFixed(1);
      const areaD = `${d} L ${pts[pts.length - 1].x.toFixed(1)} ${midY} L ${pts[0].x.toFixed(1)} ${midY} Z`;
      const stroke = eq.enabled ? "var(--accent)" : "var(--dim)";
      svg.querySelector(".eq-area").setAttribute("d", areaD);
      svg.querySelector(".eq-line").setAttribute("d", d);
      svg.querySelector(".eq-line").setAttribute("stroke", stroke);
      svg.querySelector(".eq-area").setAttribute("fill", stroke);
    };

    const yPct = (v) => `${(6 + ((120 - v) / 240) * 88).toFixed(2)}%`;

    el.eqSliders.innerHTML = `
      <div class="eq-vals-row">${bands.map((b, i) => `<span id="eq-v-${b.index}">${fmtDb(eqState[i])}</span>`).join("")}</div>
      <div class="eq-axis-col"><span>+12</span><span>+6</span><span>0</span><span>-6</span><span>-12</span></div>
      <div class="eq-plot-wrap">
        <svg class="eq-curve-svg" viewBox="0 0 1000 180" preserveAspectRatio="none" aria-hidden="true">
          <line x1="0" y1="10" x2="1000" y2="10" stroke="currentColor" stroke-opacity="0.14" stroke-width="1"/>
          <line x1="0" y1="50" x2="1000" y2="50" stroke="currentColor" stroke-opacity="0.14" stroke-width="1"/>
          <line x1="0" y1="90" x2="1000" y2="90" stroke="currentColor" stroke-opacity="0.38" stroke-width="1.5"/>
          <line x1="0" y1="130" x2="1000" y2="130" stroke="currentColor" stroke-opacity="0.14" stroke-width="1"/>
          <line x1="0" y1="170" x2="1000" y2="170" stroke="currentColor" stroke-opacity="0.14" stroke-width="1"/>
          <path class="eq-area" fill="var(--accent)" fill-opacity="0.18"></path>
          <path class="eq-line" fill="none" stroke="var(--accent)" stroke-width="3" stroke-linecap="round" stroke-linejoin="round"></path>
        </svg>
        <div class="eq-cols">${bands.map((b, i) => `
          <div class="eq-col" data-eq-pos="${i}" data-eq-idx="${b.index}" role="slider" aria-label="${shortFreq(b.freq)} Hz" aria-valuemin="-12" aria-valuemax="12" aria-valuenow="${(eqState[i] / 10).toFixed(1)}">
            <div class="eq-rail"></div>
            <div class="eq-knob" style="top:${yPct(eqState[i])}"></div>
          </div>`).join("")}
        </div>
      </div>
      <div class="eq-freqs-row">${bands.map((b) => `<span>${shortFreq(b.freq)}</span>`).join("")}</div>`;

    drawEqCurve();

    const plotWrap = el.eqSliders.querySelector(".eq-plot-wrap");
    el.eqSliders.querySelectorAll(".eq-col").forEach((col) => {
      const pos = Number(col.dataset.eqPos);
      const idx = col.dataset.eqIdx;
      const knob = col.querySelector(".eq-knob");
      const updateAt = (clientY) => {
        if (!plotWrap || eqLocked) return;
        const r = plotWrap.getBoundingClientRect();
        const pad = r.height * 0.06;
        const usable = Math.max(1, r.height - pad * 2);
        const norm = Math.max(0, Math.min(1, (clientY - r.top - pad) / usable));
        const raw = 120 - norm * 240;
        const snapped = Math.round(raw / 5) * 5;
        if (snapped === eqState[pos]) return;
        eqState[pos] = snapped;
        if (knob) knob.style.top = yPct(snapped);
        const valEl = $(`eq-v-${idx}`);
        if (valEl) valEl.textContent = fmtDb(snapped);
        col.setAttribute("aria-valuenow", (snapped / 10).toFixed(1));
        drawEqCurve();
        debouncedAudioBand({ eq_band: idx, eq_tenths: snapped });
      };
      col.addEventListener("pointerdown", (ev) => {
        if (eqLocked) return;
        ev.preventDefault();
        col.classList.add("is-dragging");
        try { col.setPointerCapture(ev.pointerId); } catch {}
        updateAt(ev.clientY);
      });
      col.addEventListener("pointermove", (ev) => {
        if (!col.classList.contains("is-dragging")) return;
        ev.preventDefault();
        updateAt(ev.clientY);
      });
      const stopDrag = () => col.classList.remove("is-dragging");
      col.addEventListener("pointerup", stopDrag);
      col.addEventListener("pointercancel", stopDrag);
      col.addEventListener("dblclick", () => {
        if (eqLocked) return;
        eqState[pos] = 0;
        if (knob) knob.style.top = yPct(0);
        const valEl = $(`eq-v-${idx}`);
        if (valEl) valEl.textContent = "0";
        col.setAttribute("aria-valuenow", "0.0");
        drawEqCurve();
        debouncedAudioBand({ eq_band: idx, eq_tenths: 0 });
      });
    });

    // DSP
    const dsp = data.dsp || {};
    el.audSfEn.checked = !!dsp.soundfield_enabled;
    el.audSfVal.value = dsp.soundfield_width ?? 150;
    el.audSfTxt.textContent = `${((dsp.soundfield_width ?? 150) / 100).toFixed(2)}x`;
    el.audCfEn.checked = !!dsp.crossfeed_enabled;
    el.audCfVal.value = dsp.crossfeed_level ?? 60;
    el.audCfTxt.textContent = `${dsp.crossfeed_level ?? 60}%`;
    el.audBalEn.checked = !!dsp.balance_enabled;
    el.audBalVal.value = dsp.balance_value ?? 0;
    el.audBalTxt.textContent = `${((dsp.balance_value ?? 0) / 10).toFixed(1)} dB`;
    el.audMonoEn.checked = !!dsp.mono_enabled;
  }

  async function loadAudio() {
    try {
      renderAudio(await apiGet("/api/audio"));
    } catch {
      toast("Không đọc được cấu hình âm thanh", false);
    }
  }

  el.audGain.onchange = () => postAudio({ gain: el.audGain.value }, false);
  el.audFilter.onchange = () => postAudio({ filter: el.audFilter.value }, false);
  if (el.audDsdGain) el.audDsdGain.onchange = () => postAudio({ dsd_gain: el.audDsdGain.value }, false);
  el.audNos.onchange = () => postAudio({ nos: el.audNos.checked ? 1 : 0 }, false);
  el.audDre.onchange = () => postAudio({ dre: el.audDre.checked ? 1 : 0 }, false);
  el.audLineout.onchange = () => postAudio({ lineout: el.audLineout.checked ? 1 : 0 }, false);
  el.audVollimit.onchange = () => postAudio({ volume_limit: el.audVollimit.checked ? 1 : 0 }, false);
  el.audGapless.onchange = () => postAudio({ gapless: el.audGapless.checked ? 1 : 0 }, false);
  if (el.audUsbdacMode) {
    el.audUsbdacMode.onchange = async () => {
      const wantDac = el.audUsbdacMode.checked;
      if (el.setUsbMode) el.setUsbMode.value = wantDac ? "dac" : "storage";
      await postSettings({ usb_mode: wantDac ? "dac" : "storage" }, wantDac ? "Đã bật chế độ USB DAC" : "Đã chuyển về Bộ nhớ USB");
      setTimeout(loadAudio, 1200);
    };
  }
  if (el.audUsbdacLl) el.audUsbdacLl.onchange = () => postAudio({ usbdac_low_latency: el.audUsbdacLl.checked ? 1 : 0 }, false);
  el.audAutoeq.onchange = () => postAudio({ autoeq_out: el.audAutoeq.checked ? 1 : 0 }, false);
  if (el.aeqSlots) {
    el.aeqSlots.forEach((sel, slot) => {
      if (!sel) return;
      sel.onchange = () => postAudio({ autoeq_slot: slot, autoeq_spec: sel.value }, false);
    });
  }
  el.audMsebEn.onchange = () => postAudio({ mseb_enabled: el.audMsebEn.checked ? 1 : 0 }, false);
  el.btnMsebReset.onclick = async () => renderAudio(await postAudio({ mseb_reset: 1 }, false));
  el.audEqEn.onchange = () => postAudio({ eq_enabled: el.audEqEn.checked ? 1 : 0 }, false);
  el.audEqAuto.onchange = () => postAudio({ eq_auto_level: el.audEqAuto.checked ? 1 : 0 }, false);
  el.btnEqReset.onclick = async () => renderAudio(await postAudio({ eq_reset: 1 }, false));
  el.btnEqPreset.onclick = async () => {
    if (!el.audEqPreset.value) return;
    renderAudio(await postAudio({ eq_preset: el.audEqPreset.value, eq_enabled: 1 }, false));
  };
  el.audSfEn.onchange = () => postAudio({ soundfield_enabled: el.audSfEn.checked ? 1 : 0 }, true);
  el.audSfVal.addEventListener("input", () => {
    el.audSfTxt.textContent = `${(Number(el.audSfVal.value) / 100).toFixed(2)}x`;
    debouncedAudioBand({ soundfield_width: el.audSfVal.value });
  });
  el.audCfEn.onchange = () => postAudio({ crossfeed_enabled: el.audCfEn.checked ? 1 : 0 }, true);
  el.audCfVal.addEventListener("input", () => {
    el.audCfTxt.textContent = `${el.audCfVal.value}%`;
    debouncedAudioBand({ crossfeed_level: el.audCfVal.value });
  });
  el.audBalEn.onchange = () => postAudio({ balance_enabled: el.audBalEn.checked ? 1 : 0 }, true);
  el.audBalVal.addEventListener("input", () => {
    el.audBalTxt.textContent = `${(Number(el.audBalVal.value) / 10).toFixed(1)} dB`;
    debouncedAudioBand({ balance_value: el.audBalVal.value });
  });
  el.audMonoEn.onchange = () => postAudio({ mono_enabled: el.audMonoEn.checked ? 1 : 0 }, true);

  // Settings & System
  async function postSettings(params, msg) {
    try {
      await apiPostForm("/api/settings", params);
      if (msg) toast(msg, true);
    } catch (err) {
      toast(`Lỗi lưu cài đặt: ${err.message}`, false);
    }
  }

  async function postSystem(action, label) {
    try {
      await apiPostForm("/api/system", { action });
      if (label) toast(label, true);
    } catch (err) {
      toast(`Lỗi thao tác: ${err.message}`, false);
    }
  }

  function closestOption(sel, target) {
    const opts = Array.from(sel.options).map((o) => Number(o.value));
    if (!opts.length) return String(target);
    let best = opts[0];
    for (const v of opts) {
      if (Math.abs(v - target) < Math.abs(best - target)) best = v;
    }
    return String(best);
  }

  async function loadSettings() {
    try {
      const s = await apiGet("/api/settings");
      el.setBrightness.value = s.brightness_pct ?? 80;
      el.setBrightnessTxt.textContent = `${s.brightness_pct ?? 80}%`;
      el.setScreenoff.value = closestOption(el.setScreenoff, s.screen_off_sec || 0);
      el.setAutooff.value = closestOption(el.setAutooff, s.auto_off_min || 0);
      el.setTheme.value = String(s.theme ?? 0);
      el.setLayout.value = String(s.player_layout ?? 0);
      el.setAuraLight.checked = !!s.aura_light;
      if (el.setDtap) el.setDtap.checked = !!s.double_tap_wake;
      if (el.rowDtap && s.double_tap_supported === false) el.rowDtap.classList.add("hidden");
      if (el.setUsbMode && s.usb_mode) el.setUsbMode.value = s.usb_mode;
      if (el.setLang && Array.isArray(s.languages) && s.languages.length) {
        fillSelect(el.setLang, s.languages.map((l) => ({ value: l.id, label: l.label || l.id })), s.language);
      }
      if (el.setRotation) el.setRotation.value = String(s.rotation ?? 0);
      if (el.setTopSwipe) el.setTopSwipe.value = String(s.top_swipe_action ?? 0);
      if (el.setClockPos) el.setClockPos.value = String(s.clock_pos ?? 1);
      if (el.setReplaygain) el.setReplaygain.value = String(s.replaygain ?? 0);
      if (el.setBatPct) el.setBatPct.checked = s.battery_percent !== false;
      if (el.setScreensaver) el.setScreensaver.checked = !!s.screensaver;
      if (el.setFade) el.setFade.checked = !!s.fade;
      if (el.setAbLoop) el.setAbLoop.checked = s.ab_loop !== false;
      if (el.setRemTrack) el.setRemTrack.checked = !!s.remember_track;
      if (el.setRemVol) el.setRemVol.checked = !!s.remember_volume;
      if (el.setNpBoot) el.setNpBoot.checked = !!s.nowplaying_at_boot;
      if (el.setLibCovers) el.setLibCovers.checked = !!s.browse_covers;
      if (el.setAlbumGrid) el.setAlbumGrid.checked = !!s.album_grid;
      if (el.setTracksGrid) el.setTracksGrid.checked = !!s.tracks_grid;
      if (el.setLibGrid) el.setLibGrid.checked = !!s.browse_grid;
      if (el.setGridCols) el.setGridCols.value = String(s.grid_columns || 2);
      if (el.hsEnabled) el.hsEnabled.checked = s.hs_enabled !== false;
      if (el.hsMode && s.hs_mode !== undefined) el.hsMode.value = String(s.hs_mode);
      if (el.hsStyle && s.hs_clock_style !== undefined) el.hsStyle.value = String(s.hs_clock_style);
      if (el.hsPos && s.hs_clock_pos !== undefined) el.hsPos.value = String(s.hs_clock_pos);
      if (el.hsSize && s.hs_clock_size !== undefined) el.hsSize.value = String(s.hs_clock_size);
      if (el.ytRegion && s.yt_region) el.ytRegion.value = String(s.yt_region).toUpperCase();
      if (el.hsAlign) el.hsAlign.value = String(s.hs_align ?? 1);
      if (el.hsSeconds) el.hsSeconds.checked = !!s.hs_show_seconds;
      if (el.hsLunar) {
        el.hsLunar.checked = !!s.hs_show_lunar;
        el.hsLunar.disabled = s.lunar_enabled === false;
      }
      if (el.hsLunarNote) {
        el.hsLunarNote.textContent = s.lunar_enabled === false ? "(cần bật plugin Âm lịch)" : "";
      }
      if (el.hsCustomText) el.hsCustomText.value = s.hs_custom_text || "";
      if (s.accent) el.setAccent.value = s.accent;
      el.ledEn.checked = !!s.led_enabled;
      el.ledStealth.checked = !!s.led_stealth;
      el.ledIdleoff.checked = !!s.led_idle_off;
      el.ledBright.value = s.led_brightness ?? 5;
      el.ledBrightTxt.textContent = `${s.led_brightness ?? 5}/10`;
      if (el.ledVisEn) el.ledVisEn.checked = !!s.led_visualizer;
      if (el.ledVisStyle && s.led_visualizer_style !== undefined) el.ledVisStyle.value = String(s.led_visualizer_style);
      if (el.ledTransMs && s.led_transition_ms !== undefined) {
        el.ledTransMs.value = s.led_transition_ms;
        if (el.ledTransTxt) el.ledTransTxt.textContent = `${s.led_transition_ms}ms`;
      }
      if (el.ledFxBadge) {
        el.ledFxBadge.textContent = s.led_effects_available === false ? "Pattern" : "RGB Direct";
      }
      if (el.setFullCutoff) el.setFullCutoff.checked = !!s.full_charge_cutoff;
      if (el.setCharge80) el.setCharge80.checked = !!s.charge_limit_80;
      if (el.setCharge500ma) el.setCharge500ma.checked = !!s.charge_500ma;
      if (el.setStandbyMem) el.setStandbyMem.checked = s.standby_mem !== false;
      if (el.setLockKeys) el.setLockKeys.checked = !!s.lock_keys_screen_off;
      if (el.setLockSkip) el.setLockSkip.checked = !!s.lock_skip_screen_off;
      if (el.setHoldMenu) el.setHoldMenu.checked = s.hold_power_menu !== false;
      if (el.setChargeBadge) {
        const held = !!s.charging_held;
        const chg = !!(curState && curState.charging);
        el.setChargeBadge.textContent = held ? t("pwr_st_held") : (chg ? t("pwr_st_charging") : t("pwr_st_idle"));
        el.setChargeBadge.className = "status-pill " + (held ? "pill-warn" : (chg ? "pill-ok" : "pill-muted"));
      }
      if (el.ytKeepalive) el.ytKeepalive.checked = !!s.yt_keepalive;
      if (el.setAutoOta) el.setAutoOta.checked = s.auto_ota !== false;
      el.setShotEn.checked = !!s.screenshot_enabled;
      el.logTosd.checked = !!s.log_to_sd;
      if (el.logAutoDaily) el.logAutoDaily.checked = !!s.log_auto_daily;
      if (el.setOpmode && s.operating_mode !== undefined) {
        el.setOpmode.value = String(s.operating_mode);
        el.setOpmode.dataset.prev = String(s.operating_mode);
      }
      el.logPathTxt.textContent = (s.log_to_sd || s.log_auto_daily) && s.log_path ? s.log_path.split("/").pop() : "RAM Buffer";
      el.infoSd.textContent = s.sd_writable ? t("sd_rw") : t("sd_ro");
      if (s.webui_source) {
        webuiSource = s.webui_source;
        if (el.infoWebuiSrc) el.infoWebuiSrc.textContent = webuiSource === "sd" ? t("webui_sd") : t("webui_rom");
      }
      el.infoUptime.textContent = fmtUptime(s.uptime_sec || 0);
      if (el.infoTemp) {
        if (typeof s.temp_c === "number" && s.temp_c > 0) {
          el.infoTemp.textContent = s.thermal_throttled ? `${s.temp_c}°C · ${t("temp_throttled")}` : `${s.temp_c}°C`;
          el.infoTemp.style.color = s.temp_c >= 56 ? "#ef4444" : (s.temp_c >= 48 ? "#f59e0b" : "");
        } else {
          el.infoTemp.textContent = "--";
          el.infoTemp.style.color = "";
        }
      }
      if (s.ram_total_kb > 0) {
        const totMb = (s.ram_total_kb / 1024).toFixed(1);
        const avMb = (s.ram_avail_kb / 1024).toFixed(1);
        const usedPct = Math.max(0, Math.min(100, ((s.ram_total_kb - s.ram_avail_kb) / s.ram_total_kb) * 100));
        el.infoRam.textContent = `${avMb} / ${totMb} MB`;
        el.ramFill.style.width = `${usedPct.toFixed(1)}%`;
      }
    } catch {
      // ignore
    }
  }

  const debouncedBright = debounce((v) => postSettings({ brightness_pct: v }), 150);
  el.setBrightness.addEventListener("input", () => {
    el.setBrightnessTxt.textContent = `${el.setBrightness.value}%`;
    debouncedBright(el.setBrightness.value);
  });
  el.setScreenoff.onchange = () => postSettings({ screen_off_sec: el.setScreenoff.value }, "Đã cập nhật thời gian tắt màn hình");
  el.setAutooff.onchange = () => postSettings({ auto_off_min: el.setAutooff.value }, "Đã cập nhật tự tắt nguồn");
  el.setTheme.onchange = () => postSettings({ theme: el.setTheme.value }, "Đã đổi theme hệ thống");
  el.setLayout.onchange = () => {
    curState.player_layout = Number(el.setLayout.value);
    syncPlayerTheme(curState);
    postSettings({ player_layout: el.setLayout.value }, "Đã đổi giao diện Player");
  };
  el.setAuraLight.onchange = () => {
    curState.aura_light = el.setAuraLight.checked;
    syncPlayerTheme(curState);
    postSettings({ aura_light: el.setAuraLight.checked ? 1 : 0 }, "Đã đổi chế độ Aura");
  };
  if (el.hsEnabled) el.hsEnabled.onchange = () => postSettings({ hs_enabled: el.hsEnabled.checked ? 1 : 0 }, "Đã cập nhật màn hình chính");
  if (el.hsMode) el.hsMode.onchange = () => postSettings({ hs_mode: el.hsMode.value }, "Đã đổi chế độ nền màn hình chính");
  if (el.hsStyle) el.hsStyle.onchange = () => postSettings({ hs_clock_style: el.hsStyle.value }, "Đã đổi kiểu đồng hồ");
  if (el.hsPos) el.hsPos.onchange = () => postSettings({ hs_clock_pos: el.hsPos.value }, "Đã đổi vị trí dọc đồng hồ");
  if (el.hsSize) el.hsSize.onchange = () => postSettings({ hs_clock_size: el.hsSize.value }, "Đã đổi cỡ chữ đồng hồ");
  if (el.ytRegion) el.ytRegion.onchange = () => postSettings({ yt_region: el.ytRegion.value }, `Đã đổi vùng đề xuất YouTube Music: ${el.ytRegion.value}`);
  if (el.hsAlign) el.hsAlign.onchange = () => postSettings({ hs_align: el.hsAlign.value }, "Đã cập nhật căn lề đồng hồ màn hình chính");
  if (el.hsSeconds) el.hsSeconds.onchange = () => postSettings({ hs_show_seconds: el.hsSeconds.checked ? 1 : 0 }, "Đã cập nhật hiển thị giây");
  if (el.hsLunar) el.hsLunar.onchange = () => postSettings({ hs_show_lunar: el.hsLunar.checked ? 1 : 0 }, "Đã cập nhật hiển thị Âm lịch Việt Nam");
  if (el.btnHsTextSave && el.hsCustomText) {
    el.btnHsTextSave.onclick = () => postSettings({ hs_custom_text: el.hsCustomText.value.trim() }, "Đã lưu dòng chữ ký màn hình chính");
  }
  if (el.setDtap) {
    el.setDtap.onchange = () => postSettings({ double_tap_wake: el.setDtap.checked ? 1 : 0 }, "Đã cập nhật chạm 2 lần sáng màn hình");
  }
  if (el.setUsbMode) {
    el.setUsbMode.onchange = () => postSettings({ usb_mode: el.setUsbMode.value }, "Đã đổi chế độ USB");
  }
  if (el.setLang) el.setLang.onchange = () => postSettings({ language: el.setLang.value }, "Đã đổi ngôn ngữ giao diện");
  if (el.setRotation) el.setRotation.onchange = () => postSettings({ rotation: el.setRotation.value }, "Đã đổi góc xoay màn hình (0°↔180° áp dụng ngay; đổi ngang↔dọc cần khởi động lại)");
  if (el.setTopSwipe) el.setTopSwipe.onchange = () => postSettings({ top_swipe_action: el.setTopSwipe.value }, "Đã cập nhật thao tác vuốt từ trên xuống");
  if (el.setClockPos) el.setClockPos.onchange = () => postSettings({ clock_pos: el.setClockPos.value }, "Đã đổi vị trí đồng hồ");
  if (el.setReplaygain) el.setReplaygain.onchange = () => postSettings({ replaygain: el.setReplaygain.value }, "Đã cập nhật ReplayGain");
  if (el.setBatPct) el.setBatPct.onchange = () => postSettings({ battery_percent: el.setBatPct.checked ? 1 : 0 }, "Đã cập nhật hiển thị % pin");
  if (el.setScreensaver) el.setScreensaver.onchange = () => postSettings({ screensaver: el.setScreensaver.checked ? 1 : 0 }, "Đã cập nhật màn hình chờ");
  if (el.setFade) el.setFade.onchange = () => postSettings({ fade: el.setFade.checked ? 1 : 0 }, "Đã cập nhật chuyển bài mượt");
  if (el.setAbLoop) el.setAbLoop.onchange = () => postSettings({ ab_loop: el.setAbLoop.checked ? 1 : 0 }, "Đã cập nhật lặp đoạn A-B");
  if (el.setRemTrack) el.setRemTrack.onchange = () => postSettings({ remember_track: el.setRemTrack.checked ? 1 : 0 }, "Đã cập nhật nhớ bài hát");
  if (el.setRemVol) el.setRemVol.onchange = () => postSettings({ remember_volume: el.setRemVol.checked ? 1 : 0 }, "Đã cập nhật nhớ âm lượng");
  if (el.setNpBoot) el.setNpBoot.onchange = () => postSettings({ nowplaying_at_boot: el.setNpBoot.checked ? 1 : 0 }, "Đã cập nhật mở Player khi khởi động");
  if (el.setLibCovers) el.setLibCovers.onchange = () => postSettings({ browse_covers: el.setLibCovers.checked ? 1 : 0 }, "Đã cập nhật ảnh bìa thư viện");
  if (el.setAlbumGrid) el.setAlbumGrid.onchange = () => postSettings({ album_grid: el.setAlbumGrid.checked ? 1 : 0 }, "Đã cập nhật dạng lưới Album");
  if (el.setTracksGrid) el.setTracksGrid.onchange = () => postSettings({ tracks_grid: el.setTracksGrid.checked ? 1 : 0 }, "Đã cập nhật dạng lưới Tất cả bài hát");
  if (el.setLibGrid) el.setLibGrid.onchange = () => postSettings({ browse_grid: el.setLibGrid.checked ? 1 : 0 }, "Đã cập nhật dạng lưới Duyệt tệp");
  if (el.setGridCols) el.setGridCols.onchange = () => postSettings({ grid_columns: el.setGridCols.value }, `Đã đổi số cột lưới: ${el.setGridCols.value}`);
  el.btnAccentApply.onclick = () => {
    const hex = el.setAccent.value;
    document.documentElement.style.setProperty("--accent", hex);
    postSettings({ accent: hex }, `Đã đổi màu nhấn ${hex}`);
  };
  document.querySelectorAll(".swatch").forEach((sw) => {
    sw.onclick = () => {
      el.setAccent.value = sw.dataset.hex;
      document.documentElement.style.setProperty("--accent", sw.dataset.hex);
      postSettings({ accent: sw.dataset.hex }, `Đã đổi màu nhấn ${sw.dataset.hex}`);
    };
  });
  el.ledEn.onchange = () => postSettings({ led_enabled: el.ledEn.checked ? 1 : 0 }, "Đã cập nhật LED");
  el.ledStealth.onchange = () => postSettings({ led_stealth: el.ledStealth.checked ? 1 : 0 }, "Đã cập nhật Stealth LED");
  el.ledIdleoff.onchange = () => postSettings({ led_idle_off: el.ledIdleoff.checked ? 1 : 0 }, "Đã cập nhật LED khi nghỉ");
  el.ledBright.addEventListener("input", () => {
    el.ledBrightTxt.textContent = `${el.ledBright.value}/10`;
  });
  el.ledBright.onchange = () => postSettings({ led_brightness: el.ledBright.value }, "Đã đổi độ sáng LED");
  if (el.ledTransMs) {
    el.ledTransMs.addEventListener("input", () => {
      if (el.ledTransTxt) el.ledTransTxt.textContent = `${el.ledTransMs.value}ms`;
    });
    el.ledTransMs.onchange = () => postSettings({ led_transition_ms: el.ledTransMs.value }, "Đã đổi tốc độ chuyển màu LED");
  }
  if (el.ledVisEn) el.ledVisEn.onchange = () => postSettings({ led_visualizer: el.ledVisEn.checked ? 1 : 0 }, "Đã cập nhật Smart LED Visualizer");
  if (el.ledVisStyle) el.ledVisStyle.onchange = () => postSettings({ led_visualizer_style: el.ledVisStyle.value }, "Đã đổi kiểu hiệu ứng Smart LED");
  if (el.setFullCutoff) el.setFullCutoff.onchange = () => postSettings({ full_charge_cutoff: el.setFullCutoff.checked ? 1 : 0 }, uiLang === "en" ? "100% auto-cutoff updated" : "Đã cập nhật tự ngắt sạc 100%");
  if (el.setCharge80) el.setCharge80.onchange = () => postSettings({ charge_limit_80: el.setCharge80.checked ? 1 : 0 }, uiLang === "en" ? "80% charge limit updated" : "Đã cập nhật giới hạn sạc 80%");
  if (el.setCharge500ma) el.setCharge500ma.onchange = () => postSettings({ charge_500ma: el.setCharge500ma.checked ? 1 : 0 }, uiLang === "en" ? "500 mA USB charge limit updated" : "Đã cập nhật giới hạn dòng sạc 500 mA");
  if (el.setStandbyMem) el.setStandbyMem.onchange = () => postSettings({ standby_mem: el.setStandbyMem.checked ? 1 : 0 }, uiLang === "en" ? "Deep sleep updated" : "Đã cập nhật ngủ sâu");
  if (el.setLockKeys) el.setLockKeys.onchange = () => postSettings({ lock_keys_screen_off: el.setLockKeys.checked ? 1 : 0 }, uiLang === "en" ? "Key lock updated" : "Đã cập nhật khóa phím cứng");
  if (el.setLockSkip) el.setLockSkip.onchange = () => postSettings({ lock_skip_screen_off: el.setLockSkip.checked ? 1 : 0 }, uiLang === "en" ? "Skip lock updated" : "Đã cập nhật khóa phím chuyển bài");
  if (el.setHoldMenu) el.setHoldMenu.onchange = () => postSettings({ hold_power_menu: el.setHoldMenu.checked ? 1 : 0 }, uiLang === "en" ? "Power hold menu updated" : "Đã cập nhật thao tác giữ nút nguồn");
  if (el.ytKeepalive) el.ytKeepalive.onchange = () => postSettings({ yt_keepalive: el.ytKeepalive.checked ? 1 : 0 }, uiLang === "en" ? "YT Keep-Alive updated" : "Đã cập nhật YT Keep-Alive");
  if (el.setAutoOta) el.setAutoOta.onchange = () => postSettings({ auto_ota: el.setAutoOta.checked ? 1 : 0 }, uiLang === "en" ? "Auto OTA check updated" : "Đã cập nhật tự động kiểm tra OTA");

  // Hardware Button Remapper (/api/keymap)
  const KM_ACTIONS_VI = ["Không", "Phát / Tạm dừng", "Bài trước", "Bài tiếp", "Âm lượng +", "Âm lượng −", "Quay lại", "Trang chủ", "Trình phát"];
  const KM_ACTIONS_EN = ["None", "Play / Pause", "Previous", "Next", "Volume +", "Volume −", "Back", "Home", "Now Playing"];
  const KM_BTNS_VI = ["Prev", "Play", "Next", "Vol+", "Vol−", "Tắt"];
  const KM_BTNS_EN = ["Prev", "Play", "Next", "Vol+", "Vol−", "Off"];
  function populateKeymapSelects() {
    const acts = (uiLang === "en" ? KM_ACTIONS_EN : KM_ACTIONS_VI).map((label, value) => ({ value, label }));
    const btns = (uiLang === "en" ? KM_BTNS_EN : KM_BTNS_VI).map((label, value) => ({ value, label }));
    [el.kmPrev, el.kmPlay, el.kmNext, el.kmVolUp, el.kmVolDown, el.kmDblAct].forEach((s) => fillSelect(s, acts, s ? s.value : 0));
    fillSelect(el.kmDblBtn, btns, el.kmDblBtn ? el.kmDblBtn.value : 1);
  }
  async function loadKeymap() {
    if (!el.kmPrev) return;
    populateKeymapSelects();
    try {
      const km = await apiGet("/api/keymap");
      if (el.kmPrev) el.kmPrev.value = String(km.prev ?? 2);
      if (el.kmPlay) el.kmPlay.value = String(km.play ?? 1);
      if (el.kmNext) el.kmNext.value = String(km.next ?? 3);
      if (el.kmVolUp) el.kmVolUp.value = String(km.vol_up ?? 4);
      if (el.kmVolDown) el.kmVolDown.value = String(km.vol_down ?? 5);
      if (el.kmDblBtn) el.kmDblBtn.value = String(km.double_btn ?? 1);
      if (el.kmDblAct) el.kmDblAct.value = String(km.double_action ?? 6);
    } catch { /* ignore */ }
  }
  async function saveKeymap(params) {
    try {
      await apiPostForm("/api/keymap", params);
      toast(uiLang === "en" ? "Button mapping saved!" : "Đã lưu ánh xạ phím cứng!", true);
      if (params.reset) await loadKeymap();
    } catch (err) {
      toast(`Keymap error: ${err.message}`, false);
    }
  }
  if (el.kmPrev) el.kmPrev.onchange = () => saveKeymap({ prev: el.kmPrev.value });
  if (el.kmPlay) el.kmPlay.onchange = () => saveKeymap({ play: el.kmPlay.value });
  if (el.kmNext) el.kmNext.onchange = () => saveKeymap({ next: el.kmNext.value });
  if (el.kmVolUp) el.kmVolUp.onchange = () => saveKeymap({ vol_up: el.kmVolUp.value });
  if (el.kmVolDown) el.kmVolDown.onchange = () => saveKeymap({ vol_down: el.kmVolDown.value });
  if (el.kmDblBtn) el.kmDblBtn.onchange = () => saveKeymap({ double_btn: el.kmDblBtn.value, double_action: el.kmDblAct ? el.kmDblAct.value : 0 });
  if (el.kmDblAct) el.kmDblAct.onchange = () => saveKeymap({ double_btn: el.kmDblBtn ? el.kmDblBtn.value : 1, double_action: el.kmDblAct.value });
  if (el.btnKmReset) el.btnKmReset.onclick = () => saveKeymap({ reset: 1 });
  el.setShotEn.onchange = () => postSettings({ screenshot_enabled: el.setShotEn.checked ? 1 : 0 }, "Đã cập nhật phím tắt chụp màn hình");
  el.logTosd.onchange = () => postSettings({ log_to_sd: el.logTosd.checked ? 1 : 0 }, "Đã cập nhật ghi log ra microSD");
  if (el.logAutoDaily) {
    el.logAutoDaily.onchange = () => postSettings({ log_auto_daily: el.logAutoDaily.checked ? 1 : 0 }, "Đã cập nhật log xoay vòng theo ngày");
  }
  if (el.setOpmode) {
    el.setOpmode.onchange = () => {
      const next = Number(el.setOpmode.value);
      const prev = el.setOpmode.dataset.prev !== undefined ? el.setOpmode.dataset.prev : "0";
      if (next !== 0 && !confirm(t("opmode_warn_off"))) {
        el.setOpmode.value = prev;
        return;
      }
      el.setOpmode.dataset.prev = String(next);
      postSettings({ operating_mode: next }, "Đã chuyển chế độ hoạt động");
    };
  }

  el.btnScreenToggle.onclick = () => postSystem("screen_toggle", "Đã bật/tắt màn hình V3");
  el.btnScreenshot.onclick = () => postSystem("screenshot", "Đã yêu cầu chụp màn hình (lưu ở /Screenshots/)");
  el.btnRescan.onclick = () => {
    sendCmd("do=scan");
    toast("Đã bắt đầu quét lại thẻ nhớ microSD!", true);
  };
  if (el.btnRestoreWebui) {
    el.btnRestoreWebui.onclick = async () => {
      try {
        const res = await apiPostForm("/api/system", { action: "restore_webui" });
        webuiSource = res.webui_source || "rom";
        if (el.infoWebuiSrc) el.infoWebuiSrc.textContent = webuiSource === "sd" ? t("webui_sd") : t("webui_rom");
        toast(res.restored_to_sd ? t("webui_restored_sd") : t("webui_restored_rom"), true);
      } catch (err) {
        toast(`Lỗi khôi phục WebUI: ${err.message}`, false);
      }
    };
  }
  let otaPollTimer = null;
  function renderOtaStatus(res) {
    if (!el.otaMsg) return false;
    const cur = res.current || "2.6.2";
    const st = Number(res.state ?? 0);
    const rcode = Number(res.result ?? 0);
    const tag = (res.latest_tag || "").trim();
    const name = (res.latest_name || "").trim();
    if (st === 1) {
      showPanelMsg(el.otaMsg, uiLang === "en" ? "Checking GitHub Releases for updates..." : "Đang kiểm tra bản cập nhật trên GitHub Releases...", true);
      return false;
    }
    if (rcode === 0 && tag) {
      const curClean = cur.replace(/^v/i, "");
      const tagClean = tag.replace(/^v/i, "");
      if (tagClean === curClean) {
        showPanelMsg(el.otaMsg, uiLang === "en" ? `You are up to date (${cur}).` : `Bạn đang dùng bản mới nhất (${cur}).`, true);
      } else {
        const extra = name ? ` — ${name}` : "";
        showPanelMsg(el.otaMsg, uiLang === "en" ? `New version available: ${tag}${extra} (installed: ${cur}). Update from Settings → System on V3.` : `Có bản mới: ${tag}${extra} (đang dùng: ${cur}). Mở Cài đặt → Hệ thống trên V3 để cập nhật.`, true);
      }
      return true;
    }
    showPanelMsg(el.otaMsg, uiLang === "en" ? `Could not check OTA (code ${rcode}). Check Wi-Fi connection.` : `Không kiểm tra được OTA (mã ${rcode}). Hãy kiểm tra kết nối Wi-Fi.`, false);
    return true;
  }
  if (el.btnOtaCheck) {
    el.btnOtaCheck.onclick = async () => {
      if (otaPollTimer) { clearInterval(otaPollTimer); otaPollTimer = null; }
      el.btnOtaCheck.disabled = true;
      showPanelMsg(el.otaMsg, uiLang === "en" ? "Checking GitHub Releases for updates..." : "Đang kiểm tra bản cập nhật trên GitHub Releases...", true);
      try {
        const first = await apiPostForm("/api/system", { action: "ota_check" });
        if (renderOtaStatus(first)) {
          el.btnOtaCheck.disabled = false;
          return;
        }
        let tries = 0;
        otaPollTimer = setInterval(async () => {
          tries++;
          try {
            const st = await apiGet("/api/system?action=ota_status");
            if (renderOtaStatus(st) || tries >= 10) {
              clearInterval(otaPollTimer); otaPollTimer = null;
              el.btnOtaCheck.disabled = false;
            }
          } catch {
            if (tries >= 10) {
              clearInterval(otaPollTimer); otaPollTimer = null;
              el.btnOtaCheck.disabled = false;
            }
          }
        }, 1200);
      } catch (err) {
        showPanelMsg(el.otaMsg, (uiLang === "en" ? "OTA check failed: " : "Lỗi kiểm tra OTA: ") + err.message, false);
        el.btnOtaCheck.disabled = false;
      }
    };
  }
  el.btnReboot.onclick = () => {
    if (confirm("Khởi động lại TempoTec V3 Blaze ngay bây giờ?")) {
      postSystem("reboot", "Đang khởi động lại V3 Blaze...");
    }
  };
  el.btnPoweroff.onclick = () => {
    if (confirm("Tắt nguồn TempoTec V3 Blaze?")) {
      postSystem("poweroff", "Đang tắt nguồn V3 Blaze...");
    }
  };

  // Fonts Manager
  function showPanelMsg(node, text, ok) {
    if (!node) return;
    node.textContent = text;
    node.classList.remove("hidden", "ok", "err");
    node.classList.add(ok ? "ok" : "err");
  }

  async function loadFonts() {
    if (!el.fontUiSel || !el.fontClockSel) return;
    try {
      const data = await apiGet("/api/fonts");
      const items = (data.items || []).map((it) => ({
        value: it.id,
        label: it.label || it.name || it.id,
      }));
      fillSelect(el.fontUiSel, items, data.current || "notosans");
      const clkItems = [{ value: "", label: "Theo phông giao diện chính" }, ...items];
      fillSelect(el.fontClockSel, clkItems, data.clock_font || "");
    } catch {
      // ignore if locked/offline
    }
  }

  if (el.btnFontsRefresh) el.btnFontsRefresh.onclick = loadFonts;
  if (el.fontUiSel) {
    el.fontUiSel.onchange = async () => {
      try {
        await apiPostForm("/api/fonts/set", { section: "ui", font: el.fontUiSel.value });
        loadActiveFont(el.fontUiSel.value, true);
        showPanelMsg(el.fontMsg, uiLang === "en" ? "Main UI font updated!" : "Đã đổi phông giao diện chính!", true);
      } catch (err) {
        showPanelMsg(el.fontMsg, `Lỗi đổi phông: ${err.message}`, false);
      }
    };
  }
  if (el.fontClockSel) {
    el.fontClockSel.onchange = async () => {
      try {
        await apiPostForm("/api/fonts/set", { section: "clock", font: el.fontClockSel.value });
        showPanelMsg(el.fontMsg, "Đã đổi phông đồng hồ màn hình chính!", true);
      } catch (err) {
        showPanelMsg(el.fontMsg, `Lỗi đổi phông đồng hồ: ${err.message}`, false);
      }
    };
  }
  if (el.fontUploadInp) {
    el.fontUploadInp.addEventListener("change", async () => {
      const f = el.fontUploadInp.files && el.fontUploadInp.files[0];
      if (!f) return;
      const apply = el.fontApplyNow && el.fontApplyNow.checked ? "1" : "0";
      showPanelMsg(el.fontMsg, `Đang tải lên "${f.name}" (0%)...`, true);
      try {
        const url = `/api/fonts/upload?name=${encodeURIComponent(f.name)}&apply=${apply}`;
        const data = await uploadFileChunked(url, f, (sent, total) => {
          const pct = total > 0 ? Math.min(100, Math.round((sent / total) * 100)) : 100;
          showPanelMsg(el.fontMsg, `Đang tải lên "${f.name}" (${pct}% — ${fmtSize(sent)} / ${fmtSize(total)})...`, true);
        });
        if (apply === "1" && data.id) loadActiveFont(data.id, true);
        showPanelMsg(el.fontMsg, `Đã tải lên "${f.name}" (${fmtSize(data.size || f.size)})${apply === "1" ? " và áp dụng ngay!" : "!"}`, true);
        await loadFonts();
      } catch (err) {
        showPanelMsg(el.fontMsg, `Lỗi tải phông: ${err.message}`, false);
      } finally {
        el.fontUploadInp.value = "";
      }
    });
  }

  // Wallpaper Manager
  async function loadWallpapers() {
    if (!el.wpGrid) return;
    el.wpGrid.innerHTML = '<div class="empty small">Đang tải ảnh nền...</div>';
    try {
      const data = await apiGet("/api/wallpapers");
      const cur = data.current || "";
      const items = data.items || [];
      if (!items.length) {
        el.wpGrid.innerHTML = '<div class="empty small">Chưa có ảnh nền nào trong /bg/</div>';
        return;
      }
      el.wpGrid.innerHTML = items.map((it) => {
        const isActive = (it.path || "") === cur;
        const label = it.builtin ? "Mặc định" : String(it.name || it.path).replace(/\.(jpg|jpeg|png)$/i, "").replace(/_/g, " ");
        const thumb = it.builtin
          ? '<div class="wp-thumb-default">V3<br>Default</div>'
          : `<img class="wp-thumb" src="/api/file?path=${encodeURIComponent(it.full || it.path)}" alt="${esc(label)}" loading="lazy">`;
        const delBtn = (!it.builtin && it.full)
          ? `<button type="button" class="wp-del" data-wp-del="${esc(it.full)}" data-wp-name="${esc(label)}" title="Xóa ảnh nền">✕</button>`
          : "";
        return `<div class="wp-item ${isActive ? "active" : ""}" data-wp-path="${esc(it.path || "")}">
          ${thumb}
          ${isActive ? '<span class="wp-badge">✓</span>' : ""}
          ${delBtn}
          <div class="wp-caption">${esc(label)}</div>
        </div>`;
      }).join("");

      el.wpGrid.querySelectorAll("[data-wp-path]").forEach((card) => {
        card.onclick = async () => {
          const wpPath = card.dataset.wpPath || "";
          try {
            await apiPostForm("/api/wallpapers/set", { path: wpPath });
            showPanelMsg(el.wpMsg, wpPath ? "Đã đổi ảnh nền!" : "Đã về ảnh nền mặc định!", true);
            await loadWallpapers();
          } catch (err) {
            showPanelMsg(el.wpMsg, `Lỗi đổi ảnh nền: ${err.message}`, false);
          }
        };
      });
      el.wpGrid.querySelectorAll("[data-wp-del]").forEach((btn) => {
        btn.onclick = async (ev) => {
          ev.stopPropagation();
          const full = btn.dataset.wpDel;
          const nm = btn.dataset.wpName;
          if (!confirm(`Xóa ảnh nền "${nm}" khỏi thẻ nhớ microSD?`)) return;
          try {
            await apiPostForm("/api/file/delete", { path: full });
            showPanelMsg(el.wpMsg, `Đã xóa "${nm}"!`, true);
            await loadWallpapers();
          } catch (err) {
            showPanelMsg(el.wpMsg, `Lỗi xóa ảnh nền: ${err.message}`, false);
          }
        };
      });
    } catch {
      el.wpGrid.innerHTML = '<div class="empty small">Không đọc được danh sách ảnh nền</div>';
    }
  }

  if (el.btnWpRefresh) el.btnWpRefresh.onclick = loadWallpapers;
  if (el.btnWpReset) {
    el.btnWpReset.onclick = async () => {
      try {
        await apiPostForm("/api/wallpapers/set", { path: "" });
        showPanelMsg(el.wpMsg, "Đã đặt lại ảnh nền mặc định!", true);
        await loadWallpapers();
      } catch (err) {
        showPanelMsg(el.wpMsg, `Lỗi đặt lại: ${err.message}`, false);
      }
    };
  }
  if (el.wpUploadInp) {
    el.wpUploadInp.addEventListener("change", async () => {
      const f = el.wpUploadInp.files && el.wpUploadInp.files[0];
      if (!f) return;
      const apply = el.wpApplyNow && el.wpApplyNow.checked ? "1" : "0";
      showPanelMsg(el.wpMsg, `Đang tải ảnh nền "${f.name}" (0%)...`, true);
      try {
        const url = `/api/wallpapers/upload?name=${encodeURIComponent(f.name)}&apply=${apply}`;
        const data = await uploadFileChunked(url, f, (sent, total) => {
          const pct = total > 0 ? Math.min(100, Math.round((sent / total) * 100)) : 100;
          showPanelMsg(el.wpMsg, `Đang tải ảnh nền "${f.name}" (${pct}% — ${fmtSize(sent)} / ${fmtSize(total)})...`, true);
        });
        showPanelMsg(el.wpMsg, `Đã tải ảnh nền "${f.name}" (${fmtSize(data.size || f.size)})${apply === "1" ? " và áp dụng ngay!" : "!"}`, true);
        await loadWallpapers();
      } catch (err) {
        showPanelMsg(el.wpMsg, `Lỗi tải ảnh nền: ${err.message}`, false);
      } finally {
        el.wpUploadInp.value = "";
      }
    });
  }

  // Addons / Plugins
  async function loadAddons() {
    try {
      const data = await apiGet("/api/addons");
      const list = data.addons || [];
      if (!list.length) {
        el.addonsList.innerHTML = '<div class="empty small">Không có plugin nào.</div>';
        return;
      }
      let html = "";
      let lastSec = null;
      for (const a of list) {
        const sec = niceAddonSection(a);
        const lbl = niceAddonLabel(a);
        const note = niceAddonNote(a);
        if (sec !== lastSec) {
          lastSec = sec;
          html += `<div class="addon-section">${esc(sec)}</div>`;
        }
        html += `<label class="toggle-row">
          <div class="addon-meta">
            <div class="addon-name">${esc(lbl)}</div>
            <div class="addon-note">${esc(note)}</div>
          </div>
          <input type="checkbox" class="sw" data-addon="${esc(a.id)}" ${a.enabled ? "checked" : ""}>
        </label>`;
      }
      el.addonsList.innerHTML = html;
      el.addonsList.querySelectorAll("[data-addon]").forEach((inp) => {
        inp.onchange = async () => {
          try {
            await apiPostForm("/api/addons/set", { id: inp.dataset.addon, enabled: inp.checked ? 1 : 0 });
            toast(`Đã ${inp.checked ? "bật" : "tắt"} ${inp.dataset.addon} (cần Reboot để áp dụng)`, true);
          } catch (err) {
            inp.checked = !inp.checked;
            toast(`Lỗi plugin: ${err.message}`, false);
          }
        };
      });
    } catch {
      el.addonsList.innerHTML = '<div class="empty small">Không tải được danh sách plugin.</div>';
    }
    loadExtPlugins();
  }

  async function loadExtPlugins() {
    if (!el.extpluginsList) return;
    try {
      const data = await apiGet("/api/extplugins");
      const list = data.plugins || [];
      if (!list.length) {
        el.extpluginsList.innerHTML = `<div class="empty small">${esc(t("extp_empty"))}</div>`;
        return;
      }
      const stLabel = (s) => t(`extp_st_${s}`) || s;
      el.extpluginsList.innerHTML = list.map((p) => {
        const err = p.error ? ` — ${esc(p.error)}` : "";
        return `<div class="extp-card">
          <div class="extp-top">
            <div class="extp-meta">
              <div class="extp-name">${esc(p.name)} <small style="color:var(--dim);font-weight:400">v${esc(p.version)}</small></div>
              <div class="extp-desc">${esc(p.author ? `${p.author} — ${p.description || ""}` : (p.description || p.id))}</div>
            </div>
            <input type="checkbox" class="sw" data-extp-en="${esc(p.id)}" ${p.enabled ? "checked" : ""}>
          </div>
          <div class="extp-row">
            <span class="extp-badge ${esc(p.state)}">${esc(stLabel(p.state))}${err}</span>
            <div class="extp-controls">
              ${p.enabled ? `<label class="extp-auto-lbl"><span>${esc(t("extp_autostart"))}</span><input type="checkbox" class="sw" data-extp-auto="${esc(p.id)}" ${p.autostart ? "checked" : ""}></label>` : ""}
              ${p.state === "loaded" ? `<button type="button" class="mini-btn" data-extp-stop="${esc(p.id)}">${esc(t("extp_stop"))}</button>` : ""}
            </div>
          </div>
        </div>`;
      }).join("");
      el.extpluginsList.querySelectorAll("[data-extp-en]").forEach((inp) => {
        inp.onchange = async () => {
          try {
            await apiPostForm("/api/extplugins/set", { id: inp.dataset.extpEn, enabled: inp.checked ? 1 : 0 });
            setTimeout(loadExtPlugins, 350);
          } catch (err) {
            inp.checked = !inp.checked;
            toast(`Lỗi plugin: ${err.message}`, false);
          }
        };
      });
      el.extpluginsList.querySelectorAll("[data-extp-auto]").forEach((inp) => {
        inp.onchange = async () => {
          try {
            await apiPostForm("/api/extplugins/set", { id: inp.dataset.extpAuto, autostart: inp.checked ? 1 : 0 });
            setTimeout(loadExtPlugins, 450);
          } catch (err) {
            inp.checked = !inp.checked;
            toast(`Lỗi plugin: ${err.message}`, false);
          }
        };
      });
      el.extpluginsList.querySelectorAll("[data-extp-stop]").forEach((btn) => {
        btn.onclick = async () => {
          if (!confirm(t("extp_stop_confirm"))) return;
          try {
            await apiPostForm("/api/extplugins/stop", { id: btn.dataset.extpStop });
            setTimeout(loadExtPlugins, 350);
          } catch (err) {
            toast(`Lỗi dừng plugin: ${err.message}`, false);
          }
        };
      });
    } catch {
      el.extpluginsList.innerHTML = `<div class="empty small">${esc(t("extp_empty"))}</div>`;
    }
  }
  if (el.btnExtpRescan) {
    el.btnExtpRescan.onclick = async () => {
      try {
        await apiPostForm("/api/extplugins/rescan", {});
        toast(uiLang === "vi" ? "Đang quét lại /Plugins/..." : "Rescanning /Plugins/...", true);
        setTimeout(loadExtPlugins, 600);
      } catch (err) {
        toast(`Lỗi quét lại: ${err.message}`, false);
      }
    };
  }

  // Live Logs
  function renderLogs() {
    const q = (el.logFilter.value || "").trim().toLowerCase();
    let txt = rawLogText || "(Chưa có log)";
    if (q) {
      const filtered = txt.split("\n").filter((ln) => ln.toLowerCase().includes(q));
      txt = filtered.length ? filtered.join("\n") : `(Không có dòng log nào chứa "${q}")`;
    }
    const atBottom = el.logView.scrollTop + el.logView.clientHeight >= el.logView.scrollHeight - 24;
    el.logView.textContent = txt;
    if (atBottom) el.logView.scrollTop = el.logView.scrollHeight;
  }

  async function loadLogs() {
    try {
      const data = await apiGet("/api/logs?max=24576");
      rawLogText = data.text || "";
      el.logTosd.checked = !!data.log_to_sd;
      if (el.logAutoDaily && data.auto_daily !== undefined) el.logAutoDaily.checked = !!data.auto_daily;
      el.logPathTxt.textContent = (data.log_to_sd || data.auto_daily) && data.path ? data.path.split("/").pop() : "RAM Buffer";
      renderLogs();
    } catch (err) {
      if (err && err.status === 401) {
        el.logView.textContent = "Cần nhập mã đăng nhập trên màn hình Không dây → SonixLink → Nii của V3 Blade Nii để xem log.";
      } else {
        el.logView.textContent = "Không đọc được log từ V3 Blaze.";
      }
    }
  }

  el.btnLogRefresh.onclick = loadLogs;
  el.logFilter.addEventListener("input", renderLogs);
  el.btnLogCopy.onclick = async () => {
    try {
      await navigator.clipboard.writeText(el.logView.textContent || "");
      toast("Đã copy log vào clipboard!", true);
    } catch {
      toast("Trình duyệt không cho phép copy tự động.", false);
    }
  };

  function syncLogTimer() {
    clearInterval(logTimer);
    logTimer = null;
    if (activeView === "view-sys" && allowControl && isAuthed && el.logAuto.checked) {
      logTimer = setInterval(() => {
        if (!document.hidden) loadLogs();
      }, 2000);
    }
  }
  el.logAuto.onchange = syncLogTimer;

  // YouTube Music session & advanced config (preserved)
  const YT_ERRORS = {
    empty_body: "Bạn chưa chọn file cookies.txt hoặc dán chuỗi cookie.",
    ytmusic_session_file_invalid: "Không đọc được định dạng cookies.txt hoặc thiếu khóa SAPISID.",
    ytmusic_session_storage_error: "Không ghi được phiên vào bộ nhớ V3 Blaze.",
    ytmusic_invalid_session: "Cookie thiếu khóa SAPISID / __Secure-3PAPISID.",
    ytmusic_library_needs_session: "Chưa lưu cookie YouTube Music trên V3 Blaze.",
    ytmusic_session_expired: "Google đã từ chối cookie (hết hạn hoặc chưa đăng nhập music.youtube.com).",
    ytmusic_clock_invalid: "Đồng hồ hệ thống trên V3 Blaze sai ngày giờ — khiến chữ ký SAPISIDHASH bị từ chối.",
    invalid_relay_url: "Địa chỉ Relay phải bắt đầu bằng http:// hoặc https://",
    ytmusic_relay_unauthorized: "Token bảo vệ Relay bị sai hoặc thiếu.",
    invalid_source: "Nguồn phát không hợp lệ.",
  };

  function showYtMsg(node, text, ok) {
    if (!node) return;
    node.textContent = text;
    node.classList.remove("hidden", "ok", "err");
    node.classList.add(ok ? "ok" : "err");
  }

  async function verifyYtSession(autoRun = false) {
    if (!el.ytBadge) return;
    if (el.btnYtVerify) el.btnYtVerify.disabled = true;
    el.ytBadge.textContent = "Đang xác thực với Google…";
    el.ytBadge.classList.remove("on");
    if (!autoRun) {
      showYtMsg(el.ytMsg, "Đang gửi yêu cầu kiểm tra thực tế tới YouTube Music…", true);
    }
    try {
      const r = await fetchAuthAware("/api/ytmusic/verify", { method: "POST" });
      const data = await r.json().catch(() => ({}));
      if (r.ok && data.valid) {
        const acct = data.account_name || data.account_handle || "YouTube";
        el.ytBadge.textContent = `Đã xác thực · ${acct}`;
        el.ytBadge.classList.add("on");
        const countTxt = `${data.liked_count || 0}${data.liked_count >= 8 ? "+" : ""}`;
        showYtMsg(
          el.ytMsg,
          `Phiên đăng nhập chính xác! Tài khoản: ${acct}` +
            (data.account_handle && data.account_handle !== acct ? ` (${data.account_handle})` : "") +
            ` — Đọc được ${countTxt} bài trong mục Yêu thích.`,
          true
        );
      } else {
        el.ytBadge.textContent = "Phiên lỗi / hết hạn";
        el.ytBadge.classList.remove("on");
        let detail = "";
        if (data.clock_ok === false) {
          detail = YT_ERRORS.ytmusic_clock_invalid + ` (epoch: ${data.device_time || 0})`;
        } else if (data.error === "ytmusic_session_expired") {
          detail =
            `${YT_ERRORS.ytmusic_session_expired}` +
            (data.http_status ? ` [HTTP ${data.http_status}]` : "") +
            " Hãy đăng nhập lại music.youtube.com và xuất cookie mới.";
        } else {
          detail =
            (YT_ERRORS[data.error] || data.error || "Không xác thực được phiên đăng nhập.") +
            (data.http_status ? ` [HTTP ${data.http_status}]` : "");
        }
        showYtMsg(el.ytMsg, detail, false);
      }
    } catch {
      el.ytBadge.textContent = "Lỗi kết nối";
      el.ytBadge.classList.remove("on");
      showYtMsg(el.ytMsg, "Mất kết nối tới V3 Blaze khi kiểm tra phiên.", false);
    } finally {
      if (el.btnYtVerify) el.btnYtVerify.disabled = false;
    }
  }

  async function loadYtStatus() {
    if (!el.ytBadge) return;
    try {
      const st = await apiGet("/api/ytmusic/status");
      const modeLbl = st.auth_mode === "oauth" ? "OAuth" : "Cookie";
      el.ytBadge.textContent = st.signed_in
        ? (uiLang === "en" ? `Signed in (${modeLbl})` : `Đã lưu phiên (${modeLbl})`)
        : (uiLang === "en" ? "Signed out" : "Chưa đăng nhập");
      el.ytBadge.classList.toggle("on", !!st.signed_in);
      if (el.ytKeepalive && typeof st.keepalive === "boolean") el.ytKeepalive.checked = st.keepalive;
      if (el.ytOauthCid && st.oauth_client_id && !el.ytOauthCid.value) el.ytOauthCid.value = st.oauth_client_id;
      if (el.ytOauthSetup && !st.oauth_configured) el.ytOauthSetup.open = true;
      if (el.btnYtLogout) el.btnYtLogout.classList.toggle("hidden", !st.signed_in);
      if (el.btnYtVerify) el.btnYtVerify.classList.toggle("hidden", !st.signed_in);
      if (el.ytSource && st.source) {
        const isCustom = /^https?:\/\//i.test(st.source);
        el.ytSource.value = isCustom ? "custom" : st.source;
        if (el.ytCustomInst && isCustom) el.ytCustomInst.value = st.source;
        if (el.ytCustomInstWrap) el.ytCustomInstWrap.classList.toggle("hidden", !isCustom);
      }
      if (el.ytRelay && typeof st.relay_base === "string") el.ytRelay.value = st.relay_base;
      if (el.ytRelayTokenState) {
        el.ytRelayTokenState.textContent = st.has_relay_token ? "Đã đặt" : "Chưa đặt";
        el.ytRelayTokenState.classList.toggle("on", !!st.has_relay_token);
      }
      if (el.ytRelayToken) {
        el.ytRelayToken.placeholder = st.has_relay_token ? "Đã lưu token (để trống để giữ nguyên)" : "Nhập token (tuỳ chọn)";
      }
      if (el.ytApiKey) {
        el.ytApiKey.placeholder = st.has_api_key ? "Đã lưu API Key (để trống để giữ nguyên)" : "AIza...";
      }
    } catch (err) {
      const code = err && err.message ? ` (${err.message})` : "";
      el.ytBadge.textContent = `Không đọc được${code}`;
      el.ytBadge.classList.remove("on");
    }
  }

  async function submitYtCookie(rawText) {
    const trimmed = (rawText || "").trim();
    if (!trimmed) {
      showYtMsg(el.ytMsg, YT_ERRORS.empty_body, false);
      return;
    }
    el.btnYtSave.disabled = true;
    try {
      const r = await fetchAuthAware("/api/ytmusic/session", {
        method: "POST",
        headers: { "Content-Type": "text/plain; charset=utf-8" },
        body: trimmed,
      });
      const data = await r.json().catch(() => ({}));
      if (r.ok && data.ok) {
        el.ytCookie.value = "";
        el.ytFile.value = "";
        el.ytFilename.textContent = "Đã nạp thành công";
        showYtMsg(el.ytMsg, "Đã lưu cookie! Đang tự động xác thực với YouTube Music…", true);
        await loadYtStatus();
        await verifyYtSession(true);
      } else {
        showYtMsg(el.ytMsg, YT_ERRORS[data.error] || data.error || "Lưu phiên thất bại.", false);
        loadYtStatus();
      }
    } catch {
      showYtMsg(el.ytMsg, "Mất kết nối tới V3 Blaze.", false);
    } finally {
      el.btnYtSave.disabled = false;
    }
  }

  if (el.btnYtVerify) el.btnYtVerify.onclick = () => verifyYtSession(false);

  if (el.ytFile) {
    el.ytFile.addEventListener("change", async () => {
      const f = el.ytFile.files && el.ytFile.files[0];
      if (!f) return;
      el.ytFilename.textContent = f.name;
      try {
        const txt = await f.text();
        el.ytCookie.value = txt;
        showYtMsg(el.ytMsg, `Đã đọc "${f.name}" — bấm "Lưu & Kích hoạt phiên" để gửi tới V3 Blaze.`, true);
      } catch {
        showYtMsg(el.ytMsg, "Không đọc được file đã chọn.", false);
      }
    });
  }
  if (el.btnYtSave) el.btnYtSave.onclick = () => submitYtCookie(el.ytCookie.value);

  // YouTube Music auth tabs + Google TV OAuth Device Code sign-in
  let ytOauthPollTimer = null;
  function stopYtOauthPoll() {
    if (ytOauthPollTimer) {
      clearInterval(ytOauthPollTimer);
      ytOauthPollTimer = null;
    }
    if (el.btnYtOauthCancel) el.btnYtOauthCancel.classList.add("hidden");
    if (el.btnYtOauthStart) el.btnYtOauthStart.disabled = false;
  }
  document.querySelectorAll("[data-yt-tab]").forEach((btn) => {
    btn.onclick = () => {
      const target = btn.dataset.ytTab;
      document.querySelectorAll("[data-yt-tab]").forEach((b) => b.classList.toggle("active", b === btn));
      if (el.ytPaneOauth) el.ytPaneOauth.classList.toggle("hidden", target !== "oauth");
      if (el.ytPaneCookie) el.ytPaneCookie.classList.toggle("hidden", target !== "cookie");
    };
  });
  if (el.btnYtOauthSave) {
    el.btnYtOauthSave.onclick = async () => {
      const cid = el.ytOauthCid ? el.ytOauthCid.value.trim() : "";
      const csec = el.ytOauthCsec ? el.ytOauthCsec.value.trim() : "";
      if (!cid || !csec) {
        showYtMsg(el.ytMsg, uiLang === "en" ? "Please enter both Client ID and Client Secret." : "Hãy nhập đủ cả Client ID và Client Secret.", false);
        return;
      }
      el.btnYtOauthSave.disabled = true;
      try {
        const r = await fetchAuthAware("/api/ytmusic/oauth/config", {
          method: "POST",
          headers: { "Content-Type": "text/plain; charset=utf-8" },
          body: `client_id=${cid}\nclient_secret=${csec}`,
        });
        const data = await r.json().catch(() => ({}));
        if (r.ok && data.ok) {
          if (el.ytOauthCsec) el.ytOauthCsec.value = "";
          if (el.ytOauthSetup) el.ytOauthSetup.open = false;
          showYtMsg(el.ytMsg, uiLang === "en" ? "OAuth Client saved! Click Start Google Sign-In." : "Đã lưu OAuth Client! Nhấn Bắt đầu đăng nhập Google.", true);
          loadYtStatus();
        } else {
          const msg = r.status === 404
            ? (uiLang === "en"
              ? "API /api/ytmusic/oauth/config returned 404 — your V3 firmware binary (sonix_player) is older than this WebUI. Please clean rebuild and reflash."
              : "Lỗi 404 (/api/ytmusic/oauth/config) — file chạy sonix_player trên máy V3 cũ hơn giao diện WebUI này. Hãy build sạch lại và flash lại firmware mới.")
            : (data.error || "Failed to save OAuth client.");
          showYtMsg(el.ytMsg, msg, false);
        }
      } catch {
        showYtMsg(el.ytMsg, uiLang === "en" ? "Connection lost." : "Mất kết nối tới V3 Blaze.", false);
      } finally {
        el.btnYtOauthSave.disabled = false;
      }
    };
  }
  if (el.btnYtOauthCopy) {
    el.btnYtOauthCopy.onclick = () => {
      const code = el.ytOauthCode ? el.ytOauthCode.textContent.trim() : "";
      if (code && navigator.clipboard) {
        navigator.clipboard.writeText(code).then(() => toast(uiLang === "en" ? "Code copied!" : "Đã sao chép mã!", true)).catch(() => {});
      }
    };
  }
  if (el.btnYtOauthCancel) {
    el.btnYtOauthCancel.onclick = () => {
      stopYtOauthPoll();
      if (el.ytOauthBox) el.ytOauthBox.classList.add("hidden");
    };
  }
  if (el.btnYtOauthStart) {
    el.btnYtOauthStart.onclick = async () => {
      stopYtOauthPoll();
      el.btnYtOauthStart.disabled = true;
      showYtMsg(el.ytMsg, uiLang === "en" ? "Requesting Google sign-in code..." : "Đang lấy mã đăng nhập từ Google...", true);
      try {
        const r = await fetchAuthAware("/api/ytmusic/oauth/start", { method: "POST" });
        const data = await r.json().catch(() => ({}));
        if (!r.ok || !data.ok) {
          el.btnYtOauthStart.disabled = false;
          if (data.error === "ytmusic_oauth_no_client" && el.ytOauthSetup) el.ytOauthSetup.open = true;
          showYtMsg(
            el.ytMsg,
            data.error === "ytmusic_oauth_no_client"
              ? (uiLang === "en" ? "Enter your Google TV OAuth Client ID & Secret first." : "Hãy nhập Google TV OAuth Client ID & Secret trước.")
              : (data.error || "Could not start Google OAuth."),
            false
          );
          return;
        }
        if (el.ytOauthCode) el.ytOauthCode.textContent = data.user_code || "----";
        if (el.ytOauthLink && data.verification_url) el.ytOauthLink.href = data.verification_url;
        if (el.ytOauthBox) el.ytOauthBox.classList.remove("hidden");
        if (el.btnYtOauthCancel) el.btnYtOauthCancel.classList.remove("hidden");
        showYtMsg(el.ytMsg, uiLang === "en" ? "Open google.com/device and enter the code above." : "Mở google.com/device và nhập mã hiển thị phía trên.", true);
        let intervalMs = Math.max(4, Number(data.interval || 5)) * 1000;
        const pollTick = async () => {
          try {
            const pr = await fetchAuthAware("/api/ytmusic/oauth/poll", { method: "POST" });
            const pd = await pr.json().catch(() => ({}));
            if (pd.status === "ok") {
              stopYtOauthPoll();
              if (el.ytOauthBox) el.ytOauthBox.classList.add("hidden");
              showYtMsg(el.ytMsg, uiLang === "en" ? "Signed in to YouTube Music with Google OAuth!" : "Đã đăng nhập YouTube Music bằng Google OAuth!", true);
              await loadYtStatus();
              await verifyYtSession(true);
            } else if (pd.status === "slow_down") {
              clearInterval(ytOauthPollTimer);
              intervalMs += 5000;
              ytOauthPollTimer = setInterval(pollTick, intervalMs);
            } else if (pd.status === "expired" || pd.status === "denied" || pd.status === "error") {
              stopYtOauthPoll();
              showYtMsg(el.ytMsg, pd.error || pd.status, false);
            }
          } catch { /* keep polling */ }
        };
        ytOauthPollTimer = setInterval(pollTick, intervalMs);
      } catch {
        el.btnYtOauthStart.disabled = false;
        showYtMsg(el.ytMsg, uiLang === "en" ? "Connection lost." : "Mất kết nối tới V3 Blaze.", false);
      }
    };
  }
  if (el.btnYtLogout) {
    el.btnYtLogout.onclick = async () => {
      try {
        stopYtOauthPoll();
        if (el.ytOauthBox) el.ytOauthBox.classList.add("hidden");
        const r = await fetchAuthAware("/api/ytmusic/logout", { method: "POST" });
        showYtMsg(el.ytMsg, r.ok ? "Đã đăng xuất YouTube Music khỏi V3 Blade Nii." : "Không thể đăng xuất.", r.ok);
        loadYtStatus();
      } catch {
        showYtMsg(el.ytMsg, "Mất kết nối tới V3 Blaze.", false);
      }
    };
  }
  if (el.ytRelayTokenClear) {
    el.ytRelayTokenClear.onclick = async () => {
      el.ytRelayTokenClear.disabled = true;
      try {
        const r = await fetchAuthAware("/api/ytmusic/config", {
          method: "POST",
          headers: { "Content-Type": "text/plain; charset=utf-8" },
          body: "clear_relay_token=1",
        });
        const data = await r.json().catch(() => ({}));
        if (r.ok && data.ok) {
          if (el.ytRelayToken) el.ytRelayToken.value = "";
          showYtMsg(el.ytCfgMsg, "Đã xoá token bảo vệ Relay.", true);
          loadYtStatus();
        } else {
          showYtMsg(el.ytCfgMsg, YT_ERRORS[data.error] || data.error || "Xoá token thất bại.", false);
        }
      } catch {
        showYtMsg(el.ytCfgMsg, "Mất kết nối tới V3 Blaze.", false);
      } finally {
        el.ytRelayTokenClear.disabled = false;
      }
    };
  }
  if (el.ytSource && el.ytCustomInstWrap) {
    el.ytSource.addEventListener("change", () => {
      el.ytCustomInstWrap.classList.toggle("hidden", el.ytSource.value !== "custom");
    });
  }
  if (el.btnYtCfg) {
    el.btnYtCfg.onclick = async () => {
      let srcVal = el.ytSource.value;
      if (srcVal === "custom") {
        const customUrl = el.ytCustomInst ? el.ytCustomInst.value.trim() : "";
        if (!/^https?:\/\/.+/i.test(customUrl)) {
          showYtMsg(el.ytCfgMsg, uiLang === "en" ? "Enter a valid http:// or https:// Invidious URL." : "Nhập URL Invidious hợp lệ (http:// hoặc https://).", false);
          return;
        }
        srcVal = customUrl;
      }
      const lines = [`source=${srcVal}`, `relay_base=${el.ytRelay.value.trim()}`];
      const rtok = el.ytRelayToken ? el.ytRelayToken.value.trim() : "";
      if (rtok) lines.push(`relay_token=${rtok}`);
      const key = el.ytApiKey.value.trim();
      if (key) lines.push(`api_key=${key}`);
      el.btnYtCfg.disabled = true;
      try {
        const r = await fetchAuthAware("/api/ytmusic/config", {
          method: "POST",
          headers: { "Content-Type": "text/plain; charset=utf-8" },
          body: lines.join("\n"),
        });
        const data = await r.json().catch(() => ({}));
        if (r.ok && data.ok) {
          if (el.ytRelayToken) el.ytRelayToken.value = "";
          el.ytApiKey.value = "";
          showYtMsg(el.ytCfgMsg, "Đã lưu cấu hình YouTube Music!", true);
          loadYtStatus();
        } else {
          showYtMsg(el.ytCfgMsg, YT_ERRORS[data.error] || data.error || "Lưu cấu hình thất bại.", false);
        }
      } catch {
        showYtMsg(el.ytCfgMsg, "Mất kết nối tới V3 Blaze.", false);
      } finally {
        el.btnYtCfg.disabled = false;
      }
    };
  }
  // Tidal & Qobuz stock firmware key extraction
  let skPollTimer = null;
  const SK_ERRORS = {
    no_stock_file: "Không tìm thấy tệp v3_analog_2025.upt.stock trên thẻ microSD (thư mục gốc hoặc /stock/).",
    no_source: "Chưa tìm thấy tệp firmware gốc trên thẻ microSD. Hãy chép v3_analog_2025.upt.stock vào gốc thẻ nhớ hoặc /stock/.",
    no_space: "Không đủ dung lượng trống (cần ~48 MB).",
    download_failed: "Không thể tải firmware gốc từ URL tùy chỉnh.",
    extract_failed: "Không thể trích xuất khóa từ tệp firmware đã chọn.",
    save_failed: "Không thể lưu streaming-keys.ini.",
    cancelled: "Đã hủy trích xuất.",
  };

  function showSkMsg(text, ok) {
    if (!el.skMsg) return;
    el.skMsg.textContent = text;
    el.skMsg.classList.remove("hidden", "ok", "err");
    el.skMsg.classList.add(ok ? "ok" : "err");
  }

  function renderStockkeysStatus(st, showDone = false) {
    if (el.skSdBadge) {
      el.skSdBadge.textContent = st.sd_candidate ? "Đã tìm thấy FW gốc" : "Chưa có v3_analog_2025.upt.stock";
      el.skSdBadge.classList.toggle("on", !!st.sd_candidate);
    }
    if (el.skTidalBadge) el.skTidalBadge.textContent = st.has_tidal ? "Đã sẵn sàng" : "Chưa có khóa";
    if (el.skQobuzBadge) el.skQobuzBadge.textContent = st.has_qobuz ? "Đã sẵn sàng" : "Chưa có khóa";
    if (el.btnSkExtract) el.btnSkExtract.disabled = !!st.busy || !st.sd_candidate;

    if (st.busy) {
      const phLabel = st.phase === "extracting"
        ? "Đang trích xuất khóa Tidal & Qobuz từ v3_analog_2025.upt.stock..."
        : st.phase === "downloading"
          ? "Đang tải firmware gốc..."
          : "Đang quét thẻ nhớ microSD...";
      showSkMsg(phLabel, true);
      if (!skPollTimer) skPollTimer = setInterval(() => loadStockkeysStatus(true), 600);
      return;
    }

    if (skPollTimer) {
      clearInterval(skPollTimer);
      skPollTimer = null;
    }
    if (showDone && st.state === "finished") {
      if (st.result === "ok") {
        showSkMsg("Đã trích xuất và nạp khóa Tidal & Qobuz thành công! Bạn có thể xóa v3_analog_2025.upt.stock để tiết kiệm dung lượng.", true);
      } else {
        const msg = SK_ERRORS[st.result] || ("Trích xuất thất bại: " + (st.error || st.result));
        showSkMsg(msg, false);
      }
    }
  }

  async function loadStockkeysStatus(showDone = false) {
    if (!el.skSdBadge) return;
    try {
      const st = await apiGet("/api/stockkeys/status");
      renderStockkeysStatus(st, showDone);
    } catch {
      if (el.skSdBadge) el.skSdBadge.textContent = "Không đọc được";
    }
  }

  if (el.btnSkRefresh) el.btnSkRefresh.onclick = () => loadStockkeysStatus(true);
  if (el.btnSkExtract) {
    el.btnSkExtract.onclick = async () => {
      el.btnSkExtract.disabled = true;
      showSkMsg("Đang bắt đầu trích xuất khóa từ thẻ nhớ microSD...", true);
      try {
        const r = await fetchAuthAware("/api/stockkeys/extract", { method: "POST" });
        const data = await r.json().catch(() => ({}));
        if (!r.ok || data.ok === false) {
          showSkMsg(SK_ERRORS[data.error] || data.error || `HTTP ${r.status}`, false);
          await loadStockkeysStatus(false);
          return;
        }
        await loadStockkeysStatus(true);
        if (!skPollTimer) skPollTimer = setInterval(() => loadStockkeysStatus(true), 600);
      } catch {
        showSkMsg("Mất kết nối tới V3 Blade Nii.", false);
        el.btnSkExtract.disabled = false;
      }
    };
  }

  if (el.btnJumpYt) {
    el.btnJumpYt.onclick = () => {
      const ctrlTab = document.querySelector('.tab[data-view="view-ctrl"]');
      if (ctrlTab) ctrlTab.click();
      setTimeout(() => {
        if (el.ytCard) el.ytCard.scrollIntoView({ behavior: "smooth", block: "start" });
      }, 60);
    };
  }

  // Bottom tabs
  document.querySelectorAll(".tab").forEach((tab) => {
    tab.onclick = () => {
      activeView = tab.dataset.view;
      document.querySelectorAll(".tab").forEach((t) => t.classList.toggle("active", t === tab));
      document.querySelectorAll(".view").forEach((v) => v.classList.toggle("active", v.id === activeView));
      syncPlayerTheme(curState);
      syncLogTimer();
      if (activeView === "view-lib") {
        if (activeLTab === "files") loadFolder(curFolder);
        else if (activeLTab === "queue") loadQueue();
        else if (activeLTab === "history") loadHistory();
        else if (activeLTab === "favs") loadFavs();
        else loadPlaylists();
      } else if (activeView === "view-audio") {
        if (allowControl && isAuthed) loadAudio();
      } else if (activeView === "view-ctrl") {
        if (allowControl && isAuthed) { loadSettings(); loadKeymap(); loadAddons(); loadFonts(); loadWallpapers(); loadYtStatus(); loadStockkeysStatus(); }
      } else if (activeView === "view-sys") {
        if (allowControl && isAuthed) { loadSettings(); loadLogs(); }
      }
    };
  });

  // Library subtabs
  document.querySelectorAll("[data-ltab]").forEach((btn) => {
    btn.onclick = () => {
      activeLTab = btn.dataset.ltab;
      document.querySelectorAll("[data-ltab]").forEach((b) => b.classList.toggle("active", b === btn));
      el.paneFiles.classList.toggle("hidden", activeLTab !== "files");
      el.qList.classList.toggle("hidden", activeLTab !== "queue");
      el.hList.classList.toggle("hidden", activeLTab !== "history");
      el.libFavs.classList.toggle("hidden", activeLTab !== "favs");
      el.libPlaylists.classList.toggle("hidden", activeLTab !== "playlists");
      if (activeLTab === "files") loadFolder(curFolder);
      else if (activeLTab === "queue") loadQueue();
      else if (activeLTab === "history") loadHistory();
      else if (activeLTab === "favs") loadFavs();
      else loadPlaylists();
    };
  });

  (async () => {
    applyLang(uiLang, false);
    await checkAuthStatus();
    const m = /^#([A-Za-z0-9]{6})$/.exec(window.location.hash || "");
    if (m) {
      try {
        history.replaceState(null, "", window.location.pathname + window.location.search);
      } catch {
        // ignore
      }
      if (allowControl) {
        const ok = await loginWithCode(m[1], true);
        if (ok) toast("Đã mở khóa điều khiển qua mã QR!", true);
        else toast("Mã QR hết hạn hoặc không hợp lệ.", false);
      } else {
        toast("Điều khiển qua Web đang TẮT trên V3 Blade Nii.", false);
      }
    }
    loadInfo();
    pollState(true);
    setInterval(() => pollState(false), 1000);
    setInterval(() => {
      if (document.hidden) return;
      if (curState.state !== 1 && Date.now() - lastUserActMs > 25 * 60 * 1000) return;
      checkAuthStatus();
    }, 10000);
    document.addEventListener("visibilitychange", () => {
      if (!document.hidden) {
        lastUserActMs = Date.now();
        pollIdleSkip = 0;
        pollState(true);
        checkAuthStatus();
        if (activeView === "view-sys" && allowControl && isAuthed && el.logAuto.checked) {
          loadLogs();
        }
      }
    });
  })();
})();
