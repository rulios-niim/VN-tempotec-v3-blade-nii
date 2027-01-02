/**
 * TempoTec Variations V1 — Interactive Browser Emulator Frontend
 *
 * Dual-runtime architecture:
 *   1) In-Browser WebAssembly Mode (GitHub Pages / static hosting, or `?mode=wasm`):
 *      Runs compiled `sonix_player_wasm.wasm` directly in browser pthreads via
 *      `./wasm-runtime.js`, with a universal `.sonix-web.zip` Firmware Build Loader
 *      (catalog switcher, drag-and-drop, file picker, URL fetch, IndexedDB persistence).
 *   2) Local Native Bridge Mode (when served by `tools/v1-emulator/server.mjs`):
 *      Streams RGB565 frames, ALSA PCM, and telemetry over `/ws` from native `sonix_player_web`.
 */

import { publishedBuilds } from "./build-catalog.js";
import { WEB_BUILD_HINT } from "./firmware-bundle.js";
import { SonixWasmBackend } from "./wasm-runtime.js?v=39";

/* --------------------------------------------------------------------------
 * Fast RGB565 lookup tables
 * -------------------------------------------------------------------------- */
const LUT5 = new Uint8Array(32);
const LUT6 = new Uint8Array(64);
for (let i = 0; i < 32; i++) LUT5[i] = Math.round((i * 255) / 31);
for (let i = 0; i < 64; i++) LUT6[i] = Math.round((i * 255) / 63);

/* --------------------------------------------------------------------------
 * DOM references
 * -------------------------------------------------------------------------- */
const el = {
	brandSub: document.getElementById("brand-sub"),
	runtimePill: document.getElementById("runtime-pill"),
	connPill: document.getElementById("conn-pill"),
	lifecyclePill: document.getElementById("lifecycle-pill"),
	fpsPill: document.getElementById("fps-pill"),
	audioPill: document.getElementById("audio-pill"),
	audioToggleBtn: document.getElementById("btn-audio-toggle"),
	audioDot: document.getElementById("audio-dot"),
	audioBtnLabel: document.getElementById("audio-btn-label"),
	screenshotBtn: document.getElementById("btn-screenshot"),
	deviceShotBtn: document.getElementById("btn-device-shot"),
	buildFwBtn: document.getElementById("btn-build-fw"),
	openSonixlinkBtn: document.getElementById("btn-open-sonixlink"),
	langToggleBtn: document.getElementById("btn-lang-toggle"),
	fwBuildStartBtn: document.getElementById("btn-fw-build-start"),
	fwUploadStockBtn: document.getElementById("btn-fw-upload-stock"),
	fwStockInput: document.getElementById("fw-stock-input"),
	fwStockBadge: document.getElementById("fw-stock-badge"),
	fwBuildStatus: document.getElementById("fw-build-status"),
	fwArtifactsList: document.getElementById("fw-artifacts-list"),
	rebuildWebBtn: document.getElementById("btn-rebuild-web"),

	buildRuntimeBadge: document.getElementById("build-runtime-badge"),
	buildSelect: document.getElementById("build-select"),
	buildLatestBtn: document.getElementById("btn-build-latest"),
	buildResult: document.getElementById("build-result"),
	buildStandalone: document.getElementById("build-standalone"),
	buildLoadBtn: document.getElementById("btn-build-load"),
	buildDelBtn: document.getElementById("btn-build-del"),
	buildMeta: document.getElementById("build-meta"),
	buildProgress: document.getElementById("build-progress"),
	buildProgressText: document.getElementById("build-progress-text"),
	buildProgressFill: document.getElementById("build-progress-fill"),
	buildDropzone: document.getElementById("build-dropzone"),
	buildFileInput: document.getElementById("build-file-input"),
	buildUrlInput: document.getElementById("build-url-input"),
	buildUrlForm: document.getElementById("build-url-form"),

	canvas: document.getElementById("v1-canvas"),
	stageCanvasWrap: document.getElementById("stage-canvas-wrap"),
	screenStage: document.getElementById("v1-screen-stage"),
	backlightDim: document.getElementById("v1-backlight-dim"),
	shutterFlash: document.getElementById("v1-shutter-flash"),
	touchRipple: document.getElementById("v1-touch-ripple"),
	screenOverlay: document.getElementById("v1-screen-overlay"),
	overlayTitle: document.getElementById("overlay-title"),
	overlaySub: document.getElementById("overlay-sub"),
	overlayBootBtn: document.getElementById("overlay-boot-btn"),
	rotBadge: document.getElementById("v1-rot-badge"),
	realBadge: document.getElementById("v1-real-badge"),
	realSizeNote: document.getElementById("real-size-note"),
	realSizeNoteDetail: document.getElementById("real-size-note-detail"),
	realSizeNoteSource: document.getElementById("real-size-note-source"),
	realSizeNoteFit: document.getElementById("real-size-note-fit"),
	usbcPort: document.getElementById("v1-usbc"),
	topJacks: document.getElementById("v1-top-jacks"),
	sdSlotBtn: document.getElementById("v1-sd-slot"),
	v1Assembly: document.getElementById("v1-assembly"),
	v1ChassisBack: document.getElementById("v1-chassis-back"),
	flipDeviceBtn: document.getElementById("btn-flip-device"),

	ledGlow: document.getElementById("v1-led-glow"),
	ledCore: document.getElementById("v1-led-core"),
	ledInspectorOrb: document.getElementById("led-inspector-orb"),
	ledModeBadge: document.getElementById("led-mode-badge"),
	ledHex: document.getElementById("led-hex"),
	ledSteps: document.getElementById("led-steps"),
	ledTiming: document.getElementById("led-timing"),

	teleLedDot: document.getElementById("tele-led-dot"),
	teleLedText: document.getElementById("tele-led-text"),
	teleBacklight: document.getElementById("tele-backlight"),
	teleVolume: document.getElementById("tele-volume"),
	teleBattery: document.getElementById("tele-battery"),
	teleScreen: document.getElementById("tele-screen"),

	batSlider: document.getElementById("bat-slider"),
	batReadout: document.getElementById("bat-readout"),

	holdPowerBtn: document.getElementById("btn-hold-power"),
	comboShotBtn: document.getElementById("btn-combo-shot"),
	chargeScreenBtn: document.getElementById("btn-charge-screen"),
	rebootBtn: document.getElementById("btn-reboot"),
	powerToggleBtn: document.getElementById("btn-power-toggle"),
	resetConfigBtn: document.getElementById("btn-reset-config"),

	airpodsEnable: document.getElementById("airpods-enable"),
	airpodsControls: document.getElementById("airpods-controls"),
	airpodsModel: document.getElementById("airpods-model"),
	airpodsNoise: document.getElementById("airpods-noise"),
	apL: document.getElementById("ap-l"),
	apR: document.getElementById("ap-r"),
	apC: document.getElementById("ap-c"),
	apLVal: document.getElementById("ap-l-val"),
	apRVal: document.getElementById("ap-r-val"),
	apCVal: document.getElementById("ap-c-val"),

	sdCrumbs: document.getElementById("sd-crumbs"),
	sdList: document.getElementById("sd-list"),
	sdDropzone: document.getElementById("sd-dropzone"),
	sdUploadInput: document.getElementById("sd-upload-input"),
	sdRefreshBtn: document.getElementById("btn-sd-refresh"),
	sdStorageBar: document.getElementById("sd-storage-bar"),
	sdStorageInfo: document.getElementById("sd-storage-info"),
	sdMkdirBtn: document.getElementById("btn-sd-mkdir"),
	sdClearAllBtn: document.getElementById("btn-sd-clear-all"),

	logBody: document.getElementById("log-body"),
	logCount: document.getElementById("log-count"),
	logFilter: document.getElementById("log-filter"),
	logAutoscroll: document.getElementById("log-autoscroll"),
	logCopyBtn: document.getElementById("btn-log-copy"),
	logClearBtn: document.getElementById("btn-log-clear"),

	shotModal: document.getElementById("shot-modal"),
	shotModalBackdrop: document.getElementById("shot-modal-backdrop"),
	shotModalClose: document.getElementById("shot-modal-close"),
	shotModalTitle: document.getElementById("shot-modal-title"),
	shotModalImg: document.getElementById("shot-modal-img"),
	shotModalDownload: document.getElementById("shot-modal-download"),
	showcaseGrid: document.getElementById("showcase-grid"),

	toastStack: document.getElementById("toast-stack"),
};

const ctx = el.canvas.getContext("2d", { alpha: false });
let imgData = ctx.createImageData(320, 480);

/* --------------------------------------------------------------------------
 * Client state & dual-runtime controller
 * -------------------------------------------------------------------------- */
let runtimeMode = "detecting"; // "wasm" | "native"
let ws = null;
let wsClosedManually = false;
let reconnectDelay = 500;
let wasmBackend = null;
let catalogBuilds = []; // { id, name, ref, shortCommit, builtAt, size, url, source: 'catalog'|'custom' }
let buildBusyText = null;
let buildError = null;
let localServerAvailable = false;
let catalogRequest = 0;
let loadRequest = null;
let loadQueue = Promise.resolve();
let followedBuild = null; // null when pinned to an explicit build; "" while awaiting the first publish.
let checkingLatest = false;
let activeSdBlobUrls = [];
let deviceState = {
	lifecycle: "starting",
	mode: "normal",
	width: 320,
	height: 480,
	rotated: false,
	screenOn: true,
	backlight: { value: 200, max: 255, percent: 78 },
	led: {
		mode: "off",
		r: 0,
		g: 0,
		b: 0,
		r_step: 0,
		g_step: 0,
		b_step: 0,
		rise_ms: 0,
		fall_ms: 0,
		period_ms: 0,
	},
	volume: 50,
	battery: { percent: 82, status: "Discharging" },
	airpods: { enabled: false, model: "A3047", left: 85, right: 80, caseBat: 65, noise: 2 },
	fps: 0,
	audioRate: 0,
	audioActive: false,
};

let currentSdDir = "Music";
let activeStreamFilter = "all";
const allLogs = [];
const MAX_CLIENT_LOGS = 1500;

/* --------------------------------------------------------------------------
 * Toasts
 * -------------------------------------------------------------------------- */
function showToast(message) {
	const t = document.createElement("div");
	t.className = "toast";
	t.textContent = message;
	el.toastStack.appendChild(t);
	setTimeout(() => {
		t.style.opacity = "0";
		t.style.transition = "opacity 0.25s ease";
		setTimeout(() => t.remove(), 260);
	}, 2600);
}

/* --------------------------------------------------------------------------
 * Web Audio streaming player (virtual ALSA DAC -> browser speakers)
 * -------------------------------------------------------------------------- */
let audioEnabled = false;
let audioCtx = null;
let audioNextTime = 0;
let audioUnlocked = false;
const isCoarsePointer = () => window.matchMedia?.("(pointer: coarse)")?.matches ?? false;

function ensureAudioContext() {
	if (!audioCtx) {
		const AudioCtor = window.AudioContext || window.webkitAudioContext;
		if (!AudioCtor) {
			showToast("Web Audio API is unavailable in this browser.");
			return null;
		}
		audioCtx = new AudioCtor();
		audioNextTime = 0;
	}
	if (audioCtx.state === "suspended") {
		audioCtx.resume().catch(() => {});
	}
	// iOS Safari requires playing a silent buffer inside a direct user gesture to unlock audio output.
	if (!audioUnlocked && audioCtx) {
		try {
			const silent = audioCtx.createBuffer(1, 1, 22050);
			const src = audioCtx.createBufferSource();
			src.buffer = silent;
			src.connect(audioCtx.destination);
			src.start(0);
			audioUnlocked = true;
		} catch {}
	}
	return audioCtx;
}

function resumeAudioIfEnabled() {
	if (audioEnabled && audioCtx && audioCtx.state === "suspended") {
		audioCtx.resume().catch(() => {});
	}
}

function setAudioEnabled(on) {
	audioEnabled = on;
	el.audioDot.classList.toggle("on", on);
	el.audioBtnLabel.textContent = on ? emuT("audio_on") : emuT("audio_off");
	el.topJacks?.classList.toggle("audio-active", on);
	if (on) {
		ensureAudioContext();
	}
	sendWsJson({ type: "audio_pref", enabled: on });
}

function schedulePcmBytes(pcmBytesView, rate, channels) {
	if (!audioEnabled || !audioCtx || audioCtx.state !== "running") return;
	if (rate < 8000 || rate > 384000 || channels < 1 || channels > 2) return;

	const totalSamples = Math.floor(pcmBytesView.byteLength / 2);
	const frames = Math.floor(totalSamples / channels);
	if (frames <= 0) return;

	let targetRate = rate;
	let outFrames = frames;
	let ratio = 1;
	if (rate > 96000) {
		targetRate = 48000;
		ratio = rate / targetRate;
		outFrames = Math.max(1, Math.floor(frames / ratio));
	}

	let buf;
	try {
		buf = audioCtx.createBuffer(channels, outFrames, targetRate);
	} catch {
		return;
	}

	const chL = buf.getChannelData(0);
	const chR = channels > 1 ? buf.getChannelData(1) : null;
	// Ensure 2-byte alignment for Int16Array
	const aligned =
		pcmBytesView.byteOffset % 2 === 0
			? new Int16Array(pcmBytesView.buffer, pcmBytesView.byteOffset, totalSamples)
			: new Int16Array(pcmBytesView.slice().buffer, 0, totalSamples);

	if (ratio === 1) {
		if (channels === 2) {
			for (let i = 0; i < outFrames; i++) {
				chL[i] = aligned[i * 2] / 32768;
				chR[i] = aligned[i * 2 + 1] / 32768;
			}
		} else {
			for (let i = 0; i < outFrames; i++) {
				chL[i] = aligned[i] / 32768;
			}
		}
	} else {
		for (let i = 0; i < outFrames; i++) {
			const srcIdx = Math.min(frames - 1, Math.floor(i * ratio));
			if (channels === 2) {
				chL[i] = aligned[srcIdx * 2] / 32768;
				chR[i] = aligned[srcIdx * 2 + 1] / 32768;
			} else {
				chL[i] = aligned[srcIdx] / 32768;
			}
		}
	}

	const src = audioCtx.createBufferSource();
	src.buffer = buf;
	src.connect(audioCtx.destination);

	const now = audioCtx.currentTime;
	const lead = isCoarsePointer() ? 0.065 : 0.04;
	if (audioNextTime < now + 0.015 || audioNextTime > now + 0.4) {
		audioNextTime = now + lead;
	}
	src.start(audioNextTime);
	audioNextTime += buf.duration;
}

function handleAudioPacket(view) {
	if (view.byteLength < 7) return;
	const rate = view.getUint32(1, false);
	const channels = view.getUint16(5, false);
	const pcmView = new Uint8Array(view.buffer, view.byteOffset + 7, view.byteLength - 7);
	schedulePcmBytes(pcmView, rate, channels);
}

/* --------------------------------------------------------------------------
 * Framebuffer RGB565 renderer
 * -------------------------------------------------------------------------- */
function renderRgb565Bytes(bytes, w, h) {
	const pxCount = w * h;
	if (w <= 0 || h <= 0 || bytes.byteLength < pxCount * 2) return;

	if (el.canvas.width !== w || el.canvas.height !== h) {
		el.canvas.width = w;
		el.canvas.height = h;
		imgData = ctx.createImageData(w, h);
	}

	const dst = imgData.data;
	for (let i = 0, s = 0, d = 0; i < pxCount; i++, s += 2, d += 4) {
		const px = bytes[s] | (bytes[s + 1] << 8); // RGB565 little-endian
		dst[d] = LUT5[(px >> 11) & 0x1f];
		dst[d + 1] = LUT6[(px >> 5) & 0x3f];
		dst[d + 2] = LUT5[px & 0x1f];
		dst[d + 3] = 255;
	}
	ctx.putImageData(imgData, 0, 0);
	const stage = document.getElementById("v1-screen-stage");
	if (stage) {
		stage.classList.toggle("landscape", w > h);
	}
	const chassis = document.getElementById("v1-chassis");
	if (chassis) {
		chassis.classList.toggle("landscape", w > h);
	}
}

function handleFramePacket(view) {
	if (view.byteLength < 5) return;
	const w = view.getUint16(1, false);
	const h = view.getUint16(3, false);
	const expectedBytes = 5 + w * h * 2;
	if (w <= 0 || h <= 0 || view.byteLength < expectedBytes) return;
	const bytes = new Uint8Array(view.buffer, view.byteOffset + 5, w * h * 2);
	renderRgb565Bytes(bytes, w, h);
}

/* --------------------------------------------------------------------------
 * Live SGM31324 RGB LED animation loop (steady + hardware breathing curve)
 * -------------------------------------------------------------------------- */
let ledAnimStart = performance.now();

function updateLedMetadata() {
	const led = deviceState.led;
	const hex = `#${[led.r, led.g, led.b]
		.map((v) => Math.max(0, Math.min(255, Math.round(v))).toString(16).padStart(2, "0"))
		.join("")
		.toUpperCase()}`;

	el.ledModeBadge.textContent = (led.mode || "off").toUpperCase();
	el.ledHex.textContent = hex;
	el.ledSteps.textContent = `R:${led.r_step} G:${led.g_step} B:${led.b_step}`;

	if (led.mode === "breathing") {
		el.ledTiming.textContent = `rise ${led.rise_ms}ms / fall ${led.fall_ms}ms / ${led.period_ms}ms`;
		el.teleLedText.textContent = `BREATH ${hex}`;
	} else if (led.mode === "steady") {
		el.ledTiming.textContent = "Steady";
		el.teleLedText.textContent = `ON ${hex}`;
	} else {
		el.ledTiming.textContent = "Off";
		el.teleLedText.textContent = "OFF";
	}
}

function renderLedFrame(now) {
	const led = deviceState.led;
	let intensity = 0;

	if (led.mode === "steady") {
		intensity = 1;
	} else if (led.mode === "breathing") {
		const rise = Math.max(150, led.rise_ms || 1200);
		const fall = Math.max(150, led.fall_ms || 1200);
		const period = Math.max(rise + fall + 100, led.period_ms || 3000);
		const phase = (now - ledAnimStart) % period;
		if (phase < rise) {
			const u = phase / rise;
			intensity = 0.5 - 0.5 * Math.cos(Math.PI * u);
		} else if (phase < rise + fall) {
			const u = (phase - rise) / fall;
			intensity = 0.5 + 0.5 * Math.cos(Math.PI * u);
		} else {
			intensity = 0;
		}
		intensity = 0.08 + 0.92 * intensity;
	}

	if (intensity <= 0.01 || (led.r === 0 && led.g === 0 && led.b === 0)) {
		el.ledCore.style.background = "rgba(20, 24, 32, 0.55)";
		el.ledCore.style.boxShadow = "inset 0 0 1px rgba(255,255,255,0.08)";
		el.ledGlow.style.opacity = "0";
		el.ledInspectorOrb.style.background = "#141923";
		el.ledInspectorOrb.style.boxShadow = "none";
		el.teleLedDot.style.background = "#222936";
		el.teleLedDot.style.boxShadow = "none";
	} else {
		const r = Math.min(255, Math.round(led.r * intensity));
		const g = Math.min(255, Math.round(led.g * intensity));
		const b = Math.min(255, Math.round(led.b * intensity));
		const coreR = Math.min(255, Math.round(r + (255 - r) * 0.42 * intensity));
		const coreG = Math.min(255, Math.round(g + (255 - g) * 0.42 * intensity));
		const coreB = Math.min(255, Math.round(b + (255 - b) * 0.42 * intensity));
		const rgb = `rgb(${r}, ${g}, ${b})`;
		const coreRgb = `rgb(${coreR}, ${coreG}, ${coreB})`;

		el.ledCore.style.background = `linear-gradient(180deg, ${rgb} 0%, ${coreRgb} 50%, ${rgb} 100%)`;
		el.ledCore.style.boxShadow = `0 0 ${Math.round(6 * intensity)}px ${coreRgb}, 0 0 ${Math.round(14 * intensity)}px ${rgb}`;
		el.ledGlow.style.background = `radial-gradient(ellipse at center, ${rgb} 0%, transparent 72%)`;
		el.ledGlow.style.opacity = String(Math.min(1, 0.92 * intensity));

		el.ledInspectorOrb.style.background = coreRgb;
		el.ledInspectorOrb.style.boxShadow = `0 0 ${Math.round(22 * intensity)}px ${rgb}`;

		el.teleLedDot.style.background = coreRgb;
		el.teleLedDot.style.boxShadow = `0 0 8px ${rgb}`;
	}

	requestAnimationFrame(renderLedFrame);
}
requestAnimationFrame(renderLedFrame);

/* --------------------------------------------------------------------------
 * UI State Synchronization
 * -------------------------------------------------------------------------- */
function syncUiFromState() {
	// V3 FW Builder & Web Rebuild always target this server's working tree.
	const fwBusy = Boolean(fwStatus?.building);
	if (el.buildFwBtn) {
		el.buildFwBtn.classList.toggle("hidden", !localServerAvailable);
		el.buildFwBtn.disabled = fwBusy;
		el.buildFwBtn.textContent = fwBusy ? emuT("topbar_building_fw") : emuT("topbar_build_fw");
	}
	if (el.fwBuildStartBtn) {
		el.fwBuildStartBtn.disabled = !localServerAvailable || fwBusy;
	}
	if (el.fwUploadStockBtn) {
		el.fwUploadStockBtn.disabled = !localServerAvailable || fwBusy;
	}
	if (el.rebuildWebBtn) {
		el.rebuildWebBtn.disabled = !localServerAvailable || Boolean(buildBusyText) || (runtimeMode === "native" && deviceState.lifecycle === "building");
	}
	updateSdStorageBar();
	// Runtime & build header pills
	if (runtimeMode === "wasm") {
		el.runtimePill.className = "pill pill-info";
		el.runtimePill.textContent = "WASM · Browser";
		el.connPill.className = deviceState.lifecycle === "running" ? "pill pill-ok" : "pill pill-muted";
		el.connPill.textContent = deviceState.build?.shortCommit ? `Build ${deviceState.build.shortCommit}` : "In-Browser";
		el.buildRuntimeBadge.textContent = "WASM";
		el.brandSub.textContent = deviceState.build?.name
			? `${deviceState.build.name} · LVGL 9.6 · 320×480`
			: "WebAssembly sonix-player · LVGL 9.6 · 320×480";
	} else if (runtimeMode === "native") {
		el.runtimePill.className = "pill pill-muted";
		el.runtimePill.textContent = "Native Bridge";
		el.buildRuntimeBadge.textContent = "NATIVE";
		el.brandSub.textContent = "Native sonix-player · LVGL 9.6 · 320×480";
	}

	// Lifecycle badge
	const lc = deviceState.lifecycle;
	el.lifecyclePill.className = "pill";
	if (lc === "running") {
		el.lifecyclePill.classList.add("pill-ok");
		el.lifecyclePill.textContent =
			deviceState.mode === "charge_screen" || deviceState.chargeScreen ? "Charge Screen" : "Running";
	} else if (lc === "building") {
		el.lifecyclePill.classList.add("pill-warn");
		el.lifecyclePill.textContent = "Building...";
	} else if (lc === "powered_off" || lc === "stopped") {
		el.lifecyclePill.classList.add("pill-muted");
		el.lifecyclePill.textContent = "Powered Off";
	} else if (lc === "crashed") {
		el.lifecyclePill.classList.add("pill-err");
		el.lifecyclePill.textContent = "Stopped";
	} else {
		el.lifecyclePill.classList.add("pill-info");
		el.lifecyclePill.textContent = "Booting...";
	}

	// Power Off / Boot toggle button
	el.powerToggleBtn.textContent = lc === "powered_off" || lc === "stopped" ? "Boot V3" : "Power Off";

	// FPS & audio pills
	el.fpsPill.textContent = `${deviceState.fps || 0} FPS`;
	if (deviceState.audioActive && deviceState.audioRate) {
		const khz = (deviceState.audioRate / 1000).toFixed(
			deviceState.audioRate % 1000 === 0 ? 0 : 1
		);
		el.audioPill.textContent = `DAC ${khz} kHz`;
		el.audioPill.className = "pill pill-mono pill-ok";
	} else {
		el.audioPill.textContent = "DAC Idle";
		el.audioPill.className = "pill pill-mono";
	}

	// Screen overlay & backlight dimming
	const blPct = Math.max(0, Math.min(100, deviceState.backlight?.percent ?? 78));
	const dimOpacity = deviceState.screenOn ? Math.max(0, (100 - blPct) * 0.0072) : 0.96;
	el.backlightDim.style.opacity = String(dimOpacity);
	el.teleBacklight.textContent = `${blPct}%`;
	el.teleVolume.textContent = `${deviceState.volume ?? 50}%`;
	el.rotBadge.classList.toggle("hidden", !deviceState.rotated);
	if (deviceState.rotated) {
		el.rotBadge.textContent = `${deviceState.rotation || 180}° Rotated`;
	}

	if (buildBusyText) {
		el.screenOverlay.classList.remove("hidden");
		el.overlayTitle.textContent = "Loading Firmware...";
		el.overlaySub.textContent = buildBusyText;
		el.overlayBootBtn.classList.add("hidden");
		el.teleScreen.textContent = "Loading";
	} else if (lc === "building") {
		el.screenOverlay.classList.remove("hidden");
		el.overlayTitle.textContent = "Rebuilding Firmware...";
		el.overlaySub.textContent = "Compiling sonix_player_web via make web-emu";
		el.overlayBootBtn.classList.add("hidden");
		el.teleScreen.textContent = "Building";
	} else if (lc === "powered_off" || lc === "stopped") {
		el.screenOverlay.classList.remove("hidden");
		const issue = runtimeMode === "wasm" && wasmSupportIssue();
		const noBundle = runtimeMode === "wasm" && !wasmBackend?.activeBundle;
		if (issue) {
			el.overlayTitle.textContent = "Web build needs isolation";
			el.overlaySub.textContent = issue;
			el.overlayBootBtn.textContent = window.top !== window.self ? "Open in new tab" : "Reload Page";
			el.overlayBootBtn.classList.remove("hidden");
		} else if (noBundle) {
			el.overlayTitle.textContent = buildError ? "Firmware not loaded" : "Select a Sonix Build";
			el.overlaySub.textContent = buildError || "Choose a published build or load a web firmware ZIP in Builds.";
			el.overlayBootBtn.textContent = "Open Builds";
			el.overlayBootBtn.classList.remove("hidden");
		} else {
			el.overlayTitle.textContent = "V3 Blade Nii (Off)";
			el.overlaySub.textContent = "Hold side PWR button (1s) or tap below to boot";
			el.overlayBootBtn.textContent = "Power On V3";
			el.overlayBootBtn.classList.remove("hidden");
		}
		el.teleScreen.textContent = "Powered Off";
	} else if (lc === "crashed") {
		el.screenOverlay.classList.remove("hidden");
		el.overlayTitle.textContent = "Process Stopped";
		el.overlaySub.textContent = deviceState.error || "Inspect live logs or reboot the emulator";
		el.overlayBootBtn.textContent = "Retry boot";
		el.overlayBootBtn.classList.remove("hidden");
		el.teleScreen.textContent = "Stopped";
	} else if (!deviceState.screenOn) {
		el.screenOverlay.classList.remove("hidden");
		el.overlayTitle.textContent = "Display Asleep";
		el.overlaySub.textContent = "Press Power (P) or click below to wake";
		el.overlayBootBtn.textContent = "Wake Screen";
		el.overlayBootBtn.classList.remove("hidden");
		el.teleScreen.textContent = "Asleep";
	} else {
		el.screenOverlay.classList.add("hidden");
		el.overlayBootBtn.textContent = "Power On V3";
		el.teleScreen.textContent = deviceState.rotated ? `Active (${deviceState.rotation || 180}°)` : "Active";
	}

	// Battery & USB-C visual
	const bat = deviceState.battery || { percent: 82, status: "Discharging" };
	el.batSlider.value = String(bat.percent);
	el.batReadout.textContent = `${bat.percent}%`;
	el.teleBattery.textContent = `${bat.percent}% · ${bat.status}`;
	const plugged = bat.status !== "Discharging";
	el.usbcPort.classList.toggle("plugged", plugged);
	document.querySelectorAll("[data-bat-status]").forEach((btn) => {
		btn.classList.toggle("active", btn.dataset.batStatus === bat.status);
	});

	// AirPods UI
	const ap = deviceState.airpods;
	if (ap) {
		el.airpodsEnable.checked = Boolean(ap.enabled);
		el.airpodsControls.classList.toggle("enabled", Boolean(ap.enabled));
		if (ap.model) el.airpodsModel.value = String(ap.model);
		if (el.airpodsNoise && ap.noise) el.airpodsNoise.value = String(ap.noise);
		el.apL.value = String(ap.left ?? 85);
		el.apR.value = String(ap.right ?? 80);
		el.apC.value = String(ap.caseBat ?? 65);
		el.apLVal.textContent = `${ap.left ?? 85}%`;
		el.apRVal.textContent = `${ap.right ?? 80}%`;
		el.apCVal.textContent = `${ap.caseBat ?? 65}%`;
	}

	updateLedMetadata();
}

