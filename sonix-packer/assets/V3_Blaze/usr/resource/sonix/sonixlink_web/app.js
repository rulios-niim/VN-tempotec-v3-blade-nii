(() => {
  "use strict";

  const $ = (id) => document.getElementById(id);
  const el = {
    dot: $("conn-dot"),
    devName: $("dev-name"),
    batTxt: $("battery-txt"),
    banner: $("offline-banner"),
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
    fileSearch: $("file-search"),
    fileUpload: $("file-upload"),
    btnMkdir: $("btn-mkdir"),
    btnFileRefresh: $("btn-file-refresh"),
    fCrumb: $("folder-crumb"),
    fPath: $("folder-path"),
    btnFolderUp: $("btn-folder-up"),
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
    audAutoeq: $("aud-autoeq"),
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
    setAccent: $("set-accent"),
    btnAccentApply: $("btn-accent-apply"),
    ledEn: $("led-en"),
    ledStealth: $("led-stealth"),
    ledIdleoff: $("led-idleoff"),
    ledBright: $("led-bright"),
    ledBrightTxt: $("led-bright-txt"),
    addonsList: $("addons-list"),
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
    ytMsg: $("yt-msg"),
    ytSource: $("yt-source"),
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
    setLibGrid: $("set-lib-grid"),
    infoTracks: $("info-tracks"),
    infoBat: $("info-bat"),
    infoMode: $("info-mode"),
    infoUptime: $("info-uptime"),
    infoSd: $("info-sd"),
    infoRam: $("info-ram"),
    ramFill: $("ram-fill"),
    btnScreenToggle: $("btn-screen-toggle"),
    btnScreenshot: $("btn-screenshot"),
    btnRescan: $("btn-rescan"),
    setShotEn: $("set-shot-en"),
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
    btnAuthPill: $("btn-auth-pill"),
    authModal: $("auth-modal"),
    authCodeInput: $("auth-code-input"),
    authErr: $("auth-err"),
    btnAuthSubmit: $("btn-auth-submit"),
    btnAuthCancel: $("btn-auth-cancel"),
    toast: $("toast"),
  };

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
  };
  const ADDON_NOTE_VI = {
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
  const TXT_EXT = new Set(["txt", "log", "ini", "cfg", "lrc", "json", "xml", "css", "js", "html", "htm", "csv", "md", "conf"]);

  let curState = {};
  let seeking = false;
  let volDragging = false;
  let lastArtPath = null;
  let activeView = "view-now";
  let activeLTab = "files";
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
        box.innerHTML = `<div class="lock-gate-card">
          <div class="lock-gate-icon"><svg viewBox="0 0 24 24" width="24" height="24" fill="none" stroke="currentColor" stroke-width="2"><path d="M1 12s4-8 11-8 11 8 11 8-4 8-11 8-11-8-11-8z"/><circle cx="12" cy="12" r="3"/></svg></div>
          <h3>Chế độ chỉ xem</h3>
          <p>Điều khiển nâng cao qua Web UI đang <strong>TẮT</strong> trên V3 Blade Nii để bảo vệ thiết bị khi dùng Wi-Fi công cộng.<br>Dù có mã đúng vẫn chỉ xem được thông tin phát nhạc.</p>
          <p style="margin-bottom:0;font-size:11.5px">Hãy vào mục <strong>SonixLink</strong> trên máy và bật <strong>Cho phép điều khiển qua Web</strong> nếu bạn muốn chỉnh cài đặt.</p>
        </div>`;
      } else {
        const lockNote = lockoutSec > 0
          ? `<div class="yt-msg err">Nhập sai quá nhiều lần. Vui lòng thử lại sau <strong>${lockoutSec}s</strong>.</div>`
          : `<div class="yt-msg err hidden" data-gate-err></div>`;
        box.innerHTML = `<div class="lock-gate-card">
          <div class="lock-gate-icon"><svg viewBox="0 0 24 24" width="24" height="24" fill="none" stroke="currentColor" stroke-width="2"><rect x="3" y="11" width="18" height="11" rx="2"/><path d="M7 11V7a5 5 0 0 1 10 0v4"/></svg></div>
          <h3>Khu vực được bảo vệ</h3>
          <p>Nhập mã 6 ký tự đang hiển thị trên màn hình <strong>SonixLink</strong> của V3 Blade Nii để mở khóa âm thanh, cài đặt, plugin, tệp và nhật ký.</p>
          <input type="text" class="auth-input" data-gate-input maxlength="6" autocomplete="off" autocapitalize="characters" spellcheck="false" placeholder="A2B3C4" ${lockoutSec > 0 ? "disabled" : ""}>
          ${lockNote}
          <div class="yt-actions">
            <button class="action-btn" data-gate-submit type="button" ${lockoutSec > 0 ? "disabled" : ""}>Mở khóa</button>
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
        el.btnAuthPill.textContent = "Chỉ xem";
        el.btnAuthPill.classList.add("viewonly");
      } else if (isAuthed) {
        el.btnAuthPill.textContent = "Đã mở khóa";
        el.btnAuthPill.classList.add("unlocked");
      } else {
        el.btnAuthPill.textContent = "Đang khóa";
        el.btnAuthPill.classList.add("locked");
      }
    }
    renderLockGates();
  }

  function onUnlockedRefresh() {
    if (!allowControl || !isAuthed) return;
    if (activeView === "view-audio") loadAudio();
    else if (activeView === "view-ctrl") { loadSettings(); loadAddons(); loadYtStatus(); loadStockkeysStatus(); }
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
      if (!silent) setErr(errNode, "Mã đăng nhập gồm đúng 6 ký tự trên màn hình SonixLink.");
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
        toast("Hãy bật 'Cho phép điều khiển qua Web' trong SonixLink trên V3 Blade Nii.", false);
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
      toast("Chế độ chỉ xem — Bật điều khiển qua Web trong SonixLink trên máy.", false);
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

  function updateUI(s) {
    curState = s;
    if (s.accent) {
      document.documentElement.style.setProperty("--accent", s.accent);
    }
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
      if (artPath) {
        el.coverImg.src = `/api/cover?path=${encodeURIComponent(artPath)}&t=${Date.now()}`;
      } else {
        el.coverImg.classList.add("hidden");
        el.coverFallback.classList.remove("hidden");
      }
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

  async function pollState() {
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
      if (el.infoOs) el.infoOs.textContent = info.os_version || info.firmware || "V3 Blade Nii 2.4.1";
      el.infoModel.textContent = info.model || "TempoTec V3 Blaze";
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
  async function loadQueue() {
    el.qList.innerHTML = '<div class="empty">Đang tải hàng đợi...</div>';
    try {
      const q = await apiGet("/api/queue?limit=80");
      const items = q.items || [];
      if (!items.length) {
        el.qList.innerHTML = '<div class="empty">Hàng đợi trống</div>';
        return;
      }
      el.qList.innerHTML = items
        .map((it) => {
          const name = it.title || (it.path ? it.path.split("/").pop() : "Track");
          const cur = it.index === q.position;
          return `<div class="row ${cur ? "current" : ""}">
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
        const icon = entry.dir ? "📁" : AUDIO_EXT.has(ext) ? "🎵" : IMG_EXT.has(ext) ? "🖼" : TXT_EXT.has(ext) ? "📄" : "📦";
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

  async function loadFolder(path = "") {
    el.libFolders.innerHTML = '<div class="empty">Đang đọc thẻ nhớ...</div>';
    try {
      const url = path ? `/api/browse?path=${encodeURIComponent(path)}` : "/api/browse";
      const data = await apiGet(url);
      folderRoot = data.root || folderRoot;
      curFolder = data.path || "";
      folderParent = data.parent || "";
      folderEntries = data.entries || [];
      el.fPath.textContent = curFolder || "/";
      el.btnFolderUp.classList.toggle("hidden", !folderParent);
      renderFolders();
    } catch {
      el.libFolders.innerHTML = '<div class="empty">Không thể đọc thư mục thẻ nhớ</div>';
    }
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
  el.fileUpload.addEventListener("change", async () => {
    const f = el.fileUpload.files && el.fileUpload.files[0];
    if (!f) return;
    if (f.size > 4 * 1024 * 1024) {
      toast("File quá lớn (tối đa 4 MB trên SonixLink; file nhạc lớn hãy dùng Wi-Fi Transfer)", false);
      el.fileUpload.value = "";
      return;
    }
    toast(`Đang tải lên ${f.name}...`, true);
    try {
      const url = `/api/file/upload?dir=${encodeURIComponent(curFolder || folderRoot)}&name=${encodeURIComponent(f.name)}`;
      const r = await fetchAuthAware(url, { method: "POST", body: f });
      const data = await r.json().catch(() => ({}));
      if (!r.ok || !data.ok) throw new Error(data.error || `HTTP ${r.status}`);
      toast(`Đã tải lên ${f.name} (${fmtSize(data.size)})`, true);
      loadFolder(curFolder);
    } catch (err) {
      toast(`Upload lỗi: ${err.message}`, false);
    } finally {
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
    el.eqSliders.innerHTML = (eq.bands || [])
      .map((b) => {
        const fl = b.freq >= 1000 ? `${(b.freq / 1000).toFixed(b.freq % 1000 === 0 ? 0 : 1)} kHz` : `${b.freq} Hz`;
        const db = (b.tenths / 10).toFixed(1);
        return `<div class="slider-row">
          <span>${fl}</span>
          <input type="range" min="-120" max="120" step="5" value="${b.tenths}" data-eq="${b.index}">
          <strong id="eq-v-${b.index}">${b.tenths > 0 ? "+" : ""}${db}</strong>
        </div>`;
      })
      .join("");
    el.eqSliders.querySelectorAll("[data-eq]").forEach((inp) => {
      const idx = inp.dataset.eq;
      inp.addEventListener("input", () => {
        const v = Number(inp.value);
        $(`eq-v-${idx}`).textContent = `${v > 0 ? "+" : ""}${(v / 10).toFixed(1)}`;
        debouncedAudioBand({ eq_band: idx, eq_tenths: v });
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
  el.audAutoeq.onchange = () => postAudio({ autoeq_out: el.audAutoeq.checked ? 1 : 0 }, false);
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
      if (el.setLibGrid) el.setLibGrid.checked = !!s.browse_grid;
      if (s.accent) el.setAccent.value = s.accent;
      el.ledEn.checked = !!s.led_enabled;
      el.ledStealth.checked = !!s.led_stealth;
      el.ledIdleoff.checked = !!s.led_idle_off;
      el.ledBright.value = s.led_brightness ?? 3;
      el.ledBrightTxt.textContent = `${s.led_brightness ?? 3}/5`;
      el.setShotEn.checked = !!s.screenshot_enabled;
      el.logTosd.checked = !!s.log_to_sd;
      el.logPathTxt.textContent = s.log_to_sd && s.log_path ? s.log_path.split("/").pop() : "RAM Buffer";
      el.infoSd.textContent = s.sd_writable ? "Ghi được (R/W)" : "Chỉ đọc (Read-Only)";
      el.infoUptime.textContent = fmtUptime(s.uptime_sec || 0);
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
  el.setLayout.onchange = () => postSettings({ player_layout: el.setLayout.value }, "Đã đổi giao diện Player");
  el.setAuraLight.onchange = () => postSettings({ aura_light: el.setAuraLight.checked ? 1 : 0 }, "Đã đổi chế độ Aura");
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
  if (el.setLibGrid) el.setLibGrid.onchange = () => postSettings({ browse_grid: el.setLibGrid.checked ? 1 : 0 }, "Đã cập nhật dạng hiển thị thư viện");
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
    el.ledBrightTxt.textContent = `${el.ledBright.value}/5`;
  });
  el.ledBright.onchange = () => postSettings({ led_brightness: el.ledBright.value }, "Đã đổi độ sáng LED");
  el.setShotEn.onchange = () => postSettings({ screenshot_enabled: el.setShotEn.checked ? 1 : 0 }, "Đã cập nhật phím tắt chụp màn hình");
  el.logTosd.onchange = () => postSettings({ log_to_sd: el.logTosd.checked ? 1 : 0 }, "Đã cập nhật ghi log ra microSD");

  el.btnScreenToggle.onclick = () => postSystem("screen_toggle", "Đã bật/tắt màn hình V3");
  el.btnScreenshot.onclick = () => postSystem("screenshot", "Đã yêu cầu chụp màn hình (lưu ở /Screenshots/)");
  el.btnRescan.onclick = () => {
    sendCmd("do=scan");
    toast("Đã bắt đầu quét lại thẻ nhớ microSD!", true);
  };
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
      el.logPathTxt.textContent = data.log_to_sd && data.path ? data.path.split("/").pop() : "RAM Buffer";
      renderLogs();
    } catch (err) {
      if (err && err.status === 401) {
        el.logView.textContent = "Cần nhập mã đăng nhập trên màn hình SonixLink của V3 Blaze để xem log.";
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
      logTimer = setInterval(loadLogs, 2000);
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
      el.ytBadge.textContent = st.signed_in ? "Đã lưu cookie (chưa kiểm tra)" : "Chưa đăng nhập";
      el.ytBadge.classList.toggle("on", !!st.signed_in);
      if (el.btnYtLogout) el.btnYtLogout.classList.toggle("hidden", !st.signed_in);
      if (el.btnYtVerify) el.btnYtVerify.classList.toggle("hidden", !st.signed_in);
      if (el.ytSource && st.source) el.ytSource.value = st.source;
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
  if (el.btnYtLogout) {
    el.btnYtLogout.onclick = async () => {
      try {
        const r = await fetchAuthAware("/api/ytmusic/logout", { method: "POST" });
        showYtMsg(el.ytMsg, r.ok ? "Đã đăng xuất YouTube Music khỏi V3 Blaze." : "Không thể đăng xuất.", r.ok);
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
  if (el.btnYtCfg) {
    el.btnYtCfg.onclick = async () => {
      const lines = [`source=${el.ytSource.value}`, `relay_base=${el.ytRelay.value.trim()}`];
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
        if (allowControl && isAuthed) { loadSettings(); loadAddons(); loadYtStatus(); loadStockkeysStatus(); }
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
    pollState();
    setInterval(pollState, 1000);
    setInterval(checkAuthStatus, 10000);
  })();
})();
