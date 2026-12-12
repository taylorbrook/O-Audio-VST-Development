/*
   This file is part of O-AmbiComp, an Ouaricon Audio plugin.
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
// ═══════════════════════════════════════════════════════════════════════
// O-AmbiComp page controller (from mockup v1, Stage 3 plan P12).
//
//   js/meters.js   ballistics step and LED mapping (pure, importable under node)
//   js/curve.js    the compressor's static law (pure, importable under node)
//   js/i18n.js     label and tooltip table
//
// The ES MODULE NAMESPACE, not window.__JUCE__: the canon block below calls
// Juce.getNativeFunction(), which carries the promise contract.
// ═══════════════════════════════════════════════════════════════════════
import * as Juce from './juce/index.js';
import { LANGUAGES, I18N, LABELS, TIP_BINDINGS, tr } from './i18n.js';
import { stepBallistics, levelSegmentClass, reductionSegmentLit } from './meters.js';
import { gainReductionDb, outDb } from './curve.js';

// ── Module state (top block: everything init() and the binders touch) ──
const KNOB_IDS = [
  'threshold', 'ratio', 'attack_time', 'release_time', 'knee', 'output_gain', 'mix',
  'sc_hpf', 'sc_lpf', 'ceiling', 'limiter_release', 'lookahead',
];
const SELECT_IDS = ['detector_source', 'detector_mode', 'detector_order'];

// Units and decimals only. The number comes from getScaledValue(): the C++
// NormalisableRange is the only range, and no range is mirrored here.
// toFixed without a negative zero: a value a few 1e-7 under 0 (a float
// default on a stepped range) must read "0.0", never "-0.0".
const fix = (v, digits) => {
  const t = v.toFixed(digits);
  return /^-0(\.0+)?$/.test(t) ? t.slice(1) : t;
};
const fmtDb1    = (v) => fix(v, 1) + ' dB';
const fmtSigned = (v) => { const t = fix(v, 1); return (t.startsWith('-') ? '' : '+') + t + ' dB'; };
const fmtMs1    = (v) => fix(v, 1) + ' ms';
const fmtMs0    = (v) => fix(v, 0) + ' ms';
// Filter corners: one decimal below 10 Hz, whole hertz from there up. The
// parameter step is 0.1 Hz, so the first positions above Off read "0.1 Hz",
// "0.2 Hz"..., never "0 Hz" (which would look like Off while the filter runs).
// The whole-hertz face stops at 19999, so 19999.5...19999.9 Hz (low-pass
// still on) cannot read "20000 Hz", the value at which the engine has it off.
const SC_LPF_OFF_AT_HZ = 20000;       // Source/dsp/ScFilterBank.h: wantLpf = lpfHz > 0 && lpfHz < 20000.0f
const fmtHz     = (v) => (v < 9.95 ? fix(v, 1) : String(Math.min(Math.round(v), SC_LPF_OFF_AT_HZ - 1))) + ' Hz';
const FORMAT = {
  threshold:       fmtDb1,
  ratio:           (v) => fix(v, 1) + ':1',
  attack_time:     fmtMs1,
  release_time:    fmtMs0,
  knee:            fmtDb1,
  output_gain:     fmtSigned,
  mix:             (v) => fix(v, 0) + '%',
  sc_hpf:          fmtHz,
  sc_lpf:          fmtHz,
  ceiling:         fmtDb1,
  limiter_release: fmtMs0,
  lookahead:       fmtMs1,
};

// "Off" for the two sidechain filters, as the ENGINE reads them:
//   Source/dsp/ScFilterBank.h, setCorners():
//       wantHpf = hpfHz > 0
//       wantLpf = lpfHz > 0 && lpfHz < 20000
//   (Source/dsp/EngineParams.h says the same in words: sc_hpf "0 = off",
//   sc_lpf "0 or >= 20 kHz = off".)
// The parameter step is 0.1 Hz, so the page tests half a step either side:
// getScaledValue() is a double rebuilt from the normalised value and can sit
// a few 1e-6 off the float the engine compares.
const FILTER_HALF_STEP_HZ = 0.05;
const IS_OFF = {
  sc_hpf: (v) => v < FILTER_HALF_STEP_HZ,
  sc_lpf: (v) => v < FILTER_HALF_STEP_HZ || v >= SC_LPF_OFF_AT_HZ - FILTER_HALF_STEP_HZ,
};

const KNOB_MIN_DEG   = -135;   // normalised 0 (fluted-dial contract)
const KNOB_MAX_DEG   = 135;    // normalised 1
const DRAG_TRAVEL_PX = 200;    // vertical px for a full sweep
const FINE_DRAG_RATE = 0.25;   // Shift-drag
const NUDGE_STEP     = 0.02;   // wheel / arrow key, as a share of the travel
const WHEEL_GESTURE_MS = 250;

const TOOLTIP_MARGIN   = 8;
const TOOLTIP_DELAY_MS = 350;
const DELETE_ARM_MS    = 3000;   // how long the preset delete button stays armed

// Meter scales (plan P15). Display scales, not parameter ranges.
const LEVEL_MIN = -60, LEVEL_MAX = 6;
const COMP_GR_RANGE = 24, LIM_GR_RANGE = 12;
const METER_FLOOR_DB = -120;          // kMeterFloorDb: idle
const LEVEL_RELEASE_DB_PER_S = 20;
const GR_RELEASE_DB_PER_S = 12;
const HISTORY_SIZE = 300;             // 10 s at 30 Hz
const HISTORY_DT = 1 / 30;

// Canvas cannot read var(): these mirror the :root tokens.
const CANVAS_INK = {
  ink:        '#3C2F2F',
  inkSoft:    '#5C4033',
  cream:      '#FFF8DC',
  sage:       '#6B8E4E',
  leaf:       '#4E6839',
  leafText:   '#3F5530',          // the threshold caption: 4.5:1 with the envelope line under its backing
  leafFill:   'rgba(107, 142, 78, 0.18)',
  ochre:      '#A56A1C',
  ochreFill:  'rgba(185, 122, 43, 0.50)',
  madder:     '#8C3B2E',
  madderFill: 'rgba(140, 59, 46, 0.95)',   // 3:1 against the compressor fill it lies on
  paper:      (a) => `rgba(245, 230, 211, ${a})`,
  walnut:     (a) => `rgba(139, 115, 85, ${a})`,
  madderA:    (a) => `rgba(140, 59, 46, ${a})`,
};
const CANVAS_FONT = "'EB Garamond', 'Times New Roman', 'PingFang SC', 'Microsoft YaHei', serif";

const sliderState = {};        // id -> Juce SliderState
const toggleState = {};        // id -> Juce ToggleState
const comboState  = {};        // id -> Juce ComboBoxState
let paramDefaults = null;      // { id: engineering default } from getParamDefaults

let tooltipEl         = null;
let tooltipTimer      = null;
let tooltipTarget     = null;
let tooltipSuppressed = false;
let tipsEnabled       = true;

let presetManager     = null;   // PresetManager 1.1.1 (/modules/preset-manager.js)
let presetNameEl      = null;
let presetDropdownEl  = null;
let presetListEl      = null;
let deleteArmTimer    = null;
let deleteGateToken   = 0;      // discards a stale isFactoryPreset answer

let ambiStatus = null;         // { order, channels } from the ambiStatus event; null until it arrives

// Latest meter frame (dB) and what the columns currently show.
const meters = { levelIn: METER_FLOOR_DB, levelOut: METER_FLOOR_DB, compGr: 0, limGr: 0, env: METER_FLOOR_DB };
const shown  = { levelIn: METER_FLOOR_DB, levelOut: METER_FLOOR_DB, compGr: 0, limGr: 0 };
let segIn = [], segOut = [], segComp = [], segLim = [];
let lastFrame = 0, historyClock = 0;

let curve = null, dot = null, hist = null;      // { ctx, w, h } per canvas
const history = {
  env:  new Float32Array(HISTORY_SIZE).fill(LEVEL_MIN),
  comp: new Float32Array(HISTORY_SIZE),
  lim:  new Float32Array(HISTORY_SIZE),
  index: 0,
};

const clamp = (v, lo, hi) => Math.max(lo, Math.min(hi, v));
const val = (id) => sliderState[id].getScaledValue();
const isOn = (id) => !!toggleState[id].getValue();

// Disable context menu (REQUIRED)
document.addEventListener('contextmenu', (e) => { e.preventDefault(); return false; });

// ═══════════════════════════════════════════════════════════════════════
// Function declarations (hoisted: safe to reference from init() below)
// ═══════════════════════════════════════════════════════════════════════

function normToDeg(n) {
  return KNOB_MIN_DEG + n * (KNOB_MAX_DEG - KNOB_MIN_DEG);
}

// Scaled (C++ parameter units) -> normalised [0,1], from the LIVE range the
// WebSliderRelay pushes up (state.properties), never a JS mirror. Clamps
// before the pow(): a fractional skew on a negative base is NaN, and that
// NaN would ride setNormalisedValue() straight into the parameter.
// (Copied from O-Comp 1.11.5.)
function scaledToNorm(v, props) {
  const start = props.start, end = props.end;
  const skew = props.skew > 0 ? props.skew : 1;
  if (!(end > start)) return 0;
  const t = Math.min(1, Math.max(0, (v - start) / (end - start)));
  return skew === 1 ? t : Math.pow(t, skew);
}

// ── Knobs (fluted dial; only the index turns) ──────────────────────────
function updateKnobVisual(id) {
  const st = sliderState[id];
  if (!st) return;

  const scaled = st.getScaledValue();           // never a JS range map
  const text = FORMAT[id](scaled);
  const off = IS_OFF[id] ? IS_OFF[id](scaled) : false;

  const knob = document.getElementById(id + '-knob');
  if (knob) {
    const hit = knob.querySelector('.knob-visual');
    if (hit) hit.style.setProperty('--fd-rot', normToDeg(st.getNormalisedValue()) + 'deg');
  }

  // Two child spans on the filter readouts: this path writes the NUMBER
  // span only. The Off span is a [data-i18n] node owned by the language
  // sweep. Never textContent on the parent.
  // Not while a value field is open in the readout: this write would wipe
  // it (the field's close() repaints from the live state).
  const valEl = document.getElementById(id + '-value');
  const editing = !!(valEl && valEl.dataset.editing === '1');
  const numEl = document.getElementById(id + '-num');
  const offEl = document.getElementById(id + '-off');
  let spoken = text;
  if (numEl && offEl) {
    if (!editing) {
      offEl.hidden = !off;
      numEl.hidden = off;
      numEl.textContent = text;
    }
    if (off) spoken = offEl.textContent;
  } else if (valEl && !editing) {
    valEl.textContent = text;
  }
  if (knob) knob.setAttribute('aria-valuetext', spoken);
}

// One nudge of the wheel or an arrow key: NUDGE_STEP of the travel, and
// never less than ONE PARAMETER STEP in scaled units. setNormalisedValue()
// snaps to the interval, so a smaller move rounds straight back: on the
// two skewed filter ranges a plain 0.02 from the bottom lands under half
// a step and the knob would never leave Off.
function stepBy(st, nudges, id) {
  const dir = nudges > 0 ? 1 : -1;
  let next = st.getNormalisedValue() + nudges * NUDGE_STEP;
  const p = st.properties || {};
  if (p.interval > 0) {
    const oneStep = scaledToNorm(st.getScaledValue() + dir * p.interval, p);
    if (dir > 0) next = Math.max(next, oneStep);
    else         next = Math.min(next, oneStep);
  }
  st.setNormalisedValue(clamp(next, 0, 1));
  updateKnobVisual(id);
}

function resetToDefault(st, id) {
  // Test the TYPE: the filter defaults are 0 (Off), which is falsy.
  if (!paramDefaults || typeof paramDefaults[id] !== 'number') return;
  st.sliderDragStarted();
  st.setNormalisedValue(scaledToNorm(paramDefaults[id], st.properties || {}));
  st.sliderDragEnded();
  updateKnobVisual(id);
}

// ── Double-click value entry (copied from O-Comp 1.11.5) ───────────────
// Opens an inline editor. formatFn renders a normalised value as display
// text; formatFn.parse(text, currentText) converts typed text back to a
// SCALED value, or null to reject. Enter/blur commits, Esc cancels, and
// untouched text is never written back (the readout is rounded).
//
// opts.dial: for a dial with no readout, valueEl is the dial's own
// (non-rotating) host; the field opens centred over it on a chip and there
// is no readout text to hide or re-render.
// opts.text / opts.render: for a readout whose face is NOT its plain
// textContent (child spans, a localized Off word), the text shown and the
// page's own repaint, used instead of reading/writing textContent.
function attachValueEntry(valueEl, state, formatFn, opts) {
  if (!valueEl || !state) return;
  if (typeof formatFn !== 'function' || typeof formatFn.parse !== 'function') return;
  if (valueEl.dataset.editing === '1') return;   // already open
  const dial = !!(opts && opts.dial);

  const render = opts && opts.render;
  const currentText = (opts && typeof opts.text === 'string') ? opts.text
    : dial ? formatFn(state.getNormalisedValue()) : valueEl.textContent;
  const prevPosition = valueEl.style.position;
  const prevColor = valueEl.style.color;
  // Read the readout's ink BEFORE hiding it (it is about to go transparent).
  const inkColor = getComputedStyle(valueEl).color;

  const input = document.createElement('input');
  input.type = 'text';
  input.className = dial ? 'knob-value-input knob-value-input--dial' : 'knob-value-input';
  input.value = currentText;
  input.spellcheck = false;
  input.autocomplete = 'off';
  if (!dial) input.style.color = inkColor;

  // A readout keeps its own text (rendered transparent) so its box stays
  // the same size — the input is overlaid on top. Zero layout shift.
  valueEl.dataset.editing = '1';
  if (getComputedStyle(valueEl).position === 'static') valueEl.style.position = 'relative';
  if (!dial) valueEl.style.color = 'transparent';
  valueEl.appendChild(input);
  input.focus();
  input.select();

  let closed = false;

  // Clicking away commits even where a dial's drag handler preventDefault()s
  // its mousedown: that suppresses the focus change that would blur this
  // field, so grabbing another dial used to leave it open with its readout
  // frozen. Capture phase on document, so it commits before any drag starts.
  const onOutsidePointer = (e) => { if (e.target !== input) input.blur(); };
  document.addEventListener('pointerdown', onOutsidePointer, true);

  const close = () => {
    if (closed) return;
    closed = true;
    document.removeEventListener('pointerdown', onOutsidePointer, true);
    delete valueEl.dataset.editing;
    input.remove();
    valueEl.style.position = prevPosition;
    valueEl.style.color = prevColor;
    // Re-render from live state: the parameter may have moved while
    // readout updates were suppressed.
    if (render) render();
    else if (!dial) valueEl.textContent = formatFn(state.getNormalisedValue());
  };

  const commit = () => {
    if (closed) return;
    if (input.value === currentText) { close(); return; }
    const scaled = formatFn.parse(input.value, currentText);
    if (scaled !== null && isFinite(scaled)) {
      // setNormalisedValue() snaps to `interval`; only scaled->norm needs guarding.
      state.sliderDragStarted();
      state.setNormalisedValue(scaledToNorm(scaled, state.properties || {}));
      state.sliderDragEnded();
    }
    close();
  };

  input.addEventListener('keydown', (e) => {
    // Keep digits away from the knob's arrow keys and the global key handlers.
    e.stopPropagation();
    if (e.key === 'Enter') { e.preventDefault(); commit(); }
    else if (e.key === 'Escape') { e.preventDefault(); close(); }
  });
  input.addEventListener('blur', commit);
  // The field sits inside the knob's drag area — without these, clicking
  // into it would start a knob drag (or a wheel step) underneath it.
  input.addEventListener('pointerdown', (e) => e.stopPropagation());
  input.addEventListener('mousedown', (e) => e.stopPropagation());
  input.addEventListener('dblclick', (e) => e.stopPropagation());
  input.addEventListener('wheel', (e) => e.stopPropagation());
}

// ─── VALUE-ENTRY PARSERS ───
// First signed decimal in the string, or null if there isn't one.
// A typographic minus (U+2212) or an en dash (U+2013) reads as "-", and a
// decimal comma as ".": a French keypad types "2,5", and a pasted readout
// carries U+2212.
const numOf = (t) => {
  const m = String(t).replace(/[\u2212\u2013]/g, '-').replace(/,/g, '.').match(/-?\d*\.?\d+/);
  if (!m) return null;
  const v = parseFloat(m[0]);
  return isFinite(v) ? v : null;
};
// Display value already IS the scaled value (dB, plain Hz, ms on ms params).
const parseDirect = (t) => numOf(t);
// Display is the scaled value x100 (percent readouts on 0..1 / -1..1 params).
const parsePercent = (t) => {
  const v = numOf(t);
  return v === null ? null : v / 100;
};
// Hz readouts that switch to kHz. A bare number is always Hz; "1.2k" is kHz.
const parseFreq = (t) => {
  const v = numOf(t);
  if (v === null) return null;
  return /k/i.test(String(t)) ? v * 1000 : v;
};
// Times are scaled in MILLISECONDS here and always read "ms": a bare number
// is ms; an explicit "s" (not "ms") means seconds.
const parseMs = (t) => {
  const v = numOf(t);
  if (v === null) return null;
  return (/s/i.test(String(t)) && !/ms/i.test(String(t))) ? v * 1000 : v;
};

// Per-parameter value-entry formatter: renders like the readout, parses
// typed text back to the SCALED (C++) value. Every readout here already IS
// the scaled value (dB, ":1", ms, Hz, and Mix on its 0...100 range), so no
// percent division. The two filters accept "off", "-inf", the localized
// Off word and 0: all enter as the range start (0 Hz = Off).
const MS_IDS = ['attack_time', 'release_time', 'limiter_release', 'lookahead'];
function entryFormatter(id) {
  const fmt = () => FORMAT[id](sliderState[id].getScaledValue());
  if (IS_OFF[id]) {
    fmt.parse = (t) => {
      const s = String(t).trim();
      const offEl = document.getElementById(id + '-off');
      if (/^(off|-?inf)$/i.test(s) || (offEl && s.toLowerCase() === offEl.textContent.trim().toLowerCase()))
        return (sliderState[id].properties || {}).start || 0;
      return parseFreq(s);
    };
  } else if (MS_IDS.includes(id)) {
    fmt.parse = parseMs;
  } else {
    fmt.parse = parseDirect;
  }
  return fmt;
}

function bindKnob(id) {
  const st = Juce.getSliderState(id);
  sliderState[id] = st;

  st.valueChangedEvent.addListener(() => updateKnobVisual(id));
  st.propertiesChangedEvent.addListener(() => updateKnobVisual(id));
  updateKnobVisual(id);

  const knob = document.getElementById(id + '-knob');
  if (!knob) { console.error('Missing knob element: ' + id + '-knob'); return; }

  knob.setAttribute('tabindex', '0');
  knob.setAttribute('role', 'slider');

  let dragging = false, startY = 0, startNorm = 0, lastY = 0, fine = false;

  // The open wheel gesture, if any. Every other interaction closes it
  // first, so no begin / end pair nests inside it.
  let wheelTimer = null;
  const endWheelGesture = () => {
    if (wheelTimer === null) return;
    clearTimeout(wheelTimer);
    wheelTimer = null;
    st.sliderDragEnded();
  };

  knob.addEventListener('keydown', (e) => {
    let dir = 0;
    if (e.key === 'ArrowUp' || e.key === 'ArrowRight') dir = 1;
    else if (e.key === 'ArrowDown' || e.key === 'ArrowLeft') dir = -1;
    else return;
    endWheelGesture();
    st.sliderDragStarted();
    stepBy(st, dir, id);
    st.sliderDragEnded();
    e.preventDefault();
  });

  const onMove = (e) => {
    if (!dragging) return;
    if (e.shiftKey !== fine) {           // re-base when Shift flips: no jump
      fine = e.shiftKey;
      startY = lastY;
      startNorm = st.getNormalisedValue();
    }
    lastY = e.clientY;
    const travel = fine ? DRAG_TRAVEL_PX / FINE_DRAG_RATE : DRAG_TRAVEL_PX;
    st.setNormalisedValue(clamp(startNorm + (startY - e.clientY) / travel, 0, 1));
    updateKnobVisual(id);
    e.preventDefault();
  };

  // Ends the gesture ONCE, whichever of the three events arrives first.
  const onUp = (e) => {
    if (!dragging) return;
    dragging = false;
    st.sliderDragEnded();
    knob.removeEventListener('pointermove', onMove);
    knob.removeEventListener('pointerup', onUp);
    knob.removeEventListener('pointercancel', onUp);
    knob.removeEventListener('lostpointercapture', onUp);
    if (e && e.pointerId !== undefined) {
      try { knob.releasePointerCapture(e.pointerId); } catch (_) { /* already released */ }
    }
  };

  // Alt / Option-click resets. CAPTURE phase, so it runs ahead of the drag
  // below and stops it outright.
  knob.addEventListener('pointerdown', (e) => {
    if (!e.altKey) return;
    e.preventDefault();
    e.stopImmediatePropagation();
    endWheelGesture();
    resetToDefault(st, id);
  }, true);

  knob.addEventListener('pointerdown', (e) => {
    endWheelGesture();
    dragging = true;
    startY = e.clientY;
    lastY = e.clientY;
    fine = e.shiftKey;
    startNorm = st.getNormalisedValue();
    st.sliderDragStarted();
    // Capture on the KNOB, never listeners on window: a release outside
    // the plugin window still ends the gesture.
    try { knob.setPointerCapture(e.pointerId); } catch (_) { /* older backends */ }
    knob.addEventListener('pointermove', onMove);
    knob.addEventListener('pointerup', onUp);
    knob.addEventListener('pointercancel', onUp);
    knob.addEventListener('lostpointercapture', onUp);
    knob.focus({ preventScroll: true });
    e.preventDefault();
  });

  knob.addEventListener('wheel', (e) => {
    if (dragging) { e.preventDefault(); return; }
    if (Math.abs(e.deltaX) >= Math.abs(e.deltaY)) return;   // sideways swipe is not ours
    e.preventDefault();
    if (wheelTimer === null) st.sliderDragStarted();
    else clearTimeout(wheelTimer);
    wheelTimer = setTimeout(endWheelGesture, WHEEL_GESTURE_MS);
    stepBy(st, e.deltaY < 0 ? 1 : -1, id);
  }, { passive: false });

  // Double-click (on the dial or on its readout) opens the value field.
  // Alt-click above is the reset. The two filter readouts own two child
  // spans (number / localized Off), so the field takes the visible face as
  // its text and repaints through updateKnobVisual(), never textContent.
  const valueEl = document.getElementById(id + '-value');
  const entryFmt = entryFormatter(id);
  const entryOpts = () => {
    const offEl = document.getElementById(id + '-off');
    const numEl = document.getElementById(id + '-num');
    return {
      text: offEl && numEl ? (offEl.hidden ? numEl.textContent : offEl.textContent) : undefined,
      render: () => updateKnobVisual(id),
    };
  };
  const openEntry = (e) => {
    if (e.altKey) return;
    endWheelGesture();
    e.preventDefault();
    hideTooltip();              // and none opens while the field is (initTipGuards)
    attachValueEntry(valueEl, st, entryFmt, entryOpts());
  };
  knob.addEventListener('dblclick', openEntry);
  if (valueEl) valueEl.addEventListener('dblclick', openEntry);
}

