/*
   This file is part of O-simpleBeatmaker, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU Affero General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU Affero General Public License for more details.

   You should have received a copy of the GNU Affero General Public License
   along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/
// ============================================================================
// O-simpleBeatmaker — WebView UI controller
// Binds the 41 visible APVTS params two-way (28 knobs + 1 selector + 12 toggles; the 42nd, swing, is hidden), builds
// the 6×N step grid with the velocity cycle (off → normal → accent → ghost), runs
// the live playhead, draws the applied-Δt timing lane (QUAL-02: the Δt baked into
// the audio, drained from VizAnalyzer — never a UI recompute), prints the live
// MIDI readout, and runs the pedagogical tooltip layer.
//
// Two namespaces (project memory): getSliderState / getComboBoxState /
// getToggleState / getNativeFunction live on the `Juce` ES-module namespace.
// window.__JUCE__.backend.addEventListener is the low-level channel for the one
// C++-pushed "frame" event (playhead + drained hits + transport).
//
// INTERFACE COPY (v1.1.0): every label, heading, button face, hint, legend key,
// MIDI row and tooltip on this page comes from js/i18n.js in English or French.
// applyI18n() writes each tooltip onto its anchor as data-tip-title + data-tip
// and each caption into its [data-i18n] element; the renderer below only
// positions what the anchor already carries. The value readouts, the six lesson
// preset names and the MIDI note numbers stay English (D-01/D-02/D-03).
// ============================================================================

import * as Juce from "./juce/index.js";

// ════════════════════════════════════════════════════════════════════════════
// INTERFACE LANGUAGE (v1.1.0) — canon v2, verbatim from scripts/i18n-canon.js.
//
// It sits HERE, directly under the imports and above every other declaration in
// this module, because `uiLanguage` is a module-level `let`: anything above it
// that reached applyLabel() would touch it inside its temporal dead zone and
// throw out of module evaluation, taking the 42 parameter bindings, the step
// grid, the timing lane and the MIDI readout with it
// (pattern_module_toplevel_init_tdz). This file DOES have eager top-level work
// below — VOICES, SLIDER_IDS, the FORMAT table — so the ordering is load-bearing
// here, not merely defensive. `node scripts/boot-all-uis.js` is the ONLY gate in
// the repo that sees this class of failure.
//
// Do NOT edit the region between the import line and the close of initI18n():
// check-i18n assertion 6 byte-compares it against scripts/i18n-canon.js.
// ════════════════════════════════════════════════════════════════════════════
import { LANGUAGES, I18N, LABELS, TIP_BINDINGS, tr } from './i18n.js';

let uiLanguage = 'en';
let getUiLanguageNative = null;
let setUiLanguageNative = null;

// LABELS first, I18N as the fallback: a control whose tooltip title already IS
// its label carries one key, not two copies of the same string.
function trLabel(key, lang, vars) {
    const entry = (typeof LABELS === 'object' && LABELS && LABELS[key]) || I18N[key];
    if (!entry) { console.warn(`i18n: missing label key ${key}`); return key; }
    const s = entry[lang] || entry.en;
    const resolve = (v) => {
        const nested = (typeof LABELS === 'object' && LABELS && LABELS[v]) || I18N[v];
        return nested ? String((nested[lang] || nested.en).t) : String(v);
    };
    return vars
        ? String(s.t).replace(/\{(\w+)\}/g, (m, n) => (n in vars ? resolve(vars[n]) : m))
        : String(s.t);
}

function applyLabel(el) {
    const key = el.dataset.i18n;
    if (!key) return;
    let vars = null;
    try { vars = el.dataset.i18nVars ? JSON.parse(el.dataset.i18nVars) : null; }
    catch (e) { console.warn(`i18n: bad vars on ${key}`); }
    const s = trLabel(key, uiLanguage, vars);
    el.dataset.label = s;
    el.textContent   = s;
}

function applyI18nAttributes(el) {
    const pairs = [['i18nAria', 'aria-label'], ['i18nPlaceholder', 'placeholder'], ['i18nAlt', 'alt']];
    for (const [prop, attr] of pairs) {
        const key = el.dataset[prop];
        if (key) el.setAttribute(attr, trLabel(key, uiLanguage, null));
    }
}

function setLabel(el, key, vars) {
    if (!el) return;
    el.dataset.i18n = key;
    if (vars) el.dataset.i18nVars = JSON.stringify(vars); else delete el.dataset.i18nVars;
    applyLabel(el);
}

function applyI18n(lang) {
    uiLanguage = LANGUAGES.includes(lang) ? lang : 'en';
    // <html lang> follows the selector: screen readers pick the French voice,
    // and CSS hyphens:auto / quotes resolve in the page's actual language.
    document.documentElement.lang = uiLanguage;
    for (const [selector, key, wrapper, vars] of TIP_BINDINGS) {
        const el = document.querySelector(selector);
        if (!el) { console.warn(`i18n: tip target not found: ${selector}`); continue; }
        const target = wrapper ? (el.closest(wrapper) || el) : el;
        const s = tr(key, uiLanguage, vars);
        target.setAttribute('data-tip-title', s.t);
        target.setAttribute('data-tip', s.b);
    }
    for (const el of document.querySelectorAll('[data-i18n]')) applyLabel(el);
    for (const el of document.querySelectorAll('[data-i18n-aria],[data-i18n-placeholder],[data-i18n-alt]'))
        applyI18nAttributes(el);
    const sel = document.getElementById('lang-select');
    if (sel && sel.value !== uiLanguage) sel.value = uiLanguage;
}

// Exposed so a clamp gate can drive the language without teaching the ui-stub a
// promise contract: page.evaluate((l) => window.__setLanguage(l), 'fr').
window.__setLanguage = applyI18n;
// Exposed for the same reason, and so a sibling module can write a localized
// label without app.js having to export anything — O-Bitrot's controller is an
// inline <script type="module">, where an export declaration has nowhere to go.
window.__setLabel = setLabel;
window.__reapplyI18n = () => applyI18n(uiLanguage);

function initI18n() {
    try {
        getUiLanguageNative = Juce.getNativeFunction('getUiLanguage');
        setUiLanguageNative = Juce.getNativeFunction('setUiLanguage');
    } catch (e) {
        console.warn('Language preference not available, session-only:', e);
    }

    // Paint the default SYNCHRONOUSLY first. Never blank, never a flash.
    try { applyI18n('en'); } catch (e) { console.error('i18n init failed:', e); }

    if (getUiLanguageNative) {
        getUiLanguageNative()
            .then((code) => applyI18n(code))
            .catch((e) => console.warn('Could not read language preference:', e));
    }

    const sel = document.getElementById('lang-select');
    if (sel) sel.addEventListener('change', (e) => {
        applyI18n(e.target.value);
        if (setUiLanguageNative) setUiLanguageNative(uiLanguage).catch(() => {});
    });
}

// ── Voice roster — row order MUST match BeatmakerIDs kVoicePrefix / kGmNotes ──
// `name` is the v1.0.3 English face, kept as the no-i18n fallback and as the
// {voice} token's last resort; `key` is what the six one-line writers below
// actually use. VOICE_NAME_WRITERS exists because check-i18n assertion 13
// requires every setLabel key to be a plain string literal and assertion 15
// counts only literal keys as references — VOICES[v].key is neither, so a
// key-driven call would fail one gate and report all six keys DEAD to the other.
// `ink` (v1.4.0) is `hue` at brightness 0.7, the strip-name colour the CSS used
// to reach through `filter: brightness(0.7)`. Same pixels; 5.13-7.74 on the strip.
const VOICES = [
  { prefix: "kick",      name: "Kick",       key: "label.voiceKick",      note: 36, hue: "#c0532b", ink: "#863a1e" },
  { prefix: "snare",     name: "Snare",      key: "label.voiceSnare",     note: 38, hue: "#b5862e", ink: "#7f5e20" },
  { prefix: "clap",      name: "Clap",       key: "label.voiceClap",      note: 39, hue: "#9a6b3f", ink: "#6c4b2c" },
  { prefix: "closedHat", name: "Closed Hat", key: "label.voiceClosedHat", note: 42, hue: "#5f9e57", ink: "#436f3d" },
  { prefix: "openHat",   name: "Open Hat",   key: "label.voiceOpenHat",   note: 46, hue: "#3f8e93", ink: "#2c6367" },
  { prefix: "tom",       name: "Tom",        key: "label.voiceTom",       note: 45, hue: "#7a5ba6", ink: "#554074" },
];
const VOICE_NAME_WRITERS = {
  kick:      (el) => setLabel(el, "label.voiceKick"),
  snare:     (el) => setLabel(el, "label.voiceSnare"),
  clap:      (el) => setLabel(el, "label.voiceClap"),
  closedHat: (el) => setLabel(el, "label.voiceClosedHat"),
  openHat:   (el) => setLabel(el, "label.voiceOpenHat"),
  tom:       (el) => setLabel(el, "label.voiceTom"),
};
// The four repeating knob captions and the two toggle faces, keyed ONCE each and
// applied to all six strips — not six copies of one key.
const VOICE_KNOB_WRITERS = {
  Tune:  (el) => setLabel(el, "label.knobTune"),
  Decay: (el) => setLabel(el, "label.knobDecay"),
  Tone:  (el) => setLabel(el, "label.knobTone"),
  Level: (el) => setLabel(el, "label.knobLevel"),
};
const VOICE_TOGGLE_WRITERS = {
  Mute: (el) => setLabel(el, "label.mute"),
  Solo: (el) => setLabel(el, "label.solo"),
};
// The accessible-name key each generated knob carries. A TABLE, not
// `"voice" + suffix`: check-i18n assertion 15 reads a dataset.i18nAria
// assignment with a plain string literal on the right as a key REFERENCE, and
// the concatenated form handed it the prefix `voice` as if that were the key —
// a dangling reference to a key that does not exist and never could.
const VOICE_KNOB_ARIA = {
  Tune:  "voiceTune",
  Decay: "voiceDecay",
  Tone:  "voiceTone",
  Level: "voiceLevel",
};
const NUM_VOICES = VOICES.length;   // 6
const MAX_STEPS = 32;

// Velocity quick-states (the "click-again-to-accent, generalised to velocity").
const VEL_GHOST = 40, VEL_NORMAL = 100, VEL_ACCENT = 127;
function nextVelocity(v) {
  if (v === 0)   return VEL_NORMAL;   // off    → normal
  if (v <= 55)   return 0;            // ghost  → off
  if (v <= 112)  return VEL_ACCENT;   // normal → accent
  return VEL_GHOST;                   // accent → ghost
}
function velTier(v) { return v === 0 ? "off" : v <= 55 ? "ghost" : v <= 112 ? "normal" : "accent"; }
// Velocity glyphs, and the per-tier accessible-name key. Both are LOOKUP TABLES
// rather than the v1.0.3 chained ternary in the textContent assignment itself:
// the extractor collects every string literal on the right-hand side of a
// textContent write, including a comparison operand, so `tier === "accent"`
// there reported "accent" and "ghost" as raw English prose writes and failed
// check-i18n assertion 12 over two words the page never renders.
const VEL_MARK = { off: "", ghost: "·", normal: "", accent: "▲" };
const VEL_ARIA_KEY = {
  off:    "aria.cellOff",
  ghost:  "aria.cellGhost",
  normal: "aria.cellNormal",
  accent: "aria.cellAccent",
};

// ── Parameter inventory (must match OSimpleBeatmaker::ParamIDs exactly) ──────
const GLOBAL_SLIDERS = ["humanize", "quantizeStrength", "tempo", "outputLevel"];
const VOICE_SLIDER_SUFFIX = ["Tune", "Decay", "Tone", "Level"];
const VOICE_TOGGLE_SUFFIX = ["Mute", "Solo"];
const SLIDER_IDS = [
  ...GLOBAL_SLIDERS,
  ...VOICES.flatMap((v) => VOICE_SLIDER_SUFFIX.map((s) => v.prefix + s)),
];
const COMBO_IDS = ["patternLength"];
const TOGGLE_IDS = VOICES.flatMap((v) => VOICE_TOGGLE_SUFFIX.map((s) => v.prefix + s));

// ── Display formatters (receive the *scaled* param value) ────────────────────
const fmtPct = (v) => `${Math.round(v * 100)}%`;          // 0–1 → 0–100%
const fmtBpm = (v) => `${Math.round(v)} BPM`;
const fmtDb = (v) => (v <= -59.95 ? "−∞ dB" : `${v.toFixed(1)} dB`);
const fmtSt = (v) => `${v >= 0 ? "+" : "−"}${Math.abs(v).toFixed(1)} st`;
const FORMAT = {
  humanize: fmtPct, quantizeStrength: fmtPct, tempo: fmtBpm, outputLevel: fmtDb,
};
function voiceFmt(suffix) {
  if (suffix === "Tune") return fmtSt;
  if (suffix === "Level") return fmtDb;
  return fmtPct;   // Decay, Tone
}

// ── Double-click value entry + Alt/Option-click reset (v1.4.2) ─────────────
// Ported from O-Prism (index.html: scaledToNorm, attachValueEntry, the value-
// entry parsers). Double-click a dial — or its readout — to type a value;
// Alt/Option-click resets it to its default. Both write inside ONE
// sliderDragStarted / sliderDragEnded gesture so hosts record a single edit.
//
// One difference from Prism: this file's formatters take the SCALED value
// (NormalisableRange::convertFrom0to1 output), not the normalised one, so the
// editor re-renders through state.getScaledValue().

// The Alt-click reset reads `paramDefaults` (below, filled at boot from the
// getParameterDefaults native fn) — never a hand-copied JS table, never 0.5.

// Scaled (C++ units) -> normalised [0,1], from the LIVE start/end/skew the
// slider relay pushes up from C++. Clamps BEFORE the pow(): a value below
// `start` would give a negative base and a fractional skew turns that into NaN.
function scaledToNorm(v, props) {
  const start = props.start, end = props.end;
  const skew = props.skew > 0 ? props.skew : 1;
  if (!(end > start)) return 0;
  const t = Math.min(1, Math.max(0, (v - start) / (end - start)));
  return skew === 1 ? t : Math.pow(t, skew);
}

// ── Parsers: typed text -> SCALED value (C++ units), or null to reject ──────
// Called as parse(text, currentText, props). "-inf" / "inf" / "off" mean the
// range start (the readout's floor).
const numOf = (t) => {
  // U+2212 (the typographic minus some readouts print) reads as "-".
  const m = String(t).replace(/\u2212/g, "-").match(/-?\d*\.?\d+/);
  if (!m) return null;
  const v = parseFloat(m[0]);
  return isFinite(v) ? v : null;
};
const isFloorWord = (t) => /inf|off|∞/i.test(String(t));
// Display value already IS the scaled value (dB, Hz without k, plain numbers).
const parseDirect = (t, cur, props) => (isFloorWord(t) ? props.start : numOf(t));
// Display is the scaled value x100 (percent readouts on 0..1 / -1..1 params).
const parsePercent = (t, cur, props) => {
  if (isFloorWord(t)) return props.start;
  const v = numOf(t);
  return v === null ? null : v / 100;
};
// Hz readouts. A bare number is always Hz; "k" multiplies by 1000.
const parseFreq = (t, cur, props) => {
  if (isFloorWord(t)) return props.start;
  const v = numOf(t);
  if (v === null) return null;
  return /k/i.test(String(t)) ? v * 1000 : v;
};
// Time readouts that flip between ms and s, on params scaled in SECONDS. An
// explicit unit wins; a bare number inherits the unit on screen, so re-typing
// what you see round-trips ("2" on "30 ms" is 2 ms, on "1.40 s" it is 2 s).
const parseSeconds = (t, cur, props) => {
  if (isFloorWord(t)) return props.start;
  const v = numOf(t);
  if (v === null) return null;
  const s = String(t);
  if (/ms/i.test(s)) return v / 1000;      // before /s/ — "ms" contains "s"
  if (/s/i.test(s)) return v;
  return /ms/i.test(String(cur || "")) ? v / 1000 : v;
};

// Opens an inline editor over a readout. formatFn(scaled) renders a value;
// formatFn.parse(text, currentText, props) converts typed text back to a SCALED
// value or null. Enter/blur commits, Esc cancels, unparseable input is dropped
// without writing, and untouched text is never written back (readouts round).
function attachValueEntry(valueEl, state, formatFn) {
  if (!valueEl || !state) return;
  if (typeof formatFn !== "function" || typeof formatFn.parse !== "function") return;
  if (valueEl.dataset.editing === "1") return;   // already open

  const currentText = valueEl.textContent;
  const prevPosition = valueEl.style.position;
  const prevColor = valueEl.style.color;
  // Read the ink BEFORE the readout goes transparent — `inherit` on the input
  // would otherwise resolve to invisible.
  const inkColor = getComputedStyle(valueEl).color;

  const input = document.createElement("input");
  input.type = "text";
  input.className = "knob-value-input";
  input.value = currentText;
  input.spellcheck = false;
  input.autocomplete = "off";
  input.style.color = inkColor;

  // The readout keeps its own text (transparent) so its box keeps its size; the
  // input is overlaid on it. Zero layout shift.
  valueEl.dataset.editing = "1";
  valueEl.style.position = "relative";
  valueEl.style.color = "transparent";
  valueEl.appendChild(input);
  input.focus();
  input.select();

  let closed = false;

  // Clicking away commits even where a dial's drag handler preventDefault()s
  // its mousedown: that suppresses the focus change that would blur this
  // field, so grabbing another dial used to leave it open with its readout
  // frozen. Capture phase on document, so it commits before any drag starts.
  const onOutsidePointer = (e) => { if (e.target !== input) input.blur(); };
  document.addEventListener("pointerdown", onOutsidePointer, true);

  const close = () => {
    if (closed) return;
    closed = true;
    document.removeEventListener("pointerdown", onOutsidePointer, true);
    delete valueEl.dataset.editing;
    input.remove();
    valueEl.style.position = prevPosition;
    valueEl.style.color = prevColor;
    // Re-render from live state: automation or a preset may have moved the
    // parameter while readout writes were suppressed.
    valueEl.textContent = formatFn(state.getScaledValue());
  };

  const commit = () => {
    if (closed) return;
    if (input.value === currentText) { close(); return; }
    const props = state.properties || {};
    const scaled = formatFn.parse(input.value, currentText, props);
    if (scaled !== null && isFinite(scaled)) {
      // setNormalisedValue() snaps to the interval and clamps internally.
      state.sliderDragStarted();
      state.setNormalisedValue(scaledToNorm(scaled, props));
      state.sliderDragEnded();
    }
    close();
  };

  input.addEventListener("keydown", (e) => {
    // Keep digits away from the pad/transport keys and every other global handler.
    e.stopPropagation();
    if (e.key === "Enter") { e.preventDefault(); commit(); }
    else if (e.key === "Escape") { e.preventDefault(); close(); }
  });
  input.addEventListener("blur", commit);
  // Never start a knob drag (or anything else) from inside the field.
  for (const type of ["pointerdown", "mousedown", "dblclick", "wheel", "keyup"])
    input.addEventListener(type, (e) => e.stopPropagation());
}

// Each formatter's inverse (see attachValueEntry above). One .parse per shared
// formatter covers the global knobs and the 24 generated voice-strip knobs.
fmtPct.parse = parsePercent;            // humanize/quantize/decay/tone: 0..1, reads %
fmtBpm.parse = parseDirect;             // tempo 40..240 BPM
fmtDb.parse = parseDirect;              // levels -60..0 dB ("-inf" / "−∞" = floor)
fmtSt.parse = parseDirect;              // voice tune -12..12 st (reads U+2212 minus)

// ── Tooltip copy ────────────────────────────────────────────────────────────
// It lives in js/i18n.js now, in BOTH languages, and applyI18n writes it onto
// each anchor as data-tip-title + data-tip. Through v1.0.3 a TIPS object here
// held [title, bodyHtml] pairs keyed by the anchor's OWN data-tip attribute —
// which canon v2 overwrites with the tip BODY, so the key and the copy would
// have fought over one attribute, and check-i18n assertion 3 requires index.html
// to carry zero data-tip literals. The six parameter cells in the markup and the
// 24 generated ones carry a data-param attribute from v1.1.0; the three panels
// and the lesson row carry an id; the twelve mute/solo buttons already had one;
// the six lesson chips are addressed by the data-preset they already carried.

// ── Knob geometry (relative vertical drag, matches the simple family) ────────
const KNOB_MIN_DEG = -135, KNOB_MAX_DEG = 135, DRAG_TRAVEL_PX = 220;
const sliderState = {};   // id -> Juce SliderState
const comboState = {};    // id -> Juce ComboBoxState
const toggleState = {};   // id -> Juce ToggleState
let paramDefaults = null; // id -> normalised default (getParameterDefaults native fn)
function normToDeg(n) { return KNOB_MIN_DEG + n * (KNOB_MAX_DEG - KNOB_MIN_DEG); }

function fmtFor(id) {
  if (FORMAT[id]) return FORMAT[id];
  for (const v of VOICES)
    for (const s of VOICE_SLIDER_SUFFIX)
      if (id === v.prefix + s) return voiceFmt(s);
  return (x) => x.toFixed(2);
}

function updateKnobVisual(id) {
  const st = sliderState[id];
  if (!st) return;
  const norm = st.getNormalisedValue();
  const knob = document.getElementById(`knob-${id}`);
  const valText = fmtFor(id)(st.getScaledValue());
  if (knob) {
    // v1.6.1 fluted dial, A-lift: only .fluted-dial-pointer turns; it inherits --fd-rot.
    knob.style.setProperty("--fd-rot", `${normToDeg(norm)}deg`);
    knob.setAttribute("aria-valuenow", norm.toFixed(3));
    knob.setAttribute("aria-valuetext", valText);
  }
  const valEl = document.getElementById(`val-${id}`);
  // Skip while the value-entry field is open: it lives inside this readout and
  // a textContent write would wipe it. close() re-renders from live state.
  if (valEl && valEl.dataset.editing !== "1") valEl.textContent = valText;
}

function nudge(st, delta, id) {
  const n = Math.max(0, Math.min(1, st.getNormalisedValue() + delta));
  st.sliderDragStarted(); st.setNormalisedValue(n); st.sliderDragEnded();
  updateKnobVisual(id);
}

function bindKnob(id) {
  const st = Juce.getSliderState(id);
  sliderState[id] = st;
  st.valueChangedEvent.addListener(() => updateKnobVisual(id));
  st.propertiesChangedEvent.addListener(() => updateKnobVisual(id));
  updateKnobVisual(id);

  const knob = document.getElementById(`knob-${id}`);
  if (!knob) { console.error(`Missing knob element: knob-${id}`); return; }
  knob.setAttribute("tabindex", "0");
  knob.setAttribute("role", "slider");
  knob.setAttribute("aria-valuemin", "0");
  knob.setAttribute("aria-valuemax", "1");
  // v1.0.3 named the knob by copying its caption's textContent HERE, once, at
  // bind time — which runs before initI18n(), so the accessible name was the
  // English fallback forever and never followed a language switch. The name now
  // comes from data-i18n-aria (in the markup for the five global knobs, set by
  // buildVoiceStrips for the 24 generated ones) and is rewritten by every sweep.
  knob.addEventListener("keydown", (e) => {
    let d = 0;
    if (e.key === "ArrowUp" || e.key === "ArrowRight") d = 0.02;
    else if (e.key === "ArrowDown" || e.key === "ArrowLeft") d = -0.02;
    else return;
    nudge(st, d, id); e.preventDefault();
  });

  let dragging = false, startY = 0, startNorm = 0;
  const onMove = (e) => {
    if (!dragging) return;
    let n = startNorm + (startY - e.clientY) / DRAG_TRAVEL_PX;
    n = Math.max(0, Math.min(1, n));
    st.setNormalisedValue(n); updateKnobVisual(id); e.preventDefault();
  };
  // pointercancel (pen/touch, OS gesture interruption) must also end the drag,
  // or the host automation gesture (sliderDragStarted) is left open.
  const onUp = () => {
    if (!dragging) return;
    dragging = false; st.sliderDragEnded();
    window.removeEventListener("pointermove", onMove);
    window.removeEventListener("pointerup", onUp);
    window.removeEventListener("pointercancel", onUp);
  };
  knob.addEventListener("pointerdown", (e) => {
    dragging = true; startY = e.clientY; startNorm = st.getNormalisedValue();
    st.sliderDragStarted();
    try { knob.setPointerCapture(e.pointerId); } catch (_) { /* mouse w/o capture support */ }
    window.addEventListener("pointermove", onMove);
    window.addEventListener("pointerup", onUp);
    window.addEventListener("pointercancel", onUp);
    e.preventDefault();
  });
  knob.addEventListener("wheel", (e) => { nudge(st, e.deltaY < 0 ? 0.02 : -0.02, id); e.preventDefault(); }, { passive: false });

  // Alt/Option-click resets to the C++ default (v1.4.2 — this was double-click).
  // Bound on the CAPTURE phase of the knob's cell — an ancestor of the
  // pointerdown drag target — so it runs first and cancels the drag outright.
  // Same event type as the drag (pointerdown): a capture mousedown never fires
  // after a preventDefault()ed pointerdown. Gesture pair kept from the old reset.
  const cell = knob.closest(".knob-cell") || knob.parentElement || knob;
  cell.addEventListener("pointerdown", (e) => {
    if (!e.altKey) return;
    if (e.target && e.target.closest && e.target.closest(".knob-value-input")) return;
    e.preventDefault();
    e.stopPropagation();
    const d = paramDefaults ? paramDefaults[id] : undefined;
    if (typeof d !== "number" || !isFinite(d)) return;
    st.sliderDragStarted(); st.setNormalisedValue(d); st.sliderDragEnded();
    updateKnobVisual(id);
  }, true);

  // Double-click — on the dial or its readout — opens inline value entry. It
  // never writes the parameter itself; reset lives on Alt/Option-click above.
  const valEl = document.getElementById(`val-${id}`);
  const fmt = fmtFor(id);
  knob.addEventListener("dblclick", (e) => {
    if (e.altKey) return;
    e.preventDefault();
    attachValueEntry(valEl, st, fmt);
  });
  if (valEl) valEl.addEventListener("dblclick", (e) => {
    if (e.altKey) return;
    e.preventDefault();
    attachValueEntry(valEl, st, fmt);
  });
}