/* --------------------------------------------------------------------------
 * Transport dispatch (WebAssembly in-browser OR local WebSocket server)
 * -------------------------------------------------------------------------- */
function sendWsJson(obj) {
	if (runtimeMode === "wasm") {
		if (!wasmBackend) return;
		if (obj.type === "pointer") wasmBackend.sendPointer(obj.x, obj.y, obj.down);
		else if (obj.type === "key") wasmBackend.sendKey(obj.button, obj.down);
		return;
	}
	if (ws && ws.readyState === WebSocket.OPEN) {
		ws.send(JSON.stringify(obj));
	}
}

function disconnectWs() {
	wsClosedManually = true;
	if (ws) {
		try { ws.close(); } catch {}
		ws = null;
	}
}

function connectWs() {
	if (runtimeMode !== "native" || ws) return;
	wsClosedManually = false;
	const proto = location.protocol === "https:" ? "wss:" : "ws:";
	const url = `${proto}//${location.host}/ws`;
	el.connPill.className = "pill pill-warn";
	el.connPill.textContent = "Connecting";

	const sock = new WebSocket(url);
	sock.binaryType = "arraybuffer";
	ws = sock;

	sock.onopen = () => {
		if (runtimeMode !== "native") return;
		reconnectDelay = 500;
		el.connPill.className = "pill pill-ok";
		el.connPill.textContent = "Connected";
		sendWsJson({ type: "audio_pref", enabled: audioEnabled });
	};

	sock.onmessage = (ev) => {
		if (runtimeMode !== "native") return;
		if (ev.data instanceof ArrayBuffer) {
			const view = new DataView(ev.data);
			if (view.byteLength < 1) return;
			const kind = view.getUint8(0);
			if (kind === 1) {
				handleFramePacket(view);
			} else if (kind === 3) {
				handleAudioPacket(view);
			}
			return;
		}
		try {
			const msg = JSON.parse(ev.data);
			handleServerJson(msg);
		} catch {
			/* ignore */
		}
	};

	sock.onclose = () => {
		if (ws !== sock) return;
		ws = null;
		if (wsClosedManually || runtimeMode !== "native") return;
		el.connPill.className = "pill pill-err";
		el.connPill.textContent = "Reconnecting";
		setTimeout(connectWs, reconnectDelay);
		reconnectDelay = Math.min(3000, Math.round(reconnectDelay * 1.4));
	};

	sock.onerror = () => {
		try {
			sock.close();
		} catch {
			/* ignore */
		}
	};
}

function handleServerJson(msg) {
	switch (msg.type) {
		case "init":
			deviceState = { ...deviceState, ...msg.state };
			if (msg.fw) renderFwStatus(msg.fw);
			allLogs.length = 0;
			if (Array.isArray(msg.logs)) {
				for (const entry of msg.logs) allLogs.push(entry);
			}
			rebuildLogDom();
			syncUiFromState();
			refreshSdList();
			break;
		case "fw_build":
			if (msg.fw) {
				const wasBuilding = Boolean(fwStatus?.building);
				renderFwStatus(msg.fw);
				syncUiFromState();
				if (wasBuilding && !msg.fw.building) {
					if (msg.fw.status === "success") {
						showToast(emuT("toast_fw_done"));
						if (userTriggeredFwBuild) {
							userTriggeredFwBuild = false;
							const upt = (msg.fw.artifacts || []).find((a) => a.name === "v3_analog_2025.upt");
							if (upt) {
								const a = document.createElement("a");
								a.href = upt.url;
								a.download = upt.name;
								document.body.appendChild(a);
								a.click();
								a.remove();
							}
						}
					} else if (msg.fw.status === "failed") {
						userTriggeredFwBuild = false;
						showToast(emuT("toast_fw_fail"));
					}
				}
			}
			break;
		case "state":
			deviceState = { ...deviceState, ...msg.state };
			syncUiFromState();
			break;
		case "led":
			deviceState.led = msg.led || {
				mode: msg.mode || "off",
				r: msg.r || 0,
				g: msg.g || 0,
				b: msg.b || 0,
				r_step: msg.r_step || 0,
				g_step: msg.g_step || 0,
				b_step: msg.b_step || 0,
				rise_ms: msg.rise_ms || 0,
				fall_ms: msg.fall_ms || 0,
				period_ms: msg.period_ms || 0,
			};
			ledAnimStart = performance.now();
			updateLedMetadata();
			break;
		case "backlight":
			deviceState.backlight = msg.backlight || {
				value: msg.value,
				max: msg.max,
				percent: msg.percent,
			};
			syncUiFromState();
			break;
		case "screen":
			deviceState.screenOn = Boolean(msg.on);
			syncUiFromState();
			break;
		case "rotated":
			deviceState.rotated = Boolean(msg.rotated);
			deviceState.rotation = Number.isFinite(Number(msg.degrees))
				? Number(msg.degrees)
				: (deviceState.rotated ? 180 : 0);
			syncUiFromState();
			break;
		case "volume":
			deviceState.volume = msg.percent;
			syncUiFromState();
			break;
		case "battery":
			deviceState.battery = msg.battery;
			syncUiFromState();
			break;
		case "airpods":
			deviceState.airpods = msg.airpods;
			syncUiFromState();
			break;
		case "audio_info":
			deviceState.audioRate = msg.rate;
			deviceState.audioActive = Boolean(msg.active);
			syncUiFromState();
			break;
		case "metrics":
			deviceState.fps = msg.fps;
			deviceState.audioActive = Boolean(msg.audioActive);
			syncUiFromState();
			break;
		case "log":
			appendLogEntry(msg.entry);
			break;
		case "logs_cleared":
			allLogs.length = 0;
			rebuildLogDom();
			break;
		case "sd_changed":
			refreshSdList();
			break;
		case "power":
			if (msg.action === "poweroff") showToast("TempoTec V3 Blaze powered off");
			if (msg.action === "reboot") showToast("TempoTec V3 Blaze rebooting...");
			break;
		default:
			break;
	}
}

/* --------------------------------------------------------------------------
 * Touch / Pointer / Scroll forwarding on 240x320 screen
 * -------------------------------------------------------------------------- */
let activePointerId = null;

function canvasCoordsFromEvent(ev) {
	const rect = el.canvas.getBoundingClientRect();
	const x = Math.round(((ev.clientX - rect.left) / rect.width) * el.canvas.width);
	const y = Math.round(((ev.clientY - rect.top) / rect.height) * el.canvas.height);
	return {
		x: Math.max(0, Math.min(el.canvas.width - 1, x)),
		y: Math.max(0, Math.min(el.canvas.height - 1, y)),
		rx: ev.clientX - rect.left,
		ry: ev.clientY - rect.top,
	};
}

function showRipple(rx, ry, active) {
	el.touchRipple.style.left = `${rx}px`;
	el.touchRipple.style.top = `${ry}px`;
	el.touchRipple.classList.toggle("active", active);
}

el.canvas.addEventListener("contextmenu", (ev) => ev.preventDefault());
el.screenStage.addEventListener("contextmenu", (ev) => ev.preventDefault());

el.canvas.addEventListener("pointerdown", (ev) => {
	if (ev.button !== 0 && ev.pointerType === "mouse") return;
	ev.preventDefault();
	resumeAudioIfEnabled();
	activePointerId = ev.pointerId;
	try { el.canvas.setPointerCapture(ev.pointerId); } catch {}
	const pt = canvasCoordsFromEvent(ev);
	showRipple(pt.rx, pt.ry, true);
	sendWsJson({ type: "pointer", x: pt.x, y: pt.y, down: true });
});

el.canvas.addEventListener("pointermove", (ev) => {
	if (activePointerId !== ev.pointerId) return;
	ev.preventDefault();
	const pt = canvasCoordsFromEvent(ev);
	showRipple(pt.rx, pt.ry, true);
	sendWsJson({ type: "pointer", x: pt.x, y: pt.y, down: true });
});

function releasePointer(ev) {
	if (ev && activePointerId !== ev.pointerId) return;
	if (activePointerId === null) return;
	activePointerId = null;
	const pt = ev ? canvasCoordsFromEvent(ev) : { x: 0, y: 0, rx: 0, ry: 0 };
	showRipple(pt.rx, pt.ry, false);
	sendWsJson({ type: "pointer", x: pt.x, y: pt.y, down: false });
}

el.canvas.addEventListener("pointerup", releasePointer);
el.canvas.addEventListener("pointercancel", releasePointer);
el.canvas.addEventListener("lostpointercapture", releasePointer);

// Mouse wheel scrolling -> smooth synthesized vertical swipe on the touch panel
let wheelBusy = false;
el.canvas.addEventListener(
	"wheel",
	(ev) => {
		ev.preventDefault();
		if (wheelBusy || activePointerId !== null) return;
		wheelBusy = true;
		const pt = canvasCoordsFromEvent(ev);
		const dir = ev.deltaY > 0 ? -1 : 1; // wheel down -> swipe finger upward
		const startY = Math.max(40, Math.min(el.canvas.height - 40, pt.y));
		const steps = 4;
		const totalDelta = dir * 68;

		sendWsJson({ type: "pointer", x: pt.x, y: startY, down: true });
		for (let i = 1; i <= steps; i++) {
			setTimeout(() => {
				const ny = Math.max(
					4,
					Math.min(el.canvas.height - 5, Math.round(startY + (totalDelta * i) / steps))
				);
				sendWsJson({ type: "pointer", x: pt.x, y: ny, down: i < steps });
				if (i === steps) {
					wheelBusy = false;
				}
			}, i * 24);
		}
	},
	{ passive: false }
);

/* --------------------------------------------------------------------------
 * Physical Side Buttons (mouse/multi-touch hold + haptics + keyboard)
 * -------------------------------------------------------------------------- */
const pressedButtons = new Set();

function triggerHaptic(ms = 10) {
	try {
		if (typeof navigator !== "undefined" && typeof navigator.vibrate === "function") {
			navigator.vibrate(ms);
		}
	} catch {}
}

function setHwButton(btnName, down) {
	const domBtn = document.querySelector(`[data-hw-btn="${btnName}"]`);
	if (down) {
		if (pressedButtons.has(btnName)) return;
		pressedButtons.add(btnName);
		domBtn?.classList.add("pressed");
		sendWsJson({ type: "key", button: btnName, down: true });
	} else {
		if (!pressedButtons.has(btnName)) return;
		pressedButtons.delete(btnName);
		domBtn?.classList.remove("pressed");
		sendWsJson({ type: "key", button: btnName, down: false });
	}
}

function releaseAllInputs() {
	releasePointer(null);
	for (const btn of Array.from(pressedButtons)) {
		setHwButton(btn, false);
	}
}

document.querySelectorAll("[data-hw-btn]").forEach((btn) => {
	const name = btn.dataset.hwBtn;
	let heldPointerId = null;

	btn.addEventListener("contextmenu", (ev) => ev.preventDefault());

	btn.addEventListener("pointerdown", (ev) => {
		if (ev.button !== 0 && ev.pointerType === "mouse") return;
		ev.preventDefault();
		resumeAudioIfEnabled();
		heldPointerId = ev.pointerId;
		try { btn.setPointerCapture(ev.pointerId); } catch {}
		if (ev.pointerType === "touch") triggerHaptic(10);
		setHwButton(name, true);
	});
	const up = (ev) => {
		if (heldPointerId !== null && ev.pointerId !== heldPointerId) return;
		ev.preventDefault();
		heldPointerId = null;
		setHwButton(name, false);
	};
	btn.addEventListener("pointerup", up);
	btn.addEventListener("pointercancel", up);
	btn.addEventListener("lostpointercapture", () => {
		if (heldPointerId !== null) {
			heldPointerId = null;
			setHwButton(name, false);
		}
	});
});

// Keyboard shortcuts
const KEY_MAP = {
	KeyP: "power",
	ArrowUp: "vol_up",
	Equal: "vol_up",
	NumpadAdd: "vol_up",
	ArrowDown: "vol_down",
	Minus: "vol_down",
	NumpadSubtract: "vol_down",
	ArrowLeft: "prev",
	BracketLeft: "prev",
	Space: "play",
	Enter: "play",
	ArrowRight: "next",
	BracketRight: "next",
};

function isTypingInField() {
	const tag = document.activeElement?.tagName;
	return tag === "INPUT" || tag === "TEXTAREA" || tag === "SELECT";
}

window.addEventListener("keydown", (ev) => {
	// Keep keyboard activation of workbench controls (including Browse ZIP)
	// separate from the device's Space/Enter play button.
	if ((ev.code === "Enter" || ev.code === "Space") && ev.target.closest?.("button:not([data-hw-btn]), a")) return;
	if (isTypingInField() || ev.ctrlKey || ev.metaKey || ev.altKey) return;
	if (ev.code === "KeyS") {
		ev.preventDefault();
		captureBrowserScreenshot();
		return;
	}
	const btn = KEY_MAP[ev.code];
	if (btn) {
		ev.preventDefault();
		if (!ev.repeat) setHwButton(btn, true);
	}
});

window.addEventListener("keyup", (ev) => {
	const btn = KEY_MAP[ev.code];
	if (btn) {
		setHwButton(btn, false);
	}
});

window.addEventListener("blur", releaseAllInputs);
window.addEventListener("pagehide", () => {
	releaseAllInputs();
	if (runtimeMode === "wasm") wasmBackend?._persistMemfsState?.();
});
document.addEventListener("visibilitychange", () => {
	if (document.hidden) {
		releaseAllInputs();
		if (runtimeMode === "wasm") wasmBackend?._persistMemfsState?.();
	}
});

/* --------------------------------------------------------------------------
 * Screenshots (Instant PNG download + Firmware Device Shot)
 * -------------------------------------------------------------------------- */
function triggerShutterFlash() {
	el.shutterFlash.classList.add("flash");
	requestAnimationFrame(() => {
		requestAnimationFrame(() => {
			el.shutterFlash.classList.remove("flash");
		});
	});
}

function captureBrowserScreenshot() {
	triggerShutterFlash();
	const ts = new Date().toISOString().replace(/[:.]/g, "-").slice(0, 19);
	const filename = `tempotec-v1-${ts}.png`;
	const dataUrl = el.canvas.toDataURL("image/png");
	const a = document.createElement("a");
	a.href = dataUrl;
	a.download = filename;
	document.body.appendChild(a);
	a.click();
	a.remove();
	showToast(`Saved ${filename}`);
}

el.screenshotBtn.addEventListener("click", captureBrowserScreenshot);

el.deviceShotBtn.addEventListener("click", async () => {
	triggerShutterFlash();
	if (runtimeMode === "wasm") {
		wasmBackend?.requestDeviceScreenshot();
		showToast("Requested firmware screenshot -> /Screenshots/");
		return;
	}
	await fetch("/api/screenshot/device", { method: "POST" });
	showToast("Requested firmware screenshot -> /Screenshots/");
});

/* --------------------------------------------------------------------------
 * Responsive Scale Switcher (Fit / 1x / 1.25x / 1.5x / 2x), Mobile Views,
 * Audio Toggle, Flip View & Hardware Port Shortcuts
 * -------------------------------------------------------------------------- */
const mobileScaleQuery = window.matchMedia("(max-width: 768px)");
let desktopScaleMode = window.innerWidth <= 980 ? "fit" : "1.25";
let activeScaleMode = mobileScaleQuery.matches ? "real" : desktopScaleMode;

mobileScaleQuery.addEventListener("change", (event) => {
	if (event.matches) {
		desktopScaleMode = activeScaleMode;
		applyScreenScale("real");
	} else {
		applyScreenScale(desktopScaleMode);
	}
});

/**
 * Fixed scale multipliers for the 356x548 TempoTec V3 Blaze chassis
 * (native 320x480 panel).
 */
const SCALE_STEPS = { "1": 0.90, "1.25": 1.08, "1.5": 1.28, "2": 1.65 };

function isMobileViewport() {
	return window.innerWidth <= 768;
}

/* --------------------------------------------------------------------------
 * Real size — draw the TempoTec V3 Blaze at true physical dimensions
 *
 * The real TempoTec V3 Blaze body is ~63.0 x 100.0 x 16.5 mm, and the 3.2"
 * 320x480 IPS LCD inside it is 44.8 x 67.2 mm (0.140 mm per device pixel, 181 ppi).
 * -------------------------------------------------------------------------- */
const V1_REAL = {
	bodyW: 63.0,
	bodyH: 100.0,
	bodyD: 16.5,
	screenW: 44.8,
	screenH: 67.2,
	mmPerDevicePx: 0.140,
	ppi: 181,
};
const CSS_MM_PER_PX = 25.4 / 96; // the CSS reference pixel

/**
 * Panels worth identifying from the CSS viewport alone: {dpr, cssWidth, ppi}.
 * Portrait only, and only where the CSS size is coherent with the density (a
 * 375 px phone at devicePixelRatio 2 is 750 physical px across).
 */
const KNOWN_PANELS = [
	// iPhone, 460 ppi (12/13/14/15/16 class), 3x
	{ name: "iPhone", dpr: 3, cssWidth: 390, ppi: 460 },
	{ name: "iPhone", dpr: 3, cssWidth: 393, ppi: 460 },
	{ name: "iPhone", dpr: 3, cssWidth: 402, ppi: 460 },
	{ name: "iPhone", dpr: 3, cssWidth: 430, ppi: 460 },
	{ name: "iPhone", dpr: 3, cssWidth: 375, ppi: 476 },
	{ name: "iPhone", dpr: 3, cssWidth: 428, ppi: 458 },
	{ name: "iPhone", dpr: 3, cssWidth: 414, ppi: 458 },
	// iPhone, 326 ppi (XR/11 and the 4.7" models), 2x
	{ name: "iPhone", dpr: 2, cssWidth: 414, ppi: 326 },
	{ name: "iPhone", dpr: 2, cssWidth: 375, ppi: 326 },
	{ name: "iPhone", dpr: 2, cssWidth: 320, ppi: 326 },
	{ name: "iPhone", dpr: 2, cssWidth: 390, ppi: 401 },
	// iPad, 264 ppi, 2x
	{ name: "iPad", dpr: 2, cssWidth: 768, ppi: 264 },
	{ name: "iPad", dpr: 2, cssWidth: 810, ppi: 264 },
	{ name: "iPad", dpr: 2, cssWidth: 820, ppi: 264 },
	{ name: "iPad", dpr: 2, cssWidth: 834, ppi: 264 },
	{ name: "iPad", dpr: 2, cssWidth: 1024, ppi: 264 },
	{ name: "iPad", dpr: 2, cssWidth: 1080, ppi: 264 },
	{ name: "iPad", dpr: 2, cssWidth: 1112, ppi: 264 },
	{ name: "iPad", dpr: 2, cssWidth: 1194, ppi: 264 },
	{ name: "iPad", dpr: 2, cssWidth: 1366, ppi: 264 },
	// The common Android phone viewports, FHD-class panels near 400 ppi, 3x
	{ name: "phone", dpr: 3, cssWidth: 360, ppi: 400 },
	{ name: "phone", dpr: 3, cssWidth: 384, ppi: 412 },
	{ name: "phone", dpr: 3, cssWidth: 393, ppi: 400 },
	{ name: "phone", dpr: 3, cssWidth: 412, ppi: 400 },
	{ name: "phone", dpr: 2.625, cssWidth: 412, ppi: 401 },
];

let calibration = { mmPerCssPx: CSS_MM_PER_PX, source: "css", detail: "CSS 96 dpi reference" };

/**
 * How many millimetres the browser thinks a CSS pixel is, from a 1in probe.
 * Returns null when the probe was not laid out, and the value is still the 96
 * dpi reference on any browser that does not expose the real DPI.
 */
function measureScreenMmPerCssPx() {
	const probe = document.getElementById("real-size-probe");
	if (!probe) return null;
	const width = probe.getBoundingClientRect().width;
	// 1in is 96 px at the CSS reference; anything wildly outside that means the
	// probe was not laid out (display: none, print stylesheet, ...).
	if (!Number.isFinite(width) || width < 40 || width > 2000) return null;
	return 25.4 / width;
}

/** The panel this page is running on, when its CSS viewport identifies it. */
function matchKnownPanel() {
	if (window.innerHeight <= window.innerWidth) return null; // portrait only
	const dpr = window.devicePixelRatio || 1;
	const width = window.innerWidth;
	return (
		KNOWN_PANELS.find(
			(p) => Math.abs(p.dpr - dpr) < 0.05 && Math.abs(p.cssWidth - width) <= Math.max(6, p.cssWidth * 0.05),
		) || null
	);
}

/**
 * Pick the best available millimetre. A known panel beats a reported DPI,
 * which beats the 96 dpi CSS reference.
 */
function resolveCalibration() {
	const panel = matchKnownPanel();
	if (panel) {
		return {
			mmPerCssPx: (panel.dpr * 25.4) / panel.ppi,
			source: "device",
			detail: `${panel.name} panel, ${panel.dpr}× at ${panel.ppi} ppi`,
		};
	}
	const measured = measureScreenMmPerCssPx();
	// Only trust a measurement that is clearly not just the CSS reference pixel
	// (some browsers do expose the real DPI, most report exactly 96 dpi).
	if (measured && Math.abs(measured - CSS_MM_PER_PX) > CSS_MM_PER_PX * 0.04) {
		return { mmPerCssPx: measured, source: "screen", detail: "reported display DPI" };
	}
	return {
		mmPerCssPx: CSS_MM_PER_PX,
		source: "css",
		detail: "CSS 96 dpi reference — this device does not report its real DPI",
	};
}

/**
 * CSS pixels per device pixel that make one panel pixel exactly 0.127 mm:
 * a CSS px is mmPerCssPx millimetres long, so a device pixel needs
 * 0.127 / mmPerCssPx CSS px.
 *
 * This is never scaled down to fit the window. Real size means real size: when
 * the life-size player is taller than the stage (typical on a phone, where the
 * true draw is ~540 CSS px) the stage scrolls instead, so the drawn dimensions
 * stay correct and the readout can be held against the real device.
 */
function computeRealSizeScale() {
	calibration = resolveCalibration();
	const scale = V1_REAL.mmPerDevicePx / calibration.mmPerCssPx;
	return Math.round(scale * 10000) / 10000;
}

/** Millimetres the mockup actually measures once Real size has been applied. */
function realSizeReport(scale) {
	const toMm = (devicePx) => devicePx * scale * calibration.mmPerCssPx;
	return {
		scale,
		screenW: toMm(320),
		screenH: toMm(480),
		bodyW: toMm(V1_REAL.bodyW / V1_REAL.mmPerDevicePx),
		bodyH: toMm(V1_REAL.bodyH / V1_REAL.mmPerDevicePx),
	};
}

function updateRealSizeReadout(scale) {
	const report = realSizeReport(scale);
	const fmt = (n) => n.toFixed(1);
	// Only an identified panel is a real measurement. A reported DPI is a
	// second-hand reading and the 96 dpi reference is a guess, so both are
	// labelled approximate rather than dressed up as 1:1.
	const approximate = calibration.source !== "device";
	const label = approximate ? "Screen ≈1:1" : "Screen 1:1";
	if (el.realBadge) {
		el.realBadge.textContent = `${label} · ${fmt(report.screenW)} × ${fmt(report.screenH)} mm`;
		el.realBadge.classList.toggle("v1-real-badge-approx", approximate);
		el.realBadge.title =
			`The 3.2" 320x480 LCD is drawn ${fmt(report.screenW)} x ${fmt(report.screenH)} mm ` +
			`inside a ${fmt(report.bodyW)} x ${fmt(report.bodyH)} mm body ` +
			`(TempoTec V3 Blaze: ${V1_REAL.bodyW} x ${V1_REAL.bodyH} x ${V1_REAL.bodyD} mm, ${V1_REAL.ppi} ppi panel). ` +
			`Size source: ${calibration.detail}.`;
	}
	if (el.realSizeNoteDetail) {
		el.realSizeNoteDetail.textContent =
			`3.2" 320x480 LCD · ${fmt(report.screenW)} × ${fmt(report.screenH)} mm · ` +
			`body ${fmt(report.bodyW)} × ${fmt(report.bodyH)} × ${V1_REAL.bodyD.toFixed(1)} mm`;
	}
	if (el.realSizeNoteSource) {
		el.realSizeNoteSource.textContent = calibration.detail;
		el.realSizeNote?.classList.toggle("real-size-note-approx", approximate);
	}
}

function computeFitScale() {
	const wrap = el.stageCanvasWrap;
	const mobile = isMobileViewport();
	// Space the pane actually gives the device: the wrapper's own box, minus the
	// key badges either side and the jacks / USB-C above and below.
	const rect = wrap ? wrap.getBoundingClientRect() : null;
	const hasMeasured = rect && rect.width > 120 && rect.height > 120;
	const availW = hasMeasured ? rect.width - (mobile ? 8 : 28) : window.innerWidth - (mobile ? 16 : 440);
	const availH = hasMeasured ? rect.height - (mobile ? 28 : 44) : window.innerHeight - (mobile ? 210 : 160);

	// Account for left + right flanks (compact icon badges on mobile vs full key badges on desktop)
	const flankW = mobile ? 96 : 196;
	const portH = mobile ? 28 : 44; // top gold jacks + bottom USB-C + breathing room
	// TempoTec V3 Blaze mockup: 356 x 548 device px at scale 1, plus the 16 px jack strip.
	const baseW = 356;
	const baseH = 548 + 16;
	const scaleByW = (availW - flankW) / baseW;
	const scaleByH = (availH - portH) / baseH;

	let target = Math.min(scaleByW, scaleByH);
	if (!Number.isFinite(target) || target <= 0) target = 1;
	// Clamp so tiny phones stay usable and the fitted view keeps a little headroom
	// below 1x, which is life size on a 200-ppi-equivalent display.
	target = Math.max(0.25, Math.min(mobile ? 0.9 : 1.15, target));
	return Math.round(target * 1000) / 1000;
}

function applyScreenScale(mode) {
	activeScaleMode = String(mode);
	const isReal = activeScaleMode === "real";
	let numericScale;
	if (activeScaleMode === "fit") numericScale = computeFitScale();
	else if (isReal) numericScale = computeRealSizeScale();
	else numericScale = SCALE_STEPS[activeScaleMode] ?? SCALE_STEPS["1.25"];
	document.documentElement.style.setProperty("--screen-scale", String(numericScale));
	document.documentElement.dataset.scale = activeScaleMode;
	// One device pixel per CSS pixel keeps the firmware's 240x320 bitmap crisp;
	// any other factor is resampled smoothly.
	const isIntegerScale = Math.abs(numericScale - Math.round(numericScale)) < 0.01;
	document.documentElement.dataset.scaleSmooth = isIntegerScale ? "0" : "1";
	document.querySelectorAll("[data-scale]").forEach((b) => {
		b.classList.toggle("active", b.dataset.scale === activeScaleMode);
	});
	// A true-size chassis can be taller/wider than the stage: allow scrolling
	// instead of clipping it, and tell the user what they are looking at.
	document.documentElement.classList.toggle("real-size-mode", isReal);
	el.realBadge?.classList.toggle("hidden", !isReal);
	el.realSizeNote?.classList.toggle("hidden", !isReal);
	if (isReal) updateRealSizeReadout(numericScale);
}

function setMobileView(view) {
	document.body.dataset.mobileView = view;
	document.querySelectorAll("[data-mobile-nav]").forEach((b) => {
		b.classList.toggle("active", b.dataset.mobileNav === view);
	});
	if (view === "builds" || view === "hardware" || view === "sd" || view === "remote" || view === "credits" || view === "showcase" || view === "guide" || view === "donate") {
		activateTab(view, false);
	}
	if (view === "device" && activeScaleMode === "fit") {
		requestAnimationFrame(() => applyScreenScale("fit"));
	}
}

document.querySelectorAll("[data-mobile-nav]").forEach((btn) => {
	btn.addEventListener("click", () => {
		setMobileView(btn.dataset.mobileNav);
	});
});