// ── Toggles ────────────────────────────────────────────────────────────
// opts.fixedFace: the face is the caption itself (Bypass) and is not
// rewritten. opts.onPaint: a pure function of the toggle state.
function bindToggle(id, opts) {
  const el = document.getElementById(id + '-toggle');
  const st = Juce.getToggleState(id);
  toggleState[id] = st;
  if (!el) { console.error('Missing toggle element: ' + id + '-toggle'); return; }

  const paint = () => {
    const value = !!st.getValue();
    el.classList.toggle('active', value);
    el.setAttribute('aria-pressed', value ? 'true' : 'false');
    if (!(opts && opts.fixedFace)) {
      // Two calls in two branches, never a ternary inside setLabel.
      if (value) setLabel(el, 'label.on');
      else       setLabel(el, 'label.off');
    }
    if (opts && opts.onPaint) opts.onPaint(value);
  };

  st.valueChangedEvent.addListener(paint);
  st.propertiesChangedEvent.addListener(paint);
  el.addEventListener('click', () => st.setValue(!st.getValue()));
  paint();
}

// ── Selects ────────────────────────────────────────────────────────────
// The option faces are in the markup (the exact host strings; the two
// translated ones are [data-i18n] nodes). This only moves the selection.
function bindSelect(id) {
  const el = document.getElementById(id + '-select');
  const st = Juce.getComboBoxState(id);
  comboState[id] = st;
  if (!el) { console.error('Missing select element: ' + id + '-select'); return; }

  const paint = () => {
    const index = st.getChoiceIndex();
    if (el.selectedIndex !== index) el.selectedIndex = index;
    paintStatus();
  };

  st.valueChangedEvent.addListener(paint);
  st.propertiesChangedEvent.addListener(paint);
  el.addEventListener('change', () => st.setChoiceIndex(el.selectedIndex));
  paint();
}