// ── Pattern-length selector (also re-renders grid columns) ───────────────────
let patternLen = 16;
function bindCombo(id) {
  const st = Juce.getComboBoxState(id);
  comboState[id] = st;
  const sel = document.getElementById(`combo-${id}`);
  if (!sel) { console.error(`Missing combo element: combo-${id}`); return; }
  const buildOptions = () => {
    const choices = (st.properties && st.properties.choices) || [];
    if (choices.length === 0) return false;
    if (sel.options.length === choices.length) return true;
    sel.textContent = "";
    choices.forEach((c, i) => { const o = document.createElement("option"); o.value = String(i); o.textContent = c; sel.appendChild(o); });
    return true;
  };
  const refresh = () => {
    buildOptions();
    const idx = st.getChoiceIndex();
    if (idx >= 0 && idx < sel.options.length) sel.selectedIndex = idx;
    const lens = [8, 16, 32];
    patternLen = lens[idx] || 16;
    const lenEl = document.getElementById("readLength");
    if (lenEl) lenEl.textContent = String(patternLen);
    renderGridColumns();
  };
  st.propertiesChangedEvent.addListener(refresh);
  st.valueChangedEvent.addListener(refresh);
  refresh();
  sel.addEventListener("change", () => st.setChoiceIndex(sel.selectedIndex));
}