applyScreenScale(activeScaleMode);

if (typeof ResizeObserver !== "undefined" && el.stageCanvasWrap) {
	const ro = new ResizeObserver(() => {
		if (activeScaleMode === "fit") {
			applyScreenScale("fit");
		}
	});
	ro.observe(el.stageCanvasWrap);
}

window.addEventListener("resize", () => {
	if (activeScaleMode === "fit" || activeScaleMode === "real") {
		applyScreenScale(activeScaleMode);
	}
});

window.addEventListener("orientationchange", () => {
	setTimeout(() => {
		if (activeScaleMode === "fit" || activeScaleMode === "real") {
			applyScreenScale(activeScaleMode);
		}
	}, 120);
});

// Zooming changes how many CSS px a millimetre is, so re-solve Real size after it
window.addEventListener("pageshow", () => {
	if (activeScaleMode === "real") applyScreenScale("real");
});

document.querySelectorAll("[data-scale]").forEach((btn) => {
	btn.addEventListener("click", () => {
		applyScreenScale(btn.dataset.scale);
	});
});

el.realSizeNoteFit?.addEventListener("click", () => {
	applyScreenScale("fit");
});

el.audioToggleBtn.addEventListener("click", () => {
	setAudioEnabled(!audioEnabled);
	showToast(audioEnabled ? "Live DAC audio playback enabled" : "Browser audio muted");
});

el.topJacks?.addEventListener("click", () => {
	setAudioEnabled(!audioEnabled);
	showToast(audioEnabled ? "Headphones connected · Live DAC audio enabled" : "Headphones unplugged · Browser audio muted");
});

function setDeviceFlipped(flipped) {
	el.v1Assembly?.classList.toggle("flipped", flipped);
	if (el.flipDeviceBtn) {
		el.flipDeviceBtn.textContent = flipped ? emuT("btn_front_view") : emuT("btn_back_view");
		el.flipDeviceBtn.classList.toggle("active", flipped);
	}
}

el.flipDeviceBtn?.addEventListener("click", () => {
	if (isMobileViewport() && document.body.dataset.mobileView !== "device") {
		setMobileView("device");
	}
	const next = !el.v1Assembly?.classList.contains("flipped");
	setDeviceFlipped(next);
});

el.v1ChassisBack?.addEventListener("click", () => {
	setDeviceFlipped(false);
});

el.sdSlotBtn?.addEventListener("click", () => {
	activateTab("sd");
});

el.usbcPort?.addEventListener("click", () => {
	activateTab("hardware");
});

/* --------------------------------------------------------------------------
 * Bilingual UI (VI / EN), V3 Blaze Firmware Builder & Credits
 * -------------------------------------------------------------------------- */