// ── Header readout line ────────────────────────────────────────────────
// Plain: "Order 3 · 16 ch". The detector order is added only when it is
// CLAMPED by the track order (a choice above it), or when Omni (W)
// replaces it ("detector W"). order < 1 = the bus is not ambisonic.
function paintStatus() {
  const el = document.getElementById('status-line');
  if (!el || !ambiStatus) return;                 // markup default until the first event
  const srcSt = comboState.detector_source;
  const ordSt = comboState.detector_order;
  if (!srcSt || !ordSt) return;

  const n = ambiStatus.order;
  const q = ambiStatus.channels;
  const ambisonic = n >= 1;
  if (!ambisonic) { setLabel(el, 'status.notAmbisonic', { q }); return; }

  // Effective detector order: Auto (0) = the track order, any other choice
  // is held to the track order. Omni (W) replaces it.
  const choice = ordSt.getChoiceIndex();          // 0 = Auto
  const omni = srcSt.getChoiceIndex() === 1;
  const effective = choice === 0 ? n : Math.min(choice, n);
  const clamped = choice > n;
  let d = String(effective);
  if (omni) d = 'W';
  if (omni || clamped) setLabel(el, 'status.clamped', { n, q, d });
  else                 setLabel(el, 'status.plain', { n, q });
}