// ── Toggle (mute / solo) binding ─────────────────────────────────────────────
function bindToggle(id) {
  const st = Juce.getToggleState(id);
  toggleState[id] = st;
  const el = document.getElementById(`toggle-${id}`);
  if (!el) { console.error(`Missing toggle element: toggle-${id}`); return; }
  const refresh = () => {
    const on = st.getValue();
    el.classList.toggle("active", on);
    el.setAttribute("aria-pressed", on ? "true" : "false");
  };
  st.valueChangedEvent.addListener(refresh);
  refresh();
  el.addEventListener("click", () => { st.setValue(!st.getValue()); refresh(); });
}

// ── Step grid ────────────────────────────────────────────────────────────────
// Full 6×32 mirror; only the active patternLen columns are rendered.
const gridState = Array.from({ length: NUM_VOICES }, () => new Array(MAX_STEPS).fill(0));
let setStepFn = null;
const cellEls = Array.from({ length: NUM_VOICES }, () => new Array(MAX_STEPS).fill(null));

function paintCell(v, s) {
  const el = cellEls[v][s];
  if (!el) return;
  const vel = gridState[v][s];
  const tier = velTier(vel);
  el.classList.toggle("on", vel > 0);
  el.classList.remove("vel-ghost", "vel-normal", "vel-accent");
  if (vel > 0) el.classList.add(`vel-${tier}`);
  const fill = el.querySelector(".cell-fill");
  if (fill) fill.style.height = vel > 0 ? `${Math.max(20, Math.round((vel / 127) * 100))}%` : "0%";
  const mark = el.querySelector(".cell-mark");
  if (mark) mark.textContent = VEL_MARK[tier] || "";
  // a11y: announce the cell's voice, step and current velocity state, in the
  // current language. NOT a [data-i18n] element and not a setLabel call: there
  // are 96 to 192 of these and every one has a different name, so it is composed
  // per cell through trLabel() with vars. {voice} is itself a LABELS key and
  // resolves to the localized voice name; {step} and {vel} are numbers and
  // substitute verbatim (D-03). No prose literal appears in this call — the four
  // sentence shapes are in the table, which is what keeps assertion 12 green.
  el.setAttribute("aria-pressed", vel > 0 ? "true" : "false");
  el.setAttribute("aria-label", trLabel(VEL_ARIA_KEY[tier], uiLanguage,
                                        { voice: VOICES[v].key, step: s + 1, vel }));
}