const EMU_I18N = {
	vi: {
		topbar_github: "GitHub ↗",
		topbar_build_fw: "Build & Tải FW V3",
		btn_sonixlink_web: "Nii Web (:7800)",
		btn_sonixlink_web_title: "Mở giao diện Nii Web Hub ở cổng 7800 (cần bật Không dây → SonixLink → Nii trên màn hình V3)",
		topbar_building_fw: "Đang build FW...",
		btn_back_view: "Mặt sau",
		btn_front_view: "Mặt trước",
		scale_fit: "Vừa khung",
		scale_fit_title: "Co giãn thiết bị vừa khung màn hình",
		scale_real: "Thật",
		scale_real_title: "Hiển thị kích thước vật lý thật 3.2 inch",
		audio_toggle_title: "Bật/tắt âm thanh từ DAC ảo",
		audio_off: "Âm thanh: Tắt",
		audio_on: "Âm thanh: Bật",
		flip_title: "Lật xem mặt sau TempoTec V3 Blaze",
		shot_title: "Chụp ảnh 320×480 PNG (phím tắt: S)",
		dev_shot_title: "Chụp màn hình lưu vào /Screenshots/ trên máy",
		fw_btn_build_title: "Biên dịch firmware TempoTec V3 Blaze (.upt) và tải về",
		rot_badge: "Xoay 180°",
		real_badge: "Tỉ lệ 1:1",
		sd_slot_title: "Khe thẻ nhớ microSD (bấm để mở trình quản lý thẻ)",
		overlay_off: "Màn hình tắt",
		overlay_press_pwr: "Nhấn nút Nguồn để bật",
		btn_power_on: "Bật nguồn V3",
		btn_prev_title: "Bài trước / Tua lùi (phím: ←)",
		btn_play_title: "Phát / Tạm dừng (phím: Space)",
		btn_next_title: "Bài tiếp / Tua tới (phím: →)",
		back_flip_title: "Bấm để quay lại màn hình trước",
		back_hint: "Bấm để quay lại màn hình",
		bottom_jacks_title: "Cổng 4.4mm Balanced, Type-C và 3.5mm SE (bấm cổng tai nghe để bật/tắt âm thanh)",
		usbc_title: "USB Type-C Sạc / Dữ liệu (bấm để mở tab Phần cứng)",
		btn_pwr_title: "Nguồn (nhấn: tắt/mở màn · giữ 2s: menu nguồn · phím: P)",
		btn_volup_title: "Tăng âm lượng (phím: ↑ / +)",
		btn_voldown_title: "Giảm âm lượng (phím: ↓ / -)",
		tele_led: "LED",
		tele_backlight: "Đèn nền",
		tele_volume: "Âm lượng",
		tele_battery: "Pin",
		tele_screen: "Màn hình",
		btn_boot_sel: "Khởi động bản chọn",
		btn_del: "Xóa",
		meta_checking: "Đang kiểm tra bản dựng...",
		btn_boot_latest: "Khởi động bản mới nhất",
		link_open_tab: "Mở emulator ở tab mới",
		test_web_title: "Thử bản dựng web tùy chỉnh",
		btn_browse_zip: "Chọn file ZIP",
		dropzone_zip_html: "Kéo thả gói <strong>.sonix-web.zip</strong> vào đây để chạy thử",
		btn_fetch: "Tải",
		hw_bat_title: "Pin & Bộ sạc",
		bat_crit: "3% Nguy kịch",
		bat_low: "15% Yếu",
		chg_discharging: "Xả pin",
		chg_charging: "Đang sạc",
		chg_full: "Đầy",
		chg_hold: "Cắm sạc (Giữ)",
		hw_led_title: "Đèn LED RGB SGM31324",
		led_color: "Màu sắc",
		led_steps: "Mức dòng (0–79)",
		led_timing: "Nhịp thở",
		hw_actions_title: "Thao tác & Tổ hợp phím",
		act_hold_pwr: "Giữ nguồn (2s)",
		act_combo_shot: "Chụp Vol+ & Nguồn",
		act_chg_screen: "Màn hình sạc",
		act_reboot: "Khởi động lại V3",
		act_power_off: "Tắt nguồn",
		act_reset_cfg: "Đặt lại lần đầu",
		hw_airpods_title: "Mô phỏng AirPods",
		ap_model: "Mẫu tai nghe",
		ap_noise: "Chống ồn",
		ap_noise_anc: "Chống ồn chủ động (ANC)",
		ap_noise_trans: "Xuyên âm (Transparency)",
		ap_noise_adapt: "Thích ứng (Adaptive)",
		ap_noise_off: "Tắt (Off)",
		ap_left: "Trái",
		ap_right: "Phải",
		ap_case: "Hộp sạc",
		ap_hint: "Sau khi bật (máy sẽ khởi động lại), vào <strong>Không dây → Bluetooth → AirPods</strong> trên màn hình V3 để xem pin &amp; chỉnh chống ồn.",
		sd_upload: "Tải tệp lên",
		sd_refresh: "Làm mới",
		sd_dropzone: "Bấm hoặc kéo thả nhạc (.mp3, .flac, .wav, .ogg, .m4a), game (.gba, .gb/.gbc, .jar/.jad), ảnh nền, phông chữ (.ttf/.otf), sách (.epub) hoặc theme vào đây",
		sd_local_badge: "💾 Lưu cục bộ trên trình duyệt (IndexedDB · không tải lên server)",
		sd_local_stats: "💾 Lưu trên trình duyệt (IndexedDB) · {count} tệp ({size})",
		sd_new_folder: "+ Thư mục",
		sd_clear_all: "Xóa hết",
		sd_mkdir_prompt: "Nhập tên thư mục mới:",
		sd_clear_confirm: "Xóa toàn bộ tệp trên thẻ nhớ ảo (lưu cục bộ trên trình duyệt)?",
		sd_cleared_toast: "Đã xóa hết tệp trên thẻ nhớ ảo!",
		sd_empty: "Thư mục trống. Tải tệp lên hoặc kéo thả vào khung phía trên.",
		usb_title: "Điều khiển USB trực tiếp (V3 Blade Nii)",
		usb_desc_html: "Tính năng này kết nối với máy <strong>TempoTec V3 Blaze</strong> thật qua cáp USB (WebUSB). Hãy bật <strong>Tùy chọn nhà phát triển → ADB</strong> trên máy và cắm thẻ microSD.",
		usb_connect: "Kết nối V3",
		usb_disconnect: "Ngắt kết nối",
		usb_dl_log: "Tải log lỗi",
		usb_status_idle: "Chưa kết nối. Các trình chỉnh sửa vẫn dùng được ngoại tuyến.",
		usb_log_note_html: "Cần bật <strong>Ghi log ra microSD</strong>. Tệp nhật ký xử lý ngay trên trình duyệt, không tải lên máy chủ ngoài.",
		usb_peq_title: "Parametric EQ (PEQ)",
		usb_peq_desc: "Chọn dải tần rồi kéo trên biểu đồ để chỉnh tần số và gain. Đường đáp tuyến ước tính ở 48 kHz.",
		lbl_enabled: "Bật",
		lbl_type: "Loại lọc",
		lbl_freq: "Tần số (Hz)",
		lbl_gain: "Gain (dB)",
		usb_open_local: "Mở file máy tính",
		usb_list_presets: "Danh sách preset V3",
		usb_open_preset: "Mở preset V3",
		usb_new_preset: "Tên preset mới",
		usb_export_apo: "Xuất file APO",
		usb_save_peq: "Lưu preset vào V3",
		usb_peq_note_html: "Lưu tại thư mục <code>PEQ/</code> trên thẻ nhớ.",
		usb_kit_title: "Bộ âm thanh Tape Deck",
		usb_kit_desc: "Chọn các tệp PCM WAV từ máy tính cho 16 pad trống.",
		usb_kit_name: "Tên bộ kit mới",
		usb_save_kit: "Lưu bộ kit vào V3",
		usb_kit_note_html: "Trên V3 Blade Nii, mở <strong>Tape Deck → Pads → Kits → Tải bộ trống</strong>.",
		usb_pl_title: "Trình sửa Playlist",
		usb_pl_desc_html: "Mỗi dòng là một đường dẫn nhạc tính từ gốc thẻ nhớ, ví dụ <code>Music/Album/BaiHat.flac</code>.",
		usb_open_pl: "Mở playlist máy tính",
		usb_list_pl: "Danh sách playlist V3",
		usb_load_pl: "Mở playlist V3",
		usb_pl_content: "Nội dung playlist",
		usb_pl_name: "Tên playlist mới",
		usb_export_m3u: "Xuất M3U",
		usb_save_pl: "Lưu playlist vào V3",
		usb_pl_note_html: "Dùng mục <strong>Playlists → Sao lưu / Nhập</strong> trên V3 Blade Nii.",
		keys_title: "Bản đồ phím tắt & Nút cứng",
		key_pwr: "Nút nguồn (nhấn / giữ 2s)",
		key_vol: "Tăng / Giảm âm lượng (cạnh phải)",
		key_transport: "Trước / Phát-Dừng / Tiếp (3 nút mặt trước)",
		key_shot: "Chụp ảnh PNG trình duyệt",
		key_scroll: "Cuộn danh sách trên màn hình",
		key_scroll_val: "Kéo chuột hoặc Con lăn",
		tips_title: "Gợi ý thử nghiệm nhanh",
		tips_list_html: "<li>Mở <strong>Nhạc</strong> và chọn bài hát mẫu (bật <strong>Âm thanh: Bật</strong> trên thanh công cụ để nghe âm thanh PCM).</li><li>Chuyển giữa các bài 44.1 kHz / 96 kHz để xem đèn <strong>LED RGB SGM31324</strong> bên cạnh phải đổi màu theo chuẩn TempoTec V3 Blaze.</li><li>Nhấn giữ nút <strong>Nguồn (2s)</strong> để mở menu nguồn của V3.</li><li>Kéo thanh pin về <strong>15%</strong> hoặc chọn <strong>Đang sạc</strong> để kiểm tra đèn LED và biểu tượng pin.</li><li>Thử 3 nút cứng <strong>|&lt; &nbsp; &gt; &nbsp; &gt;|</strong> ở phần cằm mặt trước giống máy thật.</li>",
		vid_title: "Video cho TempoTec V3 Blaze",
		vid_desc_html: "Chip Ingenic X1600E không có bộ giải mã phần cứng H.264/HEVC. V3 Blade Nii phát video bằng giải mã mềm <strong>MPEG-1 + âm thanh MP2</strong> trong định dạng <code>.mpg</code>.",
		vid_conv_title: "Lệnh chuyển đổi nhanh ffmpeg",
		vid_conv_hint_html: 'Chuyển đổi mọi video sang <code>.mpg</code> tương thích V3 Blaze (cần cài <a href="https://ffmpeg.org/download.html" target="_blank" rel="noopener">ffmpeg</a>).',
		vid_rec: "Khuyên dùng (320×240, 24 fps):",
		vid_small: "Dung lượng nhẹ (bitrate thấp):",
		btn_copy: "Sao chép",
		vid_tips_html: "<li>Chép tệp <code>.mpg</code> vào thẻ microSD rồi mở từ mục <strong>Tệp</strong>.</li><li>Chạm đúp vào video để đổi chế độ ngang / dọc.</li><li>Phím Tiếp/Trước tua ±30s, Phát/Dừng tạm dừng.</li><li>Giữ bitrate ≤ 1.5 Mbps để giải mã mượt trên CPU MIPS.</li><li>Trình phát video cần framebuffer phần cứng nên chỉ chạy trên máy thật.</li>",
		logs_title: "Nhật ký trực tiếp",
		logs_filter: "Lọc nhật ký...",
		logs_follow: "Theo dõi",
		logs_clear: "Xóa",
		stream_all: "Tất cả",
		mob_builds: "FW",
		mob_hw: "Cứng",
		mob_logs: "Log",
		modal_shot: "Ảnh chụp màn hình",
		btn_close: "Đóng",
		btn_dl_png: "Tải PNG",
		btn_screenshot: "Chụp ảnh PNG",
		btn_device_shot: "Chụp trên máy",
		tab_builds: "Firmware V3",
		tab_hardware: "Phần cứng",
		tab_sd: "microSD",
		tab_remote: "Live USB",
		tab_keys: "Phím tắt",
		tab_video: "Video",
		tab_credits: "Giới thiệu & Tính năng",
		tab_showcase: "✦ Showcase",
		tab_guide: "Hướng dẫn",
		tab_donate: "♥ Ủng hộ",
		mob_credits: "Tính năng",
		mob_showcase: "Ảnh",
		mob_guide: "H.dẫn",
		mob_donate: "Ủng hộ",
		showcase_hero_title: "✦ Trải nghiệm thực tế V3 Blade Nii 2.6.2",
		showcase_hero_html: `<p class="showcase-hero-prose">Khám phá <strong>11 ảnh chụp màn hình thật 320×480</strong> trên <strong>TempoTec V3 Blaze</strong> — từ giao diện phát nhạc Aura xoay đĩa mượt mà, EQ 10 dải có Preset nhanh, USB DAC kép AK4493SEQ, kho Streaming trực tuyến đến giả lập GBA, Java J2ME &amp; thú cưng ảo Kanna. <strong>Bấm vào bất kỳ ảnh nào để phóng to!</strong></p>`,
		showcase_cat_all: "Tất cả (11)",
		showcase_cat_audio: "Âm thanh & Giao diện",
		showcase_cat_streaming: "Nhạc trực tuyến",
		showcase_cat_games: "Giả lập & Game",
		showcase_cat_personal: "Pet & Hệ thống",
		showcase_zoom_hint: "Bấm để phóng to ↗",
		donate_thanks_title: "♥ Lời cảm ơn chân thành",
		donate_thanks_body_html: `
			<p class="donate-thanks-prose">
				<strong>Cảm ơn bạn rất nhiều</strong> đã dành thời gian ghé thăm, trải nghiệm và ủng hộ dự án mã nguồn mở <strong>V3 Blade Nii</strong> dành cho TempoTec V3 Blaze!
			</p>
			<p class="donate-thanks-prose">
				Dự án được chia sẻ hoàn toàn miễn phí theo giấy phép <strong>GPL-3.0</strong>. Mọi sự đóng góp — dù chỉ là một ly cà phê, một lời động viên, một báo lỗi chi tiết hay một lượt chia sẻ — đều là nguồn động lực vô cùng lớn giúp mình tiếp tục duy trì, sửa lỗi và phát triển thêm nhiều tính năng mới cho cộng đồng.
			</p>
			<p class="donate-thanks-sign">Trân trọng &amp; biết ơn rất nhiều! — Seiiin.o [Niim]</p>`,
		donate_bank_title: "Ngân hàng Việt Nam (VietQR)",
		donate_bank_desc_html: `Mở ứng dụng ngân hàng hoặc ví điện tử hỗ trợ <strong>VietQR / Napas 247</strong> và quét mã phía trên để ủng hộ trực tiếp trong nước.<br>Cảm ơn bạn rất nhiều vì đã tiếp thêm năng lượng cho dự án!`,
		donate_kofi_title: "Quốc tế qua Ko-fi",
		donate_kofi_desc_html: `Nếu bạn đang ở ngoài Việt Nam hoặc muốn mời mình một ly cà phê qua <strong>Ko-fi</strong> (hỗ trợ PayPal &amp; thẻ quốc tế), hãy nhấn nút bên dưới nhé.`,
		donate_kofi_btn: "☕ Ủng hộ qua Ko-fi ↗",
		fw_builder_title: "Build & Tải Firmware TempoTec V3 Blaze (.upt)",
		fw_status_idle: "Sẵn sàng biên dịch và đóng gói v3_analog_2025.upt trực tiếp trên server.",
		fw_status_building: "Đang biên dịch firmware V3 Blaze (MIPS32 X1600E)... Xem tiến độ ở khung Live Logs bên dưới.",
		fw_status_success: "Build thành công! Bạn có thể tải file .upt và mã MD5 bên dưới.",
		fw_status_no_stock: "Chưa tìm thấy v3_analog_2025.upt.stock. Hãy bấm \"Tải lên .upt gốc\" trước khi build.",
		fw_stock_ready: "Có .upt gốc",
		fw_stock_missing: "Thiếu .upt gốc",
		fw_btn_build: "Build Firmware V3 (.upt)",
		fw_btn_upload_stock: "Tải lên .upt gốc",
		fw_btn_rebuild_web: "Rebuild Web Emulator",
		fw_btn_download: "Tải về",
		fw_no_artifacts: "Chưa có file firmware nào được build trong thư mục dist/.",
		emu_builds_title: "Bản dựng Web Emulator",
		build_hint_html: 'Dùng <code>make -C sonix-player web-wasm-bundle</code> để tạo gói thử nghiệm trên trình duyệt. File cập nhật máy thật là <code>v3_analog_2025.upt</code> (không nạp vào khung này). Chỉ nạp gói bạn tin tưởng.',
		toast_fw_started: "Đang bắt đầu build firmware V3 Blaze...",
		toast_fw_done: "Đã build xong v3_analog_2025.upt!",
		toast_fw_fail: "Build firmware thất bại — xem chi tiết trong Live Logs.",
		toast_stock_uploaded: "Đã tải lên file firmware gốc v3_analog_2025.upt.stock!",
		toast_no_stock: "Chưa có file .upt gốc! Hãy tải lên trước khi build.",
		credits_btn_github: "Mở GitHub Open-Source ↗",
		credits_btn_releases: "Tải Firmware (Releases) ↗",
		credits_btn_issues: "Báo lỗi / Góp ý",
		features_title: "Danh sách tính năng & Điểm nổi bật",
		features_body_html: `
			<div class="feature-groups">
				<div class="feature-group">
					<h3 class="feature-group-title">🎧 Âm thanh Dual AK4493SEQ &amp; Bản vá lõi V3 Blaze</h3>
					<ul class="credits-list">
						<li><strong>Phần cứng DAC:</strong> chỉnh Gain (Low / <strong>Mid — đã sửa icon &amp; nhãn <code>M Gain</code></strong> / High), 6 Digital Filter, NOS Mode, DRE, DoP (DSD over PCM), Line-Out, Volume Limit, Gapless, Crossfade &amp; ReplayGain.</li>
						<li><strong>Tinh chỉnh chuyên sâu:</strong> <strong>MSEB (MageSound 8-Ball)</strong> theo cảm giác nghe, <strong>EQ 10 dải có dải chọn Preset nhanh ngay trên màn EQ</strong> (Phẳng, Rock, Pop, Jazz, Cổ điển, Dance, Âm trầm, Âm cao, Giọng hát, Acoustic), Parametric EQ (PEQ) &amp; <strong>Auto-EQ</strong> tự đổi theo cổng ra (<code>3.5 SE</code> / <code>4.4 BAL</code> / Bluetooth / USB DAC).</li>
						<li><strong>Pin &amp; Bảo vệ sạc:</strong> <strong>tự ngắt sạc khi đầy 100%</strong> qua AXP2101 (chỉ sạc lại khi rút cắm lại cáp hoặc tụt về <code>&le; 95%</code>, chạy cả khi tắt nguồn sạc; tôn trọng giới hạn 80%) và thông số dung lượng pin chuẩn <strong><code>3500 mAh</code></strong> của V3 Blaze.</li>
						<li><strong>DSP &amp; Thư giãn:</strong> Soundfield, Crossfeed, Balance L/R, Mono &amp; <strong>Ambient / Sleep Soundscapes</strong> (mưa, lửa trại, ồn trắng/hồng/nâu tạo bằng code C).</li>
						<li><strong>Ổn định phần cứng V3 Blaze:</strong> <strong>sửa đúng chiều phím cứng Trước / Tiếp (Prev / Next)</strong>, <strong>sửa kênh màu BGR đèn LED RGB SGM31324 &amp; LED sạc khi tắt nguồn</strong>, khôi phục bộ lọc số &amp; âm lượng <strong>AK4493SEQ</strong> sau ngủ sâu, lọc codec <strong>Bluetooth Receiver</strong> theo chiều thu (tránh lỗi <code>bluealsa</code>), bảo vệ đèn nền Boot Logo, giữ nguyên fix <code>libldacdec.so.1</code>, BT BR/EDR, <code>mount -o noatime</code>, chạm 2 lần sáng màn hình, chuyển đổi USB DAC / Mass Storage &amp; popup âm lượng toàn cục.</li>
					</ul>
					<div class="led-legend" aria-label="Bảng màu LED SGM31324">
						<span class="led-chip"><span class="led-dot" style="background:#1c2028"></span>Tắt: Standby</span>
						<span class="led-chip"><span class="led-dot" style="background:#ef4444"></span>Đỏ: Sạc</span>
						<span class="led-chip"><span class="led-dot" style="background:#60a5fa"></span>Xanh nhạt: Chờ</span>
						<span class="led-chip"><span class="led-dot" style="background:#facc15"></span>Vàng: ≤48 kHz</span>
						<span class="led-chip"><span class="led-dot" style="background:#06b6d4"></span>Cyan: 88.2–192</span>
						<span class="led-chip"><span class="led-dot" style="background:#f97316"></span>Cam: ≥352.5</span>
						<span class="led-chip"><span class="led-dot" style="background:#f8fafc"></span>Trắng: DSD</span>
						<span class="led-chip"><span class="led-dot" style="background:#1d4ed8"></span>Xanh đậm: MQA</span>
					</div>
				</div>
				<div class="feature-group">
					<h3 class="feature-group-title">🎨 Giao diện, Đồng bộ Player &amp; Trung tâm điều khiển</h3>
					<ul class="credits-list">
						<li><strong>13 Player Themes:</strong> Standard, Waveform, Studio, Immersive, Poster, Album Art Max, Vinyl (đĩa xoay 30 FPS), Sticker, Aura (Sáng/Tối), Halo, CD Wave, Gallery, Punch — tự đồng bộ sang <strong>mini-player Trang chủ</strong> &amp; <strong>Màn hình chờ</strong>.</li>
						<li><strong>Cá nhân hóa sâu:</strong> 7 theme hệ thống (thêm <strong>Colorful / Sặc sỡ</strong> lấy cảm hứng từ macOS, tinh chỉnh Sáng/Tối giữ <strong>icon &amp; bố cục mặc định</strong>, tách riêng bộ icon <strong>Tối giản (Nét mảnh)</strong>, OLED &amp; Transparent), logo <strong>Giới thiệu</strong> tràn viền không khung trắng, 13 ngôn ngữ (VI/EN…), <strong>Color Picker</strong> màu nhấn, <strong>7 ảnh nền có sẵn + bộ sưu tập vuốt xem trước</strong>, font mặc định <strong>Google Noto Sans + fallback Trung/Nhật/Hàn/Thái/Ả Rập</strong>, căn lề/giây/Âm lịch/chữ ký màn hình chính &amp; xoay màn hình <code>0°/90°/180°/270°</code> &amp; <strong>chạm 2 lần vùng trống màn hình chính để tắt màn</strong>.</li>
						<li><strong>Âm lịch Việt Nam (Plugin ngoài):</strong> lịch âm truyền thống Việt Nam (UTC+7), Can Chi, nổi bật Tết Nguyên Đán (Giao thừa &rarr; Mùng 3 nền đỏ chữ vàng) &amp; các ngày lễ Việt Nam, tự làm mới mỗi <strong>1 giờ</strong> khi bật.</li>
						<li><strong>Plugin ngoài Lazy (<code>/Plugins/</code>) &amp; Khiên bảo vệ 7 lớp:</strong> mặc định nạp theo yêu cầu (<code>0 KB RAM</code> khi chưa mở) kèm công tắc Tự khởi động ưu tiên trên V3; bảo vệ bằng <strong>SHA-256</strong>, kiểm tra ELF 64-byte/giới hạn <code>4 MB</code>, <strong>chạy thử cách ly bằng <code>fork()</code></strong> (tránh làm sập máy nếu file <code>.so</code> lỗi/crash), cờ <code>.loading</code> xuyên suốt cả Lazy &amp; <code>on_open()</code>, từ chối trùng <code>id</code> và nút thoát khẩn cấp <code>/Plugins/.disable</code>; có sẵn <strong>SD Photo Gallery</strong> đóng gói trong <code>V3_Blade_Nii_Plugins_Pack.zip</code>.</li>
						<li><strong>Trung tâm điều khiển 3 nút/trang:</strong> tên nút dài tự cuộn ngang; thẻ theo dõi <strong>RAM</strong>, <strong>microSD</strong>, <strong>nguồn phát</strong>, các tiến trình <strong>chạy ngầm/nóng máy</strong> &amp; <strong>plugin ngoài đang chạy</strong> (chạm sẽ hỏi xác nhận trước khi dừng).</li>
						<li><strong>Dạng lưới Thư viện 2 / 3 / 4 cột:</strong> hỗ trợ lưới ảnh bìa cho cả <strong>Album</strong>, <strong>Tất cả bài hát</strong> và <strong>Duyệt tệp</strong> trong <em>Cài đặt → Thư viện</em> hoặc trên Nii Web Hub.</li>
						<li><strong>6 Chế độ hoạt động đặc thù (thực thi phần cứng &amp; dịch vụ):</strong> <em>Bình thường</em> (khôi phục đầy đủ), <em>Chỉ nghe nhạc Offline</em> (khóa cứng Wi-Fi/server/LED nháy nhạc, giữ BT, standby + tắt màn 30s), <em>Chỉ USB DAC</em> (tắt Wi-Fi/BT/chạm 2 lần, sáng &le;40%, tắt màn 30s), <em>Siêu tiết kiệm pin</em> (tắt Wi-Fi/BT/LED/crossfade/chạm 2 lần, sáng &le;20%, tắt màn 15s, tự tắt 15p), <em>Tập trung &amp; Ngủ</em> (offline, tắt LED/chạm 2 lần, sáng &le;25%, tắt màn 20s, tự tắt 15p) và <strong>Ngủ kèm Streaming</strong> (giữ Wi-Fi/BT/YouTube/Podcast/Tidal, tắt server/crossfade/LED/chạm 2 lần &amp; hẹn giờ tự tắt).</li>
						<li><strong>Log xoay vòng theo ngày (Chế độ lập trình) &amp; Ổn định 30 FPS:</strong> mặc định <strong>tắt</strong> để không ghi thẻ nhớ/ROM; chỉ tự bật log gọn theo ngày tại <code>.local/logs/sonix_YYYY-MM-DD.log</code> khi mở <em>Chế độ nhà phát triển</em> (tự xóa sau 2 ngày). Giữ nguyên đĩa xoay <strong>30 FPS mượt mà kèm khử răng cưa &amp; bóng đổ Aura</strong> cùng các bản vá ổn định USB/FB/Wi-Fi/WebUI.</li>
						<li><strong>Màn hình cập nhật FW &amp; Tự kiểm tra OTA (2 lần/ngày):</strong> trang cập nhật toàn màn hình theo đúng màu <strong>theme hệ thống</strong> (hỗ trợ <strong>vuốt phải quay lại</strong>, release notes dài cuộn mượt kèm nút <em>Cập nhật / Quay lại</em> ghim dưới), kèm <strong>tác vụ tự kiểm tra OTA ngầm mỗi 12 giờ khi có Wi-Fi</strong> hiển thị thanh <em>Xem / Bỏ qua</em> trên <strong>Màn hình chính</strong> &amp; <strong>Trung tâm điều khiển</strong> + nháy LED báo bản mới.</li>
					</ul>
				</div>
				<div class="feature-group">
					<h3 class="feature-group-title">🌐 Nii Web Hub (<code>Không dây → SonixLink → Nii</code>, cổng <code>:7800</code> — tính năng mở rộng nằm trong SonixLink (dùng chung worker, tách riêng khỏi app SonixLink gốc))</h3>
					<ul class="credits-list">
						<li><strong>Giao diện shadcn/ui (Zinc) ngoại tuyến &amp; tách riêng khỏi SonixLink gốc:</strong> giữ SonixLink cho ứng dụng di động gốc, còn mọi điều khiển trình duyệt nằm dưới <strong>Không dây → SonixLink → Nii</strong> với biểu tượng riêng. Sidebar trái <code>216px</code> trên PC / bottom bar trên điện thoại, render 100% bằng JS, <strong>chuyển Sáng / Tối</strong>, đồng bộ 13 theme Player + ảnh bìa, <strong>Pin &amp; Bảo vệ sạc (gồm ngắt 100%)</strong>, <strong>LED &amp; Smart Visualizer Studio (<code>1..10</code>)</strong>, <strong>Gán lại phím cứng</strong>, <strong>Tự kiểm tra OTA (2 lần/ngày)</strong>, <strong>USB DAC</strong> (46ms), <strong>Auto-EQ</strong>, <strong>lưới tách riêng</strong>, <strong>Màn hình chính</strong>, <strong>YT Music Direct OAuth / Smart Import / Custom Invidious</strong>, <strong>Plugin ngoài</strong>, Phông chữ, Ảnh nền &amp; log trực tiếp.</li>
						<li><strong>Tối ưu iPhone (Safari PWA):</strong> hiển thị địa chỉ IP &amp; mã QR ngay trên máy V3, thêm vào màn hình chính dùng như app gốc mà không cần app rời.</li>
						<li><strong>An toàn trên Wi-Fi công cộng:</strong> mặc định khóa ở chế độ <strong>Chỉ xem</strong>, muốn thay đổi phải bật <em>Cho phép điều khiển qua Web</em> trên V3 và nhập mã 6 ký tự ngẫu nhiên (tự khóa 60s nếu sai 5 lần).</li>
					</ul>
				</div>
				<div class="feature-group">
					<h3 class="feature-group-title">🌐 Streaming, YouTube Music, Podcasts &amp; Radio</h3>
					<ul class="credits-list">
						<li><strong>8 dịch vụ trực tuyến:</strong> SoundCloud, YouTube Music, Qobuz, Tidal, Jellyfin, Subsonic / Navidrome, Podcasts &amp; Radio.</li>
						<li><strong>YouTube Music:</strong> <strong>Đăng nhập trực tiếp Google OAuth 2.0 Device Code (QR)</strong> trên V3 &amp; Nii Web Hub (tự gia hạn <code>refresh_token</code>, hỗ trợ <code>/ytmusic_oauth.ini</code>), <strong>Nhập thông minh</strong> (<code>Copy as cURL</code> bash/Windows cmd, <code>Copy as fetch</code>, <code>oauth.json</code>, <code>cookies.txt</code>), <strong>4 tầng dự phòng</strong> gồm LAN Relay &amp; <strong>Custom Invidious URL</strong>, kiểm tra phiên thực tế &amp; nút Hủy.</li>
						<li><strong>Podcasts &amp; Radio:</strong> duyệt bảng xếp hạng hoặc đăng ký RSS feed, tải tập nghe offline, nhớ tiến độ, tua nhanh &amp; hẹn giờ ngủ; hỗ trợ nghe đài qua danh sách tùy chỉnh <code>radio.txt</code>.</li>
					</ul>
				</div>
				<div class="feature-group">
					<h3 class="feature-group-title">📚 Sách nói (Audiobooks) &amp; Sách điện tử (EPUB)</h3>
					<ul class="credits-list">
						<li><strong>Sách nói (Audiobooks):</strong> tự quét thư viện từ thẻ nhớ, gom theo tác giả/bộ truyện (series), <strong>tự nhớ vị trí đang nghe</strong>, đánh dấu mốc (bookmark), xem tóm tắt sách &amp; hẹn giờ ngủ riêng cho sách nói.</li>
						<li><strong>Đọc sách điện tử (EPUB):</strong> đọc <code>.epub</code> trong <code>/Books/</code>, hỗ trợ đánh dấu trang, mục lục &amp; đổi font chữ thoải mái trên màn 3.2".</li>
					</ul>
				</div>
				<div class="feature-group">
					<h3 class="feature-group-title">🎮 Giả lập Game (GB / GBC / GBA / J2ME) &amp; Mini-games</h3>
					<ul class="credits-list">
						<li><strong>GB / GBC (<code>Gearboy</code>):</strong> save-state kèm ảnh thu nhỏ, lọc LCD-grid, bảng màu GB, tự động flush <code>.sav</code> khi tạm dừng/thoát.</li>
						<li><strong>GBA (<code>gpSP</code>):</strong> gán nút cứng V3, tùy chỉnh ẩn/hiện/vị trí phím ảo &amp; kích thước màn hình, tự lưu SRAM định kỳ kèm snapshot <code>.sram</code>.</li>
						<li><strong>Java J2ME (<code>nano_j2me</code>):</strong> chơi thẳng <code>.jar</code>/<code>.jad</code> không cần JVM rời, lưu RMS riêng từng game trong <code>/Games/J2ME/Saves/</code>.</li>
						<li><strong>Mini-game giải trí:</strong> Sudoku (5 độ khó + nút trái tim thử sai không giới hạn), Rắn săn mồi (vuốt đổi hướng), 2048 &amp; Dino.</li>
					</ul>
				</div>
				<div class="feature-group">
					<h3 class="feature-group-title">🐾 Nuôi thú cưng ảo (Virtual Pet) &amp; Tiện ích</h3>
					<ul class="credits-list">
						<li><strong>Virtual Pet HD &amp; Pixel:</strong> hỗ trợ PNG RGBA sắc nét (như Kanna <code>222×240</code>) &amp; Pixel Art nhiều khung hình động (<code>idle</code>, <code>walk</code>, <code>happy</code>, <code>sleep</code>), tải trực tiếp từ <code>/Pets/</code> để tiết kiệm ROM/RAM.</li>
						<li><strong>Đổi nền phòng Pet tùy chỉnh:</strong> nạp ảnh nền tĩnh hoặc chuỗi ảnh động (<code>bg.ini</code>) trực tiếp từ <code>/Pets/bg/</code>.</li>
						<li><strong>Tiện ích khác:</strong> <strong>Pomodoro / Focus Timer</strong> tự giảm âm lượng khi hết phiên, xem video <strong>MPEG-1 <code>.mpg</code></strong>, Ghi chú &amp; Vault.</li>
					</ul>
				</div>
			</div>`,
		guide_install_title: "Cài đặt, Cập nhật OTA & Khôi phục",
		guide_install_html: `
			<h3 class="guide-subhead">1. Cách lấy &amp; lưu firmware gốc v1.3 (khi tự build / trích khóa)</h3>
			<ol class="guide-steps">
				<li>Kho mã nguồn <strong>không phát tán FW gốc</strong> và <strong>không ghép sẵn khóa Tidal/Qobuz</strong>. Hiện trang chủ TempoTec chỉ đăng bản <strong>v1.2</strong>, còn bản <strong>v1.3</strong> được trả về qua OTA.</li>
				<li>Tải đúng <strong>"TempoTec V3 Blaze Firmware V1.2"</strong> tại <a href="https://www.tempotec.net/pages/firmware-download" target="_blank" rel="noopener">trang firmware TempoTec</a> (KHÔNG chọn bản <code>V3 V1.0</code> thường).</li>
				<li>Chép <code>v3_analog_2025.upt</code> (bản v1.2) vào gốc thẻ nhớ microSD, rồi cài qua <strong>Cài đặt → Hệ thống → Cập nhật firmware → Từ thẻ SD</strong> <em>(bỏ qua nếu máy đang ở sẵn v1.2 gốc)</em>.</li>
				<li>Kết nối Wi-Fi cho máy, vào <strong>Cài đặt → Hệ thống → Cập nhật firmware → Cập nhật OTA</strong> để server TempoTec tải về gói <strong>firmware gốc v1.3</strong> (<code>v3_analog_2025.upt</code>).</li>
				<li><strong>Lưu lại file v1.3 ngay:</strong> chép file <code>v3_analog_2025.upt</code> vừa tải từ thẻ nhớ sang máy tính/dự phòng (hủy/tạm dừng trước khi máy tự reboot hoặc chép ngay sau khi tải xong trước khi bị xóa), đổi tên bản sao thành <code>v3_analog_2025.upt.stock</code>.</li>
				<li>Kiểm tra mã SHA-256 phải khớp bản v1.3: <code>5aa1bf262e9241737086076eef0f238e54e75ae226fa0c845d126de11ac01e95</code>.</li>
			</ol>
			<h3 class="guide-subhead">2. Cài đặt bản build sẵn từ GitHub Releases</h3>
			<ol class="guide-steps">
				<li><strong>Chuyển từ FW mod khác:</strong> khuyên nên quay về FW gốc <strong>v1.3</strong> (hoặc đặt lại <code>/data</code>) trước khi flash, vì file <code>.upt</code> chỉ ghi đè kernel chính + rootfs còn <code>/data</code> và <code>.local/</code> vẫn giữ lại nên có thể xung đột.</li>
				<li>Tải <code>v3_analog_2025.upt</code> (và kiểm tra <code>v3_analog_2025_md5.txt</code>) tại mục <a href="https://github.com/rulios-niim/VN-tempotec-v3-blade-nii/releases" target="_blank" rel="noopener">Releases</a>.</li>
				<li>Chép file vào <strong>thư mục gốc</strong> thẻ nhớ microSD (FAT32 / exFAT), đảm bảo pin máy <strong>≥ 50%</strong>.</li>
				<li>Vào <strong>Cài đặt → Cập nhật hệ thống → Chọn file .upt trên thẻ nhớ</strong> và chờ máy tự nạp (~2–3 phút).</li>
			</ol>
			<h3 class="guide-subhead">3. Cập nhật OTA, Khôi phục về gốc &amp; Cứu máy (Recovery)</h3>
			<ul class="guide-steps">
				<li><strong>OTA qua Wi-Fi &amp; Tự kiểm tra ngầm (2 lần/ngày):</strong> sau khi cài V3 Blade Nii, vào <strong>Cài đặt → Cập nhật hệ thống → Cập nhật OTA</strong> để kiểm tra ngay; hoặc để mặc định <strong>Tự kiểm tra OTA (2 lần/ngày)</strong> — mỗi 12 giờ khi có Wi-Fi máy sẽ tự báo thanh <em>Xem / Bỏ qua</em> trên <strong>Màn hình chính</strong> &amp; <strong>Trung tâm điều khiển</strong> (kèm nháy LED).</li>
				<li><strong>Về firmware gốc:</strong> chép firmware gốc vào gốc thẻ nhớ với tên <code>v3_analog_2025.upt</code> rồi vào <strong>Cài đặt → Hệ thống → Cập nhật firmware → Từ thẻ SD</strong> (bản v1.2 tại <a href="https://www.tempotec.net/pages/firmware-download" target="_blank" rel="noopener">trang firmware TempoTec</a>, không phải <code>V3 V1.0</code>; v1.3 cập nhật OTA từ đó).</li>
				<li><strong>Nếu máy không khởi động được:</strong> tắt hẳn máy, giữ đồng thời <strong>Power + Bài trước (Previous track)</strong> qua khỏi logo TempoTec cho đến khi updater hiện ra.</li>
				<li><strong>Lưu ý:</strong> file <code>v3_analog_2025.upt</code> hợp lệ ở gốc thẻ nhớ sẽ <strong>tự động flash ngay mà không hỏi</strong>. Gói <code>.upt</code> chỉ ghi <strong>kernel chính và rootfs</strong>; bootloader và recovery không bao giờ bị động tới.</li>
			</ul>`,
		guide_usage_title: "Hướng dẫn sử dụng chi tiết từng tính năng",
		guide_usage_html: `
			<h3 class="guide-subhead">1. Thao tác nhanh, EQ Preset &amp; Trung tâm điều khiển</h3>
			<ul class="guide-steps">
				<li><strong>Một tay:</strong> vuốt từ cạnh dưới lên để mở <em>Trung tâm điều khiển</em> (3 nút/trang); vuốt từ cạnh trên xuống để mở <em>EQ chi tiết</em> (tùy chỉnh lại trong <em>Cài đặt → Thao tác vuốt</em>).</li>
				<li><strong>Chọn nhanh Preset EQ:</strong> ngay dưới công tắc <em>Bật</em> trong màn <strong>EQ</strong> có thanh cuộn ngang 10 preset sẵn (Phẳng, Rock, Pop, Jazz, Cổ điển, Dance, Âm trầm, Âm cao, Giọng hát, Acoustic) — chạm là tự bật EQ và áp dụng ngay; bấm <em>Tải Preset</em> bên phải để mở danh sách preset đã lưu.</li>
				<li><strong>Player Theme đồng bộ:</strong> bấm nút đổi giao diện ngay trong màn Player (13 kiểu); mini-player Trang chủ &amp; Màn hình chờ sẽ tự đồng bộ theo.</li>
				<li><strong>Kiểm tra nóng máy:</strong> mở Trung tâm điều khiển xem RAM, microSD, nguồn phát và các dịch vụ chạy ngầm (<em>Wi-Fi, SonixLink, Nii Web, Truyền tệp, AirPlay, DLNA, High Gain</em>); chạm vào thẻ màu hổ phách để tắt nhanh.</li>
			</ul>
			<h3 class="guide-subhead">2. Kết nối Nii Web Hub (iOS / Android / PC — shadcn/ui Zinc ngoại tuyến)</h3>
			<ol class="guide-steps">
				<li>Kết nối V3 Blaze vào cùng mạng Wi-Fi với điện thoại hoặc máy tính.</li>
				<li>Vào <strong>Không dây → SonixLink → Nii</strong> và bật <strong>Nii Web Hub</strong> → màn hình sẽ hiện <strong>địa chỉ IP</strong>, <strong>mã QR</strong> và <strong>mã PIN 6 ký tự</strong> (đổi ngẫu nhiên mỗi lần bật).</li>
				<li>Mở <code>http://&lt;IP-V3&gt;:7800</code> (sidebar trái 216px trên PC; trên iPhone, bấm <em>Chia sẻ → Thêm vào màn hình chính</em> để dùng như app).</li>
				<li>Mặc định Web UI ở chế độ <strong>Chỉ xem</strong>. Bật <strong>Cho phép điều khiển qua Web</strong> trên V3 rồi nhập mã 6 ký tự để mở toàn bộ công cụ chỉnh sâu: <strong>Pin &amp; Bảo vệ sạc (tự ngắt 100%)</strong>, <strong>LED &amp; Visualizer Studio (1..10)</strong>, <strong>Gán lại phím cứng</strong>, <strong>Tự kiểm tra OTA (2 lần/ngày)</strong>, DAC/MSEB/EQ/PEQ, upload file, YouTube Music &amp; Plugin ngoài.</li>
			</ol>
			<h3 class="guide-subhead">3. Đăng nhập &amp; sử dụng YouTube Music (OAuth QR, Nhập thông minh &amp; Đa dự phòng)</h3>
			<ol class="guide-steps">
				<li><strong>Cách A — Đăng nhập trực tiếp Google OAuth 2.0 Device Code (QR, khuyên dùng):</strong> (1) Tạo project mới tại <a href="https://console.cloud.google.com/projectcreate" target="_blank" rel="noopener">Google Cloud New Project</a> &rarr; (2) Bật <a href="https://console.cloud.google.com/apis/library/youtube.googleapis.com" target="_blank" rel="noopener">YouTube Data API v3</a> &rarr; (3) Cấu hình <a href="https://console.cloud.google.com/auth/overview" target="_blank" rel="noopener">OAuth Consent (External)</a> &amp; thêm Gmail vào <a href="https://console.cloud.google.com/auth/audience" target="_blank" rel="noopener">Test users</a> &rarr; (4) Tạo Client ID loại <strong>TVs and Limited Input devices</strong> tại <a href="https://console.cloud.google.com/auth/clients" target="_blank" rel="noopener">Google Auth Clients</a> &rarr; (5) Dán vào <strong>Nii Web Hub → YouTube Music → Direct OAuth</strong> (hoặc <code>/ytmusic_oauth.ini</code>), quét QR <code>google.com/device</code> và nhập mã. Token tự gia hạn qua <code>refresh_token</code>.</li>
				<li><strong>Cách B — Nhập phiên thông minh (cURL / fetch / <code>oauth.json</code> / <code>cookies.txt</code>):</strong> mở <strong>Cửa sổ Ẩn danh (Incognito / Private)</strong>, đăng nhập <a href="https://music.youtube.com" target="_blank" rel="noopener">music.youtube.com</a>, rồi sao chép request từ DevTools (<strong>Copy as cURL</strong> bash hoặc Windows <code>cmd.exe</code>, <strong>Copy as fetch</strong>), nạp <code>oauth.json</code> của <code>ytmusicapi</code>, hoặc mở <code>https://www.youtube.com/robots.txt</code> xuất <code>cookies.txt</code> bằng <strong>Get cookies.txt LOCALLY</strong>.</li>
				<li>Dán hoặc tải lên tại <strong>Nii Web Hub → YouTube Music → Quick Import</strong> rồi bấm lưu. <strong>Đóng ngay cửa sổ ẩn danh (tuyệt đối KHÔNG bấm Đăng xuất / Sign out!).</strong></li>
				<li><strong>Đa tầng dự phòng:</strong> hỗ trợ 4 tầng độc lập gồm <em>LAN Relay</em>, <em>Invidious sẵn / <strong>URL Invidious tùy chỉnh</strong></em>, <em><code>WEB_REMIX</code> đăng nhập</em> và <em>InnerTube 4-client trực tiếp</em>. Bấm <strong>Kiểm tra phiên đăng nhập</strong> trên V3 để xác nhận, hoặc dùng nút <strong>Hủy</strong> nếu bài tải lâu.</li>
			</ol>
			<h3 class="guide-subhead">4. Thiết lập Tidal &amp; Qobuz từ firmware gốc (<code>v3_analog_2025.upt.stock</code>)</h3>
			<ol class="guide-steps">
				<li>Dự án <strong>không kèm sẵn khóa độc quyền</strong> và <strong>không tải firmware gốc từ internet</strong>. Hãy chép tệp firmware gốc <code>v3_analog_2025.upt.stock</code> vào <strong>thư mục gốc thẻ nhớ microSD</strong> hoặc <code>/stock/v3_analog_2025.upt.stock</code> (cũng hỗ trợ <code>v3_stock.upt</code>, <code>v3_original.upt</code>, <code>v3_analog_2025.upt</code> trong <code>/stock/</code> hoặc <code>/firmware/</code>).</li>
				<li>Trên V3 Blaze, mở <strong>Tidal</strong> hoặc <strong>Qobuz</strong> rồi bấm <strong>Thiết lập từ firmware gốc</strong> — hoặc vào <strong>Nii Web Hub → Cài đặt → Tidal &amp; Qobuz → Trích xuất khóa từ thẻ microSD</strong>.</li>
				<li>Máy sẽ đọc trực tiếp <code>/usr/bin/hiby_player</code> ngoại tuyến từ tệp gốc trên thẻ nhớ, lưu khóa vào <code>streaming-keys.ini</code> và áp dụng ngay. Sau khi xong có thể xóa tệp <code>v3_analog_2025.upt.stock</code> để tiết kiệm ~44 MB.</li>
			</ol>
			<h3 class="guide-subhead">5. Podcasts, Radio, Sách nói (Audiobooks) &amp; EPUB</h3>
			<ul class="guide-steps">
				<li><strong>Podcasts:</strong> vào <em>Nhạc trực tuyến → Podcasts</em> để duyệt top show, tìm kiếm hoặc đăng ký nguồn RSS; hỗ trợ tải tập nghe offline và hẹn giờ ngủ riêng.</li>
				<li><strong>Radio tùy chỉnh:</strong> tạo file <code>/radio.txt</code> trên thẻ nhớ (mỗi dòng gồm tên đài &amp; URL stream) để nghe trong mục <em>Radio → Danh sách riêng</em>.</li>
				<li><strong>Sách nói (Audiobooks):</strong> chép thư mục sách nói (MP3/M4B/M4A…) vào thẻ nhớ rồi vào <em>Sách nói → Quét thư viện</em>. Máy tự nhớ vị trí nghe, hỗ trợ bookmark và hẹn giờ ngủ.</li>
				<li><strong>Sách điện tử (EPUB):</strong> chép file <code>.epub</code> vào <code>/Books/</code> và mở từ mục <em>Đọc sách</em>.</li>
			</ul>
			<h3 class="guide-subhead">6. Hướng dẫn thêm &amp; chơi Game (GB / GBC / GBA / Java)</h3>
			<ol class="guide-steps">
				<li>Chép file game đúng định dạng vào thư mục tương ứng trên microSD:
					<ul>
						<li><code>/Games/GB/</code> → Game Boy (<code>.gb</code>)</li>
						<li><code>/Games/GBC/</code> → Game Boy Color (<code>.gbc</code>)</li>
						<li><code>/Games/GBA/</code> → Game Boy Advance (<code>.gba</code>)</li>
						<li><code>/Games/J2ME/</code> → Java Nokia (<code>.jar</code>, <code>.jad</code>)</li>
					</ul>
				</li>
				<li>Mở mục <strong>Khác → Game</strong> trên V3 để chọn và chơi. Nhấn nút menu trong game để <strong>Save/Load State</strong>, bật lọc LCD-grid, <strong>gán nút cứng V3</strong> (Play/Vol/Prev/Next) hoặc <strong>ẩn/hiện &amp; di chuyển phím ảo</strong>.</li>
				<li>Mọi dữ liệu lưu đều ghi an toàn (<code>fsync</code>) vào <code>/Games/Saves/</code> (GB/GBC/GBA) và <code>/Games/J2ME/Saves/</code> (RMS Java).</li>
			</ol>
			<h3 class="guide-subhead">7. Hướng dẫn tạo &amp; thêm Thú cưng ảo (Virtual Pet) mới</h3>
			<ol class="guide-steps">
				<li>Tạo thư mục mới theo dạng <code>/Pets/&lt;ten_pet&gt;/</code> trên thẻ nhớ microSD (ví dụ <code>/Pets/kanna/</code>).</li>
				<li>Đặt các file ảnh <strong>PNG nền trong suốt (RGBA)</strong> theo tên hoạt ảnh:
					<ul>
						<li><strong>Nhiều frame rời:</strong> <code>idle_0.png</code>..<code>idle_3.png</code>, <code>walk_0.png</code>..<code>walk_3.png</code>, <code>happy_0.png</code>..<code>happy_3.png</code>, <code>sleep_0.png</code>..<code>sleep_3.png</code>.</li>
						<li><strong>Hoặc 1 ảnh / sprite strip ngang:</strong> <code>idle.png</code>, <code>walk.png</code>, <code>happy.png</code>, <code>sleep.png</code> (hoặc <code>sprite.png</code> đơn giản).</li>
					</ul>
				</li>
				<li>Tạo file <code>pet.ini</code> bên trong thư mục pet đó:
					<pre class="sd-tree-pre">name=Kanna
mode=hd          # hd (sắc nét tới 280px, VD 222×240) | pixel | auto
max_h=240        # chiều cao tối đa hiển thị (64–280)
scale=2          # tùy chọn hệ số phóng to pixel (1–6)</pre>
				</li>
				<li><strong>Thêm nền phòng Pet riêng:</strong> chép ảnh <code>.png/.jpg</code> vào <code>/Pets/bg/</code> (nền tĩnh), hoặc tạo thư mục con <code>/Pets/bg/&lt;ten_nen&gt;/</code> chứa tối đa 6 frame + file <code>bg.ini</code> ghi <code>fps=4</code> (từ 1–8).</li>
				<li>Mở app <strong>Pet</strong> → <strong>Tùy chỉnh</strong> để chọn pet hoặc nền mới. Bạn cũng có thể sửa trực tiếp thư mục pet gốc được xuất sẵn tại <code>/Pets/pikachu/</code> để phối lại màu sắc!</li>
			</ol>
			<h3 class="guide-subhead">8. Thêm ảnh nền, Phông chữ, PEQ &amp; Theme</h3>
			<ul class="guide-steps">
				<li><strong>Ảnh nền:</strong> sẵn 7 ảnh nền <code>320×480</code> tự chép vào <code>/bg/</code> (xóa thoải mái), vuốt trái/phải xem trước trong <em>Cài đặt → Ảnh nền</em> hoặc tải lên qua SonixLink Web UI.</li>
				<li><strong>Phông chữ:</strong> mặc định <strong>Google Noto Sans</strong> (kèm fallback CJK/Hàn/Thái/Ả Rập); chép <code>.ttf/.otf</code> vào <code>/Fonts/</code> hoặc tải lên qua SonixLink Web UI.</li>
				<li><strong>PEQ &amp; Theme:</strong> chép file AutoEq/APO <code>.txt</code> vào <code>/PEQ/</code>, bộ theme/icon vào <code>/Themes/</code>.</li>
			</ul>
			<h3 class="guide-subhead">9. Nhiệt độ, Pin &amp; Lưu ý dùng nhiều tính năng cùng lúc</h3>
			<ul class="guide-steps">
				<li><strong>Phần cứng DAC đôi:</strong> nghe qua <strong>4.4mm BAL + High Gain</strong> hoặc phát <strong>DSD / Hi-Res 352.8–384 kHz</strong> sẽ làm máy ấm tự nhiên (35–42 °C). Tránh vừa sạc vừa nghe ở âm lượng lớn; hãy bật <strong>Tự ngắt sạc khi đầy 100%</strong> (sạc lại ở <code>&le; 95%</code> hoặc rút cắm lại), <em>Giới hạn sạc 80%</em> hoặc <em>Ngắt sạc khi làm USB DAC</em>.</li>
				<li><strong>Wi-Fi &amp; Dịch vụ chạy ngầm:</strong> bật đồng thời <strong>SonixLink / Truyền tệp / AirPlay / DLNA / Streaming</strong> hoặc dùng <strong>Bluetooth LDAC + Wi-Fi</strong> cùng lúc (chung chip 2.4 GHz) sẽ làm máy nóng rõ rệt và hao pin nhanh hơn.</li>
				<li><strong>DSP, Đồ họa &amp; Giả lập:</strong> xếp chồng <strong>PEQ + MSEB + EQ 10 dải + Soundfield + Crossfeed</strong>, bật sáng màn hình chạy <strong>đĩa xoay 30 FPS / VU Meter / Spectrum</strong>, hoặc chơi <strong>GBA/GB/J2ME</strong> sẽ tăng tải CPU đơn nhân. Khi tắt màn hình, các timer đồ họa đều tự tạm dừng (<code>0% CPU</code>).</li>
				<li><strong>Plugin &amp; Log:</strong> nên để plugin ngoài ở chế độ <strong>Lazy</strong> (chỉ chạy khi mở) thay vì <em>Autostart</em>. Ghi log thẻ nhớ đã <strong>tắt mặc định</strong>, chỉ bật khi mở Chế độ nhà phát triển.</li>
				<li><strong>Giữ máy mát nhanh &amp; tối ưu firmware:</strong> tự dừng timer hoạt ảnh 30 Hz khi màn tắt (kể cả khi chuyển bài), <strong>ngắt tuyến analog AK4493SEQ (<code>Output Port Switch = 0</code>)</strong> khi tạm dừng/dừng phát, giãn poll Wi-Fi (<strong>8 s / 30 s tắt màn</strong>), tự tắt <strong>SonixLink / Nii Web Hub</strong> sau <strong>30 phút rảnh trên pin</strong>, mặc định <strong>tắt màn 30 s</strong> (chạm đúp để mở), giãn NTP/múi giờ (backoff 6 giờ), và <strong>bảo vệ nhiệt 3 tầng AXP2101 (52 °C hạ 500 mA · 60 °C ngừng sạc · 68 °C giảm sáng &amp; tắt server nền)</strong>. Mở <strong>Trung tâm điều khiển → Chạy ngầm / Nguồn gây nóng</strong> để xem nhiệt độ/tắt dịch vụ, hoặc chuyển sang <strong>Chế độ hoạt động → Chỉ nghe nhạc offline / Siêu tiết kiệm pin</strong>.</li>
				<li><strong>Nâng cấp từ <code>carmine-bin/sonix-player-tempotec-v3-blaze</code>:</strong> hai bản dùng chung kernel gốc v1.3 và <code>/usr/data/device_config.ini</code> nên flash đè an toàn; nên đặt lại cài đặt trong <em>Hệ thống</em> nếu còn cấu hình cũ như <code>screen_off=off</code>.</li>
			</ul>`,
		guide_sd_title: "Cấu trúc thư mục thẻ nhớ microSD",
		guide_sd_html: `
			<pre class="sd-tree-pre">/
├── Music/              # Thư viện nhạc (FLAC, DSD, MP3, WAV, OPUS, M4A...)
├── radio.txt           # Danh sách đài Radio tùy chỉnh (tên + URL stream)
├── bg/                 # Ảnh nền tùy chỉnh (.jpg, .png — chuẩn 320×480)
├── Fonts/              # Phông chữ (.ttf, .otf — mặc định Google Noto Sans + CJK)
├── Pets/
│   ├── &lt;ten_pet&gt;/      # pet.ini (mode=hd|pixel) + frame PNG RGBA (idle/walk/happy/sleep)
│   └── bg/             # Nền phòng Pet tĩnh (.png/.jpg) hoặc thư mục ảnh động (+ bg.ini)
├── Games/
│   ├── GB/             # ROM Game Boy (.gb)
│   ├── GBC/            # ROM Game Boy Color (.gbc)
│   ├── GBA/            # ROM Game Boy Advance (.gba)
│   ├── J2ME/           # Game Java (.jar, .jad)
│   │   └── Saves/      # Dữ liệu RMS riêng từng game Java
│   └── Saves/          # File lưu .sav, .state1 &amp; ảnh thu nhỏ GB/GBC/GBA
├── Books/              # Sách điện tử (.epub)
├── Themes/             # Theme &amp; bộ icon tùy chỉnh
├── PEQ/                # Preset Parametric EQ (.txt định dạng APO)
├── Notes/              # Ghi chú
├── Screenshots/        # Ảnh chụp màn hình
├── v3_analog_2025.upt.stock # (Tùy chọn) FW gốc để trích xuất khóa Tidal/Qobuz — xóa sau khi xong
└── SonixLink/          # Giao diện Web UI (tự đồng bộ khi khởi động)</pre>`,
		credits_title: "Thông tin & Đóng góp nguồn (Credits)",
		credits_body_html: `
			<p class="credits-prose">
				Dự án mã nguồn mở <strong>V3 Blade Nii</strong> tồn tại nhờ nền tảng tuyệt vời từ
				<a href="https://github.com/Jepl4r/sonix-player" target="_blank" rel="noopener">Sonix Player</a> gốc của
				<a href="https://github.com/Tartarus6" target="_blank" rel="noopener">Tartarus6</a>
				và bản port đầy cảm hứng cho TempoTec của
				<a href="https://github.com/mr-f0xx" target="_blank" rel="noopener">mr-f0xx</a>
				(<a href="https://github.com/mr-f0xx/sonix-player-tempotec-v1" target="_blank" rel="noopener">sonix-player-tempotec-v1</a>).
				Gần như toàn bộ lõi trong <code>sonix-player/</code> và <code>sonix-packer/</code> đều kế thừa từ các dự án đó;
				nhánh này được phát triển và tùy biến riêng cho <strong>TempoTec V3 Blaze (320×480, Dual AK4493SEQ)</strong>.
				Mã nguồn gốc phát hành theo giấy phép <strong>GPL-3.0</strong>, và dự án này cũng tuân thủ <strong>GPL-3.0</strong>.
			</p>
			<ul class="credits-list">
				<li><strong>Phát triển &amp; Việt hoá:</strong> Seiiin.o [Niim]</li>
				<li><strong>Lõi gốc &amp; Cảm hứng:</strong> <a href="https://github.com/Tartarus6" target="_blank" rel="noopener">Tartarus6</a> · <a href="https://github.com/mr-f0xx" target="_blank" rel="noopener">mr-f0xx</a> · <a href="https://github.com/Jepl4r/sonix-player" target="_blank" rel="noopener">Jepl4r/sonix-player</a></li>
				<li><strong>Tham khảo phần cứng V3 Blaze:</strong> <a href="https://github.com/carmine-bin/tempotec-v3-blaze-mod" target="_blank" rel="noopener">carmine-bin/tempotec-v3-blaze-mod</a></li>
				<li><strong>Mã nguồn mở này:</strong> <a href="https://github.com/rulios-niim/VN-tempotec-v3-blade-nii" target="_blank" rel="noopener">rulios-niim/VN-tempotec-v3-blade-nii</a></li>
				<li><strong>Cập nhật OTA tự động:</strong> đọc release mới nhất từ <code>rulios-niim/VN-tempotec-v3-blade-nii</code></li>
				<li><strong>Thành phần tích hợp:</strong> LVGL 9.6 · gpSP (GBA) · Gearboy (GB/GBC) · nano_j2me (Java J2ME) · FFmpeg/Opus/FLAC/DSD</li>
			</ul>`,
		notices_title: "Cảnh báo & Miễn trừ trách nhiệm",
		notices_body_html: `
			<div class="notice-box notice-warn">
				<strong>⚠️ CHỈ dành cho đúng model TempoTec V3 Blaze (V3_ANALOG_2025)</strong>
				Bản firmware này chỉ dành riêng cho <strong>TempoTec V3 Blaze</strong>.
				<strong>TUYỆT ĐỐI KHÔNG</strong> cài lên TempoTec V1, V3 bản thường hay bất kỳ máy nghe nhạc nào khác để tránh hỏng máy (brick).
			</div>
			<div class="notice-box notice-warn">
				<strong>⚠️ Lưu ý &amp; Miễn trừ trách nhiệm</strong>
				Đây là phiên bản <strong>mod cá nhân</strong> theo nhu cầu sử dụng riêng và vẫn có thể phát sinh lỗi ngoài ý muốn.
				Hãy đọc kỹ hướng dẫn, luôn giữ bản sao lưu đầy đủ firmware gốc (<code>v3_analog_2025.upt</code>) cùng dữ liệu thẻ nhớ microSD, đảm bảo pin ≥ 50% trước khi cập nhật.
				Người dùng tự chịu mọi rủi ro khi cài đặt firmware tùy biến.
			</div>
			<div class="notice-box notice-info">
				<strong>ℹ️ Firmware gốc &amp; Khóa Streaming</strong>
				Dự án <strong>không phân phối firmware gốc</strong> của hãng và <strong>không ghép sẵn khóa Tidal / Qobuz</strong>.
				Người tự build cần tự tải bản firmware gốc v1.3 từ kênh chính thức của TempoTec (xem hướng dẫn chi tiết trong <code>README.md</code>).
			</div>
			<div class="notice-box notice-info">
				<strong>ℹ️ Lưu ý về trình giả lập Web</strong>
				Bản Web Demo này giúp trải nghiệm nhanh giao diện 320×480, cảm ứng, nút cứng, đèn LED và thẻ nhớ ảo ngay trên trình duyệt.
				Các tính năng phần cứng (Dual AK4493SEQ, 4.4mm BAL, DSD512, Wi-Fi/BT, SonixLink, video <code>.mpg</code>) cần kiểm tra trên máy TempoTec V3 Blaze thật.
			</div>
			<div class="notice-box notice-bug">
				<strong>🐛 Báo lỗi &amp; Đóng góp cộng đồng</strong>
				Gặp lỗi? Hãy mở <a href="https://github.com/rulios-niim/VN-tempotec-v3-blade-nii/issues" target="_blank" rel="noopener">GitHub Issues</a>
				kèm ảnh chụp màn hình và tệp log (bật <strong>Ghi log ra microSD</strong> trên máy thật).
				Mọi Pull Request cải tiến đều được hoan nghênh theo giấy phép <strong>GPL-3.0</strong>!
			</div>`,
	},
	en: {
		topbar_github: "GitHub ↗",
		topbar_build_fw: "Build & Download V3 FW",
		btn_sonixlink_web: "Nii Web (:7800)",
		btn_sonixlink_web_title: "Open Nii Web Hub on port 7800 (turn on Wireless → SonixLink → Nii on V3 first)",
		topbar_building_fw: "Building FW...",
		btn_back_view: "Back View",
		btn_front_view: "Front View",
		scale_fit: "Fit",
		scale_fit_title: "Scale device to fit stage",
		scale_real: "Real size",
		scale_real_title: "Display at physical 3.2-inch size",
		audio_toggle_title: "Toggle live virtual DAC audio",
		audio_off: "Audio: Off",
		audio_on: "Audio: On",
		flip_title: "Flip to inspect TempoTec V3 Blaze rear",
		shot_title: "Capture 320×480 PNG screenshot (shortcut: S)",
		dev_shot_title: "Trigger on-device screenshot (/Screenshots/)",
		fw_btn_build_title: "Build TempoTec V3 Blaze firmware (.upt) and download",
		rot_badge: "180° Rotated",
		real_badge: "1:1 Scale",
		sd_slot_title: "microSD slot (click to open card browser)",
		overlay_off: "Screen Off",
		overlay_press_pwr: "Press Power to wake",
		btn_power_on: "Power On V3",
		btn_prev_title: "Previous / Rewind (key: ←)",
		btn_play_title: "Play / Pause (key: Space)",
		btn_next_title: "Next / Fast-Forward (key: →)",
		back_flip_title: "Click to return to front screen",
		back_hint: "Click to return to screen",
		bottom_jacks_title: "4.4mm Balanced, Type-C & 3.5mm SE (click headphone jack to toggle audio)",
		usbc_title: "USB Type-C Power / Data (click to open Hardware tab)",
		btn_pwr_title: "Power (tap: sleep/wake · hold 2s: power menu · key: P)",
		btn_volup_title: "Volume Up (key: ↑ / +)",
		btn_voldown_title: "Volume Down (key: ↓ / -)",
		tele_led: "LED",
		tele_backlight: "Backlight",
		tele_volume: "Volume",
		tele_battery: "Battery",
		tele_screen: "Screen",
		btn_boot_sel: "Boot selected",
		btn_del: "Del",
		meta_checking: "Checking published builds...",
		btn_boot_latest: "Boot latest",
		link_open_tab: "Open emulator in a new tab",
		test_web_title: "Test custom web build",
		btn_browse_zip: "Browse ZIP",
		dropzone_zip_html: "Drop a <strong>.sonix-web.zip</strong> bundle here to boot it",
		btn_fetch: "Fetch",
		hw_bat_title: "Battery & Charger",
		bat_crit: "3% Crit",
		bat_low: "15% Low",
		chg_discharging: "Discharging",
		chg_charging: "Charging",
		chg_full: "Full",
		chg_hold: "Plugged (Hold)",
		hw_led_title: "SGM31324 RGB LED",
		led_color: "Color",
		led_steps: "Current Steps (0–79)",
		led_timing: "Breath Timing",
		hw_actions_title: "Device Actions & Combos",
		act_hold_pwr: "Hold Power (2s)",
		act_combo_shot: "Vol+ & Power Shot",
		act_chg_screen: "Charge Screen",
		act_reboot: "Reboot V3",
		act_power_off: "Power Off",
		act_reset_cfg: "First-Boot Reset",
		hw_airpods_title: "AirPods Telemetry",
		ap_model: "Model",
		ap_noise: "Noise Control",
		ap_noise_anc: "Active Noise Cancellation (ANC)",
		ap_noise_trans: "Transparency",
		ap_noise_adapt: "Adaptive",
		ap_noise_off: "Off",
		ap_left: "Left",
		ap_right: "Right",
		ap_case: "Case",
		ap_hint: "After enabling (emulator reboots), open <strong>Wireless → Bluetooth → AirPods</strong> on the V3 screen to view battery &amp; noise control.",
		sd_upload: "Upload Files",
		sd_refresh: "Refresh",
		sd_dropzone: "Click or drop audio (.mp3, .flac, .wav, .ogg, .m4a), games (.gba, .gb/.gbc, .jar/.jad), wallpapers, fonts (.ttf/.otf), books (.epub), or theme files here",
		sd_local_badge: "💾 Saved locally in browser (IndexedDB · never uploaded)",
		sd_local_stats: "💾 Browser storage (IndexedDB) · {count} files ({size})",
		sd_new_folder: "+ Folder",
		sd_clear_all: "Clear all",
		sd_mkdir_prompt: "New folder name:",
		sd_clear_confirm: "Delete all files from the virtual microSD (browser storage)?",
		sd_cleared_toast: "Cleared all virtual microSD files!",
		sd_empty: "Folder is empty. Upload files or drop them above.",
		usb_title: "Live USB Remote (V3 Blade Nii)",
		usb_desc_html: "Connects to a physical <strong>TempoTec V3 Blaze</strong> over WebUSB. Enable <strong>Developer options → ADB</strong> on the player and keep the microSD card inserted.",
		usb_connect: "Connect V3",
		usb_disconnect: "Disconnect",
		usb_dl_log: "Download debug log",
		usb_status_idle: "Not connected. The editors also work offline.",
		usb_log_note_html: "Requires <strong>Log to microSD</strong>. Files stay local in your browser.",
		usb_peq_title: "Parametric EQ (PEQ)",
		usb_peq_desc: "Select a band and drag on the chart to set frequency and gain (48 kHz estimate).",
		lbl_enabled: "Enabled",
		lbl_type: "Type",
		lbl_freq: "Frequency (Hz)",
		lbl_gain: "Gain (dB)",
		usb_open_local: "Open local preset",
		usb_list_presets: "List V3 presets",
		usb_open_preset: "Open V3 preset",
		usb_new_preset: "New preset name",
		usb_export_apo: "Export APO file",
		usb_save_peq: "Save preset to V3",
		usb_peq_note_html: "Saved to <code>PEQ/</code> on the microSD card.",
		usb_kit_title: "Tape Deck Pad Bank",
		usb_kit_desc: "Choose local PCM WAV files for the 16 drum pads.",
		usb_kit_name: "New kit name",
		usb_save_kit: "Save kit to V3",
		usb_kit_note_html: "On V3 Blade Nii, open <strong>Tape Deck → Pads → Kits → Load drum kit</strong>.",
		usb_pl_title: "Playlist Editor",
		usb_pl_desc_html: "One track path per line relative to card root, e.g. <code>Music/Album/Track.flac</code>.",
		usb_open_pl: "Open local playlist",
		usb_list_pl: "List V3 playlists",
		usb_load_pl: "Open V3 playlist",
		usb_pl_content: "Playlist contents",
		usb_pl_name: "New playlist name",
		usb_export_m3u: "Export M3U",
		usb_save_pl: "Save playlist to V3",
		usb_pl_note_html: "Use <strong>Playlists → Backup / Import</strong> on V3 Blade Nii.",
		keys_title: "Keyboard & Hardware Map",
		key_pwr: "Power button (tap / hold 2s)",
		key_vol: "Volume Up / Down (right flank)",
		key_transport: "Prev / Play-Pause / Next (3 front buttons)",
		key_shot: "Browser PNG Screenshot",
		key_scroll: "Scroll lists on screen",
		key_scroll_val: "Drag or Mouse Wheel",
		tips_title: "Quick Test Ideas",
		tips_list_html: "<li>Open <strong>Music</strong> and tap a track (enable <strong>Audio: On</strong> to hear live PCM output).</li><li>Switch between 44.1 kHz / 96 kHz tracks to watch the right-flank <strong>SGM31324 RGB LED</strong> change color.</li><li>Hold <strong>Power (2s)</strong> to summon the V3 Power Menu.</li><li>Slide Battery to <strong>15%</strong> or switch to <strong>Charging</strong> to test the breathing LED.</li><li>Try the 3 physical front chin buttons <strong>|&lt; &nbsp; &gt; &nbsp; &gt;|</strong> matching real V3 Blaze hardware.</li>",
		vid_title: "Video for TempoTec V3 Blaze",
		vid_desc_html: "Ingenic X1600E has no hardware H.264/HEVC decoder. V3 Blade Nii plays <strong>MPEG-1 video + MP2 audio</strong> in <code>.mpg</code> containers.",
		vid_conv_title: "One-Click ffmpeg Converter",
		vid_conv_hint_html: 'Convert videos to V3-ready <code>.mpg</code> (requires <a href="https://ffmpeg.org/download.html" target="_blank" rel="noopener">ffmpeg</a>).',
		vid_rec: "Recommended (320×240, 24 fps):",
		vid_small: "Smaller file (lower bitrate):",
		btn_copy: "Copy",
		vid_tips_html: "<li>Copy the <code>.mpg</code> to microSD and open it from <strong>Files</strong>.</li><li>Double-tap to toggle landscape / portrait.</li><li>Next/Prev seek ±30s, Play/Pause pauses.</li><li>Keep video bitrate ≤ 1.5 Mbps for smooth MIPS software decode.</li><li>Video playback runs on real V3 Blaze hardware.</li>",
		logs_title: "Live Logs",
		logs_filter: "Filter logs...",
		logs_follow: "Follow",
		logs_clear: "Clear",
		stream_all: "All",
		mob_builds: "FW",
		mob_hw: "HW",
		mob_logs: "Logs",
		modal_shot: "Screenshot",
		btn_close: "Close",
		btn_dl_png: "Download PNG",
		btn_screenshot: "Screenshot PNG",
		btn_device_shot: "Device Shot",
		tab_builds: "V3 Firmware",
		tab_hardware: "Hardware",
		tab_sd: "microSD",
		tab_remote: "Live USB",
		tab_keys: "Keys",
		tab_video: "Video",
		tab_credits: "Overview & Features",
		tab_showcase: "✦ Showcase",
		tab_guide: "User Guide",
		tab_donate: "♥ Donate",
		mob_credits: "Features",
		mob_showcase: "Gallery",
		mob_guide: "Guide",
		mob_donate: "Donate",
		showcase_hero_title: "✦ V3 Blade Nii 2.6.2 in Action",
		showcase_hero_html: `<p class="showcase-hero-prose">Explore <strong>11 real 320×480 screenshots</strong> captured on <strong>TempoTec V3 Blaze</strong> — featuring the Aura spinning-disc player, 10-band EQ with 1-tap presets, Dual AK4493SEQ USB DAC mode, online streaming hub, GBA &amp; Java J2ME emulators, mini-games, and virtual pet Kanna. <strong>Click any screenshot to zoom in!</strong></p>`,
		showcase_cat_all: "All (11)",
		showcase_cat_audio: "Audio & UI",
		showcase_cat_streaming: "Streaming",
		showcase_cat_games: "Emulators & Games",
		showcase_cat_personal: "Pet & System",
		showcase_zoom_hint: "Click to zoom ↗",
		donate_thanks_title: "♥ Sincere Thank You",
		donate_thanks_body_html: `
			<p class="donate-thanks-prose">
				<strong>Thank you so much</strong> for taking the time to explore, test, and support the open-source <strong>V3 Blade Nii</strong> firmware for the TempoTec V3 Blaze!
			</p>
			<p class="donate-thanks-prose">
				This project is shared completely free under <strong>GPL-3.0</strong>. Every bit of support — whether a cup of coffee, a kind word, a bug report, or simply sharing it with friends — truly means the world and keeps me motivated to maintain, polish, and build new features for the community.
			</p>
			<p class="donate-thanks-sign">With heartfelt gratitude, — Seiiin.o [Niim]</p>`,
		donate_bank_title: "Vietnam Bank Transfer (VietQR)",
		donate_bank_desc_html: `Open any Vietnamese banking or e-wallet app supporting <strong>VietQR / Napas 247</strong> and scan the QR code above to support directly.<br>Thank you so very much for your kindness!`,
		donate_kofi_title: "Support on Ko-fi",
		donate_kofi_desc_html: `If you're outside Vietnam or would like to buy me a coffee on <strong>Ko-fi</strong> (PayPal &amp; international cards supported), click the button below.`,
		donate_kofi_btn: "☕ Support on Ko-fi ↗",
		fw_builder_title: "Build & Download TempoTec V3 Blaze Firmware (.upt)",
		fw_status_idle: "Ready to cross-compile and pack v3_analog_2025.upt directly from the browser.",
		fw_status_building: "Cross-compiling V3 Blaze firmware (MIPS32 X1600E)... Watch Live Logs below.",
		fw_status_success: "Build succeeded! Download your .upt image and MD5 checksum below.",
		fw_status_no_stock: "v3_analog_2025.upt.stock not found yet. Click \"Upload Stock .upt\" first.",
		fw_stock_ready: "Stock .upt Ready",
		fw_stock_missing: "Stock .upt Missing",
		fw_btn_build: "Build V3 Firmware (.upt)",
		fw_btn_upload_stock: "Upload Stock .upt",
		fw_btn_rebuild_web: "Rebuild Web Emulator",
		fw_btn_download: "Download",
		fw_no_artifacts: "No firmware artifacts built in dist/ yet.",
		emu_builds_title: "Web Emulator Builds",
		build_hint_html: 'Run <code>make -C sonix-player web-wasm-bundle</code> to build a browser test bundle. The real device update file is <code>v3_analog_2025.upt</code> (do not drop it here). Only load bundles you trust.',
		toast_fw_started: "Started building V3 Blaze firmware...",
		toast_fw_done: "v3_analog_2025.upt built successfully!",
		toast_fw_fail: "Firmware build failed — inspect Live Logs for details.",
		toast_stock_uploaded: "Uploaded stock firmware v3_analog_2025.upt.stock!",
		toast_no_stock: "Missing stock .upt! Upload v3_analog_2025.upt.stock first.",
		credits_btn_github: "Open GitHub Repository ↗",
		credits_btn_releases: "Download Firmware (Releases) ↗",
		credits_btn_issues: "Report Bug / Issues",
		features_title: "Features & Highlights",
		features_body_html: `
			<div class="feature-groups">
				<div class="feature-group">
					<h3 class="feature-group-title">🎧 Dual AK4493SEQ Audio &amp; V3 Blaze Core Fixes</h3>
					<ul class="credits-list">
						<li><strong>DAC Controls:</strong> Gain (Low / <strong>Mid — fixed icon &amp; <code>M Gain</code> label</strong> / High), 6 Digital Filters, NOS Mode, DRE, DoP (DSD over PCM), Line-Out, Volume Limit, Gapless, Crossfade &amp; ReplayGain.</li>
						<li><strong>Sound Shaping:</strong> <strong>MSEB (MageSound 8-Ball)</strong>, <strong>10-band EQ with built-in quick Preset strip right on the EQ page</strong> (Flat, Rock, Pop, Jazz, Classical, Dance, Bass, Treble, Vocal, Acoustic), Parametric EQ (PEQ) &amp; per-output <strong>Auto-EQ</strong> (<code>3.5 SE</code> / <code>4.4 BAL</code> / Bluetooth / USB DAC).</li>
						<li><strong>Battery &amp; Charge Protection:</strong> <strong>100% full-charge auto-cutoff</strong> via AXP2101 (resumes only on unplug+replug or <code>&le; 95%</code>, works in both OS and power-off charging; respects 80% limit) &amp; accurate <strong><code>3500 mAh</code></strong> V3 Blaze battery capacity.</li>
						<li><strong>DSP &amp; Sleep:</strong> Soundfield, Crossfeed, Balance L/R, Mono &amp; C-synthesized <strong>Ambient Soundscapes</strong> (rain, campfire, white/pink/brown noise).</li>
						<li><strong>V3 Blaze Hardware Fixes:</strong> <strong>fixed reversed hardware Prev / Next buttons</strong>, <strong>fixed SGM31324 RGB LED BGR mapping &amp; power-off charging LED</strong>, <strong>AK4493SEQ</strong> suspend-resume filter &amp; volume restore, direction-aware <strong>Bluetooth Receiver</strong> codec filtering (prevents <code>bluealsa</code> crash), Boot Logo backlight guard, keeps <code>libldacdec.so.1</code>, BT BR/EDR, <code>mount -o noatime</code>, double-tap wake, USB DAC / Mass Storage switch &amp; global volume popup.</li>
					</ul>
					<div class="led-legend" aria-label="SGM31324 RGB LED map">
						<span class="led-chip"><span class="led-dot" style="background:#1c2028"></span>Off: Standby</span>
						<span class="led-chip"><span class="led-dot" style="background:#ef4444"></span>Red: Charge</span>
						<span class="led-chip"><span class="led-dot" style="background:#60a5fa"></span>Lt.Blue: Idle</span>
						<span class="led-chip"><span class="led-dot" style="background:#facc15"></span>Yellow: ≤48 kHz</span>
						<span class="led-chip"><span class="led-dot" style="background:#06b6d4"></span>Cyan: 88.2–192</span>
						<span class="led-chip"><span class="led-dot" style="background:#f97316"></span>Orange: ≥352.5</span>
						<span class="led-chip"><span class="led-dot" style="background:#f8fafc"></span>White: DSD</span>
						<span class="led-chip"><span class="led-dot" style="background:#1d4ed8"></span>Blue: MQA</span>
					</div>
				</div>
				<div class="feature-group">
					<h3 class="feature-group-title">🎨 Interface, Synced Player &amp; Control Centre</h3>
					<ul class="credits-list">
						<li><strong>13 Player Themes:</strong> Standard, Waveform, Studio, Immersive, Poster, Album Art Max, Vinyl (30 FPS spin), Sticker, Aura (Light/Dark), Halo, CD Wave, Gallery, Punch — synced to the <strong>Home mini-player</strong> &amp; <strong>Lock Screen</strong>.</li>
						<li><strong>Customization:</strong> 7 system themes (new <strong>Colorful</strong> macOS-inspired theme, refined Dark/Light keeping <strong>default layered icons</strong>, with a separate <strong>Minimal Line</strong> built-in icon set, OLED &amp; Transparent), full-bleed <strong>About</strong> brand logo, 13 languages, accent <strong>Color Picker</strong>, <strong>7 built-in wallpapers + swipe preview gallery</strong>, default <strong>Google Noto Sans + CJK/KR/TH/AR fallback</strong>, Home Screen align/seconds/lunar/signature &amp; <code>0°/90°/180°/270°</code> rotation &amp; <strong>double-tap empty space on Home Screen to sleep</strong>.</li>
						<li><strong>Vietnamese Lunar Calendar (External Plugin):</strong> Traditional Vietnamese UTC+7 lunar calendar, Can Chi, red/gold Tet highlight (Eve &rarr; Day 3) &amp; holidays, refreshing every <strong>1 hour</strong> when active.</li>
						<li><strong>Lazy External Plugins (<code>/Plugins/</code>) &amp; 7-Layer Safety Shield:</strong> on-demand loading by default (<code>0 KB RAM</code> until opened) with per-plugin Autostart override on V3; protected by optional <strong>SHA-256</strong> checksum verification, full 64-byte ELF/<code>4 MB</code> bounds checks, an isolated <strong><code>fork()</code> pre-flight probe</strong> (corrupt/crashing <code>.so</code> files only kill the disposable child), persistent <code>.loading</code> sentinels across both Autostart &amp; Lazy/<code>on_open()</code>, duplicate-<code>id</code> rejection, and a one-file <code>/Plugins/.disable</code> emergency bypass; includes <strong>SD Photo Gallery</strong> in <code>V3_Blade_Nii_Plugins_Pack.zip</code>.</li>
						<li><strong>3-Button Control Centre:</strong> auto-scrolling labels underneath; monitors <strong>RAM</strong>, <strong>microSD</strong>, <strong>active source</strong>, running <strong>background heat sources</strong> &amp; <strong>active external plugins</strong> (tapping asks for confirmation before stopping).</li>
						<li><strong>Library Grid (2 / 3 / 4 Columns):</strong> cover grid view for <strong>Albums</strong>, <strong>All Tracks</strong>, and <strong>File Browser</strong> in <em>Settings → Library</em> or Nii Web Hub.</li>
						<li><strong>6 Special Operating Modes (Hardware &amp; Service Enforced):</strong> <em>Normal</em> (full restore), <em>Pure Offline Music</em> (hard-blocks Wi-Fi/servers/LED visualizer, keeps BT, standby + 30s screen-off), <em>Pure USB DAC</em> (Wi-Fi/BT/double-tap wake off, &le;40% dim, 30s off), <em>Ultra Power Saver</em> (Wi-Fi/BT/LED/crossfade/double-tap wake off, &le;20% dim, 15s off, 15m auto-off), <em>Focus &amp; Sleep</em> (offline, LED/double-tap wake off, &le;25% dim, 20s off, 15m auto-off), and <strong>Streaming Sleep</strong> (keeps Wi-Fi/BT/YouTube/Podcasts/Tidal on, stops servers/crossfade/LED/double-tap wake &amp; arms configurable sleep timer).</li>
						<li><strong>Daily Auto-Rotating Logs (Dev Mode Only) &amp; Smooth 30 FPS:</strong> <strong>OFF by default</strong> (zero continuous SD/ROM writes); auto-enables lightweight logs at <code>.local/logs/sonix_YYYY-MM-DD.log</code> only when <em>Developer Mode</em> is unlocked (auto-deletes after 2 days). Preserves smooth <strong>30 FPS disc spin with AA &amp; Aura shadow</strong> alongside USB/FB/Wi-Fi/WebUI stability hardening.</li>
						<li><strong>Full-Screen Firmware Updater &amp; Auto-OTA (2×/day):</strong> matches the active <strong>system theme</strong> with <strong>swipe-right back</strong> (scrollable release notes &amp; pinned <em>Update / Back</em> buttons), plus a <strong>background Auto-OTA checker (every 12 h on Wi-Fi)</strong> displaying <em>View / Skip</em> banners on the <strong>Home Screen</strong> &amp; <strong>Control Centre</strong> with LED ready blink.</li>
					</ul>
				</div>
				<div class="feature-group">
					<h3 class="feature-group-title">🌐 Nii Web Hub (<code>Wireless → SonixLink → Nii</code>, port <code>:7800</code> — separate from SonixLink)</h3>
					<ul class="credits-list">
						<li><strong>Offline shadcn/ui (Zinc) Redesign &amp; Separate from SonixLink:</strong> keeps SonixLink dedicated to the original companion app, while the custom hub lives under <strong>Wireless → SonixLink → Nii</strong> with its own icon. Responsive <code>216px</code> desktop left sidebar / mobile bottom bar, 100% client-side JS, <strong>Light / Dark toggle</strong>, synced 13 Player Themes + cover art, <strong>Battery &amp; Charge Protection (incl. 100% cutoff)</strong>, <strong>LED &amp; Smart Visualizer Studio (<code>1..10</code>)</strong>, <strong>Hardware Button Remapper</strong>, <strong>Auto-OTA (2×/day)</strong>, <strong>USB DAC</strong> (46ms), <strong>Auto-EQ</strong>, <strong>separate grid toggles</strong>, <strong>Home Screen controls</strong>, <strong>YT Music Direct OAuth / Smart Import / Custom Invidious</strong>, <strong>External SD Plugins</strong>, Font &amp; Wallpaper Managers &amp; live logs.</li>
						<li><strong>iPhone Safari PWA ready:</strong> displays IP address &amp; QR code directly on V3; add to Home Screen for an app-like experience without extra installs.</li>
						<li><strong>Public Wi-Fi protection:</strong> defaults to <strong>Read-Only</strong> mode; requires enabling <em>Allow Web Control</em> on V3 plus a random 6-char pairing PIN (60s lockout after 5 wrong tries).</li>
					</ul>
				</div>
				<div class="feature-group">
					<h3 class="feature-group-title">🌐 Streaming, YouTube Music, Podcasts &amp; Radio</h3>
					<ul class="credits-list">
						<li><strong>8 Services:</strong> SoundCloud, YouTube Music, Qobuz, Tidal, Jellyfin, Subsonic / Navidrome, Podcasts &amp; Radio.</li>
						<li><strong>YouTube Music:</strong> <strong>Direct Google OAuth 2.0 Device Code (QR)</strong> sign-in on V3 &amp; Nii Web Hub (auto <code>refresh_token</code>, supports <code>/ytmusic_oauth.ini</code>), <strong>Smart Import</strong> (<code>Copy as cURL</code> bash/Windows cmd, <code>Copy as fetch</code>, <code>oauth.json</code>, <code>cookies.txt</code>), <strong>4-tier multi-fallback</strong> incl. LAN Relay &amp; <strong>Custom Invidious URL</strong>, live session verify &amp; Cancel button.</li>
						<li><strong>Podcasts &amp; Radio:</strong> browse charts or subscribe to RSS feeds, download episodes offline, resume progress &amp; sleep timer; custom streams via <code>radio.txt</code>.</li>
					</ul>
				</div>
				<div class="feature-group">
					<h3 class="feature-group-title">📚 Audiobooks &amp; E-Books (EPUB)</h3>
					<ul class="credits-list">
						<li><strong>Audiobooks:</strong> library scan with authors/series grouping, <strong>automatic resume position</strong>, bookmarks, book summaries &amp; dedicated sleep timer.</li>
						<li><strong>EPUB Reader:</strong> read <code>.epub</code> books from <code>/Books/</code> with table of contents, bookmarks &amp; selectable fonts on the 3.2" display.</li>
					</ul>
				</div>
				<div class="feature-group">
					<h3 class="feature-group-title">🎮 Game Emulators (GB / GBC / GBA / J2ME) &amp; Mini-Games</h3>
					<ul class="credits-list">
						<li><strong>GB / GBC (<code>Gearboy</code>):</strong> thumbnail save-states, LCD-grid filter, GB palettes &amp; auto-flush <code>.sav</code> on pause/exit.</li>
						<li><strong>GBA (<code>gpSP</code>):</strong> V3 hardware key mapping, resizable/toggleable touch controls, periodic SRAM flush &amp; paired <code>.sram</code> snapshots.</li>
						<li><strong>Java J2ME (<code>nano_j2me</code>):</strong> built-in <code>.jar</code>/<code>.jad</code> support with per-game RMS saves in <code>/Games/J2ME/Saves/</code>.</li>
						<li><strong>Mini-Games:</strong> Sudoku (5 levels + unlimited-mistakes heart toggle), Snake (swipe steering), 2048 &amp; Dino.</li>
					</ul>
				</div>
				<div class="feature-group">
					<h3 class="feature-group-title">🐾 Virtual Pets &amp; Daily Utilities</h3>
					<ul class="credits-list">
						<li><strong>HD &amp; Pixel Pets:</strong> crisp transparent PNG RGBA (e.g. Kanna <code>222×240</code>) &amp; multi-frame animations (<code>idle</code>, <code>walk</code>, <code>happy</code>, <code>sleep</code>) loaded from <code>/Pets/</code> on microSD.</li>
						<li><strong>Custom Pet Backgrounds:</strong> static images or animated frame folders (<code>bg.ini</code>) loaded directly from <code>/Pets/bg/</code>.</li>
						<li><strong>Extras:</strong> <strong>Pomodoro / Focus Timer</strong> (auto volume ducking), <strong>MPEG-1 <code>.mpg</code></strong> video, Notes &amp; Vault.</li>
					</ul>
				</div>
			</div>`,
		guide_install_title: "Install, OTA Updates & Restore",
		guide_install_html: `
			<h3 class="guide-subhead">1. How to Obtain &amp; Save Stock Firmware v1.3 (for Building / Keys)</h3>
			<ol class="guide-steps">
				<li>This repo distributes <strong>no stock firmware</strong> and <strong>no proprietary Tidal/Qobuz keys</strong>. TempoTec's site only hosts <strong>v1.2</strong> directly and delivers <strong>v1.3</strong> over the air (OTA).</li>
				<li>Download <strong>"TempoTec V3 Blaze Firmware V1.2"</strong> from <a href="https://www.tempotec.net/pages/firmware-download" target="_blank" rel="noopener">TempoTec's firmware page</a> (NOT the regular <code>V3 V1.0</code>).</li>
				<li>Copy the v1.2 <code>v3_analog_2025.upt</code> to the root of your microSD card and install it via <strong>Settings → System → Update firmware → From SD card</strong> <em>(skip if your device is already on official v1.2)</em>.</li>
				<li>Connect to Wi-Fi, then open <strong>Settings → System → Update firmware → OTA Update</strong> so TempoTec's server downloads the <strong>official v1.3</strong> package (<code>v3_analog_2025.upt</code>) onto your card.</li>
				<li><strong>Back up v1.3 immediately:</strong> copy that downloaded <code>v3_analog_2025.upt</code> to your PC/backup storage (pause/cancel before reboot or copy it off right after download before it gets cleared) and rename the copy to <code>v3_analog_2025.upt.stock</code>.</li>
				<li>Verify SHA-256 matches v1.3: <code>5aa1bf262e9241737086076eef0f238e54e75ae226fa0c845d126de11ac01e95</code>.</li>
			</ol>
			<h3 class="guide-subhead">2. Install from GitHub Releases</h3>
			<ol class="guide-steps">
				<li><strong>Coming from another mod:</strong> returning to clean official <strong>v1.3</strong> (or resetting <code>/data</code>) first is recommended — a <code>.upt</code> only overwrites the main kernel + rootfs while <code>/data</code> and <code>.local/</code> persist and can conflict.</li>
				<li>Download <code>v3_analog_2025.upt</code> (and check <code>v3_analog_2025_md5.txt</code>) on <a href="https://github.com/rulios-niim/VN-tempotec-v3-blade-nii/releases" target="_blank" rel="noopener">Releases</a>.</li>
				<li>Copy it to the <strong>root</strong> of your microSD card (FAT32 / exFAT) and ensure battery <strong>≥ 50%</strong>.</li>
				<li>Open <strong>Settings → System Update → Choose .upt from microSD</strong> and wait ~2–3 min for Recovery to finish.</li>
			</ol>
			<h3 class="guide-subhead">3. OTA Updates, Going Back to Stock &amp; Recovery</h3>
			<ul class="guide-steps">
				<li><strong>Wi-Fi OTA &amp; Background Auto-OTA (2×/day):</strong> open <strong>Settings → System Update → OTA Update</strong> to check manually, or keep <strong>Auto-check OTA (2×/day)</strong> ON — every 12 h on Wi-Fi, V3 displays a <em>View / Skip</em> banner on the <strong>Home Screen</strong> &amp; <strong>Control Centre</strong> (plus LED ready blink).</li>
				<li><strong>Back to stock:</strong> put the official firmware in the card root as <code>v3_analog_2025.upt</code> and install it from <strong>Settings → System → Update firmware → From SD card</strong> (v1.2 is on <a href="https://www.tempotec.net/pages/firmware-download" target="_blank" rel="noopener">TempoTec's firmware page</a>, not <code>V3 V1.0</code>; v1.3 comes via OTA from there).</li>
				<li><strong>If the player does not boot:</strong> with the player off, hold <strong>Power + Previous track</strong> past the TempoTec logo until the updater appears.</li>
				<li><strong>Important:</strong> a valid <code>v3_analog_2025.upt</code> in the card root is <strong>flashed automatically without asking</strong>, so check which file is there first. The image only writes the <strong>main kernel and rootfs</strong>; the bootloader and recovery system are never touched.</li>
			</ul>`,
		guide_usage_title: "Detailed Feature Usage Guide",
		guide_usage_html: `
			<h3 class="guide-subhead">1. One-Hand Gestures, Quick EQ Presets &amp; Control Centre</h3>
			<ul class="guide-steps">
				<li><strong>Gestures:</strong> swipe up from the bottom for <em>Control Centre</em> (3 buttons/page); swipe down from the top for <em>Detailed EQ</em> (customizable in <em>Settings → Gestures</em>).</li>
				<li><strong>Quick EQ Presets:</strong> right below the <em>On</em> toggle on the <strong>EQ</strong> screen, swipe through 10 ready-made presets (Flat, Rock, Pop, Jazz, Classical, Dance, Bass, Treble, Vocal, Acoustic) — tapping any pill enables EQ and applies it instantly; tap <em>Load preset</em> for saved presets.</li>
				<li><strong>Synced Player Themes:</strong> switch among 13 Player themes right inside the Player; the Home mini-player and Lock Screen sync automatically.</li>
				<li><strong>Heat &amp; Battery Check:</strong> open Control Centre to inspect RAM, microSD, active source, and running background services (<em>Wi-Fi, SonixLink, Nii Web, Transfer, AirPlay, DLNA, High Gain</em>); tap amber pills to disable them immediately.</li>
			</ul>
			<h3 class="guide-subhead">2. Nii Web Hub (iOS / Android / PC — Offline shadcn/ui Zinc)</h3>
			<ol class="guide-steps">
				<li>Connect V3 Blaze to the same Wi-Fi network as your phone or PC.</li>
				<li>Open <strong>Wireless → SonixLink → Nii</strong> and enable <strong>Nii Web Hub</strong> to view its <strong>IP address</strong>, <strong>QR code</strong>, and random <strong>6-char pairing PIN</strong>.</li>
				<li>Open <code>http://&lt;V3-IP&gt;:7800</code> (216px desktop left sidebar; on iPhone Safari, tap <em>Share → Add to Home Screen</em> for PWA mode).</li>
				<li>Web UI defaults to <strong>Read-Only</strong>. Toggle <strong>Allow Web Control</strong> on V3 and enter the 6-char PIN to unlock deep controls: <strong>Battery &amp; Charge Protection (incl. 100% auto-cutoff)</strong>, <strong>LED &amp; Visualizer Studio (1..10)</strong>, <strong>Hardware Button Remapper</strong>, <strong>Auto-OTA (2×/day)</strong>, DAC/EQ/MSEB, file uploads, YouTube Music &amp; plugins.</li>
			</ol>
			<h3 class="guide-subhead">3. YouTube Music Login &amp; Playback (OAuth QR, Smart Import &amp; Fallbacks)</h3>
			<ol class="guide-steps">
				<li><strong>Option A — Direct Google OAuth 2.0 Device Code (QR, recommended):</strong> (1) Create a project at <a href="https://console.cloud.google.com/projectcreate" target="_blank" rel="noopener">Google Cloud New Project</a> &rarr; (2) Enable <a href="https://console.cloud.google.com/apis/library/youtube.googleapis.com" target="_blank" rel="noopener">YouTube Data API v3</a> &rarr; (3) Set up <a href="https://console.cloud.google.com/auth/overview" target="_blank" rel="noopener">OAuth Consent (External)</a> &amp; add your Gmail under <a href="https://console.cloud.google.com/auth/audience" target="_blank" rel="noopener">Test users</a> &rarr; (4) Create a <strong>TVs and Limited Input devices</strong> client at <a href="https://console.cloud.google.com/auth/clients" target="_blank" rel="noopener">Google Auth Clients</a> &rarr; (5) Paste into <strong>Nii Web Hub → YouTube Music → Direct OAuth</strong> (or <code>/ytmusic_oauth.ini</code>), scan the <code>google.com/device</code> QR code, and enter the code. Tokens auto-renew via <code>refresh_token</code>.</li>
				<li><strong>Option B — Quick Session Import (cURL / fetch / <code>oauth.json</code> / <code>cookies.txt</code>):</strong> open an <strong>Incognito / Private window</strong>, sign in at <a href="https://music.youtube.com" target="_blank" rel="noopener">music.youtube.com</a>, and copy any DevTools request (<strong>Copy as cURL</strong> bash or Windows <code>cmd.exe</code>, <strong>Copy as fetch</strong>), use a <code>ytmusicapi</code> <code>oauth.json</code>, or export <code>cookies.txt</code> from <code>https://www.youtube.com/robots.txt</code> via <strong>Get cookies.txt LOCALLY</strong>.</li>
				<li>Paste or upload in <strong>Nii Web Hub → YouTube Music → Quick Import</strong> and save. <strong>Close the Incognito window immediately — do NOT click Sign out!</strong></li>
				<li><strong>Multi-Fallback Playback:</strong> 4 independent tiers — <em>LAN Relay</em>, <em>Built-in / <strong>Custom Invidious URL</strong></em>, <em>Authenticated <code>WEB_REMIX</code></em>, and <em>Direct 4-client InnerTube</em>. Tap <strong>Verify session</strong> on V3 to confirm, or use <strong>Cancel</strong> if a track takes too long.</li>
			</ol>
			<h3 class="guide-subhead">4. Tidal &amp; Qobuz Setup from Stock Firmware (<code>v3_analog_2025.upt.stock</code>)</h3>
			<ol class="guide-steps">
				<li>No proprietary keys are bundled and <strong>stock firmware is never downloaded from the internet</strong>. Copy your official <code>v3_analog_2025.upt.stock</code> file to the <strong>microSD root</strong> or <code>/stock/v3_analog_2025.upt.stock</code> (also supports <code>v3_stock.upt</code>, <code>v3_original.upt</code>, <code>v3_analog_2025.upt</code> inside <code>/stock/</code> or <code>/firmware/</code>).</li>
				<li>On the V3 Blaze, open <strong>Tidal</strong> or <strong>Qobuz</strong> and tap <strong>Set up from stock firmware</strong> — or use <strong>Nii Web Hub → Settings → Tidal &amp; Qobuz → Extract keys from microSD</strong>.</li>
				<li>The device extracts keys offline from <code>/usr/bin/hiby_player</code> inside your stock file, saves them to <code>streaming-keys.ini</code>, and activates immediately. You may delete <code>v3_analog_2025.upt.stock</code> afterward to free ~44 MB.</li>
			</ol>
			<h3 class="guide-subhead">5. Podcasts, Radio, Audiobooks &amp; EPUB</h3>
			<ul class="guide-steps">
				<li><strong>Podcasts:</strong> open <em>Streaming → Podcasts</em> to browse charts, subscribe to RSS feeds, download offline episodes, and set a dedicated sleep timer.</li>
				<li><strong>Custom Radio:</strong> create <code>/radio.txt</code> on microSD (station name + stream URL per line) for <em>Radio → Custom list</em>.</li>
				<li><strong>Audiobooks:</strong> copy audiobook folders onto microSD and run <em>Audiobooks → Scan library</em>. Resume position, bookmarks, and sleep timer are tracked automatically.</li>
				<li><strong>EPUB E-Books:</strong> copy <code>.epub</code> files to <code>/Books/</code> and open them from the <em>Reader</em>.</li>
			</ul>
			<h3 class="guide-subhead">6. Adding &amp; Playing Games (GB / GBC / GBA / Java)</h3>
			<ol class="guide-steps">
				<li>Place game files in the matching microSD folders:
					<ul>
						<li><code>/Games/GB/</code> → Game Boy (<code>.gb</code>)</li>
						<li><code>/Games/GBC/</code> → Game Boy Color (<code>.gbc</code>)</li>
						<li><code>/Games/GBA/</code> → Game Boy Advance (<code>.gba</code>)</li>
						<li><code>/Games/J2ME/</code> → Java games (<code>.jar</code>, <code>.jad</code>)</li>
					</ul>
				</li>
				<li>Launch from <strong>More → Games</strong>. Open the in-game menu to <strong>Save/Load State</strong>, toggle LCD-grid filter, <strong>map V3 hardware keys</strong>, or <strong>hide/resize touch controls</strong>.</li>
				<li>Saves flush safely with <code>fsync</code> to <code>/Games/Saves/</code> (GB/GBC/GBA) and <code>/Games/J2ME/Saves/</code> (Java RMS).</li>
			</ol>
			<h3 class="guide-subhead">7. Creating &amp; Adding Custom Virtual Pets</h3>
			<ol class="guide-steps">
				<li>Create a folder at <code>/Pets/&lt;pet_name&gt;/</code> on your microSD card (e.g. <code>/Pets/kanna/</code>).</li>
				<li>Add transparent <strong>RGBA PNG</strong> sprites matching these animation names:
					<ul>
						<li><strong>Separate frames:</strong> <code>idle_0.png</code>..<code>idle_3.png</code>, <code>walk_0.png</code>..<code>walk_3.png</code>, <code>happy_0.png</code>..<code>happy_3.png</code>, <code>sleep_0.png</code>..<code>sleep_3.png</code>.</li>
						<li><strong>Or single PNG / horizontal strip:</strong> <code>idle.png</code>, <code>walk.png</code>, <code>happy.png</code>, <code>sleep.png</code> (or a simple <code>sprite.png</code>).</li>
					</ul>
				</li>
				<li>Add a <code>pet.ini</code> file inside that folder:
					<pre class="sd-tree-pre">name=Kanna
mode=hd          # hd (sharp up to 280px, e.g. 222×240) | pixel | auto
max_h=240        # max display height (64–280)
scale=2          # optional pixel scale multiplier (1–6)</pre>
				</li>
				<li><strong>Custom Pet backgrounds:</strong> drop <code>.png/.jpg</code> files in <code>/Pets/bg/</code> for static rooms, or create <code>/Pets/bg/&lt;bg_name&gt;/</code> with up to 6 frames + <code>bg.ini</code> containing <code>fps=4</code> (1–8).</li>
				<li>Open the <strong>Pet</strong> app → <strong>Customize</strong> to switch pets/backgrounds. You can also recolor the auto-exported built-in sprite inside <code>/Pets/pikachu/</code>.</li>
			</ol>
			<h3 class="guide-subhead">8. Wallpapers, Fonts, PEQ &amp; Themes</h3>
			<ul class="guide-steps">
				<li><strong>Wallpapers:</strong> 7 built-in <code>320×480</code> wallpapers auto-seeded to <code>/bg/</code> (deletable), swipe preview gallery on device, or upload via SonixLink Web UI.</li>
				<li><strong>Fonts:</strong> defaults to <strong>Google Noto Sans</strong> (with CJK/KR/TH/AR fallback); copy <code>.ttf/.otf</code> to <code>/Fonts/</code> or upload via SonixLink Web UI.</li>
				<li><strong>PEQ &amp; Themes:</strong> copy AutoEq/APO <code>.txt</code> files into <code>/PEQ/</code> and custom themes/icons into <code>/Themes/</code>.</li>
			</ul>
			<h3 class="guide-subhead">9. Thermal, Battery &amp; Multi-Feature Resource Tips</h3>
			<ul class="guide-steps">
				<li><strong>Dual AK4493SEQ Hardware:</strong> driving demanding IEMs/headphones on <strong>4.4mm BAL + High Gain</strong> or playing <strong>DSD / 352.8–384 kHz PCM</strong> naturally warms the body (35–42 °C). Avoid charging while listening at high load; enable <strong>100% Full-Charge Auto-Cutoff</strong> (resumes at <code>&le; 95%</code> or replug), <em>80% Charge Limit</em>, or <em>USB DAC Charge-Off</em>.</li>
				<li><strong>Wi-Fi &amp; Background Services:</strong> running <strong>SonixLink / Transfer / AirPlay / DLNA / Streaming</strong> or combining <strong>Bluetooth LDAC + Wi-Fi</strong> (shared 2.4 GHz chip) noticeably raises chassis warmth and battery drain.</li>
				<li><strong>DSP, Visuals &amp; Emulators:</strong> stacking <strong>PEQ + MSEB + 10-band EQ + Soundfield + Crossfeed</strong>, keeping the screen on with <strong>30 FPS spinning art / VU Meter / Spectrum</strong>, or playing <strong>GBA/GB/J2ME</strong> increases single-core CPU load. Turning the screen off pauses UI/animation timers automatically (<code>0% CPU</code>).</li>
				<li><strong>Plugins &amp; Logs:</strong> keep external SD plugins in <strong>Lazy</strong> mode (on-demand) instead of <em>Autostart</em>. microSD logging is <strong>OFF by default</strong> unless Developer Mode is unlocked.</li>
				<li><strong>Stay cool fast &amp; firmware optimizations:</strong> dark-screen standby strictly pauses LVGL 30 Hz animation timers (even across track changes), <strong>parks the AK4493SEQ analog route (<code>Output Port Switch = 0</code>)</strong> when paused/stopped, slows connected Wi-Fi polling (<strong>8 s / 30 s screen off</strong>), auto-stops idle <strong>SonixLink / Nii Web Hub</strong> after <strong>30 min on battery</strong>, defaults <strong>screen-off to 30 s</strong> (double-tap wake), backs off NTP/timezone lookups (up to 6 h), and enforces a <strong>3-tier AXP2101 thermal guard (52 °C 500 mA cap · 60 °C pause charge · 68 °C dim &amp; stop servers)</strong>. Swipe up to <strong>Control Centre → Background / Heat sources</strong> to view live temp &amp; toggle services, or switch to <strong>Operating Mode → Pure Offline Music / Ultra Power Saver</strong>.</li>
				<li><strong>Upgrading from <code>carmine-bin/sonix-player-tempotec-v3-blaze</code>:</strong> both share the untouched stock v1.3 kernel and <code>/usr/data/device_config.ini</code>, so flashing directly is safe; reset settings under <em>System</em> if old preferences like <code>screen_off=off</code> carry over.</li>
			</ul>`,
		guide_sd_title: "microSD Card Folder Layout",
		guide_sd_html: `
			<pre class="sd-tree-pre">/
├── Music/              # Audio library (FLAC, DSD, MP3, WAV, OPUS, M4A...)
├── radio.txt           # Custom Radio stream list (name + stream URL)
├── bg/                 # Custom wallpapers (.jpg, .png — 320×480 recommended)
├── Fonts/              # Custom fonts (.ttf, .otf — default Google Noto Sans + CJK)
├── Pets/
│   ├── &lt;pet_name&gt;/     # pet.ini (mode=hd|pixel) + RGBA PNG frames (idle/walk/happy/sleep)
│   └── bg/             # Static pet room (.png/.jpg) or animated frame folder (+ bg.ini)
├── Games/
│   ├── GB/             # Game Boy ROMs (.gb)
│   ├── GBC/            # Game Boy Color ROMs (.gbc)
│   ├── GBA/            # Game Boy Advance ROMs (.gba)
│   ├── J2ME/           # Java games (.jar, .jad)
│   │   └── Saves/      # Per-game RMS save data
│   └── Saves/          # .sav, .state1 &amp; thumbnails for GB/GBC/GBA
├── Books/              # E-books (.epub)
├── Themes/             # Custom themes &amp; icon sets
├── PEQ/                # Parametric EQ presets (APO .txt)
├── Notes/              # Notes
├── Screenshots/        # On-device screenshots
├── v3_analog_2025.upt.stock # (Optional) Stock FW for Tidal/Qobuz key extraction — safe to delete after
└── SonixLink/          # Web UI assets (auto-synced on boot)</pre>`,
		credits_title: "Credits & Open-Source Attribution",
		credits_body_html: `
			<p class="credits-prose">
				<strong>V3 Blade Nii</strong> exists because of the original
				<a href="https://github.com/Jepl4r/sonix-player" target="_blank" rel="noopener">Sonix Player</a> project by
				<a href="https://github.com/Tartarus6" target="_blank" rel="noopener">Tartarus6</a>
				and the TempoTec port &amp; inspiration by
				<a href="https://github.com/mr-f0xx" target="_blank" rel="noopener">mr-f0xx</a>
				(<a href="https://github.com/mr-f0xx/sonix-player-tempotec-v1" target="_blank" rel="noopener">sonix-player-tempotec-v1</a>).
				Almost everything in <code>sonix-player/</code> and <code>sonix-packer/</code> builds upon their work;
				what this fork adds is dedicated <strong>TempoTec V3 Blaze (320×480, Dual AK4493SEQ)</strong> support, Vietnamese &amp; multilingual UI, extra player themes, GBA/J2ME/Sudoku/Pet features, and this web builder.
				The original is licensed under the <strong>GPL-3.0</strong>, and so is this fork.
			</p>
			<ul class="credits-list">
				<li><strong>Maintainer &amp; Vietnamese Mod:</strong> Seiiin.o [Niim]</li>
				<li><strong>Original Core &amp; Inspiration:</strong> <a href="https://github.com/Tartarus6" target="_blank" rel="noopener">Tartarus6</a> · <a href="https://github.com/mr-f0xx" target="_blank" rel="noopener">mr-f0xx</a> · <a href="https://github.com/Jepl4r/sonix-player" target="_blank" rel="noopener">Jepl4r/sonix-player</a></li>
				<li><strong>V3 Blaze Hardware Reference:</strong> <a href="https://github.com/carmine-bin/tempotec-v3-blaze-mod" target="_blank" rel="noopener">carmine-bin/tempotec-v3-blaze-mod</a></li>
				<li><strong>This Open-Source Repo:</strong> <a href="https://github.com/rulios-niim/VN-tempotec-v3-blade-nii" target="_blank" rel="noopener">rulios-niim/VN-tempotec-v3-blade-nii</a></li>
				<li><strong>OTA Updates:</strong> checks latest releases from <code>rulios-niim/VN-tempotec-v3-blade-nii</code></li>
				<li><strong>Integrated Open-Source Cores:</strong> LVGL 9.6 · gpSP (GBA) · Gearboy (GB/GBC) · nano_j2me (J2ME)</li>
			</ul>`,
		notices_title: "Warnings, Notices & Disclaimer",
		notices_body_html: `
			<div class="notice-box notice-warn">
				<strong>⚠️ ONLY for TempoTec V3 Blaze (V3_ANALOG_2025)</strong>
				This firmware is built, tested, and used exclusively on the <strong>TempoTec V3 Blaze</strong>.
				<strong>DO NOT</strong> flash it onto TempoTec V1, standard V3, or any other device model.
			</div>
			<div class="notice-box notice-warn">
				<strong>⚠️ Disclaimer &amp; Mandatory Backup</strong>
				This is a <strong>personal custom mod</strong> created for personal needs and may contain bugs.
				Follow the instructions carefully, always keep a complete backup of your stock <code>v3_analog_2025.upt</code> and microSD card, and ensure battery ≥ 50% before flashing. You flash at your own risk.
			</div>
			<div class="notice-box notice-info">
				<strong>ℹ️ Stock Firmware &amp; Streaming Keys</strong>
				No stock firmware <code>.upt</code> and no proprietary <strong>Tidal / Qobuz</strong> keys are distributed in this repository.
				If building from source, obtain official v1.3 stock firmware from TempoTec (see <code>README.md</code>).
			</div>
			<div class="notice-box notice-info">
				<strong>ℹ️ Web Demo Notice</strong>
				This browser demo lets you preview the 320×480 UI, touch, hardware keys, RGB LED, and virtual microSD.
				Real Dual AK4493SEQ audio, 4.4mm Balanced, DSD512, Wi-Fi/BT, SonixLink, and <code>.mpg</code> video must be tested on actual V3 Blaze hardware.
			</div>
			<div class="notice-box notice-bug">
				<strong>🐛 Reporting Bugs &amp; Contributing</strong>
				Found a bug? Open an issue on <a href="https://github.com/rulios-niim/VN-tempotec-v3-blade-nii/issues" target="_blank" rel="noopener">GitHub Issues</a>
				with a screenshot and debug log (enable <strong>Log to microSD</strong> on device).
				Pull requests are welcome under <strong>GPL-3.0</strong>!
			</div>`,
	},
};