// ── LED meters ─────────────────────────────────────────────────────────
function buildMeter(id) {
  const el = document.getElementById(id);
  const n = parseInt(el.dataset.segments, 10);
  for (let i = 0; i < n; i++) {
    const seg = document.createElement('div');
    seg.className = 'led-segment';
    el.appendChild(seg);
  }
  return Array.from(el.children);
}

// The segment stack inside a column: where it starts under the column's
// border-box top, and how tall it is. Read from the column's own computed
// border and padding, so a mark placed with it cannot drift against the
// segments when the column's box is restyled.
function columnScale(col) {
  const cs = getComputedStyle(col);
  const top = parseFloat(cs.borderTopWidth) + parseFloat(cs.paddingTop);
  const bottom = parseFloat(cs.borderBottomWidth) + parseFloat(cs.paddingBottom);
  return { top, height: col.offsetHeight - top - bottom };
}

// Marks are placed from the COLUMN's border box (the ruler shares its top
// and height), so a ruler cannot drift against its segments.
function buildRuler(rulerId, meterId, marks, fracOf, signed) {
  const ruler = document.getElementById(rulerId);
  const col = document.getElementById(meterId);
  const scale = columnScale(col);
  marks.forEach((m) => {
    const tick = document.createElement('div');
    tick.className = 'tick';
    tick.style.top = (scale.top + fracOf(m) * scale.height) + 'px';
    const s = document.createElement('span');
    s.textContent = (signed && m > 0 ? '+' : '') + m;
    tick.appendChild(s);
    ruler.appendChild(tick);
  });
}

// Level column: bottom-up (segment 0 is the lowest). The mapping is in
// js/meters.js.
function paintLevel(segs, db) {
  segs.forEach((seg, i) => {
    const zone = levelSegmentClass(i, segs.length, db, LEVEL_MIN, LEVEL_MAX);
    const cls = zone ? 'led-segment ' + zone : 'led-segment';
    if (seg.className !== cls) seg.className = cls;
  });
}

// Reduction column: top-down (segment 0 is the top).
function paintReduction(segs, gr, rangeDb, activeClass) {
  segs.forEach((seg, i) => {
    const cls = reductionSegmentLit(i, segs.length, gr, rangeDb) ? 'led-segment ' + activeClass : 'led-segment';
    if (seg.className !== cls) seg.className = cls;
  });
}

function paintCeilingMarker() {
  const col = document.getElementById('meter-out');
  const marker = document.getElementById('ceiling-marker');
  if (!col || !marker || !sliderState.ceiling || !toggleState.limiter_enabled) return;
  const scale = columnScale(col);
  const y = col.offsetTop + scale.top + (LEVEL_MAX - val('ceiling')) / (LEVEL_MAX - LEVEL_MIN) * scale.height;
  marker.style.top = (y - 1) + 'px';
  marker.classList.toggle('dimmed', !isOn('limiter_enabled'));
}

const fmtLevel = (v) => (v <= -99 ? '-inf' : v.toFixed(1));
const fmtGr = (v) => (v < 0.05 ? '0.0' : '-' + v.toFixed(1)) + ' dB';

// ── Compressor law: js/curve.js (GainComputer.h shape; G-CURVE gates it) ─
function curveParams() {
  const T = val('threshold'), R = val('ratio'), k = val('knee');
  const s = 1 - 1 / R;
  const M = val('output_gain') + (isOn('auto_gain') ? -T * s * 0.5 : 0);
  return { T, s, k, M, mix: val('mix') / 100 };
}

// ── Canvases ───────────────────────────────────────────────────────────
// Backing store at devicePixelRatio; drawing code works in CSS pixels.
function fitCanvas(canvas) {
  const dpr = window.devicePixelRatio || 1;
  const w = canvas.clientWidth, h = canvas.clientHeight;
  canvas.width = Math.round(w * dpr);
  canvas.height = Math.round(h * dpr);
  const ctx = canvas.getContext('2d');
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);     // scaled once, here
  return { ctx, w, h, canvas };
}

const tx = (d) => (d - LEVEL_MIN) / (LEVEL_MAX - LEVEL_MIN) * curve.w;
const ty = (d) => curve.h - (d - LEVEL_MIN) / (LEVEL_MAX - LEVEL_MIN) * curve.h;

function curveReady() {
  return curve && ['threshold', 'ratio', 'knee', 'output_gain', 'mix', 'ceiling'].every((id) => sliderState[id])
    && toggleState.auto_gain && toggleState.limiter_enabled;
}

// Static layer: redrawn on parameter change and language change only.
function drawTransferCurve() {
  if (!curveReady()) return;
  const { ctx, w, h } = curve;
  ctx.clearRect(0, 0, w, h);

  // Grid every 12 dB; the 0 dB lines are heavier.
  ctx.lineWidth = 1;
  for (let d = -48; d <= 0; d += 12) {
    ctx.strokeStyle = CANVAS_INK.walnut(d === 0 ? 0.5 : 0.2);
    const x = Math.round(tx(d)) + 0.5, y = Math.round(ty(d)) + 0.5;
    ctx.beginPath(); ctx.moveTo(x, 0); ctx.lineTo(x, h); ctx.stroke();
    ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(w, y); ctx.stroke();
  }

  // Unity diagonal
  ctx.strokeStyle = CANVAS_INK.walnut(0.4);
  ctx.setLineDash([3, 4]);
  ctx.beginPath(); ctx.moveTo(tx(LEVEL_MIN), ty(LEVEL_MIN)); ctx.lineTo(tx(LEVEL_MAX), ty(LEVEL_MAX)); ctx.stroke();
  ctx.setLineDash([]);

  // Ceiling guide: a guide line, not a clamp on the curve. Its caption is
  // painted with the numerals, after the curve.
  const cy = Math.round(ty(val('ceiling'))) + 0.5;
  ctx.strokeStyle = CANVAS_INK.madderA(isOn('limiter_enabled') ? 0.95 : 0.35);
  ctx.lineWidth = 1.25;
  ctx.setLineDash([6, 3]);
  ctx.beginPath(); ctx.moveTo(0, cy); ctx.lineTo(w, cy); ctx.stroke();
  ctx.setLineDash([]);

  // The curve, on a cream casing: the line crosses the shell drawing, where
  // sage alone has no contrast (1.4:1 sampled; 3:1 against the casing).
  const c = curveParams();
  ctx.lineJoin = 'round';
  ctx.beginPath();
  for (let px = 0; px <= w; px++) {
    const x = LEVEL_MIN + (px / w) * (LEVEL_MAX - LEVEL_MIN);
    const y = ty(outDb(x, c));
    if (px === 0) ctx.moveTo(px, y); else ctx.lineTo(px, y);
  }
  ctx.strokeStyle = CANVAS_INK.cream;
  ctx.lineWidth = 6;
  ctx.stroke();
  ctx.strokeStyle = CANVAS_INK.sage;
  ctx.lineWidth = 3;
  ctx.stroke();

  // Text last, so the curve and its casing never cut a numeral or the
  // caption.
  // Axis numerals: input along the top edge, output down the left edge.
  // Full ink: each top numeral sits on its own grid line.
  ctx.fillStyle = CANVAS_INK.ink;
  ctx.font = '9px ' + CANVAS_FONT;
  ctx.textBaseline = 'alphabetic';
  for (let d = -48; d <= 0; d += 12) {
    ctx.textAlign = 'center';
    ctx.fillText(String(d), tx(d), 10);
    ctx.textAlign = 'left';
    if (d !== 0) ctx.fillText(String(d), 4, ty(d) - 3);
  }

  // Ceiling caption, under the right end of its guide line.
  ctx.fillStyle = CANVAS_INK.madder;      // text ink is kept when dimmed
  ctx.textAlign = 'right';
  ctx.fillText(trLabel('canvas.ceiling', uiLanguage), w - 5, cy + 10);
}