// The cells are repainted on edit, not on a language change, so the sweep never
// reaches their accessible names. One equality check per animation frame does:
// it covers the selector, the asynchronous boot-time pull from C++ and any
// future caller, because it watches the RESULT rather than a particular path.
let lastAriaLang = null;
function refreshGridAria() {
  if (lastAriaLang === uiLanguage) return;
  lastAriaLang = uiLanguage;
  paintSlots();
  for (let v = 0; v < NUM_VOICES; v++)
    for (let s = 0; s < patternLen; s++) paintCell(v, s);
}

function applyStep(v, s, vel) {
  gridState[v][s] = vel;
  lastLocalEditTime = performance.now();   // guard the 4 Hz poll (see refreshGridFromBackend)
  paintCell(v, s);
  if (setStepFn) setStepFn(v, s, vel);   // push to C++ atomics
}

function renderGridColumns() {
  const rows = document.getElementById("gridRows");
  if (!rows) return;
  rows.textContent = "";
  lastPhaseCol = -1;   // cells rebuilt — force the playhead class to re-apply
  for (let v = 0; v < NUM_VOICES; v++) {
    cellEls[v].fill(null);
    const row = document.createElement("div");
    row.className = "grid-row";
    row.style.setProperty("--voice-hue", VOICES[v].hue);

    const label = document.createElement("div");
    label.className = "row-label";
    const labelName = document.createElement("span");
    VOICE_NAME_WRITERS[VOICES[v].prefix](labelName);
    const labelNote = document.createElement("span");
    labelNote.className = "row-note";
    labelNote.textContent = String(VOICES[v].note);   // a number: never translated
    label.appendChild(labelName);
    label.appendChild(labelNote);
    row.appendChild(label);

    const cells = document.createElement("div");
    cells.className = "row-cells";
    cells.style.gridTemplateColumns = `repeat(${patternLen}, 1fr)`;
    for (let s = 0; s < patternLen; s++) {
      const cell = document.createElement("div");
      cell.className = "cell" + (s % 4 === 0 ? " beat-start" : "");
      cell.dataset.voice = String(v);
      cell.dataset.step = String(s);
      cell.setAttribute("tabindex", "0");
      cell.setAttribute("role", "button");
      // createElement, not innerHTML: the copy on this page is table-sourced now
      // and localized copy must never reach a markup path (check-i18n assertion
      // 9 forbids an angle bracket in an i18n.js literal for the same reason).
      const fillEl = document.createElement("div");
      fillEl.className = "cell-fill";
      const markEl = document.createElement("div");
      markEl.className = "cell-mark";
      cell.appendChild(fillEl);
      cell.appendChild(markEl);
      cell.addEventListener("click", (e) => { e.preventDefault(); applyStep(v, s, nextVelocity(gridState[v][s])); });
      cell.addEventListener("contextmenu", (e) => { e.preventDefault(); applyStep(v, s, 0); });
      // keyboard: Enter/Space cycles velocity, Delete/Backspace clears the cell
      cell.addEventListener("keydown", (e) => {
        if (e.key === "Enter" || e.key === " ") { e.preventDefault(); applyStep(v, s, nextVelocity(gridState[v][s])); }
        else if (e.key === "Delete" || e.key === "Backspace") { e.preventDefault(); applyStep(v, s, 0); }
      });
      cells.appendChild(cell);
      cellEls[v][s] = cell;
      paintCell(v, s);
    }
    row.appendChild(cells);
    rows.appendChild(row);
  }
}

// Pull the authoritative grid from C++ (boot + after any host state restore).
let getGridFn = null, clearGridFn = null, gridPollBusy = false;
let applyPresetFn = null;
let lastLocalEditTime = -1;
const LOCAL_EDIT_HOLDOFF_MS = 300;   // a poll snapshot older than an in-flight click must not win