const urlLangParam = new URLSearchParams(location.search).get("lang");
const savedEmuLang = localStorage.getItem("v3_emu_lang");
let emuLang = (urlLangParam === "vi" || urlLangParam === "en")
	? urlLangParam
	: (savedEmuLang === "vi" || savedEmuLang === "en")
		? savedEmuLang
		: "en";
let fwStatus = { building: false, status: "idle", error: "", stockFound: false, stockName: "", artifacts: [] };
let userTriggeredFwBuild = false;

function emuT(key) {
	return EMU_I18N[emuLang]?.[key] || EMU_I18N.en[key] || EMU_I18N.vi[key] || key;
}

function applyEmuLanguage(lang) {
	emuLang = lang === "en" ? "en" : "vi";
	localStorage.setItem("v3_emu_lang", emuLang);
	document.documentElement.lang = emuLang;
	document.querySelectorAll("[data-i18n]").forEach((node) => {
		const k = node.getAttribute("data-i18n");
		if (k) node.textContent = emuT(k);
	});
	document.querySelectorAll("[data-i18n-html]").forEach((node) => {
		const k = node.getAttribute("data-i18n-html");
		if (k) node.innerHTML = emuT(k);
	});
	document.querySelectorAll("[data-i18n-title]").forEach((node) => {
		const k = node.getAttribute("data-i18n-title");
		if (k) node.setAttribute("title", emuT(k));
	});
	document.querySelectorAll("[data-i18n-placeholder]").forEach((node) => {
		const k = node.getAttribute("data-i18n-placeholder");
		if (k) node.setAttribute("placeholder", emuT(k));
	});
	if (el.langToggleBtn) {
		el.langToggleBtn.textContent = emuLang === "vi" ? "VI | EN" : "EN | VI";
	}
	if (el.audioBtnLabel) el.audioBtnLabel.textContent = audioEnabled ? emuT("audio_on") : emuT("audio_off");
	if (el.flipDeviceBtn) el.flipDeviceBtn.textContent = el.v1Assembly?.classList.contains("flipped") ? emuT("btn_front_view") : emuT("btn_back_view");
	renderFwStatus(fwStatus);
	renderShowcaseGrid();
	syncUiFromState();
}