// Live layer (second canvas): the dot at (envelope, curve (envelope)).
// Hidden while the envelope meter is at its idle floor.
//
// Redrawn only when the envelope or a curve parameter moved. The canvas
// carries what it shows as data attributes (envelope level, the static
// reduction there and the output level, in dB; the dot centre in CSS px):
// tests/ui_binding_probe.js reads them beside the pixels.
let dotKey = '';
function drawDot() {
  if (!dot || !curveReady()) return;
  const { ctx, w, h, canvas } = dot;
  const idle = meters.env <= METER_FLOOR_DB + 0.05;
  const c = curveParams();
  const key = idle ? 'idle' : [meters.env, c.T, c.s, c.k, c.M, c.mix].join('|');
  if (key === dotKey) return;
  dotKey = key;

  ctx.clearRect(0, 0, w, h);
  if (idle) {
    canvas.dataset.dot = 'hidden';
    ['env', 'gr', 'out', 'x', 'y'].forEach((n) => { delete canvas.dataset[n]; });
    return;
  }
  const x = clamp(meters.env, LEVEL_MIN, LEVEL_MAX);
  const y = outDb(x, c);
  const px = tx(x), py = clamp(ty(y), 0, h);
  canvas.dataset.dot = 'shown';
  canvas.dataset.env = x.toFixed(1);
  canvas.dataset.gr  = gainReductionDb(x, c.T, c.s, c.k).toFixed(2);
  canvas.dataset.out = y.toFixed(2);
  canvas.dataset.x   = px.toFixed(2);
  canvas.dataset.y   = py.toFixed(2);
  ctx.strokeStyle = CANVAS_INK.walnut(0.45);
  ctx.lineWidth = 1;
  ctx.beginPath(); ctx.moveTo(px, py); ctx.lineTo(px, h); ctx.stroke();
  ctx.beginPath(); ctx.arc(px, py, 5.5, 0, Math.PI * 2);
  ctx.fillStyle = CANVAS_INK.cream; ctx.fill();
  ctx.beginPath(); ctx.arc(px, py, 4, 0, Math.PI * 2);
  ctx.fillStyle = CANVAS_INK.ink; ctx.fill();
}

// History: level lane above, reduction lane below (both reductions on one
// 0...24 dB scale, hanging from 0).
const LANE = { levelTop: 24, levelBottom: 141, divider: 144, grTop: 150, grBottom: 224 };
const yLevel = (d) => LANE.levelTop + (LEVEL_MAX - clamp(d, LEVEL_MIN, LEVEL_MAX)) / (LEVEL_MAX - LEVEL_MIN) * (LANE.levelBottom - LANE.levelTop);
const yGr = (g) => LANE.grTop + clamp(g, 0, COMP_GR_RANGE) / COMP_GR_RANGE * (LANE.grBottom - LANE.grTop);

function pushHistory() {
  history.env[history.index] = meters.env;
  history.comp[history.index] = meters.compGr;
  history.lim[history.index] = meters.limGr;
  history.index = (history.index + 1) % HISTORY_SIZE;
}

function drawHistory() {
  if (!hist || !sliderState.threshold) return;
  const { ctx, w, h } = hist;
  ctx.clearRect(0, 0, w, h);
  const xi = (i) => (i / (HISTORY_SIZE - 1)) * w;
  const at = (arr, i) => arr[(history.index + i) % HISTORY_SIZE];

  // Time grid every 2 s
  ctx.lineWidth = 1;
  ctx.strokeStyle = CANVAS_INK.walnut(0.18);
  ctx.font = '9px ' + CANVAS_FONT;
  ctx.textBaseline = 'alphabetic';
  for (let s = 2; s <= 8; s += 2) {
    const x = Math.round(w * (1 - s / 10)) + 0.5;
    ctx.beginPath(); ctx.moveTo(x, LANE.levelTop); ctx.lineTo(x, LANE.grBottom); ctx.stroke();
    ctx.fillStyle = CANVAS_INK.inkSoft;
    ctx.textAlign = 'center';
    ctx.fillText('-' + s + ' s', x, h - 4);
  }

  // Level lane: 0, -20, -40 dB
  [0, -20, -40].forEach((d) => {
    const y = Math.round(yLevel(d)) + 0.5;
    ctx.strokeStyle = CANVAS_INK.walnut(d === 0 ? 0.42 : 0.18);
    ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(w, y); ctx.stroke();
  });

  // Threshold guide in the level lane
  const yT = Math.round(yLevel(val('threshold'))) + 0.5;
  ctx.strokeStyle = CANVAS_INK.leaf;
  ctx.globalAlpha = 0.7;
  ctx.setLineDash([2, 4]);
  ctx.beginPath(); ctx.moveTo(0, yT); ctx.lineTo(w, yT); ctx.stroke();
  ctx.setLineDash([]);
  ctx.globalAlpha = 1;

  // Envelope: wash + line
  ctx.beginPath();
  ctx.moveTo(0, LANE.levelBottom);
  for (let i = 0; i < HISTORY_SIZE; i++) ctx.lineTo(xi(i), yLevel(at(history.env, i)));
  ctx.lineTo(w, LANE.levelBottom);
  ctx.closePath();
  ctx.fillStyle = CANVAS_INK.leafFill;
  ctx.fill();
  ctx.beginPath();
  for (let i = 0; i < HISTORY_SIZE; i++) {
    const y = yLevel(at(history.env, i));
    if (i === 0) ctx.moveTo(xi(i), y); else ctx.lineTo(xi(i), y);
  }
  ctx.strokeStyle = CANVAS_INK.leaf;
  ctx.lineWidth = 1.75;
  ctx.lineJoin = 'round';
  ctx.stroke();

  // Level numerals and the threshold caption go over the trace.
  ctx.font = '9px ' + CANVAS_FONT;
  ctx.textAlign = 'right';
  [0, -20, -40].forEach((d) => {
    const y = Math.round(yLevel(d)) + 0.5;
    ctx.fillStyle = CANVAS_INK.paper(0.7);
    ctx.fillRect(w - 20, y - 11, 18, 10);
    ctx.fillStyle = CANVAS_INK.inkSoft;
    ctx.fillText(String(d), w - 4, y - 3);
  });

  const tLabel = trLabel('canvas.threshold', uiLanguage);
  const tW = ctx.measureText(tLabel).width;
  const tY = yT > LANE.levelTop + 16 ? yT - 14 : yT + 3;
  ctx.fillStyle = CANVAS_INK.paper(0.85);
  ctx.fillRect(4, tY, tW + 8, 11);
  ctx.fillStyle = CANVAS_INK.leafText;
  ctx.textAlign = 'left';
  ctx.fillText(tLabel, 8, tY + 8.5);

  // Lane divider and reduction scale
  ctx.lineWidth = 1;
  ctx.strokeStyle = CANVAS_INK.walnut(0.3);
  ctx.beginPath(); ctx.moveTo(0, LANE.divider + 0.5); ctx.lineTo(w, LANE.divider + 0.5); ctx.stroke();
  [6, 12, 18].forEach((g) => {
    const y = Math.round(yGr(g)) + 0.5;
    ctx.strokeStyle = CANVAS_INK.walnut(0.18);
    ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(w, y); ctx.stroke();
  });

  // Reductions hang from 0: compressor (ochre), then limiter (madder) over it.
  const hang = (arr, fill, line) => {
    ctx.beginPath();
    ctx.moveTo(0, LANE.grTop);
    for (let i = 0; i < HISTORY_SIZE; i++) ctx.lineTo(xi(i), yGr(at(arr, i)));
    ctx.lineTo(w, LANE.grTop);
    ctx.closePath();
    ctx.fillStyle = fill;
    ctx.fill();
    ctx.beginPath();
    for (let i = 0; i < HISTORY_SIZE; i++) {
      const y = yGr(at(arr, i));
      if (i === 0) ctx.moveTo(xi(i), y); else ctx.lineTo(xi(i), y);
    }
    ctx.strokeStyle = line;
    ctx.lineWidth = 1;
    ctx.stroke();
  };
  hang(history.comp, CANVAS_INK.ochreFill, CANVAS_INK.ochre);
  hang(history.lim, CANVAS_INK.madderFill, CANVAS_INK.madder);

  ctx.strokeStyle = CANVAS_INK.walnut(0.55);
  ctx.beginPath(); ctx.moveTo(0, LANE.grTop + 0.5); ctx.lineTo(w, LANE.grTop + 0.5); ctx.stroke();

  // Reduction numerals go over the fills, on a paper backing like the level
  // numerals: painted before them, a reduction above 6 dB covered them.
  ctx.textAlign = 'right';
  [6, 12, 18].forEach((g) => {
    const y = Math.round(yGr(g)) + 0.5;
    ctx.fillStyle = CANVAS_INK.paper(0.8);
    ctx.fillRect(w - 20, y - 11, 18, 10);
    ctx.fillStyle = CANVAS_INK.inkSoft;
    ctx.fillText(String(g), w - 4, y - 3);
  });
}