// Clear every cell (UI + C++ atomics) via the clearGrid native fn.
function clearAllSteps() {
  for (let v = 0; v < NUM_VOICES; v++)
    for (let s = 0; s < MAX_STEPS; s++) { gridState[v][s] = 0; if (s < patternLen) paintCell(v, s); }
  lastLocalEditTime = performance.now();
  if (clearGridFn) clearGridFn();
  else if (setStepFn) for (let v = 0; v < NUM_VOICES; v++) for (let s = 0; s < MAX_STEPS; s++) setStepFn(v, s, 0);
}
// `force` bypasses the local-edit holdoff (boot, preset load — authoritative pulls).
async function refreshGridFromBackend(force = false) {
  if (!getGridFn || gridPollBusy) return;
  const editedRecently = () =>
    !force && lastLocalEditTime >= 0 && performance.now() - lastLocalEditTime < LOCAL_EDIT_HOLDOFF_MS;
  if (editedRecently()) return;   // a cell click may still be in flight to C++
  gridPollBusy = true;
  try {
    const flat = await getGridFn();   // length 6*32, row-major
    // Re-check after the await: a click during the round-trip means this
    // snapshot is stale for that cell — drop it, the next poll is ≤250 ms away.
    if (!editedRecently() && Array.isArray(flat) && flat.length >= NUM_VOICES * MAX_STEPS) {
      for (let v = 0; v < NUM_VOICES; v++)
        for (let s = 0; s < MAX_STEPS; s++) {
          const vel = flat[v * MAX_STEPS + s] | 0;
          if (vel !== gridState[v][s]) { gridState[v][s] = vel; if (s < patternLen) paintCell(v, s); }
        }
    }
  } catch (e) { /* backend not ready */ }
  gridPollBusy = false;
}

// ── Timing / groove lane ─────────────────────────────────────────────────────
function makeCanvas(id) {
  const canvas = document.getElementById(id);
  if (!canvas) { console.error(`Missing canvas: ${id}`); return null; }
  const ctx = canvas.getContext("2d");
  const resize = () => {
    const dpr = window.devicePixelRatio || 1;
    canvas.width = Math.max(1, Math.round(canvas.clientWidth * dpr));
    canvas.height = Math.max(1, Math.round(canvas.clientHeight * dpr));
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  };
  resize();
  return { canvas, ctx, resize };
}

let lane = null;
let sampleRate = 44100, currentBpm = 120;
let playheadPhase = 0;
let seqRunning = false;              // v1.5.0: host playing or Preview on (frame.run)
const laneHits = [];                 // { v, step, dSteps, vel, src, life }
const LANE_LIFE = 95;                // frames a dot persists (~1.6 s @ 60 Hz)

function samplesPer16th() { return (60 / Math.max(1, currentBpm)) * sampleRate * 0.25; }

function pushLaneHit(h) {
  const sp16 = samplesPer16th();
  const dSteps = sp16 > 0 ? h.d / sp16 : 0;     // Δt as a fraction of a 16th step
  laneHits.push({ v: h.v, step: h.step, dSteps, vel: h.vel, src: h.src, life: LANE_LIFE });
  if (laneHits.length > 256) laneHits.splice(0, laneHits.length - 256);
}

function drawLane() {
  if (!lane) return;
  const { canvas, ctx } = lane;
  const w = canvas.clientWidth, h = canvas.clientHeight;
  ctx.clearRect(0, 0, w, h);
  if (patternLen <= 0) return;
  const stepW = w / patternLen;
  const bandH = h / NUM_VOICES;
  const xNominal = (k) => (k + 0.5) * stepW;

  // nominal grid lines (every step; heavier on beat starts)
  for (let k = 0; k < patternLen; k++) {
    const x = xNominal(k);
    ctx.strokeStyle = k % 4 === 0 ? "rgba(92,64,51,0.4)" : "rgba(139,115,85,0.18)";
    ctx.lineWidth = k % 4 === 0 ? 1.5 : 1;
    ctx.beginPath(); ctx.moveTo(x, 0); ctx.lineTo(x, h); ctx.stroke();
  }
  // faint voice-band separators
  ctx.strokeStyle = "rgba(139,115,85,0.12)";
  ctx.lineWidth = 1;
  for (let v = 1; v < NUM_VOICES; v++) { const y = v * bandH; ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(w, y); ctx.stroke(); }

  // playhead sweep (only while the sequencer runs)
  if (seqRunning) {
    const xph = ((playheadPhase % patternLen + patternLen) % patternLen + 0.5) * stepW;
    ctx.strokeStyle = "rgba(232,176,74,0.85)";
    ctx.lineWidth = 2;
    ctx.beginPath(); ctx.moveTo(xph, 0); ctx.lineTo(xph, h); ctx.stroke();
  }

  // hits — connector from grid line to actual position, dot at actual
  for (const hit of laneHits) {
    const a = Math.max(0, hit.life / LANE_LIFE);
    const yc = (hit.v + 0.5) * bandH;
    const k = hit.step < 0 ? Math.round(((playheadPhase % patternLen) + patternLen) % patternLen) : hit.step;
    const xn = xNominal(k);
    const xa = xn + hit.dSteps * stepW;
    const hue = VOICES[hit.v] ? VOICES[hit.v].hue : "#6b8e4e";
    // connector
    ctx.strokeStyle = `rgba(92,64,51,${0.3 * a})`;
    ctx.lineWidth = 1;
    ctx.beginPath(); ctx.moveTo(xn, yc); ctx.lineTo(xa, yc); ctx.stroke();
    // dot (radius scales with velocity)
    const r = 2.5 + (hit.vel / 127) * 4;
    ctx.globalAlpha = a;
    ctx.fillStyle = hue;
    ctx.beginPath(); ctx.arc(xa, yc, r, 0, Math.PI * 2); ctx.fill();
    if (hit.src === 1) { ctx.strokeStyle = "rgba(255,248,220,0.9)"; ctx.lineWidth = 1.2; ctx.stroke(); }
    ctx.globalAlpha = 1;
  }
}

function ageLaneHits() {
  for (let i = laneHits.length - 1; i >= 0; i--) { if (--laneHits[i].life <= 0) laneHits.splice(i, 1); }
}

// ── Live MIDI readout ────────────────────────────────────────────────────────
const NOTE_NAMES = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"];
function noteName(n) { return `${NOTE_NAMES[n % 12]}${Math.floor(n / 12) - 1}`; }
let midiReadout = null;
function pushMidiRow(h) {
  if (!midiReadout) return;
  const voice = VOICES[h.v];
  const note = voice ? voice.note : 0;
  const row = document.createElement("div");
  row.className = "midi-row fresh";

  // Four localized fields, built with createElement + setLabel. Two calls behind
  // an if/else for the source tag rather than a ternary in the argument:
  // check-i18n assertion 13 rejects a conditional anywhere inside a setLabel
  // call, and it is right to — a reviewer cannot tell a message-selection
  // ternary from a plural one by reading it. The v1.0.3 "SEQ " padded itself to
  // MIDI's width with a trailing space inside the string; the width is a CSS
  // min-width now, so neither face carries invisible layout.
  const srcEl = document.createElement("span");
  if (h.src === 1) { srcEl.className = "src-midi"; setLabel(srcEl, "label.srcMidi"); }
  else             { srcEl.className = "src-seq";  setLabel(srcEl, "label.srcSeq"); }

  const noteEl = document.createElement("span");
  noteEl.className = "mr-note";
  setLabel(noteEl, "label.midiNote", { n: note });

  const nameEl = document.createElement("span");
  nameEl.className = "mr-voice";
  if (voice) VOICE_NAME_WRITERS[voice.prefix](nameEl);

  const velEl = document.createElement("span");
  velEl.className = "mr-vel";
  setLabel(velEl, "label.midiVel", { v: h.vel });

  row.appendChild(srcEl);
  row.appendChild(document.createTextNode(" "));
  row.appendChild(noteEl);
  row.appendChild(document.createTextNode(" "));
  row.appendChild(nameEl);
  row.appendChild(document.createTextNode(" "));
  row.appendChild(velEl);
  midiReadout.insertBefore(row, midiReadout.firstChild);   // newest at bottom (column-reverse)
  while (midiReadout.childElementCount > 40) midiReadout.removeChild(midiReadout.lastChild);
}