const SHOWCASE_ITEMS = [
	{
		src: { vi: "showcase/showcase-player-aura.png", en: "showcase/en/showcase-player.jpg" },
		cat: "audio",
		badge: { vi: "Player Theme", en: "Player Theme" },
		title: { vi: "Aura Player — Đĩa tròn nghệ thuật", en: "Now Playing — Full-Bleed Cover UI" },
		desc: {
			vi: "Bìa album bo tròn tự xoay mượt mà 30 FPS trên nền mờ tinh tế, thanh sóng nhạc kép, thanh âm lượng trượt dọc bên trái và nút đổi nhanh chế độ Sáng/Tối ngay trong 13 Player Themes.",
			en: "Full-bleed album artwork with a smooth blurred bottom panel, crisp FLAC sample-rate badge, seek bar, favourite toggle, and quick menu — one of 13 built-in Player Themes.",
		},
	},
	{
		src: { vi: "showcase/showcase-lockscreen.png", en: "showcase/en/showcase-lockscreen.jpg" },
		cat: "audio",
		badge: { vi: "Màn hình chờ", en: "Lock Screen" },
		title: { vi: "Màn hình khóa cá nhân hóa", en: "Customizable Home & Lock Screen" },
		desc: {
			vi: "Tông đen OLED tiết kiệm pin, tùy biến phông chữ đồng hồ nghệ thuật, châm ngôn truyền cảm hứng mỗi ngày và mini-player bo tròn đồng bộ trực tiếp với giao diện đang phát.",
			en: "Custom wallpaper with clean typography, clock alignment & font options, optional plugin subline, and a sleek pill mini-player synced live with the active Player theme.",
		},
	},
	{
		src: { vi: "showcase/showcase-eq.png", en: "showcase/en/showcase-eq.png" },
		cat: "audio",
		badge: { vi: "Âm thanh", en: "Audio" },
		title: { vi: "Equalizer 10 dải & Preset nhanh", en: "10-Band Equaliser & Auto-EQ" },
		desc: {
			vi: "Kéo chỉnh trực quan đường đáp tuyến 10 dải tần (31 Hz – 16 kHz) và dải 10 Preset tích hợp sẵn (Giọng hát, Acoustic, Rock, Bass…) ngay trên đầu trang EQ, kết hợp PEQ, MSEB & Auto-EQ theo cổng ra.",
			en: "Touch-friendly 10-band curve (31 Hz – 16 kHz) with 10 instant quick presets right on screen — alongside PEQ, MSEB, and per-output Auto-EQ with live curve locking.",
		},
	},
	{
		src: { vi: "showcase/showcase-dac.png", en: "showcase/en/showcase-dac.png" },
		cat: "audio",
		badge: { vi: "USB DAC", en: "USB DAC" },
		title: { vi: "Chế độ USB DAC kép AK4493SEQ", en: "Dual AK4493SEQ USB DAC Mode" },
		desc: {
			vi: "Biến TempoTec V3 Blaze thành card âm thanh Hi-Res cao cấp cho máy tính và điện thoại chỉ với một chạm, kèm tùy chọn Độ trễ thấp (Low Latency) để xem phim và chơi game.",
			en: "Turn your TempoTec V3 Blaze into a dedicated Hi-Res external sound card with a single tap, complete with a Low Latency switch for video and gaming.",
		},
	},
	{
		src: { vi: "showcase/showcase-streaming-hub.png", en: "showcase/en/showcase-streaming-hub.png" },
		cat: "streaming",
		badge: { vi: "Streaming", en: "Streaming" },
		title: { vi: "Kho nhạc trực tuyến tất cả trong một", en: "All-in-One Streaming Hub" },
		desc: {
			vi: "Truy cập gọn gàng SoundCloud, YouTube Music, Qobuz, Tidal, Radio & Podcast (cùng Jellyfin / Subsonic) qua Wi-Fi — bố cục lưới ô lớn tối ưu cho thao tác một tay trên màn 3.2\".",
			en: "Clean one-handed grid hub for SoundCloud, YouTube Music, Qobuz, Tidal, Radio & Podcasts (plus Jellyfin / Subsonic) over Wi-Fi, tailored for the 3.2\" display.",
		},
	},
	{
		src: { vi: "showcase/showcase-streaming-search.png", en: "showcase/en/showcase-control-centre.png" },
		cat: "streaming",
		badge: { vi: "Tìm kiếm", en: "Control Centre" },
		title: { vi: "Tìm kiếm nhanh có ảnh bìa HD", en: "Redesigned Control Centre" },
		desc: {
			vi: "Tìm bài hát trực tuyến mượt mà, hiển thị chuẩn tiếng Việt có dấu, ảnh bìa sắc nét và menu thao tác nhanh ba chấm — nghe ngay, thêm yêu thích hoặc quản lý hàng chờ tức thì.",
			en: "3 quick toggles per page with auto-scrolling labels, brightness slider, and live RAM, microSD, active audio source & background/heat source monitoring.",
		},
	},
	{
		src: "showcase/showcase-gba.png",
		cat: "games",
		badge: { vi: "GBA · gpSP", en: "GBA · gpSP" },
		title: { vi: "Giả lập Game Boy Advance", en: "Game Boy Advance Emulator" },
		desc: {
			vi: "Chiến mượt các siêu phẩm kinh điển như Pokémon Emerald ngay trên máy nghe nhạc, hỗ trợ Save/Load State có ảnh thu nhỏ, ghi SRAM an toàn ra microSD và tùy chỉnh gán nút cứng / ẩn hiện phím ảo.",
			en: "Play classics like Pokémon Emerald smoothly on your DAP with thumbnail Save/Load states, FAT32/exFAT-safe microSD SRAM saves, V3 hardware button mapping, and resizable touch controls.",
		},
	},
	{
		src: "showcase/showcase-j2me.png",
		cat: "games",
		badge: { vi: "Java J2ME", en: "Java J2ME" },
		title: { vi: "Giả lập Game Java .jar / .jad", en: "Java J2ME .jar / .jad Emulator" },
		desc: {
			vi: "Sống lại tuổi thơ Nokia 6300 với các tựa game huyền thoại như Loạn 12 Sứ Quân nhờ lõi nano_j2me tích hợp sẵn — không cần cài JVM rời, lưu RMS trực tiếp ra thẻ nhớ microSD.",
			en: "Relive the golden Nokia era with legendary .jar/.jad titles via the built-in nano_j2me engine — no external JVM required, with persistent per-game RMS saves on microSD.",
		},
	},
	{
		src: "showcase/showcase-flappy.png",
		cat: "games",
		badge: { vi: "Mini-Game", en: "Mini-Game" },
		title: { vi: "Kho Mini-Game giải trí sẵn có", en: "Built-in Mini-Games" },
		desc: {
			vi: "Thư giãn nhanh giữa các album với Flappy Bird, Sudoku (5 độ khó + chế độ thử sai không giới hạn), Rắn săn mồi (vuốt đổi hướng), 2048 và Dino — chạy siêu nhẹ trực tiếp trên firmware.",
			en: "Unwind between albums with Flappy Bird, Sudoku (5 difficulties + unlimited-mistakes mode), swipe-steered Snake, 2048, and Dino — built right into the firmware.",
		},
	},
	{
		src: "showcase/showcase-pet.png",
		cat: "personal",
		badge: { vi: "Thú cưng ảo", en: "Virtual Pet" },
		title: { vi: "Nuôi thú cưng ảo gắn liền nghe nhạc", en: "Music-Powered Virtual Pet" },
		desc: {
			vi: "Mỗi phút nghe nhạc giúp thú cưng Kanna (sprite HD sắc nét) vui khỏe và lên chuỗi ngày! Tùy biến không giới hạn nhân vật & phòng nền động từ thư mục /Pets/ trên thẻ nhớ.",
			en: "Every minute of music feeds and cheers up Kanna (crisp HD sprite)! Add unlimited custom characters and animated room backgrounds straight from /Pets/ on microSD.",
		},
	},
	{
		src: { vi: "showcase/showcase-about.png", en: "showcase/en/showcase-about.png" },
		cat: "personal",
		badge: { vi: "Hệ thống", en: "System Info" },
		title: { vi: "Thông tin V3 Blade Nii 2.6.2", en: "V3 Blade Nii 2.6.2 System Info" },
		desc: {
			vi: "Logo thương hiệu nổi bật, nhận diện chuẩn phần cứng TempoTec V3 Blaze & Dual AKM AK4493SEQ, theo dõi dung lượng thẻ nhớ trực quan và hỗ trợ cập nhật OTA qua Wi-Fi.",
			en: "Signature branding banner, accurate TempoTec V3 Blaze & Dual AKM AK4493SEQ detection, live microSD usage bar, and built-in Wi-Fi OTA update support.",
		},
	},
];