// ── Render loop ────────────────────────────────────────────────────────
function paintMeters(dt) {
  shown.levelIn  = stepBallistics(shown.levelIn,  meters.levelIn,  dt, LEVEL_RELEASE_DB_PER_S);
  shown.levelOut = stepBallistics(shown.levelOut, meters.levelOut, dt, LEVEL_RELEASE_DB_PER_S);
  shown.compGr   = stepBallistics(shown.compGr,   meters.compGr,   dt, GR_RELEASE_DB_PER_S);
  // Limiter off: its column and readout are idle at once, whatever the last
  // frame held. A pure function of the toggle state, evaluated every frame.
  if (toggleState.limiter_enabled && isOn('limiter_enabled'))
    shown.limGr  = stepBallistics(shown.limGr,    meters.limGr,    dt, GR_RELEASE_DB_PER_S);
  else
    shown.limGr  = 0;

  paintLevel(segIn, shown.levelIn);
  paintLevel(segOut, shown.levelOut);
  paintReduction(segComp, shown.compGr, COMP_GR_RANGE, 'active-comp');
  paintReduction(segLim, shown.limGr, LIM_GR_RANGE, 'active-lim');

  // Numeric readouts are unclamped.
  document.getElementById('readout-in').textContent = fmtLevel(shown.levelIn);
  document.getElementById('readout-out').textContent = fmtLevel(shown.levelOut);
  document.getElementById('readout-comp-gr').textContent = fmtGr(shown.compGr);
  document.getElementById('readout-lim-gr').textContent = fmtGr(shown.limGr);
}

function frame(now) {
  const dt = Math.min(0.1, lastFrame ? (now - lastFrame) / 1000 : 0);
  lastFrame = now;
  paintMeters(dt);
  drawDot();
  // The history advances on its own 30 Hz clock: the C++ timer skips an
  // unchanged frame, and a flat trace must still scroll.
  historyClock += dt;
  let pushed = false;
  while (historyClock >= HISTORY_DT) { pushHistory(); historyClock -= HISTORY_DT; pushed = true; }
  if (pushed) drawHistory();
  requestAnimationFrame(frame);
}

// ── Backend events (plan P11) ──────────────────────────────────────────
// ambiMeters: [levelIn, levelOut, compGr, limGr, env] as integer tenths
// of a dB. ambiStatus: { order, channels, latency, sampleRate }.
function initBackendEvents() {
  const backend = window.__JUCE__ && window.__JUCE__.backend;
  if (!backend || !backend.addEventListener) { console.warn('No JUCE backend: meters and status are idle'); return; }

  backend.addEventListener('ambiMeters', (frameData) => {
    if (!frameData || frameData.length < 5) return;
    meters.levelIn  = frameData[0] / 10;
    meters.levelOut = frameData[1] / 10;
    meters.compGr   = frameData[2] / 10;
    meters.limGr    = frameData[3] / 10;
    meters.env      = frameData[4] / 10;
  });

  backend.addEventListener('ambiStatus', (s) => {
    if (!s) return;
    ambiStatus = { order: Number(s.order), channels: Number(s.channels) };
    paintStatus();
  });
}

function loadParameterDefaults() {
  let fn = null;
  try { fn = Juce.getNativeFunction('getParamDefaults'); } catch (e) { fn = null; }
  if (!fn) return;
  fn().then((d) => { if (d && typeof d === 'object') paramDefaults = d; })
      .catch((e) => console.warn('Could not read parameter defaults:', e));
}

// Tells the editor the page is bound. It answers with ambiStatus and starts
// its 30 Hz meter timer (ambiMeters).
function notifyPageReady() {
  try { Juce.getNativeFunction('pageReady')().catch(() => {}); }
  catch (e) { console.warn('pageReady not available:', e); }
}

// ── Settings popover ───────────────────────────────────────────────────
function initSettingsPopover() {
  const gearBtn = document.getElementById('gear-btn');
  const popover = document.getElementById('settings-popover');
  if (gearBtn === null || popover === null) {
    console.warn('settings popover missing: language selector unavailable');
    return;
  }

  const setOpen = (open) => {
    popover.hidden = !open;
    gearBtn.setAttribute('aria-expanded', open ? 'true' : 'false');
  };

  gearBtn.addEventListener('click', (e) => {
    e.stopPropagation();
    setOpen(popover.hidden);
  });

  // pointerdown in the capture phase, not a document mousedown: the knobs
  // call preventDefault in their own pointerdown, which suppresses the
  // compatibility mousedown and would leave the panel open.
  document.addEventListener('pointerdown', (e) => {
    if (popover.hidden) return;
    if (popover.contains(e.target) || gearBtn.contains(e.target)) return;
    setOpen(false);
  }, true);

  document.addEventListener('keydown', (e) => {
    if (e.key === 'Escape' && !popover.hidden) {
      setOpen(false);
      gearBtn.focus();
    }
  });
}

// ── Preset bar (O-Comp form; PresetManager 1.1.1) ──────────────────────
// Prev / next / Load / Save are bound by PresetManager itself. Load and Save
// open the host's file dialog (loadPresetFromFile / savePresetWithDialog);
// the name shown afterwards is the one C++ reports, i.e. the file's stem
// with "/", "\" and ":" already replaced, so the bar, the list and the
// active row always agree. The page never compares a typed name.
//
// Nothing here reads a parameter: a preset load passes every relay through
// its default first, and no hook in this block can act on that transient.
function isPresetDropdownOpen() {
  return !!presetDropdownEl && presetDropdownEl.classList.contains('open');
}

function setPresetDropdownOpen(open) {
  if (!presetDropdownEl || !presetNameEl) return;
  presetDropdownEl.classList.toggle('open', open);
  presetNameEl.setAttribute('aria-expanded', open ? 'true' : 'false');
  if (!open) disarmDelete();
}

// The FACE of a preset name (Stage 4, plan D3). A factory preset is shown in
// the page's language; a user preset is shown as its file name. Only the face
// changes: data-preset, the session state and every value sent to the native
// side stay the English file name, and the list keeps the English sort order.
//
// One literal setLabel line per factory name: check-i18n [13] rejects a
// computed key and [15] a LABELS key no literal call references. The names
// are those of Source/FactoryPresets.h; tests/ui_preset_probe.js compares the
// two sets. A user preset cannot take a factory name (savePreset refuses).
//
// The last branch removes the key BEFORE it writes the name. The bar's name
// element is reused, setLabel leaves data-i18n on it, and applyI18n rewrites
// every keyed element on a language change: a user preset shown after a
// factory one would be overwritten with the factory label.
function labelPreset(el, name) {
  if (!el) return;
  if (name === 'Default') setLabel(el, 'preset.default');
  else if (name === 'Field Gentle') setLabel(el, 'preset.fieldGentle');
  else if (name === 'Field Firm') setLabel(el, 'preset.fieldFirm');
  else if (name === 'Bed Glue') setLabel(el, 'preset.bedGlue');
  else if (name === 'Parallel') setLabel(el, 'preset.parallel');
  else if (name === 'Ceiling Only') setLabel(el, 'preset.ceilingOnly');
  else if (name === 'Omni Detector') setLabel(el, 'preset.omniDetector');
  else if (name === 'Low-Order Detector') setLabel(el, 'preset.lowOrderDetector');
  else if (name === 'Peak Catch') setLabel(el, 'preset.peakCatch');
  else {
    delete el.dataset.i18n;
    delete el.dataset.i18nVars;
    delete el.dataset.label;
    el.textContent = name;
  }
}

// The list is rebuilt from getPresetList() on every refresh. A row's face
// goes through labelPreset(); data-preset is the file name it loads.
function buildPresetList(list) {
  if (!presetListEl) return;
  presetListEl.textContent = '';

  if (!list || list.length === 0) {
    const empty = document.createElement('div');
    empty.className = 'preset-dropdown-item empty';
    setLabel(empty, 'label.noPresets');
    presetListEl.appendChild(empty);
    return;
  }

  const header = document.createElement('div');
  header.className = 'preset-dropdown-header';
  setLabel(header, 'label.presets');
  presetListEl.appendChild(header);

  const current = presetManager ? presetManager.getCurrentPreset() : '';
  list.forEach((name) => {
    const item = document.createElement('div');
    item.className = 'preset-dropdown-item';
    item.setAttribute('role', 'option');
    labelPreset(item, name);
    item.dataset.preset = name;
    if (name === current) item.classList.add('active');
    item.addEventListener('click', async (e) => {
      e.stopPropagation();
      await presetManager.loadPreset(name);
      setPresetDropdownOpen(false);
    });
    presetListEl.appendChild(item);
  });
}