// ── The one C++→JS push: a per-frame snapshot from the editor Timer ──────────
function onFrame(frame) {
  if (!frame) return;
  if (typeof frame.bpm === "number" && frame.bpm > 0) {
    currentBpm = frame.bpm;
    const tEl = document.getElementById("readTempo");
    if (tEl) tEl.textContent = String(Math.round(currentBpm));
  }
  if (typeof frame.ph === "number") playheadPhase = frame.ph;
  seqRunning = !!frame.run;
  applyHostTempo(!!frame.hostTempo);
  applyPatternFrame(frame);
  // live SR (host can switch rates after boot; boot's getSampleRate is just a seed)
  if (typeof frame.sr === "number" && frame.sr > 0) sampleRate = frame.sr;

  // THE TRANSPORT STATE LINE IS COPY, NOT A VALUE MIRROR. There is no sync
  // parameter in this plugin's APVTS — frame.sync is host transport state pushed
  // from the editor Timer — so translating it cannot make the page and a host
  // automation lane disagree, which is the D-01 test that keeps O-simpleSubtractive's
  // and O-simplePhysicalModelSynth's diagram state lines in English. Two
  // literal-keyed setLabel calls behind an if/else, never a ternary in the
  // argument (assertion 13). The bullet is inside BOTH strings in BOTH
  // languages, so no writer ever has to re-attach the glyph.
  const tEl = document.getElementById("readTransport");
  if (tEl) {
    const synced = !!frame.sync;
    if (synced)          setLabel(tEl, "label.synced");
    else if (frame.prev) setLabel(tEl, "label.previewing");
    else                 setLabel(tEl, "label.stopped");
    tEl.classList.toggle("synced", synced);
  }

  const hits = frame.hits || [];
  for (const h of hits) {
    // h = { v, s, vel, src, d, n }
    const hit = { v: h.v | 0, step: (h.s === undefined ? -1 : h.s) | 0, vel: h.vel | 0, src: h.src | 0, d: h.d || 0 };
    pushLaneHit(hit);
    pushMidiRow(hit);
    if (hit.src === 0 && hit.step >= 0 && hit.step < patternLen) flashCell(hit.v, hit.step);
  }
}

let lastPhaseCol = -1;
function updatePlayheadColumn() {
  const col = seqRunning ? ((Math.floor(playheadPhase) % patternLen) + patternLen) % patternLen : -1;
  if (col === lastPhaseCol) return;
  for (let v = 0; v < NUM_VOICES; v++) {
    if (lastPhaseCol >= 0 && cellEls[v][lastPhaseCol]) cellEls[v][lastPhaseCol].classList.remove("playhead");
    if (col >= 0 && cellEls[v][col]) cellEls[v][col].classList.add("playhead");
  }
  lastPhaseCol = col;
}

const flashTimers = {};
function flashCell(v, s) {
  const el = cellEls[v][s];
  if (!el) return;
  el.classList.add("flash");
  const key = `${v}:${s}`;
  if (flashTimers[key]) clearTimeout(flashTimers[key]);
  flashTimers[key] = setTimeout(() => el.classList.remove("flash"), 110);
}

// ── Animation loop (drives the lane + playhead column at display rate) ───────
let gridPollAccum = 0;
function raf(ts) {
  ageLaneHits();
  drawLane();
  updatePlayheadColumn();
  refreshGridAria();
  // poll the authoritative grid ~4×/s so host preset/state restores show up
  gridPollAccum++;
  if (gridPollAccum >= 15) { gridPollAccum = 0; refreshGridFromBackend(); }
  requestAnimationFrame(raf);
}

// ── Host tempo on the Tempo knob (v1.5.0) ────────────────────────────────────
// A host that reports a tempo owns it, so the knob shows that tempo and takes no
// drag. Rewritten each frame because automation can repaint the knob at any time.
let hostTempoShown = false;
function applyHostTempo(on) {
  if (on) {
    const norm = Math.min(1, Math.max(0, (currentBpm - 40) / 200));   // the tempo range, 40..240
    const tempoKnob = document.getElementById("knob-tempo");   // v1.6.1: the index reads --fd-rot
    if (tempoKnob) tempoKnob.style.setProperty("--fd-rot", `${normToDeg(norm)}deg`);
    const valEl = document.getElementById("val-tempo");
    if (valEl && valEl.dataset.editing !== "1") valEl.textContent = fmtBpm(currentBpm);
  }
  if (on === hostTempoShown) return;
  hostTempoShown = on;
  const cell = document.querySelector('[data-param="tempo"]');
  if (cell) cell.classList.toggle("host-tempo", on);
  if (!on) updateKnobVisual("tempo");
}

// ── Preview + pattern slots (v1.5.0) ─────────────────────────────────────────
// C++ owns all of this state and reports it in the frame, so a MIDI switch and a
// click repaint through the same path.
const NUM_SLOTS = 12;
const SLOT_ARIA_KEY = ["aria.slotEmpty", "aria.slotFilled"];
const slotEls = [];
let slotStoring = false, setPreviewFn = null, storeSlotFn = null, loadSlotFn = null, clearSlotFn = null;
let previewOn = false, slotMask = 0, slotActive = -1, slotModified = false, lastPatternGen = -1;

function setSlotStoring(on) {
  slotStoring = on;
  const btn = document.getElementById("storeSlotBtn");
  if (btn) { btn.classList.toggle("armed", on); btn.setAttribute("aria-pressed", on ? "true" : "false"); }
  const row = document.getElementById("slotButtons");
  if (row) row.classList.toggle("storing", on);
}

function paintSlots() {
  slotEls.forEach((el, i) => {
    const filled = (slotMask & (1 << i)) !== 0;
    const active = i === slotActive;
    el.classList.toggle("filled", filled);
    el.classList.toggle("active", active);
    el.classList.toggle("modified", active && slotModified);
    el.setAttribute("aria-pressed", active ? "true" : "false");
    el.setAttribute("aria-label", trLabel(SLOT_ARIA_KEY[filled ? 1 : 0], uiLanguage, { note: i }));
  });
}

function applyPatternFrame(frame) {
  const btn = document.getElementById("previewBtn");
  const prev = !!frame.prev;
  if (btn) {
    btn.disabled = !!frame.sync;
    if (prev !== previewOn) {
      previewOn = prev;
      btn.classList.toggle("active", prev);
      btn.setAttribute("aria-pressed", prev ? "true" : "false");
      if (prev) setLabel(btn, "label.previewStop");
      else      setLabel(btn, "label.previewPlay");
    }
  }
  const mask = frame.slots | 0;
  const active = typeof frame.active === "number" ? frame.active : -1;
  const mod = !!frame.mod;
  if (mask !== slotMask || active !== slotActive || mod !== slotModified) {
    slotMask = mask; slotActive = active; slotModified = mod;
    paintSlots();
  }
  // A recall replaced the grid: repaint now, not at the next 4 Hz poll.
  const gen = frame.gen | 0;
  if (gen !== lastPatternGen) { lastPatternGen = gen; refreshGridFromBackend(true); }
}

function initPatternControls() {
  try {
    setPreviewFn = Juce.getNativeFunction("setPreview");
    storeSlotFn  = Juce.getNativeFunction("storeSlot");
    loadSlotFn   = Juce.getNativeFunction("loadSlot");
    clearSlotFn  = Juce.getNativeFunction("clearSlot");
  } catch (e) { console.error("pattern native fns unavailable", e); }

  const previewBtn = document.getElementById("previewBtn");
  if (previewBtn) previewBtn.addEventListener("click", () => { if (setPreviewFn) setPreviewFn(!previewOn); });
  const storeBtn = document.getElementById("storeSlotBtn");
  if (storeBtn) storeBtn.addEventListener("click", () => setSlotStoring(!slotStoring));

  const row = document.getElementById("slotButtons");
  if (!row) return;
  for (let i = 0; i < NUM_SLOTS; i++) {
    const el = document.createElement("button");
    el.type = "button";
    el.className = "slot-btn";
    const num = document.createElement("span");
    num.className = "slot-num";
    num.textContent = String(i);
    const name = document.createElement("span");
    name.className = "slot-name";
    name.textContent = noteName(i);
    el.appendChild(num);
    el.appendChild(name);
    el.addEventListener("click", () => {
      if (slotStoring) { if (storeSlotFn) storeSlotFn(i); setSlotStoring(false); }
      else if (loadSlotFn) loadSlotFn(i);
    });
    el.addEventListener("contextmenu", (e) => { e.preventDefault(); if (clearSlotFn) clearSlotFn(i); });
    el.addEventListener("keydown", (e) => {
      if ((e.key === "Delete" || e.key === "Backspace") && clearSlotFn) { e.preventDefault(); clearSlotFn(i); }
    });
    row.appendChild(el);
    slotEls.push(el);
  }
  paintSlots();
}