let activeShowcaseCat = "all";

function renderShowcaseGrid() {
	if (!el.showcaseGrid) return;
	const lang = emuLang === "en" ? "en" : "vi";
	const filtered = activeShowcaseCat === "all"
		? SHOWCASE_ITEMS
		: SHOWCASE_ITEMS.filter((item) => item.cat === activeShowcaseCat);
	el.showcaseGrid.innerHTML = "";
	for (const item of filtered) {
		const card = document.createElement("button");
		card.type = "button";
		card.className = "showcase-card";
		const title = item.title[lang];
		const desc = item.desc[lang];
		const badge = item.badge[lang];
		const imgSrc = typeof item.src === "string" ? item.src : (item.src[lang] || item.src.en || item.src.vi);

		const frame = document.createElement("div");
		frame.className = "showcase-screen-frame";
		const img = document.createElement("img");
		img.src = imgSrc;
		img.alt = title;
		img.loading = "lazy";
		frame.appendChild(img);

		const body = document.createElement("div");
		body.className = "showcase-card-body";
		const badgeEl = document.createElement("span");
		badgeEl.className = "showcase-badge";
		badgeEl.textContent = badge;
		const titleEl = document.createElement("h3");
		titleEl.className = "showcase-card-title";
		titleEl.textContent = title;
		const descEl = document.createElement("p");
		descEl.className = "showcase-card-desc";
		descEl.textContent = desc;
		const hintEl = document.createElement("span");
		hintEl.className = "showcase-zoom-hint";
		hintEl.textContent = emuT("showcase_zoom_hint");

		body.append(badgeEl, titleEl, descEl, hintEl);
		card.append(frame, body);
		card.addEventListener("click", () => {
			openShotModal(title, imgSrc);
		});
		el.showcaseGrid.appendChild(card);
	}
	document.querySelectorAll(".showcase-filter-btn").forEach((b) => {
		b.classList.toggle("active", b.dataset.showcaseCat === activeShowcaseCat);
	});
}

document.querySelectorAll(".showcase-filter-btn").forEach((btn) => {
	btn.addEventListener("click", () => {
		activeShowcaseCat = btn.dataset.showcaseCat || "all";
		renderShowcaseGrid();
	});
});

function renderFwStatus(fw) {
	if (fw) fwStatus = fw;
	if (el.fwStockBadge) {
		el.fwStockBadge.textContent = fwStatus.stockFound ? emuT("fw_stock_ready") : emuT("fw_stock_missing");
		el.fwStockBadge.style.color = fwStatus.stockFound ? "var(--ok)" : "var(--warn)";
	}
	if (el.fwBuildStatus) {
		if (fwStatus.building) {
			el.fwBuildStatus.textContent = emuT("fw_status_building");
		} else if (fwStatus.status === "success") {
			el.fwBuildStatus.textContent = emuT("fw_status_success");
		} else if (fwStatus.status === "failed") {
			el.fwBuildStatus.textContent = fwStatus.error || emuT("toast_fw_fail");
		} else if (!fwStatus.stockFound) {
			el.fwBuildStatus.textContent = emuT("fw_status_no_stock");
		} else {
			el.fwBuildStatus.textContent = emuT("fw_status_idle");
		}
	}
	if (el.fwArtifactsList) {
		el.fwArtifactsList.innerHTML = "";
		const list = Array.isArray(fwStatus.artifacts) ? fwStatus.artifacts : [];
		if (list.length === 0) {
			const empty = document.createElement("div");
			empty.className = "build-meta";
			empty.textContent = emuT("fw_no_artifacts");
			el.fwArtifactsList.appendChild(empty);
		} else {
			for (const art of list) {
				const row = document.createElement("div");
				row.className = "fw-artifact-row";
				const info = document.createElement("div");
				info.className = "fw-artifact-info";
				const nm = document.createElement("span");
				nm.className = "fw-artifact-name";
				nm.textContent = art.name;
				const mt = document.createElement("span");
				mt.className = "fw-artifact-meta";
				const ts = art.mtime ? new Date(art.mtime).toLocaleString() : "";
				mt.textContent = `${formatSize(art.size || 0)}${ts ? " · " + ts : ""}`;
				info.appendChild(nm);
				info.appendChild(mt);
				const dl = document.createElement("a");
				dl.className = art.name.endsWith(".upt") ? "btn btn-primary btn-xs" : "btn btn-soft btn-xs";
				dl.href = art.url;
				dl.download = art.name;
				dl.textContent = emuT("fw_btn_download");
				row.appendChild(info);
				row.appendChild(dl);
				el.fwArtifactsList.appendChild(row);
			}
		}
	}
}

async function triggerV3FirmwareBuild() {
	if (!localServerAvailable) return;
	activateTab("builds");
	if (fwStatus?.building) return;
	if (!fwStatus?.stockFound) {
		showToast(emuT("toast_no_stock"));
		el.fwUploadStockBtn?.focus();
		return;
	}
	userTriggeredFwBuild = true;
	try {
		const res = await fetch("/api/fw/build", { method: "POST" });
		const data = await res.json().catch(() => ({}));
		if (data.fw) renderFwStatus(data.fw);
		if (!res.ok || !data.ok) {
			userTriggeredFwBuild = false;
			showToast(data.error || emuT("toast_fw_fail"));
		} else {
			showToast(emuT("toast_fw_started"));
		}
		syncUiFromState();
	} catch (err) {
		userTriggeredFwBuild = false;
		showToast(err?.message || emuT("toast_fw_fail"));
	}
}

el.langToggleBtn?.addEventListener("click", () => {
	applyEmuLanguage(emuLang === "vi" ? "en" : "vi");
});

el.openSonixlinkBtn?.addEventListener("click", () => {
	const host = window.location.hostname || "127.0.0.1";
	window.open(`http://${host}:7800/`, "_blank", "noopener");
});

el.buildFwBtn?.addEventListener("click", triggerV3FirmwareBuild);
el.fwBuildStartBtn?.addEventListener("click", triggerV3FirmwareBuild);

el.fwUploadStockBtn?.addEventListener("click", () => {
	el.fwStockInput?.click();
});

el.fwStockInput?.addEventListener("change", async () => {
	const file = el.fwStockInput.files?.[0];
	if (!file) return;
	el.fwStockInput.value = "";
	if (el.fwBuildStatus) el.fwBuildStatus.textContent = `${file.name} (${formatSize(file.size)})...`;
	try {
		const res = await fetch("/api/fw/upload-stock", {
			method: "POST",
			headers: { "Content-Type": "application/octet-stream" },
			body: file,
		});
		const data = await res.json().catch(() => ({}));
		if (!res.ok) throw new Error(data.error || `HTTP ${res.status}`);
		renderFwStatus(data);
		syncUiFromState();
		showToast(emuT("toast_stock_uploaded"));
	} catch (err) {
		showToast(err?.message || "Upload failed");
		renderFwStatus(fwStatus);
	}
});

el.rebuildWebBtn?.addEventListener("click", async () => {
	if (!localServerAvailable || buildBusyText) return;
	const intent = loadRequest;
	followedBuild = null;
	try {
		const res = await fetch("/api/power", {
			method: "POST", headers: { "Content-Type": "application/json" },
			body: JSON.stringify({ action: "rebuild" }),
		});
		if (!res.ok) throw new Error(`Local rebuild request failed (HTTP ${res.status})`);
		if (loadRequest !== intent) return;
		if (runtimeMode !== "native") {
			runtimeMode = "native";
			await wasmBackend?.stop();
			deviceState.build = deviceState.error = null;
			deviceState.chargeScreen = false;
			connectWs();
		}
		setBuildResult("Testing the local working tree. See Live Logs for build output.");
	} catch (err) { reportBuildError(err); }
});

applyEmuLanguage(emuLang);

/* --------------------------------------------------------------------------
 * Battery & Charger controls
 * -------------------------------------------------------------------------- */
let batDebounce = null;

function pushBatteryUpdate(percent, status, immediate = false) {
	if (percent !== undefined) {
		deviceState.battery.percent = Number(percent);
		el.batSlider.value = String(percent);
		el.batReadout.textContent = `${percent}%`;
	}
	if (status !== undefined) {
		deviceState.battery.status = status;
	}
	syncUiFromState();

	const send = () => {
		if (runtimeMode === "wasm") {
			wasmBackend?.setBattery(deviceState.battery.percent, deviceState.battery.status);
			return;
		}
		fetch("/api/battery", {
			method: "POST",
			headers: { "Content-Type": "application/json" },
			body: JSON.stringify(deviceState.battery),
		}).catch(() => {});
	};
	clearTimeout(batDebounce);
	if (immediate) {
		send();
	} else {
		batDebounce = setTimeout(send, 80);
	}
}

el.batSlider.addEventListener("input", () => {
	pushBatteryUpdate(Number(el.batSlider.value), undefined, false);
});

el.batSlider.addEventListener("change", () => {
	pushBatteryUpdate(Number(el.batSlider.value), undefined, true);
});

document.querySelectorAll("[data-bat-pct]").forEach((chip) => {
	chip.addEventListener("click", () => {
		pushBatteryUpdate(Number(chip.dataset.batPct), undefined, true);
	});
});

document.querySelectorAll("[data-bat-status]").forEach((btn) => {
	btn.addEventListener("click", () => {
		pushBatteryUpdate(undefined, btn.dataset.batStatus, true);
	});
});

/* --------------------------------------------------------------------------
 * Device Actions & Hardware Combos
 * -------------------------------------------------------------------------- */
el.holdPowerBtn.addEventListener("click", () => {
	showToast("Holding Power button for 2.2s...");
	setHwButton("power", true);
	setTimeout(() => setHwButton("power", false), 2200);
});

el.comboShotBtn.addEventListener("click", () => {
	showToast("Pressing Vol+ & Power combo...");
	setHwButton("vol_up", true);
	setHwButton("power", true);
	setTimeout(() => {
		setHwButton("power", false);
		setHwButton("vol_up", false);
		setTimeout(refreshSdList, 700);
	}, 260);
});

async function postPowerAction(action) {
	if (runtimeMode === "wasm") {
		if (buildBusyText) return;
		try { await wasmBackend?.powerAction(action); } catch (err) { reportBuildError(err); }
		return;
	}
	await fetch("/api/power", {
		method: "POST",
		headers: { "Content-Type": "application/json" },
		body: JSON.stringify({ action }),
	});
}

el.chargeScreenBtn.addEventListener("click", () => {
	showToast("Booting offline Charge Screen...");
	postPowerAction("charge_screen");
});

el.rebootBtn.addEventListener("click", () => {
	showToast("Rebooting TempoTec V3 Blaze...");
	postPowerAction("reboot");
});

el.powerToggleBtn.addEventListener("click", () => {
	if (deviceState.lifecycle === "powered_off" || deviceState.lifecycle === "stopped") {
		showToast("Booting TempoTec V3 Blaze...");
		postPowerAction("boot");
	} else {
		postPowerAction("poweroff");
	}
});

el.overlayBootBtn.addEventListener("click", () => {
	if (runtimeMode === "wasm" && (!window.crossOriginIsolated || typeof SharedArrayBuffer === "undefined")) {
		if (window.top !== window.self) { el.buildStandalone.click(); return; }
		try { sessionStorage.removeItem("sonix_coi_reloaded_v2"); } catch {}
		window.location.reload();
		return;
	}
	if (runtimeMode === "wasm" && !wasmBackend?.activeBundle) {
		setMobileView("builds");
		return;
	}
	if (deviceState.lifecycle === "running" && !deviceState.screenOn) {
		setHwButton("power", true);
		setTimeout(() => setHwButton("power", false), 90);
		return;
	}
	showToast("Booting TempoTec V3 Blaze...");
	postPowerAction("boot");
});

el.resetConfigBtn.addEventListener("click", () => {
	showToast("Wiping device_config.ini for First-Boot Setup...");
	postPowerAction("reset_config");
});

/* --------------------------------------------------------------------------
 * AirPods Telemetry Simulator
 * -------------------------------------------------------------------------- */
function applyAirpods() {
	const payload = {
		enabled: el.airpodsEnable.checked,
		model: el.airpodsModel.value,
		left: Number(el.apL.value),
		right: Number(el.apR.value),
		caseBat: Number(el.apC.value),
		noise: Number(el.airpodsNoise?.value || 2),
		reboot: true,
	};
	el.airpodsControls.classList.toggle("enabled", payload.enabled);
	if (runtimeMode === "wasm") {
		wasmBackend
			?.setAirpods(payload)
			.then(() => showToast(payload.enabled ? "Applied AirPods telemetry (rebooting)" : "Disabled AirPods telemetry"))
			.catch(() => {});
		return;
	}
	fetch("/api/airpods", {
		method: "POST",
		headers: { "Content-Type": "application/json" },
		body: JSON.stringify(payload),
	})
		.then(() => showToast(payload.enabled ? "Applied AirPods telemetry (rebooting)" : "Disabled AirPods telemetry"))
		.catch(() => {});
}

el.airpodsEnable.addEventListener("change", applyAirpods);
el.airpodsModel.addEventListener("change", () => {
	if (el.airpodsEnable.checked) applyAirpods();
});
if (el.airpodsNoise) {
	el.airpodsNoise.addEventListener("change", () => {
		if (el.airpodsEnable.checked) applyAirpods();
	});
}
for (const [slider, label] of [
	[el.apL, el.apLVal],
	[el.apR, el.apRVal],
	[el.apC, el.apCVal],
]) {
	slider.addEventListener("input", () => {
		label.textContent = `${slider.value}%`;
	});
	slider.addEventListener("change", () => {
		if (el.airpodsEnable.checked) applyAirpods();
	});
}

/* --------------------------------------------------------------------------
 * Inspector Tabs
 * -------------------------------------------------------------------------- */
function activateTab(target, syncMobile = true) {
	document.querySelectorAll(".tab-btn[data-tab]").forEach((b) => {
		const isTarget = b.dataset.tab === target;
		b.classList.toggle("active", isTarget);
		b.setAttribute("aria-selected", String(isTarget));
	});
	document.querySelectorAll(".tab-content").forEach((pane) => {
		pane.classList.toggle("active", pane.id === `tab-${target}`);
	});
	if (syncMobile && isMobileViewport() && (target === "builds" || target === "hardware" || target === "sd" || target === "remote" || target === "credits" || target === "showcase" || target === "guide" || target === "donate")) {
		document.body.dataset.mobileView = target;
		document.querySelectorAll("[data-mobile-nav]").forEach((b) => {
			b.classList.toggle("active", b.dataset.mobileNav === target);
		});
	}
	if (target === "sd") {
		refreshSdList();
	}
}