function markActivePreset(name) {
  if (!presetListEl) return;
  presetListEl.querySelectorAll('.preset-dropdown-item').forEach((item) => {
    item.classList.toggle('active', item.dataset.preset === name);
  });
}

// Two-click inline confirm (O-ReverseDelay form). PresetManager would fall
// back to window.confirm(), a silent no-op or a throw in some WebView
// backends. Two faces through setLabel, in two functions, never a ternary.
function disarmDelete() {
  const btn = document.getElementById('preset-delete');
  clearTimeout(deleteArmTimer);
  if (!btn || btn.dataset.armed !== '1') return;
  btn.dataset.armed = '0';
  setLabel(btn, 'label.delete');
}

function confirmDeleteInline() {
  const btn = document.getElementById('preset-delete');
  if (!btn) return false;
  if (btn.dataset.armed === '1') { disarmDelete(); return true; }
  btn.dataset.armed = '1';
  setLabel(btn, 'ui.confirm');
  clearTimeout(deleteArmTimer);
  deleteArmTimer = setTimeout(disarmDelete, DELETE_ARM_MS);
  return false;
}

// The delete row shows only while the current preset is a USER preset that
// is in the list. "Default" (nothing loaded) and a factory preset have none.
// Asked again whenever the current preset or the list may have changed; a
// token drops an answer that arrives after a newer question.
async function updateDeleteAvailability() {
  const footer = document.getElementById('preset-footer');
  if (!footer || !presetManager) return;
  const token = ++deleteGateToken;
  const name = presetManager.getCurrentPreset();
  let deletable = presetManager.getPresetList().includes(name);
  if (deletable) {
    let factory = true;
    try { factory = (await presetManager.isFactoryPreset(name)) === true; } catch (_) { factory = true; }
    if (token !== deleteGateToken) return;
    deletable = !factory;
  }
  if (!deletable) disarmDelete();
  footer.hidden = !deletable;
}

// Hoisted, called from init(). The dynamic import and the try / catch keep a
// preset-bar failure from taking the bound controls down with it.
async function initPresetBar() {
  try {
    const { PresetManager } = await import('../modules/preset-manager.js');

    presetNameEl     = document.getElementById('preset-name');
    presetDropdownEl = document.getElementById('preset-dropdown');
    presetListEl     = document.getElementById('preset-list');
    if (!presetNameEl || !presetDropdownEl || !presetListEl) { console.error('preset bar markup missing'); return; }

    // PresetManager touches its displayElement in one place, _updateDisplay():
    // a truthiness test and `displayElement.textContent = currentPreset`. The
    // adapter routes that write through labelPreset(); the getter answers
    // with what the bar shows.
    const presetNameFace = {
      get textContent() { return presetNameEl.textContent; },
      set textContent(name) { labelPreset(presetNameEl, name); },
    };

    presetManager = new PresetManager({
      displayElement: presetNameFace,
      prevButton:     document.getElementById('preset-prev'),
      nextButton:     document.getElementById('preset-next'),
      saveButton:     document.getElementById('preset-save'),
      loadButton:     document.getElementById('preset-load'),
      deleteButton:   document.getElementById('preset-delete'),
      getNativeFunction: Juce.getNativeFunction,
      onConfirmDelete: confirmDeleteInline,
      onPresetChanged: (name) => { markActivePreset(name); updateDeleteAvailability(); },
      onPresetListUpdated: (list) => { buildPresetList(list); updateDeleteAvailability(); },
    });
    await presetManager.initialize();

    presetNameEl.addEventListener('click', (e) => {
      e.stopPropagation();
      setPresetDropdownOpen(!isPresetDropdownOpen());
    });
    presetNameEl.addEventListener('keydown', (e) => {
      if (e.key === 'Enter' || e.key === ' ' || e.key === 'ArrowDown') {
        e.preventDefault();
        setPresetDropdownOpen(true);
      }
    });

    // Any press outside the name and the list closes it. pointerdown in the
    // capture phase, as for the settings popover: the knobs preventDefault
    // their own pointerdown, which suppresses the compatibility mousedown.
    document.addEventListener('pointerdown', (e) => {
      if (!isPresetDropdownOpen()) return;
      if (presetDropdownEl.contains(e.target) || presetNameEl.contains(e.target)) return;
      setPresetDropdownOpen(false);
    }, true);

    document.addEventListener('keydown', (e) => {
      if (e.key === 'Escape' && isPresetDropdownOpen()) {
        setPresetDropdownOpen(false);
        presetNameEl.focus();
      }
    });
  } catch (e) {
    console.error('[preset-bar] init failed:', e);   // the bar fails alone
  }
}

// ═══════════════════════════════════════════════════════════════════════
// i18n runtime: the canon block, copied from O-Comp at HEAD (1.11.5), only
// de-indented (check-i18n [6] compares it with scripts/i18n-canon.js).
// Nothing is added inside it; the page's own language hook wraps applyI18n
// from init().
// ═══════════════════════════════════════════════════════════════════════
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

// Runs after every language sweep: canvas text and the spoken value of
// the two filter knobs are not [data-i18n] nodes.
function afterLanguageApplied() {
  drawTransferCurve();
  drawHistory();
  KNOB_IDS.forEach(updateKnobVisual);
}

// ── Tooltips: the suite canon (scripts/ui-canon.js, O-ReverseDelay 1.20.0) ──
// The five renderer functions and the two hover-help functions below are the
// canon text, copied verbatim; only the localStorage key differs, as a string
// literal ("oac.tipsEnabled"). scripts/check-ui-canon.js compares them with
// comments and whitespace stripped: do not restyle them, and add nothing
// inside them. Page behaviour of its own goes in initTipGuards() below.
//
// They read data-tip-title / data-tip off the anchor; both are written only
// by applyI18n() from TIP_BINDINGS.
function handleTooltipOver(e) {
  const target = e.target.closest ? e.target.closest("[data-tip]") : null;
  if (!target || target === tooltipTarget) return;

  tooltipTarget = target;
  clearTimeout(tooltipTimer);

  if (tooltipSuppressed) return;
  tooltipTimer = setTimeout(() => showTooltip(target), TOOLTIP_DELAY_MS);
}

function handleTooltipOut(e) {
  const target = e.target.closest ? e.target.closest("[data-tip]") : null;
  if (!target) return;

  // Moving between children of the same control is not a real exit.
  if (e.relatedTarget && target.contains(e.relatedTarget)) return;

  hideTooltip();
}

function showTooltip(target) {
  // The pointer may have moved on, or gone down, during the delay.
  if (!tooltipEl || tooltipSuppressed || target !== tooltipTarget) return;

  // THE SWITCH, and it is a SHOW gate rather than a bind gate: this renderer
  // is delegated on document, so there is nothing to unbind. data-tip-always
  // survives it (the gear and the switch itself, see index.html).
  if (!tipsEnabled && !target.hasAttribute("data-tip-always")) return;

  const title = target.getAttribute("data-tip-title");
  const body  = target.getAttribute("data-tip");

  // textContent, not innerHTML — the copy stays inert.
  tooltipEl.textContent = "";

  if (title) {
    const titleEl = document.createElement("div");
    titleEl.className = "tooltip-title";
    titleEl.textContent = title;
    tooltipEl.appendChild(titleEl);
  }

  const bodyEl = document.createElement("div");
  bodyEl.className = "tooltip-body";
  bodyEl.textContent = body;
  tooltipEl.appendChild(bodyEl);

  const anchor = target.getBoundingClientRect();

  // MEASURE-THEN-PIN. A fixed-position box with `left` set and `width:auto`
  // shrinks to fit whatever space remains to its right, so measuring at the
  // PREVIOUS offset under-reports the width, and applying a near-edge `left`
  // afterwards re-wraps a 230 px tip into a ~70 px ribbon. Release the width,
  // measure from the left edge, pin the result in px, and only then place.
  // Here the exposed anchors are the Out meter and the gear, at the right edge.
  tooltipEl.style.width = "";
  tooltipEl.style.left  = "0px";
  tooltipEl.style.top   = "0px";

  const width = tooltipEl.getBoundingClientRect().width;
  tooltipEl.style.width = `${width}px`;

  // Height is only stable once the width is definite.
  const height = tooltipEl.getBoundingClientRect().height;

  // Prefer above; flip below only when there is no room at the top.
  let top = anchor.top - height - TOOLTIP_MARGIN;
  let placement = "above";

  if (top < TOOLTIP_MARGIN) {
    top = anchor.bottom + TOOLTIP_MARGIN;
    placement = "below";
  }

  const anchorCentreX = anchor.left + anchor.width / 2;
  const maxLeft = window.innerWidth - width - TOOLTIP_MARGIN;
  const left = Math.max(TOOLTIP_MARGIN, Math.min(maxLeft, anchorCentreX - width / 2));

  tooltipEl.style.left = `${left}px`;
  tooltipEl.style.top  = `${top}px`;
  tooltipEl.dataset.placement = placement;

  // The tip is clamped to the viewport, but the arrow still points at the
  // control — held clear of the rounded corners.
  const arrowX = Math.max(10, Math.min(width - 10, anchorCentreX - left));
  tooltipEl.style.setProperty("--arrow-x", `${arrowX}px`);

  tooltipEl.classList.add("visible");
  tooltipEl.setAttribute("aria-hidden", "false");
}