// ── Hover-help switch (v1.2.0) ──────────────────────────────────────────────
// The toggle O-simpleGrain carries, ported. It is a BROWSER-side preference
// under localStorage "osbm.tipsEnabled", not session state: this plugin has no
// tooltips bridge and never had one, and C++ state for it would be a new
// persistence surface rather than a settings-panel change. The tooltip engine
// below reads tipsEnabled at show time, so the switch takes effect on the next
// hover with nothing to rebind.
let tipsEnabled = true;                 // shipped default; localStorage wins at boot
let hideTooltip = () => {};             // published by the tooltip setup (used by the toggle)

function applyTipsEnabled(on) {
  tipsEnabled = !!on;
  if (!tipsEnabled) hideTooltip();

  const btn = document.getElementById("help-toggle");
  if (!btn) return;
  btn.setAttribute("aria-pressed", tipsEnabled ? "true" : "false");
  // Two calls behind an if/else, never a ternary in the setLabel argument:
  // check-i18n assertion 13 rejects a conditional anywhere inside the call, and
  // it is right to — a reviewer cannot tell a message-selection ternary from a
  // hand-inflection one.
  if (tipsEnabled) setLabel(btn, "ui.on");
  else             setLabel(btn, "ui.off");
}

function setupTipsToggle() {
  const btn = document.getElementById("help-toggle");
  if (!btn) { console.error("Missing help-toggle element"); return; }

  let stored = null;
  try { stored = localStorage.getItem("osbm.tipsEnabled"); } catch (e) { stored = null; }
  applyTipsEnabled(stored !== "false");

  btn.addEventListener("click", () => {
    applyTipsEnabled(!tipsEnabled);
    try { localStorage.setItem("osbm.tipsEnabled", String(tipsEnabled)); } catch (e) { /* private mode */ }
  });
}

// ── Tooltips ─────────────────────────────────────────────────────────────────
// Single floating #tooltip div. The copy is no longer looked up here: applyI18n
// has already written it onto each anchor as data-tip-title + data-tip, in the
// current language, and it rewrites both on every language change. This function
// only positions and shows what the anchor carries. Avoids native title= (slow,
// unstyled OS tooltips, and untranslated — contract §4; this page never carried
// one, and index.html still carries zero).
function initTooltips() {
  const tip = document.getElementById("tooltip");
  if (!tip) return;
  let active = null;

  // Built with createElement + textContent, not innerHTML. The tip text is
  // table-sourced and localized now rather than a fixed literal, and localized
  // copy must never reach a markup path. v1.0.3's tip bodies carried strong/em
  // tags; the words are unchanged and the tags are gone (check-i18n assertion 9
  // forbids an angle bracket in an i18n.js string literal).
  const show = (el, x, y) => {
    if (!tipsEnabled) return;
    const title = el.getAttribute("data-tip-title");
    const body = el.getAttribute("data-tip");
    if (!title && !body) return;
    tip.textContent = "";
    if (title) {
      const t = document.createElement("span");
      t.className = "tt-title";
      t.textContent = title;
      tip.appendChild(t);
    }
    if (body) tip.appendChild(document.createTextNode(body));
    tip.classList.add("show"); tip.setAttribute("aria-hidden", "false");
    position(x, y);
  };
  const position = (x, y) => {
    const r = tip.getBoundingClientRect();
    let nx = x + 14, ny = y + 16;
    if (nx + r.width > window.innerWidth - 8) nx = x - r.width - 14;
    if (ny + r.height > window.innerHeight - 8) ny = y - r.height - 14;
    tip.style.left = `${Math.max(6, nx)}px`; tip.style.top = `${Math.max(6, ny)}px`;
  };
  const hide = () => { active = null; tip.classList.remove("show"); tip.setAttribute("aria-hidden", "true"); };
  hideTooltip = hide;

  // DELEGATED on the document rather than attached per element. No anchor
  // carries data-tip until applyI18n has run, so the v1.0.3
  // querySelectorAll("[data-tip]") at setup time would bind NOTHING at all — and
  // 36 of the 55 anchors are built by buildVoiceStrips and do not exist when the
  // markup is parsed. Delegation has no ordering to get wrong.
  // pointerover/pointerout and focusin/focusout are used because — unlike
  // pointerenter/pointerleave and focus/blur — they bubble. closest() also gets
  // the nesting right for free: a knob cell sits INSIDE the panel anchor and a
  // lesson chip inside the lesson-row anchor, and the innermost wins with no
  // stopPropagation.
  const anchorOf = (t) => (t && t.closest ? t.closest("[data-tip]") : null);

  document.addEventListener("pointerover", (e) => {
    const el = anchorOf(e.target);
    if (!el || el === active) return;
    active = el;
    show(el, e.clientX, e.clientY);
  });
  document.addEventListener("pointermove", (e) => {
    if (active && anchorOf(e.target) === active) position(e.clientX, e.clientY);
  });
  document.addEventListener("pointerout", (e) => {
    if (!active) return;
    // Ignore a move between two descendants of the SAME anchor: pointerout fires
    // on every child boundary and would flicker the tip off and on.
    if (anchorOf(e.relatedTarget) === active) return;
    hide();
  });
  document.addEventListener("pointerdown", hide);

  document.addEventListener("focusin", (e) => {
    const el = anchorOf(e.target);
    if (!el) return;
    active = el;
    const r = el.getBoundingClientRect();
    show(el, r.left + r.width / 2, r.bottom);
  });
  document.addEventListener("focusout", hide);

  document.addEventListener("keydown", (e) => { if (e.key === "Escape") hide(); });
}

// ── Settings popover (v1.1.0) ───────────────────────────────────────────────
// The gear panel holding the language selector and, since v1.2.0, the
// hover-help switch (wired by setupTipsToggle above). All state lives in this
// closure, so nothing here can join a TDZ chain.
//
// Styled in this plugin's own aged-paper field-guide vocabulary in
// css/styles.css: the panel wears the .group plate's paper fill and brown rule,
// the gear wears the .tour-btn chip's border and paper fill rounded to a circle
// (and lights the same green when open), and the selector wears select.combo's
// border, radius and caret at panel scale. It is not a widget pasted in
// unchanged from another plugin.
function setupSettingsPopover() {
  const gearBtn = document.getElementById("gear-btn");
  const popover = document.getElementById("settings-popover");

  if (gearBtn === null || popover === null) {
    console.warn("Settings popover missing — language selector unavailable");
    return;
  }

  const setOpen = (open) => {
    popover.hidden = !open;
    gearBtn.setAttribute("aria-expanded", open ? "true" : "false");
    gearBtn.classList.toggle("open", open);
  };

  gearBtn.addEventListener("click", (e) => {
    e.stopPropagation();
    setOpen(popover.hidden);
  });

  // Dismiss on a press anywhere else, and on Escape. pointerdown rather than
  // click, so the panel is gone before a drag on a knob underneath it begins —
  // bindKnob calls preventDefault in its own pointerdown handler.
  document.addEventListener("pointerdown", (e) => {
    if (popover.hidden) return;
    if (popover.contains(e.target) || gearBtn.contains(e.target)) return;
    setOpen(false);
  });

  document.addEventListener("keydown", (e) => {
    if (e.key === "Escape" && !popover.hidden) {
      setOpen(false);
      gearBtn.focus();
    }
  });
}

// ── Preset tour (concept-isolating factory presets — FUNC-05) ────────────────
// DOM button order matches the C++ kBeatPresets[] index order (0 Straight … 5
// Quantize Demo), so the forEach index IS the preset index. applyPreset sets the
// timing-feel params host-notifying (knobs + length combo auto-update via their
// attachments); we only need to repaint the grid velocities afterwards.
function initPresetTour() {
  const caption = document.getElementById("tourCaption");
  document.querySelectorAll(".tour-btn").forEach((btn, index) => {
    btn.addEventListener("click", async () => {
      document.querySelectorAll(".tour-btn").forEach((b) => b.classList.remove("armed"));
      btn.classList.add("armed");
      if (applyPresetFn) {
        try { await applyPresetFn(index); } catch (e) { console.error("applyPreset failed", e); }
        await refreshGridFromBackend(true);   // authoritative pull — bypass the edit holdoff
      }
      // The NAME substitutes verbatim (D-02): it is the factory preset name the
      // chip carries and the one C++ knows. Hoisted to a const because
      // assertion 13 rejects a conditional ANYWHERE inside a setLabel call,
      // including inside the vars object.
      const presetName = btn.getAttribute("data-preset") || "";
      if (caption) setLabel(caption, "label.tourLoaded", { name: presetName });
    });
  });
}