document.querySelectorAll(".tab-btn").forEach((btn) => {
	btn.addEventListener("click", () => {
		if (!btn.dataset.tab) return; // Website tab is a link, not an inspector pane.
		activateTab(btn.dataset.tab);
	});
});

/* External showcase fallback removed: Credits & Sources now lives in-panel (#tab-credits). */

/* --------------------------------------------------------------------------
 * Virtual microSD Browser, Drag-and-Drop Upload & Screenshot Preview
 * -------------------------------------------------------------------------- */
function formatSize(bytes) {
	if (bytes < 1024) return `${bytes} B`;
	if (bytes < 1024 * 1024) return `${(bytes / 1024).toFixed(1)} KB`;
	return `${(bytes / (1024 * 1024)).toFixed(2)} MB`;
}

async function updateSdStorageBar() {
	if (!el.sdStorageBar) return;
	const show = runtimeMode === "wasm";
	el.sdStorageBar.classList.toggle("hidden", !show);
	if (!show || !el.sdStorageInfo) return;
	if (!wasmBackend) {
		el.sdStorageInfo.textContent = emuT("sd_local_badge");
		return;
	}
	try {
		const { fileCount, totalBytes } = await wasmBackend.getSdStats();
		el.sdStorageInfo.textContent = emuT("sd_local_stats")
			.replace("{count}", String(fileCount))
			.replace("{size}", formatSize(totalBytes));
	} catch {
		el.sdStorageInfo.textContent = emuT("sd_local_badge");
	}
}

async function refreshSdList(dir = currentSdDir) {
	currentSdDir = dir;
	el.sdCrumbs.textContent = `/${dir}`;
	updateSdStorageBar();
	try {
		if (runtimeMode === "wasm") {
			if (!wasmBackend) {
				renderSdEntries([]);
				return;
			}
			const data = wasmBackend.listSd(dir);
			renderSdEntries(data.items || []);
			return;
		}
		const res = await fetch(`/api/sd/list?dir=${encodeURIComponent(dir)}`);
		const data = await res.json();
		renderSdEntries(data.items || []);
	} catch {
		el.sdList.innerHTML = `<div class="sd-row">Failed to list microSD directory.</div>`;
	}
}

function revokeSdBlobUrls() {
	for (const url of activeSdBlobUrls) {
		try { URL.revokeObjectURL(url); } catch {}
	}
	activeSdBlobUrls = [];
}

function renderSdEntries(items) {
	revokeSdBlobUrls();
	el.sdList.innerHTML = "";

	if (currentSdDir) {
		const parent = currentSdDir.includes("/")
			? currentSdDir.slice(0, currentSdDir.lastIndexOf("/"))
			: "";
		const upRow = document.createElement("div");
		upRow.className = "sd-row";
		upRow.innerHTML = `<div class="sd-name"><span class="sd-badge">UP</span><span>..</span></div>`;
		upRow.querySelector(".sd-name").addEventListener("click", () => refreshSdList(parent));
		el.sdList.appendChild(upRow);
	}

	if (items.length === 0) {
		const empty = document.createElement("div");
		empty.className = "sd-row";
		empty.style.color = "var(--text-muted)";
		empty.textContent = emuT("sd_empty");
		el.sdList.appendChild(empty);
		return;
	}

	for (const item of items) {
		const row = document.createElement("div");
		row.className = "sd-row";

		const nameWrap = document.createElement("div");
		nameWrap.className = "sd-name";

		const ext = item.isDir
			? "DIR"
			: (item.name.split(".").pop() || "FILE").toUpperCase().slice(0, 5);
		const badge = document.createElement("span");
		badge.className = "sd-badge";
		badge.textContent = ext;

		const label = document.createElement("span");
		label.textContent = item.name;
		label.title = item.path;

		nameWrap.append(badge, label);

		const actions = document.createElement("div");
		actions.className = "sd-row-actions";

		if (item.isDir) {
			nameWrap.addEventListener("click", () => refreshSdList(item.path));
		} else {
			const sizeEl = document.createElement("span");
			sizeEl.className = "sd-size";
			sizeEl.textContent = formatSize(item.size);
			actions.appendChild(sizeEl);

			const isImage = /\.(png|jpe?g|webp|bmp)$/i.test(item.name);

			const openWasmOrNativeFile = async (downloadOnly) => {
				if (runtimeMode === "wasm") {
					const bytes = await wasmBackend.readSdFile(item.path);
					if (!bytes) {
						showToast(`Failed to read ${item.name}`);
						return;
					}
					const mime = item.name.toLowerCase().endsWith(".png")
						? "image/png"
						: "application/octet-stream";
					const blobUrl = URL.createObjectURL(new Blob([bytes], { type: mime }));
					activeSdBlobUrls.push(blobUrl);
					if (downloadOnly) {
						const a = document.createElement("a");
						a.href = blobUrl;
						a.download = item.name;
						document.body.appendChild(a);
						a.click();
						a.remove();
					} else {
						openShotModal(item.name, blobUrl);
					}
					return;
				}
				const fileUrl = `/api/sd/file?path=${encodeURIComponent(item.path)}`;
				if (downloadOnly) {
					const a = document.createElement("a");
					a.href = fileUrl;
					a.download = item.name;
					document.body.appendChild(a);
					a.click();
					a.remove();
				} else {
					openShotModal(item.name, fileUrl);
				}
			};

			if (isImage) {
				const previewBtn = document.createElement("button");
				previewBtn.className = "btn btn-ghost btn-xs";
				previewBtn.textContent = "View";
				previewBtn.addEventListener("click", () => openWasmOrNativeFile(false));
				nameWrap.addEventListener("click", () => openWasmOrNativeFile(false));
				actions.appendChild(previewBtn);
			}

			const dlBtn = document.createElement("button");
			dlBtn.className = "btn btn-ghost btn-xs";
			dlBtn.textContent = "DL";
			dlBtn.addEventListener("click", () => openWasmOrNativeFile(true));
			actions.appendChild(dlBtn);

			const delBtn = document.createElement("button");
			delBtn.className = "btn btn-danger-soft btn-xs";
			delBtn.textContent = "Del";
			delBtn.addEventListener("click", async () => {
				if (runtimeMode === "wasm") {
					await wasmBackend.deleteSdFile(item.path);
				} else {
					await fetch(`/api/sd/file?path=${encodeURIComponent(item.path)}`, {
						method: "DELETE",
					});
				}
				refreshSdList();
			});
			actions.appendChild(delBtn);
		}

		row.append(nameWrap, actions);
		el.sdList.appendChild(row);
	}
}

async function uploadFilesToSd(fileList) {
	const files = Array.from(fileList || []);
	if (!files.length) return;
	const targetDir = currentSdDir || "";
	const displayDir = targetDir ? `/${targetDir}/` : "/";
	const CHUNK_SIZE = 512 * 1024;
	for (const file of files) {
		try {
			const buf = new Uint8Array(await file.arrayBuffer());
			if (runtimeMode === "wasm") {
				await wasmBackend.uploadSdFile(targetDir, file.name, buf.buffer);
				showToast(`Copied ${file.name} -> ${displayDir}`);
			} else {
				const total = buf.byteLength;
				if (total === 0) {
					const url = `/api/sd/upload?dir=${encodeURIComponent(targetDir)}&name=${encodeURIComponent(file.name)}&offset=0&eof=1`;
					const res = await fetch(url, {
						method: "POST",
						headers: { "Content-Type": "application/octet-stream" },
						body: new Uint8Array(0),
					});
					if (!res.ok) {
						const detail = await res.text().catch(() => "");
						throw new Error(`HTTP ${res.status}${detail ? `: ${detail.slice(0, 120)}` : ""}`);
					}
				} else {
					for (let offset = 0; offset < total; offset += CHUNK_SIZE) {
						const end = Math.min(offset + CHUNK_SIZE, total);
						const eof = end >= total ? "1" : "0";
						const chunk = buf.subarray(offset, end);
						const url = `/api/sd/upload?dir=${encodeURIComponent(targetDir)}&name=${encodeURIComponent(file.name)}&offset=${offset}&eof=${eof}`;
						const res = await fetch(url, {
							method: "POST",
							headers: { "Content-Type": "application/octet-stream" },
							body: chunk,
						});
						if (!res.ok) {
							const detail = await res.text().catch(() => "");
							throw new Error(`HTTP ${res.status}${detail ? `: ${detail.slice(0, 120)}` : ""}`);
						}
					}
				}
				showToast(`Uploaded ${file.name} -> ${displayDir}`);
			}
		} catch (err) {
			console.error("SD upload failed:", file.name, err);
			showToast(`Upload failed (${file.name}): ${err?.message || "network error"}`);
		}
	}
	await refreshSdList(targetDir);
}

el.sdUploadInput.addEventListener("change", async () => {
	const files = Array.from(el.sdUploadInput.files || []);
	try {
		await uploadFilesToSd(files);
	} finally {
		el.sdUploadInput.value = "";
	}
});

el.sdRefreshBtn.addEventListener("click", () => refreshSdList());

el.sdMkdirBtn?.addEventListener("click", () => {
	if (runtimeMode !== "wasm" || !wasmBackend) return;
	const name = prompt(emuT("sd_mkdir_prompt"));
	if (!name) return;
	const created = wasmBackend.mkdirSd(currentSdDir, name);
	if (created) refreshSdList(created);
});

el.sdClearAllBtn?.addEventListener("click", async () => {
	if (runtimeMode !== "wasm" || !wasmBackend) return;
	if (!confirm(emuT("sd_clear_confirm"))) return;
	await wasmBackend.clearAllSd();
	await refreshSdList("");
	showToast(emuT("sd_cleared_toast"));
});

document.querySelectorAll("[data-sd-dir]").forEach((chip) => {
	chip.addEventListener("click", () => refreshSdList(chip.dataset.sdDir));
});

el.sdDropzone.style.cursor = "pointer";
el.sdDropzone.addEventListener("click", () => {
	el.sdUploadInput.click();
});

["dragenter", "dragover"].forEach((evName) => {
	el.sdDropzone.addEventListener(evName, (ev) => {
		ev.preventDefault();
		el.sdDropzone.classList.add("dragover");
	});
});
["dragleave", "drop"].forEach((evName) => {
	el.sdDropzone.addEventListener(evName, (ev) => {
		ev.preventDefault();
		el.sdDropzone.classList.remove("dragover");
	});
});
el.sdDropzone.addEventListener("drop", (ev) => {
	uploadFilesToSd(ev.dataTransfer?.files);
});

/* Screenshot preview modal */
function openShotModal(title, url) {
	el.shotModalTitle.textContent = title;
	el.shotModalImg.src = url;
	el.shotModalDownload.href = url;
	el.shotModalDownload.download = title;
	el.shotModal.classList.remove("hidden");
}

function closeShotModal() {
	el.shotModal.classList.add("hidden");
}

el.shotModalClose.addEventListener("click", closeShotModal);
el.shotModalBackdrop.addEventListener("click", closeShotModal);

/* --------------------------------------------------------------------------
 * Live Log Console
 * -------------------------------------------------------------------------- */
function formatLogTime(ts) {
	const d = new Date(ts);
	return d.toTimeString().slice(0, 8);
}

function logMatchesFilter(entry) {
	if (activeStreamFilter !== "all" && entry.stream !== activeStreamFilter) {
		return false;
	}
	const q = el.logFilter.value.trim().toLowerCase();
	if (q && !entry.line.toLowerCase().includes(q)) {
		return false;
	}
	return true;
}

function makeLogRow(entry) {
	const row = document.createElement("div");
	row.className = `log-line log-${entry.stream}`;

	const ts = document.createElement("span");
	ts.className = "log-ts";
	ts.textContent = formatLogTime(entry.ts);

	const tag = document.createElement("span");
	tag.className = "log-tag";
	tag.textContent = entry.stream;

	const msg = document.createElement("span");
	msg.className = "log-msg";
	msg.textContent = entry.line;

	row.append(ts, tag, msg);
	return row;
}

function appendLogEntry(entry) {
	if (!entry) return;
	allLogs.push(entry);
	if (allLogs.length > MAX_CLIENT_LOGS) {
		allLogs.shift();
	}
	el.logCount.textContent = String(allLogs.length);
	if (logMatchesFilter(entry)) {
		el.logBody.appendChild(makeLogRow(entry));
		while (el.logBody.childElementCount > MAX_CLIENT_LOGS) {
			el.logBody.firstElementChild?.remove();
		}
		if (el.logAutoscroll.checked) {
			el.logBody.scrollTop = el.logBody.scrollHeight;
		}
	}
}

function rebuildLogDom() {
	el.logBody.innerHTML = "";
	const frag = document.createDocumentFragment();
	for (const entry of allLogs) {
		if (logMatchesFilter(entry)) {
			frag.appendChild(makeLogRow(entry));
		}
	}
	el.logBody.appendChild(frag);
	el.logCount.textContent = String(allLogs.length);
	if (el.logAutoscroll.checked) {
		el.logBody.scrollTop = el.logBody.scrollHeight;
	}
}

el.logFilter.addEventListener("input", rebuildLogDom);

document.querySelectorAll(".stream-chip").forEach((chip) => {
	chip.addEventListener("click", () => {
		activeStreamFilter = chip.dataset.stream;
		document.querySelectorAll(".stream-chip").forEach((c) => c.classList.toggle("active", c === chip));
		rebuildLogDom();
	});
});

el.logCopyBtn.addEventListener("click", async () => {
	const text = allLogs
		.filter(logMatchesFilter)
		.map((e) => `[${formatLogTime(e.ts)}] [${e.stream}] ${e.line}`)
		.join("\n");
	try {
		await navigator.clipboard.writeText(text);
		showToast("Copied logs to clipboard");
	} catch {
		showToast("Clipboard unavailable");
	}
});

el.logClearBtn.addEventListener("click", async () => {
	if (runtimeMode === "wasm") {
		allLogs.length = 0;
		rebuildLogDom();
		return;
	}
	await fetch("/api/logs/clear", { method: "POST" });
});

/* --------------------------------------------------------------------------
 * WebAssembly Runtime & Universal .sonix-web.zip Firmware Build Loader
 * -------------------------------------------------------------------------- */
function ensureWasmBackend() {
	if (wasmBackend) return wasmBackend;
	wasmBackend = new SonixWasmBackend({
		onActivate: switchToWasmMode,
		onFrame: (rgb565Bytes, w, h) => {
			if (runtimeMode !== "wasm") return;
			renderRgb565Bytes(rgb565Bytes, w, h);
		},
		onPcm: (pcmBytes, rate, channels) => {
			if (runtimeMode !== "wasm") return;
			schedulePcmBytes(pcmBytes, rate, channels);
		},
		onState: (state) => {
			if (runtimeMode !== "wasm") return;
			deviceState = { ...deviceState, ...state };
			syncUiFromState();
		},
		onEvent: (ev) => {
			if (runtimeMode !== "wasm") return;
			handleServerJson(ev);
		},
		onLog: (entry) => {
			if (runtimeMode !== "wasm") return;
			appendLogEntry(entry);
		},
		onSdChanged: () => {
			if (runtimeMode !== "wasm") return;
			refreshSdList();
		},
	});
	return wasmBackend;
}

function switchToWasmMode() {
	if (runtimeMode === "wasm") return ensureWasmBackend();
	disconnectWs();
	runtimeMode = "wasm";
	const backend = ensureWasmBackend();
	deviceState = { ...deviceState, ...backend.state };
	syncUiFromState();
	return backend;
}

function setBuildProgress(percent, label) {
	if (label == null) {
		buildBusyText = null;
		el.buildProgress.classList.add("hidden");
		syncUiFromState();
		return;
	}
	buildBusyText = label;
	el.buildProgress.classList.remove("hidden");
	el.buildProgressText.textContent = label;
	el.buildProgressFill.style.width = `${Math.max(4, Math.min(100, percent))}%`;
	syncUiFromState();
}

function setBuildResult(message, error = false) {
	buildError = error ? message : null;
	el.buildResult.textContent = message;
	el.buildResult.classList.toggle("error", error);
}

function reportBuildError(err) {
	const message = err?.message || String(err);
	setBuildResult(message, true);
	showToast(message);
	appendLogEntry({ ts: Date.now(), stream: "stderr", line: `[firmware] ${message}` });
}

function wasmSupportIssue() {
	if (!window.isSecureContext) return "Use HTTPS or localhost for web firmware. Over plain HTTP, use the native bridge.";
	if (!window.crossOriginIsolated || typeof SharedArrayBuffer === "undefined") {
		return window.top !== window.self
			? "Open the emulator in its own tab, then load the build there. This embedded page cannot use SharedArrayBuffer."
			: "Reload once to activate cross-origin isolation. The host must support COOP/COEP for WebAssembly threads.";
	}
	return null;
}

function updateSelectedBuildMeta() {
	const item = catalogBuilds.find((b) => b.id === el.buildSelect.value);
	el.buildLoadBtn.disabled = !item;
	el.buildDelBtn.classList.toggle("hidden", item?.source !== "custom");
	const bits = [];
	if (item?.ref) bits.push(`Ref: ${item.ref}`);
	if (item?.shortCommit) bits.push(`Commit: ${item.shortCommit}`);
	if (item?.size) bits.push(formatSize(item.size));
	if (Date.parse(item?.builtAt)) bits.push(new Date(item.builtAt).toLocaleString());
	if (item?.source === "custom") bits.push("Imported in this browser");
	el.buildMeta.textContent = bits.join(" · ") || "Import a web build below, or check for the latest published firmware.";
}

async function fetchPublished(signal) {
	const res = await fetch("./builds/manifest.json", { cache: "no-store", signal });
	if (!res.ok) throw new Error(`HTTP ${res.status}`);
	return publishedBuilds(await res.json());
}

async function refreshBuildCatalog(signal) {
	const seq = ++catalogRequest;
	let published = [];
	let catalogError;
	try {
		published = await fetchPublished(signal);
	} catch (err) {
		catalogError = err; // A missing catalog must not prevent local imports.
	}
	const custom = await ensureWasmBackend().listSavedCustomBuilds();
	signal?.throwIfAborted();
	const latest = published[0];
	if (seq === catalogRequest) {
		catalogBuilds = [...published, ...custom];
		renderBuildOptions(loadRequest ? el.buildSelect.value : null);
	}
	return { latest, catalogError };
}

function renderBuildOptions(selectId) {
	const latest = catalogBuilds.find((item) => item.source === "catalog");
	el.buildSelect.replaceChildren();
	for (const item of catalogBuilds) {
		const prefix = item === latest ? "[Latest] " : item.source === "custom" ? "[Custom] " : "";
		el.buildSelect.add(new Option(prefix + item.name, item.id));
	}
	if (!catalogBuilds.length) el.buildSelect.add(new Option("No web builds available", ""));
	if (selectId && catalogBuilds.some((b) => b.id === selectId)) el.buildSelect.value = selectId;
	updateSelectedBuildMeta();
}

// A slow auto-boot must never finish over a later file/drop/URL selection.
// Cancel stale downloads; serialize teardown/startup because Emscripten exports
// its factory into the page and owns a pool of live pthread workers.
function requestBuild(label, load) {
	followedBuild = null;
	loadRequest?.abort();
	loadRequest = new AbortController();
	const { signal } = loadRequest;
	const progress = (text, fraction) => {
		if (!signal.aborted) setBuildProgress(Math.round(fraction * 100), text);
	};
	setBuildResult("");
	progress(label, 0.02);
	loadQueue = loadQueue.then(async () => {
		if (signal.aborted) return;
		try {
			const issue = wasmSupportIssue();
			if (issue) throw new Error(issue);
			const meta = await load(ensureWasmBackend(), { signal, progress });
			signal.throwIfAborted();
			const status = followedBuild ? "Following latest" : "Booted";
			setBuildResult(`${status}: ${meta.name} · ${meta.shortCommit} · ${new Date(meta.builtAt).toLocaleString()}`);
			if (isMobileViewport()) setMobileView("device");
		} catch (err) {
			if (!signal.aborted) reportBuildError(err);
		} finally {
			if (!signal.aborted) setBuildProgress(null, null);
		}
	});
	return loadQueue;
}

async function loadEntry(entry, backend, request) {
	if (entry.source === "custom") {
		const buf = await backend.getSavedCustomBuildBuffer(entry.id);
		if (!buf) throw new Error("Saved custom build not found. Browse to the file again.");
		return backend.loadBundleFromBuffer(buf, { ...entry, ...request });
	}
	return backend.loadBundleFromUrl(entry.url, { ...entry, ...request });
}

function loadLocalZipFile(file) {
	if (!file) return;
	return requestBuild(`Reading ${file.name}...`, async (backend, request) => {
		if (/\.upt$/i.test(file.name)) throw new Error(WEB_BUILD_HINT);
		const meta = await backend.loadBundleFromBuffer(await file.arrayBuffer(), {
			...request, name: file.name, saveCustom: true,
		});
		request.signal.throwIfAborted();
		// No network round trip is needed to finish a file import.
		catalogBuilds = [...catalogBuilds.filter((b) => b.id !== meta.id), meta];
		renderBuildOptions(meta.id);
		return meta;
	});
}

function bootUrl(url) {
	return requestBuild(`Fetching ${url}...`, (backend, request) =>
		backend.loadBundleFromUrl(url, { ...request, name: url.split("/").pop() || "URL build" }));
}

el.buildSelect.addEventListener("change", updateSelectedBuildMeta);

el.buildLoadBtn.addEventListener("click", () => {
	const entry = catalogBuilds.find((b) => b.id === el.buildSelect.value);
	if (entry) requestBuild(`Loading ${entry.name}...`, (backend, request) => loadEntry(entry, backend, request));
});

function buildKey(b) {
	return JSON.stringify([b.id, b.url, b.commit, b.builtAt, b.size]);
}

function bootLatest(catalog) {
	return requestBuild("Checking for the latest firmware...", async (backend, request) => {
		const { latest, catalogError } = catalog || await refreshBuildCatalog(request.signal);
		if (!latest) throw new Error(noPublishedMessage(catalogError));
		el.buildSelect.value = latest.id;
		updateSelectedBuildMeta();
		const meta = await loadEntry(latest, backend, request);
		if (!request.signal.aborted) followedBuild = buildKey(latest);
		return meta;
	});
}
el.buildLatestBtn.addEventListener("click", () => bootLatest());

// Poll just the small manifest, not the ZIP or the user's saved builds. Never
// replace a hand-picked firmware, revive a powered-off device, or apply a late
// poll response after the user has started another load.
async function checkLatest() {
	if (followedBuild === null || checkingLatest || document.hidden || (wasmBackend?.activeBundle && deviceState.lifecycle !== "running")) return;
	const previousRequest = loadRequest;
	checkingLatest = true;
	try {
		const [latest] = await fetchPublished();
		if (previousRequest === loadRequest && followedBuild !== null && latest && buildKey(latest) !== followedBuild) {
			await bootLatest();
		}
	} catch { /* Offline: keep the running firmware and try the catalog again later. */ }
	finally { checkingLatest = false; }
}
setInterval(checkLatest, 60000);
window.addEventListener("focus", checkLatest);

el.buildDelBtn.addEventListener("click", async () => {
	const entry = catalogBuilds.find((b) => b.id === el.buildSelect.value);
	if (!entry || entry.source !== "custom") return;
	const backend = ensureWasmBackend();
	await backend.deleteSavedCustomBuild(entry.id);
	showToast(`Deleted ${entry.name}`);
	catalogBuilds = catalogBuilds.filter((b) => b.id !== entry.id);
	renderBuildOptions();
});

el.buildFileInput.addEventListener("change", () => {
	const file = el.buildFileInput.files?.[0];
	el.buildFileInput.value = "";
	if (file) loadLocalZipFile(file);
});

document.getElementById("btn-build-browse").addEventListener("click", () => el.buildFileInput.click());
el.buildDropzone.addEventListener("click", () => el.buildFileInput.click());

["dragenter", "dragover"].forEach((evName) => {
	el.buildDropzone.addEventListener(evName, (ev) => {
		ev.preventDefault();
		el.buildDropzone.classList.add("dragover");
	});
});
["dragleave", "drop"].forEach((evName) => {
	el.buildDropzone.addEventListener(evName, (ev) => {
		ev.preventDefault();
		el.buildDropzone.classList.remove("dragover");
	});
});
el.buildDropzone.addEventListener("drop", (ev) => {
	const file = ev.dataTransfer?.files?.[0];
	if (file) loadLocalZipFile(file);
});

el.buildUrlForm.addEventListener("submit", (ev) => {
	ev.preventDefault();
	const url = el.buildUrlInput.value.trim();
	if (url) bootUrl(url);
	else reportBuildError(new Error("Enter a direct firmware bundle URL first."));
});

// Allow dropping a .sonix-web.zip anywhere on the stage or page
window.addEventListener("dragover", (ev) => {
	if (ev.dataTransfer?.types?.includes("Files")) {
		ev.preventDefault();
	}
});
window.addEventListener("drop", (ev) => {
	if (ev.target === el.sdDropzone || el.sdDropzone.contains(ev.target)) return;
	if (ev.target === el.buildDropzone || el.buildDropzone.contains(ev.target)) return;
	const file = ev.dataTransfer?.files?.[0];
	if (file && /\.(zip|upt)$/i.test(file.name)) {
		ev.preventDefault();
		loadLocalZipFile(file);
	}
});

/* --------------------------------------------------------------------------
 * Auto-detect runtime mode (Local Node Server vs Static GitHub Pages WASM)
 * -------------------------------------------------------------------------- */
async function probeLocalServer() {
	const host = (location.hostname || "").toLowerCase();
	if (host.endsWith(".github.io") || host.endsWith(".pages.dev") || host.endsWith(".netlify.app") || host.endsWith(".vercel.app")) {
		return false;
	}
	try {
		const ctrl = new AbortController();
		const timer = setTimeout(() => ctrl.abort(), 900);
		const res = await fetch("/api/state", { signal: ctrl.signal, cache: "no-store" });
		clearTimeout(timer);
		if (!res.ok) return false;
		const ct = res.headers.get("content-type") || "";
		if (!ct.includes("application/json")) return false;
		const data = await res.json();
		return Boolean(data && typeof data === "object" && data.state);
	} catch {
		return false;
	}
}

function noPublishedMessage(err) {
	return (err ? `Cannot read the published catalog (${err.message}).` : "No published web firmware yet.")
		+ " Import a web build below, or use Boot latest to check again.";
}

let publicDemoMode = true;

function applyPublicDemoMode(on) {
	publicDemoMode = Boolean(on);
	document.body.classList.toggle("public-demo-mode", publicDemoMode);
	if (publicDemoMode) {
		const activeBtn = document.querySelector(".tab-btn.active[data-tab]");
		const cur = activeBtn?.dataset?.tab;
		if (!cur || cur === "builds" || cur === "remote" || cur === "video") {
			activateTab("credits", false);
		}
	}
}

async function bootstrap() {
	const params = new URLSearchParams(location.search);
	const explicitUrl = params.get("build");
	const wantDev = params.get("dev") === "1";
	// Default to clean public demo UI immediately to prevent any flash of dev controls.
	applyPublicDemoMode(true);
	el.buildStandalone.href = location.href;
	el.buildStandalone.classList.toggle("hidden", window.top === window.self || !wasmSupportIssue());
	const [catalog, hasLocalServer] = await Promise.all([refreshBuildCatalog(), probeLocalServer()]);
	localServerAvailable = hasLocalServer;
	if (runtimeMode === "detecting" && hasLocalServer && params.get("mode")?.toLowerCase() !== "wasm" && !explicitUrl) {
		const forcePublic = params.get("public") === "1";
		applyPublicDemoMode(forcePublic);
		runtimeMode = "native";
		syncUiFromState();
		connectWs();
		if (!forcePublic && !loadRequest) setBuildResult("Testing the local working tree. After edits, choose Rebuild & boot local.");
		return;
	}

	switchToWasmMode();
	applyPublicDemoMode(true);
	syncUiFromState();
	if (loadRequest) return; // Don't overwrite a choice made during runtime detection.
	if (explicitUrl) {
		el.buildUrlInput.value = explicitUrl;
		return bootUrl(explicitUrl); // A bad explicit link must not boot some other revision.
	}
	if (catalog.latest) return bootLatest(catalog);
	followedBuild = "";
	setBuildResult(noPublishedMessage(catalog.catalogError), Boolean(catalog.catalogError));
	syncUiFromState();
	refreshSdList();
}

syncUiFromState();
bootstrap().catch(reportBuildError);