function hideTooltip() {
  clearTimeout(tooltipTimer);
  tooltipTarget = null;

  if (!tooltipEl) return;
  tooltipEl.classList.remove("visible");
  tooltipEl.setAttribute("aria-hidden", "true");
}

function initTooltips() {
  tooltipEl = document.getElementById("tooltip");
  if (!tooltipEl) { console.warn("Tooltip element not found — tooltips disabled"); return; }

  document.addEventListener("mouseover", handleTooltipOver);
  document.addEventListener("mouseout", handleTooltipOut);

  // Any press begins a click or a drag: get the tip out of the way and keep it
  // away until release, so it cannot hang over a knob mid-drag. Capture phase,
  // because the knobs call preventDefault in their own pointerdown handlers.
  document.addEventListener("pointerdown", () => {
    tooltipSuppressed = true;
    hideTooltip();
  }, true);

  document.addEventListener("pointerup", () => { tooltipSuppressed = false; }, true);
}

function applyTipsEnabled(on) {
  tipsEnabled = !!on;
  if (!tipsEnabled) hideTooltip();
  const btn = document.getElementById("tips-toggle");
  if (!btn) return;
  btn.setAttribute("aria-pressed", tipsEnabled ? "true" : "false");
  // TWO CALLS IN TWO BRANCHES, never one call with a ternary (check-i18n
  // assertion [13]): an inflection decided in JS is a string no translator
  // can see.
  if (tipsEnabled) setLabel(btn, "ui.on");
  else             setLabel(btn, "ui.off");
}

function initTipsToggle() {
  const btn = document.getElementById("tips-toggle");
  if (!btn) { console.error("Missing tips-toggle element"); return; }
  let stored = null;
  try { stored = localStorage.getItem("oac.tipsEnabled"); } catch (e) { stored = null; }
  // Anything that is not the literal string "false" — including a first run with
  // nothing stored, and a private-mode throw — resolves to ON.
  applyTipsEnabled(stored !== "false");
  btn.addEventListener("click", () => {
    applyTipsEnabled(!tipsEnabled);
    try { localStorage.setItem("oac.tipsEnabled", String(tipsEnabled)); }
    catch (e) { /* private mode: the switch still works, it just forgets */ }
  });
}

// Page-side guard, outside the canon functions: no tip opens while a value
// field is open. The field sits inside a tip anchor (its control group), and
// a tip over it would cover the text being typed. A capture-phase mouseover
// that stops the event keeps it from the canon handler; it is a function of
// the DOM only (an input.knob-value-input exists or it does not), so there is
// no flag to fall out of step. openEntry() hides a tip already on its way.
function valueEntryOpen() {
  return document.querySelector('.knob-value-input') !== null;
}

function initTipGuards() {
  document.addEventListener('mouseover', (e) => {
    if (valueEntryOpen()) e.stopPropagation();
  }, true);
}

// ── Entry point ────────────────────────────────────────────────────────
function init() {
  segIn = buildMeter('meter-in');
  segOut = buildMeter('meter-out');
  segComp = buildMeter('meter-comp-gr');
  segLim = buildMeter('meter-lim-gr');

  const levelFrac = (d) => (LEVEL_MAX - d) / (LEVEL_MAX - LEVEL_MIN);
  buildRuler('ruler-in', 'meter-in', [6, 0, -12, -24, -36, -48, -60], levelFrac, true);
  buildRuler('ruler-out', 'meter-out', [6, 0, -12, -24, -36, -48, -60], levelFrac, true);
  buildRuler('ruler-comp-gr', 'meter-comp-gr', [0, 6, 12, 18, 24], (g) => g / COMP_GR_RANGE, false);
  buildRuler('ruler-lim-gr', 'meter-lim-gr', [0, 3, 6, 9, 12], (g) => g / LIM_GR_RANGE, false);

  curve = fitCanvas(document.getElementById('transferCurveCanvas'));
  dot = fitCanvas(document.getElementById('transferDotCanvas'));
  hist = fitCanvas(document.getElementById('historyCanvas'));

  // The page's language hook, installed BEFORE initI18n(): the canon
  // region is byte-compared, so the hook wraps applyI18n from here.
  {
    const canonApplyI18n = applyI18n;
    applyI18n = (lang) => { canonApplyI18n(lang); afterLanguageApplied(); };
    window.__setLanguage = applyI18n;
  }

  // The settings tooltips, the same way: showTooltip is canon text too.
  // The canon places a tip above or below its anchor, which inside the
  // settings popover is on top of the other settings row. A tip whose
  // anchor is in the popover is moved to the LEFT of the popover, level
  // with its row, its arrow on the right edge at the row's centre.
  {
    const canonShowTooltip = showTooltip;
    showTooltip = (target) => {
      canonShowTooltip(target);
      if (!tooltipEl || target !== tooltipTarget || !tooltipEl.classList.contains('visible')) return;
      const popover = target.closest ? target.closest('#settings-popover') : null;
      if (!popover) return;

      const pop = popover.getBoundingClientRect();
      const row = (target.closest('.settings-row') || target).getBoundingClientRect();
      const tip = tooltipEl.getBoundingClientRect();
      const left = Math.max(TOOLTIP_MARGIN, pop.left - tip.width - TOOLTIP_MARGIN);
      const top = Math.max(TOOLTIP_MARGIN,
                           Math.min(window.innerHeight - tip.height - TOOLTIP_MARGIN, row.top));
      const arrowY = Math.max(10, Math.min(tip.height - 10, row.top + row.height / 2 - top));

      tooltipEl.style.left = `${left}px`;
      tooltipEl.style.top = `${top}px`;
      tooltipEl.dataset.placement = 'left';
      tooltipEl.style.setProperty('--arrow-y', `${arrowY}px`);
    };
  }

  // Language first: the toggles below write their faces through setLabel.
  try { initSettingsPopover(); } catch (e) { console.error('settings popover init failed:', e); }
  try { initI18n(); }           catch (e) { console.error('i18n init failed:', e); }

  KNOB_IDS.forEach((id) => bindKnob(id));
  SELECT_IDS.forEach((id) => bindSelect(id));
  bindToggle('auto_gain');
  bindToggle('sc_listen');
  bindToggle('bypass', { fixedFace: true });
  bindToggle('limiter_enabled', {
    // A pure function of the toggle state: no debounce, nothing that acts
    // on a transient value during a preset load.
    onPaint: (value) => {
      document.getElementById('sec-lim').classList.toggle('dimmed', !value);
      paintCeilingMarker();
      drawTransferCurve();
    },
  });

  // The static curve repaints on parameter change, not per frame.
  ['threshold', 'ratio', 'knee', 'output_gain', 'mix', 'ceiling'].forEach((id) => {
    sliderState[id].valueChangedEvent.addListener(drawTransferCurve);
    sliderState[id].propertiesChangedEvent.addListener(drawTransferCurve);
  });
  toggleState.auto_gain.valueChangedEvent.addListener(drawTransferCurve);
  sliderState.ceiling.valueChangedEvent.addListener(paintCeilingMarker);
  sliderState.ceiling.propertiesChangedEvent.addListener(paintCeilingMarker);

  loadParameterDefaults();       // async; nothing else waits on it

  try { initTipGuards(); }  catch (e) { console.error('tip guard init failed:', e); }   // before the renderer: capture phase, and first
  try { initTooltips(); }   catch (e) { console.error('tooltip init failed:', e); }
  try { initTipsToggle(); } catch (e) { console.error('tips toggle init failed:', e); }

  initPresetBar();               // async; fails alone

  initBackendEvents();
  paintCeilingMarker();
  drawTransferCurve();
  drawHistory();

  // Canvas text keeps the fallback face until the font has loaded.
  if (document.fonts && document.fonts.load) {
    document.fonts.load("11px 'EB Garamond'").then(() => { drawTransferCurve(); drawHistory(); });
  }

  requestAnimationFrame(frame);
  notifyPageReady();
}

// Single call, at the BOTTOM of the module: every binding above is initialised.
init();