// ── Per-voice strips (built here so IDs stay in lock-step) ────────────────────
// createElement throughout, not the v1.0.3 innerHTML template. Two reasons, and
// both are load-bearing: localized copy must never reach a markup path, and a
// template string carrying prose is reported by check-i18n assertion 12 as a raw
// English write that no I18N_EXEMPT entry can cover — an exemption lives in
// i18n.js, where assertion 9 forbids the angle bracket the template is made of.
//
// The four knob captions and the two toggle faces repeat identically down all
// six strips, so they are ONE key each applied six times by the writers above.
// The tip ANCHOR is data-param (the parameter ID) on the knob cell and the id
// bindToggle already needs on the buttons; TIP_BINDINGS names all 36 of them
// individually, because document.querySelector returns the FIRST match.
function buildVoiceStrips() {
  const host = document.getElementById("voiceStrips");
  if (!host) return;
  host.textContent = "";
  for (const v of VOICES) {
    const strip = document.createElement("div");
    strip.className = "voice-strip";
    strip.style.setProperty("--voice-hue", v.hue);
    strip.style.setProperty("--voice-ink", v.ink);

    const nameEl = document.createElement("div");
    nameEl.className = "vs-name";
    VOICE_NAME_WRITERS[v.prefix](nameEl);
    strip.appendChild(nameEl);

    const knobs = document.createElement("div");
    knobs.className = "vs-knobs";
    for (const suffix of VOICE_SLIDER_SUFFIX) {
      const id = v.prefix + suffix;

      const cell = document.createElement("div");
      cell.className = "knob-cell cell-sm";
      cell.dataset.param = id;

      const knob = document.createElement("div");
      knob.className = "knob knob-sm";
      knob.id = `knob-${id}`;
      // The accessible name reads the control's own tooltip title through
      // trLabel's I18N fallback — an accessible name IS the control's name. A
      // computed key is fine HERE (assertion 13 governs setLabel, and the four
      // tooltip keys are I18N entries, which assertion 15 does not dead-check).
      knob.dataset.i18nAria = VOICE_KNOB_ARIA[suffix];
      // v1.6.1 fluted dial, A-lift: the body (cap + pointer > index), then the printed scale cloned
      // from <template id="fd-scale-voice"> as the knob's last child. No innerHTML.
      const fdBody = document.createElement("div");
      fdBody.className = "fluted-dial";
      const fdCap = document.createElement("div");
      fdCap.className = "fluted-dial-cap";
      const fdPointer = document.createElement("div");
      fdPointer.className = "fluted-dial-pointer";
      const fdIndex = document.createElement("div");
      fdIndex.className = "fluted-dial-index";
      fdPointer.appendChild(fdIndex);
      fdBody.appendChild(fdCap);
      fdBody.appendChild(fdPointer);
      knob.appendChild(fdBody);
      knob.appendChild(document.getElementById("fd-scale-voice").content.firstElementChild.cloneNode(true));

      const cap = document.createElement("div");
      cap.className = "knob-label";
      VOICE_KNOB_WRITERS[suffix](cap);

      const val = document.createElement("div");
      val.className = "knob-value";
      val.id = `val-${id}`;
      val.textContent = "—";   // a readout placeholder, replaced on the first bind (D-03)

      cell.appendChild(knob);
      cell.appendChild(cap);
      cell.appendChild(val);
      knobs.appendChild(cell);
    }
    strip.appendChild(knobs);

    const toggles = document.createElement("div");
    toggles.className = "vs-toggles";
    for (const suffix of VOICE_TOGGLE_SUFFIX) {
      const btn = document.createElement("button");
      btn.className = `toggle-btn ${suffix.toLowerCase()}`;
      btn.id = `toggle-${v.prefix}${suffix}`;
      btn.type = "button";
      VOICE_TOGGLE_WRITERS[suffix](btn);
      toggles.appendChild(btn);
    }
    strip.appendChild(toggles);

    host.appendChild(strip);
  }
}

// ── Boot ─────────────────────────────────────────────────────────────────────
async function boot() {
  buildVoiceStrips();

  // native functions (must match PluginEditor withNativeFunction registrations)
  try { setStepFn = Juce.getNativeFunction("setStep"); } catch (e) { setStepFn = null; console.error("setStep native fn unavailable", e); }
  try { getGridFn = Juce.getNativeFunction("getGrid"); } catch (e) { getGridFn = null; }
  try { clearGridFn = Juce.getNativeFunction("clearGrid"); } catch (e) { clearGridFn = null; }
  try { applyPresetFn = Juce.getNativeFunction("applyPreset"); } catch (e) { applyPresetFn = null; console.error("applyPreset native fn unavailable", e); }
  try { sampleRate = await Juce.getNativeFunction("getSampleRate")(); } catch (e) { sampleRate = 44100; }
  try { paramDefaults = await Juce.getNativeFunction("getParameterDefaults")(); } catch (e) { paramDefaults = null; }

  // bind all params
  for (const id of SLIDER_IDS) bindKnob(id);
  for (const id of COMBO_IDS) bindCombo(id);   // sets patternLen + renders columns
  for (const id of TOGGLE_IDS) bindToggle(id);

  // grid (renderGridColumns already ran via bindCombo refresh; ensure + paint)
  if (!document.querySelector(".cell")) renderGridColumns();
  await refreshGridFromBackend(true);

  // canvases + visuals. Scale first (v1.4.0): makeCanvas sizes the backing store
  // from the canvas's layout box, which the zoom changes.
  applyUiScale();
  lane = makeCanvas("laneCanvas");
  midiReadout = document.getElementById("midiReadout");

  const clearBtn = document.getElementById("clearGridBtn");
  if (clearBtn) clearBtn.addEventListener("click", clearAllSteps);

  initTooltips();
  initPresetTour();
  initPatternControls();

  // The popover and the language sweep go here, EACH IN ITS OWN try/catch, and
  // AFTER buildVoiceStrips() and the grid render above — the sweep must see the
  // finished DOM or the 36 generated anchors get no tip and no accessible name
  // (batch I2 lesson 1.3). applyI18n is what writes data-tip onto every anchor;
  // initTooltips above reads that attribute, but delegation means the order
  // between the two is free. A translation-table typo must not be allowed to
  // take the 42 parameter bindings, the grid and the lane down with it — that is
  // the TDZ failure this repo has already paid for once.
  try { setupSettingsPopover(); } catch (e) { console.error("settings popover init failed:", e); }
  try { initI18n(); }             catch (e) { console.error("i18n init failed:", e); }
  try { setupTipsToggle(); }      catch (e) { console.error("tips toggle init failed:", e); }

  // C++ → JS per-frame push (playhead + drained hits + transport)
  if (window.__JUCE__ && window.__JUCE__.backend) {
    window.__JUCE__.backend.addEventListener("frame", onFrame);
  } else {
    console.error("window.__JUCE__.backend unavailable — playhead/lane/MIDI will not animate.");
  }

  // Scale BEFORE the lane re-measures, so its backing store is sized for the
  // frame's new layout box.
  window.addEventListener("resize", () => { applyUiScale(); if (lane) lane.resize(); });
  requestAnimationFrame(raf);
}

// ── UI scale (v1.4.0) ────────────────────────────────────────────────────────
// Below the 1060x900 design frame the page SCALES instead of only scrolling.
// Width already reflowed, but narrowing made the page taller (1041px of content
// at 1060 wide, 1283px at the 860 minimum), so a 13" laptop saw half of it below
// the fold. The frame is laid out at >= the design size and CSS-zoomed down to
// the window; at or above the design size nothing changes (no upscale — a wider
// window still means wider grid cells). Only .frame is zoomed: the tooltip is
// its sibling, positioned from unzoomed clientX/Y, and keeps its 12px face.
const DESIGN_W = 1060, DESIGN_H = 900;
function applyUiScale() {
  const frame = document.querySelector(".frame");
  if (!frame) return;
  const w = window.innerWidth, h = window.innerHeight;
  const z = Math.min(1, w / DESIGN_W, h / DESIGN_H);
  if (!(z > 0) || z >= 1) {
    frame.style.zoom = ""; frame.style.width = ""; frame.style.height = "";
    return;
  }
  frame.style.zoom = String(z);
  frame.style.width = `${w / z}px`;    // px lengths on a zoomed element are
  frame.style.height = `${h / z}px`;   // multiplied by z: this lands on w x h
}

if (document.readyState === "loading") document.addEventListener("DOMContentLoaded", boot);
else boot();
