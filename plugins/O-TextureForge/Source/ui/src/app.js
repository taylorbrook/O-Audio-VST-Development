/*
   This file is part of O-TextureForge, an Ouaricon Audio plugin.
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
/*
  ==============================================================================

    O-TextureForge — Main Application (webpack entry)
    Scatter plot, knob controllers, real-time viz

  ==============================================================================
*/

import createScatterplot from 'regl-scatterplot';

// ===== Minimal D3-compatible linear scale (avoids full D3 dependency) =====
function linearScale() {
    let _domain = [0, 1];
    let _range = [0, 1];

    function scale(value) {
        const t = (value - _domain[0]) / (_domain[1] - _domain[0]);
        return _range[0] + t * (_range[1] - _range[0]);
    }

    scale.domain = function(d) {
        if (!arguments.length) return _domain.slice();
        _domain = [d[0], d[1]];
        return scale;
    };

    scale.range = function(r) {
        if (!arguments.length) return _range.slice();
        _range = [r[0], r[1]];
        return scale;
    };

    scale.copy = function() {
        return linearScale().domain(_domain).range(_range);
    };

    return scale;
}

// ===== Constants =====
const ANGLE_MIN = -135;
const ANGLE_RANGE = 270;
const SENSITIVITY = 0.005;

// ===== State =====
let scatterplot = null;
let corpusPoints = null;
let cursorOverlayCtx = null;
let currentCursorX = 0.5;
let currentCursorY = 0.5;
let currentVariation = 0.2;
let scatterViewTransform = null;

// ===== JUCE Bridge (loaded via module script, available globally) =====
function getSliderState(name) {
    return window.__JUCE__ ? window.getSliderState(name) : null;
}

function getComboBoxState(name) {
    return window.__JUCE__ ? window.getComboBoxState(name) : null;
}

function getNativeFunction(name) {
    if (!window.__JUCE__) return () => Promise.resolve(null);
    return window.getNativeFunction(name);
}

// ===== i18n bridge =====
//
// THE BUNDLE CANNOT IMPORT THE LABEL TABLE. `import ... from './i18n.js'` here
// would be resolved by WEBPACK at build time and inlined into app.bundle.js,
// at which point public/js/i18n.js is embedded in the binary, served from
// getResource(), and read by nobody — the table shipped twice and editable in
// only one of the two copies.
//
// So the label runtime lives in public/js/i18n_init.js, a real ES module the
// page loads by src, and it exposes window.__setLabel for exactly this case.
// The canon block carries that export verbatim on all 43 plugins; O-Bitrot
// needs it because its controller is an inline module with nowhere to put an
// export, and this plugin needs it because its controller is a bundle.
//
// An element handed to this function becomes a [data-i18n] element from that
// moment on, so the language-change sweep owns it thereafter. There is no
// second code path and no subscription list that can go stale in the other
// language — the failure contract section 3 exists to prevent.
//
// NO ENGLISH FALLBACK IS SPELLED HERE. Repeating the English string in this
// file would be a second copy of a string that already lives in i18n.js, free
// to drift, and check-i18n assertion 12 would report it as unkeyed prose. If
// the runtime is missing the element shows its KEY, which is visible, greppable
// and unmistakable — a blank control would look like a layout bug instead.
//
// ── WHY THE CALL SITES SPELL window.__setLabel IN FULL ──────────────────────
//
// A local wrapper named setLabel() would read better here and would be WRONG.
// This file is minified into app.bundle.js, and terser mangles a local function
// name to a single letter — so `setLabel(el, 'toast.loadFailed')` becomes
// something like `Z(Q(),"toast.loadFailed")` in the shipped bundle, which is
// the only copy check-i18n can scan. The key is still in there as a literal,
// but nothing marks it as a LABEL REFERENCE, so assertion 15 reports every
// JS-only key as DEAD and assertion 13 cannot see the argument list at all.
//
// Terser does not mangle PROPERTY names, so `window.__setLabel(...)` survives
// minification verbatim — and it is the spelling i18n-extract.js's scanner
// already looks for, because the canon publishes window.__setLabel for exactly
// this "a sibling module writes a localized label" case.
//
// THIS STUB IS A SAFETY NET, NOT THE IMPLEMENTATION. index.html loads
// js/i18n_init.js as a deferred module, which runs AFTER this classic script
// and overwrites the binding with the canon's own setLabel. The stub survives
// only if that module fails to load — the embed-and-serve 404 that check-i18n
// assertion 8 exists to prevent — and then every caption shows its key rather
// than going blank.
if (typeof window.__setLabel !== 'function') {
    window.__setLabel = function (el, key) {
        if (!el) return;
        console.warn('i18n runtime not loaded; showing key for', key);
        el.textContent = key;
    };
}

// Text that arrives from C++ at runtime and cannot be keyed. Clears any key the
// element is still carrying from an earlier localized message, so the next
// language switch does not overwrite the message with a stale caption.
function setRawText(el, text) {
    if (!el) return;
    delete el.dataset.i18n;
    delete el.dataset.i18nVars;
    delete el.dataset.label;
    el.textContent = text;
}

// The placeholder is a fleuron glyph element plus a text span (v1.1.0). Only
// the span is keyed; writing the container with innerHTML, as v1.0.2 did, would
// re-author the glyph on every message and would be a markup path for a
// machine-drafted French string.
function placeholderText() {
    return document.querySelector('.scatter-placeholder .placeholder-text');
}

// ===== Value entry (v1.5.1 — O-Prism attachValueEntry contract) =====

// Scaled (C++ units) -> normalised [0,1], from the LIVE range the relay pushes
// up from C++ (state.properties), never a JS table. Clamped BEFORE the pow():
// a value below `start` would give a negative base and a NaN with a fractional
// skew (GRAIN_SIZE has skew 0.5), which would stick in the parameter.
function scaledToNorm(v, props) {
    const start = props.start, end = props.end;
    const skew = props.skew > 0 ? props.skew : 1;
    if (!(end > start)) return 0;
    const t = Math.min(1, Math.max(0, (v - start) / (end - start)));
    return skew === 1 ? t : Math.pow(t, skew);
}

// Opens an inline editor. formatFn(norm, state) renders the value as text and
// formatFn.parse(text, currentText) converts typed text back to a SCALED value,
// or returns null to reject it. Enter/blur commits, Esc cancels, untouched text
// is never written back, and a commit is one host gesture.
//
// valueEl is normally the readout: the input is overlaid on it and the readout
// keeps its (transparent) text, so nothing moves. When the target is the DIAL
// itself (a knob whose readout renders blank), the input floats centred over
// the dial (.on-dial) and the dial's own content is left untouched.
function attachValueEntry(valueEl, state, formatFn) {
    if (!valueEl || !state) return;
    if (typeof formatFn !== 'function' || typeof formatFn.parse !== 'function') return;
    if (valueEl.dataset.editing === '1') return;   // already open

    const onDial = valueEl.classList.contains('knob');
    const currentText = onDial
        ? formatFn(state.getNormalisedValue(), state)
        : valueEl.textContent;
    const prevPosition = valueEl.style.position;
    const prevColor = valueEl.style.color;
    // Ink read BEFORE the readout goes transparent, or `inherit` would be invisible.
    const inkColor = getComputedStyle(valueEl).color;

    const input = document.createElement('input');
    input.type = 'text';
    input.className = onDial ? 'knob-value-input on-dial' : 'knob-value-input';
    input.value = currentText;
    input.spellcheck = false;
    input.autocomplete = 'off';
    input.style.color = inkColor;

    valueEl.dataset.editing = '1';
    if (!onDial) {
        valueEl.style.position = 'relative';
        valueEl.style.color = 'transparent';
    }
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
        if (!onDial) {
            valueEl.style.position = prevPosition;
            valueEl.style.color = prevColor;
            // Re-render from live state: it may have moved while updates were held.
            valueEl.textContent = formatFn(state.getNormalisedValue(), state);
        }
    };

    const commit = () => {
        if (closed) return;
        if (input.value === currentText) { close(); return; }
        const scaled = formatFn.parse(input.value, currentText);
        if (scaled !== null && isFinite(scaled)) {
            // setNormalisedValue() snaps to the interval and clamps internally.
            state.sliderDragStarted();
            state.setNormalisedValue(scaledToNorm(scaled, state.properties || {}));
            state.sliderDragEnded();
        }
        close();
    };

    input.addEventListener('keydown', (e) => {
        e.stopPropagation();   // keep digits away from global key handling
        if (e.key === 'Enter') { e.preventDefault(); commit(); }
        else if (e.key === 'Escape') { e.preventDefault(); close(); }
    });
    input.addEventListener('blur', commit);
    // The field can sit inside the knob's drag target — never start a drag.
    input.addEventListener('pointerdown', (e) => e.stopPropagation());
    input.addEventListener('mousedown', (e) => e.stopPropagation());
    input.addEventListener('dblclick', (e) => e.stopPropagation());
    input.addEventListener('wheel', (e) => e.stopPropagation());
}

// ===== Knob Controller =====
// formatter renders the readout; entryFormatter (defaults to formatter) is what
// the value-entry field shows and parses — it differs only for the knobs whose
// readout is deliberately blank (grainSize, grainDensity, outputGain).
function setupKnob(paramId, sliderState, formatter, defaultNorm, entryFormatter = formatter) {
    const knobEl = document.querySelector(`.knob[data-param="${paramId}"]`);
    if (!knobEl || !sliderState) return;

    const indicator = knobEl.querySelector('.knob-indicator');
    const valueEl = document.querySelector(`[data-value="${paramId}"]`);
    let isDragging = false;
    let lastY = 0;

    function updateDisplay(norm) {
        const angle = ANGLE_MIN + norm * ANGLE_RANGE;
        if (indicator) indicator.style.transform = `rotate(${angle}deg)`;
        // Skipped while the value-entry field is open, or it would be wiped.
        if (valueEl && valueEl.dataset.editing !== '1') valueEl.textContent = formatter(norm);
    }

    sliderState.valueChangedEvent.addListener(() => {
        updateDisplay(sliderState.getNormalisedValue());
    });

    sliderState.propertiesChangedEvent.addListener(() => {
        updateDisplay(sliderState.getNormalisedValue());
    });

    // v1.5.1: Alt/Option-click resets to the default, one host gesture.
    // CAPTURE phase on the knob's group (an ancestor of the drag target), on
    // `mousedown` — the event the drag starts on — so it runs first and
    // stopPropagation() keeps the drag from starting. A press inside an open
    // entry field is left alone.
    (knobEl.parentElement || knobEl).addEventListener('mousedown', (e) => {
        if (!e.altKey) return;
        if (e.target && e.target.classList && e.target.classList.contains('knob-value-input')) return;
        e.preventDefault();
        e.stopPropagation();
        sliderState.sliderDragStarted();
        sliderState.setNormalisedValue(defaultNorm);
        sliderState.sliderDragEnded();
    }, true);

    knobEl.addEventListener('mousedown', (e) => {
        isDragging = true;
        lastY = e.clientY;
        sliderState.sliderDragStarted();
        e.preventDefault();
    });

    document.addEventListener('mousemove', (e) => {
        if (!isDragging) return;
        const deltaY = lastY - e.clientY;
        const norm = sliderState.getNormalisedValue();
        const newNorm = Math.max(0, Math.min(1, norm + deltaY * SENSITIVITY));
        sliderState.setNormalisedValue(newNorm);
        lastY = e.clientY;
    });

    document.addEventListener('mouseup', () => {
        if (isDragging) {
            isDragging = false;
            sliderState.sliderDragEnded();
        }
    });

    // v1.5.1: double-click (on the dial or its readout) opens inline value
    // entry; it never writes the parameter itself. A blank readout has nothing
    // to overlay, so the field opens over the dial instead.
    knobEl.addEventListener('dblclick', (e) => {
        if (e.altKey) return;
        e.preventDefault();
        const showsText = valueEl && valueEl.textContent.trim() !== '';
        attachValueEntry(showsText ? valueEl : knobEl, sliderState, entryFormatter);
    });
    if (valueEl) {
        valueEl.addEventListener('dblclick', (e) => {
            if (e.altKey) return;
            if (valueEl.textContent.trim() === '') return;
            attachValueEntry(valueEl, sliderState, entryFormatter);
        });
    }

    // Initial display
    updateDisplay(sliderState.getNormalisedValue());
}

// ===== MIDI Mode Dropdown =====
function setupMidiMode(comboState) {
    const selectEl = document.getElementById('midi-mode');
    if (!selectEl || !comboState) return;

    comboState.valueChangedEvent.addListener(() => {
        selectEl.selectedIndex = comboState.getChoiceIndex();
    });

    comboState.propertiesChangedEvent.addListener(() => {
        // Populate options from backend
        selectEl.innerHTML = '';
        if (comboState.properties.choices) {
            comboState.properties.choices.forEach((choice, i) => {
                const opt = document.createElement('option');
                opt.value = i;
                opt.textContent = choice;
                selectEl.appendChild(opt);
            });
        }
        selectEl.selectedIndex = comboState.getChoiceIndex();
    });

    selectEl.addEventListener('change', () => {
        comboState.setChoiceIndex(parseInt(selectEl.value));
    });
}

// ===== Scatter Plot =====
function initScatterPlot(data) {
    const canvas = document.getElementById('scatter-canvas');
    if (!canvas) return;

    // Hide placeholder
    const placeholder = document.querySelector('.scatter-placeholder');
    if (placeholder) placeholder.style.display = 'none';

    corpusPoints = data;

    // v1.9.0: the page can now draw a corpus twice (the status pull at init and
    // the corpusLoaded event), so a previous plot is torn down first rather
    // than left holding the canvas's WebGL context.
    disposeScatterPlot();

    try {
        scatterplot = createScatterplot({
            canvas,
            width: canvas.clientWidth,
            height: canvas.clientHeight,
            xScale: linearScale().domain([0, 1]).range([0, canvas.clientWidth]),
            yScale: linearScale().domain([0, 1]).range([canvas.clientHeight, 0]),
            pointSize: 4,
            opacity: 0.75,
            backgroundColor: [0, 0, 0, 0],
            showReticle: false,
            deselectOnDblClick: true,
            deselectOnEscape: true,
            mouseMode: 'panZoom',
        });

        // Earth-tone color mapping
        scatterplot.set({
            pointColor: ['#8B6914', '#C9A27B', '#A0522D', '#6B8E4E'],
            pointColorActive: '#6B8E4E',
            pointColorHover: '#C9A27B',
            pointSize: [3, 8],
            opacityInactiveMax: 0.4,
            colorBy: 'valueA',
            sizeBy: 'valueB',
        });

        // Draw points: [x, y, pitchNorm (color), energyNorm (size)]
        scatterplot.draw(data, {
            zDataType: 'continuous',
            wDataType: 'continuous',
        });

        // Click to select grain
        scatterplot.subscribe('select', ({ points }) => {
            if (points.length > 0) {
                const grainIdx = points[0];
                const selectGrain = getNativeFunction('selectGrain');
                selectGrain(grainIdx);

                // Also update scatter position from point coordinates
                if (corpusPoints && corpusPoints[grainIdx]) {
                    const pt = corpusPoints[grainIdx];
                    const setPos = getNativeFunction('setScatterPosition');
                    setPos(pt[0], pt[1]);
                }
            }
        });

        // Track view changes for cursor overlay coordinate mapping
        scatterplot.subscribe('view', ({ camera, xScale, yScale }) => {
            scatterViewTransform = { camera, xScale, yScale };
        });

    } catch (err) {
        console.error('Failed to initialize scatter plot:', err);
        if (placeholder) {
            placeholder.style.display = 'block';
            window.__setLabel(placeholderText(), 'placeholder.webglUnavailable');
        }
    }
}

function disposeScatterPlot() {
    if (!scatterplot) return;
    try { scatterplot.destroy(); } catch (e) {}
    scatterplot = null;
}

// ===== Active Grain Visualization =====
function updateActiveGrains(activeIndices) {
    if (!scatterplot || !activeIndices || activeIndices.length === 0) return;
    scatterplot.select(activeIndices, { preventEvent: true });
}

// ===== Cursor Crosshair + Radius Circle =====
function initCursorOverlay() {
    const canvas = document.getElementById('cursor-overlay');
    if (!canvas) return;

    const dpr = window.devicePixelRatio || 1;
    const w = canvas.clientWidth;
    const h = canvas.clientHeight;
    canvas.width = Math.round(w * dpr);
    canvas.height = Math.round(h * dpr);
    cursorOverlayCtx = canvas.getContext('2d');
}

function drawCursor(cx, cy, variation) {
    if (!cursorOverlayCtx) return;

    const ctx = cursorOverlayCtx;
    const canvas = ctx.canvas;
    const dpr = window.devicePixelRatio || 1;
    const w = canvas.clientWidth;
    const h = canvas.clientHeight;
    if (w === 0 || h === 0) return;

    // Sync backing store if canvas was resized
    const bw = Math.round(w * dpr);
    const bh = Math.round(h * dpr);
    if (canvas.width !== bw || canvas.height !== bh) {
        canvas.width = bw;
        canvas.height = bh;
    }

    // DPR transform: draw in CSS pixel coordinates, scale to backing store
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    ctx.clearRect(0, 0, w, h);

    // Map data coordinates to CSS pixel coordinates using scatter plot's view transform
    let px, py;
    if (scatterViewTransform && typeof scatterViewTransform.xScale === 'function') {
        px = scatterViewTransform.xScale(cx);
        py = scatterViewTransform.yScale(cy);
    } else {
        // Fallback before scatter plot is initialized
        px = cx * w;
        py = (1 - cy) * h;
    }

    // Compute radius in CSS pixel space using the scale transform
    let radius;
    if (scatterViewTransform && typeof scatterViewTransform.xScale === 'function') {
        const edge = scatterViewTransform.xScale(cx + variation * 0.5);
        radius = Math.abs(edge - px);
    } else {
        radius = variation * Math.min(w, h) * 0.3;
    }

    // Crosshair lines
    ctx.strokeStyle = 'rgba(139, 105, 20, 0.6)';
    ctx.lineWidth = 1;
    ctx.setLineDash([4, 4]);

    ctx.beginPath();
    ctx.moveTo(px, 0);
    ctx.lineTo(px, h);
    ctx.stroke();

    ctx.beginPath();
    ctx.moveTo(0, py);
    ctx.lineTo(w, py);
    ctx.stroke();

    // Radius circle
    ctx.setLineDash([]);
    ctx.strokeStyle = 'rgba(139, 105, 20, 0.4)';
    ctx.lineWidth = 1.5;
    ctx.beginPath();
    ctx.arc(px, py, radius, 0, Math.PI * 2);
    ctx.stroke();

    // Center dot
    ctx.fillStyle = '#8B6914';
    ctx.beginPath();
    ctx.arc(px, py, 3, 0, Math.PI * 2);
    ctx.fill();
}

// ===== Toast / Notification =====
// Two arms, deliberately. showToastNode() is the localized path: the caller
// passes a writer that names its key as a LITERAL, because a helper forwarding
// a `key` variable into window.__setLabel would be a computed key, which
// check-i18n assertion 13 rejects — a computed key cannot be checked, and a raw
// copy string there would ship English. showToast() takes text that arrived
// from C++ and cannot be keyed at all — see the loadFailed listener and the
// I18N_EXEMPT entry for 'Unsupported format: '.
function showToast(message, duration) {
    showToastNode(duration, (el) => setRawText(el, message));
}

function showToastNode(duration, write) {
    duration = duration || 4000;
    let toast = document.getElementById('toast-notification');
    if (!toast) {
        toast = document.createElement('div');
        toast.id = 'toast-notification';
        toast.style.cssText = 'position:fixed;bottom:20px;left:50%;transform:translateX(-50%);' +
            'background:rgba(43,43,43,0.95);color:#C9A27B;padding:10px 20px;border-radius:6px;' +
            'font-family:inherit;font-size:13px;z-index:1000;transition:opacity 0.3s;border:1px solid #8B6914;';
        document.body.appendChild(toast);
    }
    write(toast);
    toast.style.opacity = '1';
    toast.style.display = 'block';
    clearTimeout(toast._timer);
    toast._timer = setTimeout(function() {
        toast.style.opacity = '0';
        setTimeout(function() { toast.style.display = 'none'; }, 300);
    }, duration);
}

// ===== File Size Warning Overlay =====
function showFileSizeWarning(sizeMB) {
    let overlay = document.getElementById('file-size-overlay');
    if (!overlay) {
        overlay = document.createElement('div');
        overlay.id = 'file-size-overlay';
        overlay.style.cssText = 'position:fixed;top:0;left:0;width:100%;height:100%;' +
            'background:rgba(0,0,0,0.7);display:flex;align-items:center;justify-content:center;z-index:999;';
        overlay.innerHTML = '<div style="background:#2B2B2B;border:1px solid #8B6914;border-radius:8px;' +
            'padding:24px;text-align:center;max-width:320px;color:#C9A27B;font-family:inherit;">' +
            '<p id="file-size-msg" style="margin:0 0 16px;font-size:14px;"></p>' +
            '<button id="btn-load-anyway" style="background:#8B6914;color:#F5E6D3;border:none;' +
            'padding:8px 16px;border-radius:4px;cursor:pointer;margin-right:8px;font-size:13px;"></button>' +
            '<button id="btn-cancel-load" style="background:transparent;color:#C9A27B;border:1px solid #C9A27B;' +
            'padding:8px 16px;border-radius:4px;cursor:pointer;font-size:13px;"></button></div>';
        document.body.appendChild(overlay);

        // v1.1.0: the two captions are set through the label table rather than
        // authored into the innerHTML above. The markup is structure and inline
        // style only; no prose survives in it.
        window.__setLabel(document.getElementById('btn-load-anyway'), 'dialog.loadAnyway');
        window.__setLabel(document.getElementById('btn-cancel-load'), 'action.cancel');

        document.getElementById('btn-load-anyway').addEventListener('click', function() {
            overlay.style.display = 'none';
            var confirmLoad = getNativeFunction('confirmLargeLoad');
            confirmLoad();
        });
        document.getElementById('btn-cancel-load').addEventListener('click', function() {
            overlay.style.display = 'none';
        });
    }
    // COMPOSED, with the number as a {size} token rather than string
    // concatenation: the French word order differs and the unit symbol is Mo,
    // so the sentence has to be authored as one string per language. The value
    // itself stays a readout and is not translated (D-03).
    window.__setLabel(document.getElementById('file-size-msg'), 'dialog.largeFile',
             { size: sizeMB.toFixed(1) });
    overlay.style.display = 'flex';
}

// ===== UMAP Progress =====
function updateUmapProgress(progress) {
    const container = document.querySelector('.umap-progress-container');
    const fill = document.querySelector('.umap-progress-fill');
    if (!container || !fill) return;

    if (progress >= 0 && progress < 1) {
        container.classList.add('active');
        fill.style.width = (progress * 100) + '%';

        // Show cancel button
        let cancelBtn = document.getElementById('umap-cancel-btn');
        if (!cancelBtn) {
            cancelBtn = document.createElement('button');
            cancelBtn.id = 'umap-cancel-btn';
            window.__setLabel(cancelBtn, 'action.cancel');
            cancelBtn.style.cssText = 'position:absolute;right:8px;top:50%;transform:translateY(-50%);' +
                'background:transparent;color:#C9A27B;border:1px solid #C9A27B;border-radius:3px;' +
                'padding:2px 8px;font-size:11px;cursor:pointer;';
            cancelBtn.addEventListener('click', function() {
                var cancelUmap = getNativeFunction('cancelUmap');
                cancelUmap();
            });
            container.style.position = 'relative';
            container.appendChild(cancelBtn);
        }
        cancelBtn.style.display = 'block';
    } else {
        container.classList.remove('active');
        var cancelBtn2 = document.getElementById('umap-cancel-btn');
        if (cancelBtn2) cancelBtn2.style.display = 'none';
    }
}

// ===== PCA -> UMAP Transition =====
function transitionToUmap(newPoints) {
    if (!scatterplot || !newPoints) return;

    corpusPoints = newPoints;
    scatterplot.draw(newPoints, {
        transition: true,
        transitionDuration: 1500,
    });
}

// ===== Event Listeners from C++ =====
function listenForEvents() {
    if (!window.__JUCE__) return;

    // Corpus loaded event
    window.__JUCE__.backend.addEventListener('corpusLoaded', (event) => {
        const getCorpusData = getNativeFunction('getCorpusData');
        getCorpusData().then((data) => {
            if (data) {
                const points = JSON.parse(data);
                if (points.length === 0) {
                    // Empty corpus — keep placeholder visible
                    const placeholder = document.querySelector('.scatter-placeholder');
                    if (placeholder) {
                        placeholder.style.display = 'block';
                        // The same key the drop zone carries: one sentence, one
                        // entry, rather than two copies free to drift apart.
                        window.__setLabel(placeholderText(), 'label.dropZone');
                    }
                    return;
                }
                initScatterPlot(points);
            }
        });
    });

    // Real-time viz update (30Hz)
    window.__JUCE__.backend.addEventListener('vizUpdate', (event) => {
        try {
            const viz = typeof event === 'string' ? JSON.parse(event) : event;
            currentCursorX = viz.cx;
            currentCursorY = viz.cy;
            drawCursor(currentCursorX, currentCursorY, currentVariation);

            // Highlight active grains
            if (viz.g && viz.g.length > 0) {
                const indices = viz.g.map(g => g.i);
                updateActiveGrains(indices);
            }
        } catch (e) {
            // Silent fail on parse errors
        }
    });

    // UMAP progress
    window.__JUCE__.backend.addEventListener('umapProgress', (event) => {
        try {
            const data = typeof event === 'string' ? JSON.parse(event) : event;
            updateUmapProgress(data.progress);
        } catch (e) {}
    });

    // UMAP complete
    window.__JUCE__.backend.addEventListener('umapComplete', (event) => {
        try {
            const data = typeof event === 'string' ? JSON.parse(event) : event;
            updateUmapProgress(1.0);
            if (data) {
                const points = Array.isArray(data) ? data : JSON.parse(data);
                transitionToUmap(points);
            }
        } catch (e) {}
    });

    // UMAP cancelled — PCA layout preserved
    window.__JUCE__.backend.addEventListener('umapCancelled', () => {
        updateUmapProgress(1.0);
        showToastNode(3000, (el) => window.__setLabel(el, 'toast.umapCancelled'));
    });

    // Load failed — invalid file format
    window.__JUCE__.backend.addEventListener('loadFailed', (event) => {
        try {
            const data = typeof event === 'string' ? JSON.parse(event) : event;
            // A reason supplied by C++ is shown VERBATIM and is not localized:
            // it is authored in CorpusLoader.cpp and reaches the page as an
            // opaque string. Only the page-side fallback is keyed.
            if (data.reason) showToast(data.reason, 5000);
            else showToastNode(5000, (el) => window.__setLabel(el, 'toast.loadFailed'));
        } catch (e) {}
    });

    // File size warning
    window.__JUCE__.backend.addEventListener('fileSizeWarning', (event) => {
        try {
            const data = typeof event === 'string' ? JSON.parse(event) : event;
            showFileSizeWarning(data.sizeMB);
        } catch (e) {}
    });

    // v1.9.0: the corpus reference. Pushed whenever the processor's status
    // revision moves; the same payload is PULLED once at init
    // (initCorpusStatus), so a reopened editor shows a corpus that went
    // missing while it was closed. Replaces 1.8.1's one-shot corpusMissing.
    window.__JUCE__.backend.addEventListener('corpusStatus', (event) => {
        try {
            const st = typeof event === 'string' ? JSON.parse(event) : event;
            renderCorpusStatus(st, true);
        } catch (e) {}
    });
}

// ===== Corpus reference: missing / Locate / Embed (v1.9.0) =====
let lastCorpusStatus = null;

function showMissingPlaceholder(st) {
    const placeholder = document.querySelector('.scatter-placeholder');
    if (!placeholder) return;
    disposeScatterPlot();
    corpusPoints = null;
    placeholder.style.display = 'block';
    // The path is normalised at the payload boundary (JSON hygiene over a
    // value that crossed a process boundary). One literal key per reason: the
    // sentence is authored around each case, never selected inside an argument.
    const missingPath = String(st.path || '');
    if (st.reason === 'differentFile') {
        window.__setLabel(placeholderText(), 'placeholder.fileChanged', { path: missingPath });
    } else if (st.reason === 'unreadable') {
        window.__setLabel(placeholderText(), 'placeholder.fileUnreadable', { path: missingPath });
    } else {
        window.__setLabel(placeholderText(), 'placeholder.fileNotFound', { path: missingPath });
    }
}

function renderEmbedStatus(st) {
    const toggle = document.getElementById('embed-toggle');
    const status = document.getElementById('embed-status');
    if (!toggle || !status) return;

    const loaded = st.state === 'loaded';
    toggle.disabled = !loaded;
    toggle.setAttribute('aria-pressed', loaded && st.embed ? 'true' : 'false');

    // {size} is a readout: the embedded FLAC in MB, one decimal.
    const size = ((Number(st.bytes) || 0) / (1024 * 1024)).toFixed(1);
    let warn = false;
    if (st.state === 'missing') {
        warn = true;
        window.__setLabel(status, 'embed.missing');
    } else if (st.state === 'resolving') {
        window.__setLabel(status, 'embed.resolving');
    } else if (!loaded) {
        window.__setLabel(status, 'embed.noCorpus');
    } else if (st.embedding) {
        window.__setLabel(status, 'embed.working');
    } else if (!st.embed) {
        // Not saved: a warning only when nothing else holds the audio.
        warn = !st.fileExists;
        window.__setLabel(status, 'embed.off');
    } else if (st.tooLarge) {
        warn = true;
        window.__setLabel(status, 'embed.tooLarge');
    } else if (st.embedFailed) {
        warn = true;
        window.__setLabel(status, 'embed.failed');
    } else if (st.embedded && st.source === 'embedded' && !st.fileExists) {
        window.__setLabel(status, 'embed.fromCopy', { size });
    } else if (st.embedded) {
        window.__setLabel(status, 'embed.saved', { size });
    } else {
        window.__setLabel(status, 'embed.working');
    }
    status.classList.toggle('warn', warn);
}

function renderCorpusStatus(st, fromPush) {
    if (!st || typeof st !== 'object') return;
    const prev = lastCorpusStatus;
    lastCorpusStatus = st;

    const locate = document.getElementById('locate-btn');
    if (locate) locate.hidden = st.state !== 'missing';

    if (st.state === 'missing') {
        showMissingPlaceholder(st);
    } else if (st.state === 'loaded' && !fromPush && !scatterplot) {
        // Opened on a corpus that is already playing: draw it now (1.8.1 drew
        // only on the corpusLoaded event, so a reopened editor showed the
        // drop-to-begin invitation over a playing corpus).
        getNativeFunction('getCorpusData')().then((data) => {
            if (!data) return;
            const points = JSON.parse(data);
            if (points.length > 0) initScatterPlot(points);
        });
    }

    // Locate loaded different audio: said once, on the push that reports it.
    if (fromPush && st.state === 'loaded' && st.hashMismatch
        && !(prev && prev.hashMismatch && prev.path === st.path)) {
        showToastNode(6000, (el) => window.__setLabel(el, 'toast.relinkMismatch'));
    }

    renderEmbedStatus(st);
}

function initCorpusStatus() {
    getNativeFunction('getCorpusStatus')().then((json) => {
        if (!json) return;
        try { renderCorpusStatus(typeof json === 'string' ? JSON.parse(json) : json, false); } catch (e) {}
    });

    const toggle = document.getElementById('embed-toggle');
    if (toggle) {
        toggle.addEventListener('click', () => {
            if (toggle.disabled) return;
            const on = toggle.getAttribute('aria-pressed') !== 'true';
            toggle.setAttribute('aria-pressed', on ? 'true' : 'false');   // optimistic; the push confirms
            getNativeFunction('setCorpusEmbed')(on).then((json) => {
                if (!json) return;
                try { renderCorpusStatus(typeof json === 'string' ? JSON.parse(json) : json, true); } catch (e) {}
            });
        });
    }

    const locate = document.getElementById('locate-btn');
    if (locate) {
        // The placeholder's own click browses for a NEW file; Locate must not
        // fall through to it.
        locate.addEventListener('click', (e) => {
            e.stopPropagation();
            getNativeFunction('locateCorpus')();
        });
    }
}

// ===== Formatters =====
const fmtPercent = (n) => Math.round(n * 100) + '%';

// ----- Value-entry parsers (v1.5.1): display text -> SCALED value, or null -----
// First signed decimal in the string, or null if there isn't one.
const numOf = (t) => {
    const m = String(t).match(/-?\d*\.?\d+/);
    if (!m) return null;
    const v = parseFloat(m[0]);
    return isFinite(v) ? v : null;
};
const parseDirect = (t) => numOf(t);
const parsePercent = (t) => { const v = numOf(t); return v === null ? null : v / 100; };

// 0..1 params shown as 0-100%.
fmtPercent.parse = parsePercent;
// CROSSFADE is scaled 0..100 % in C++, so its readout IS the scaled value.
const fmtPercentScaled = (n) => fmtPercent(n);
fmtPercentScaled.parse = parseDirect;

// v1.8.0: a skewed % param. The readout is the SCALED value, from the live C++
// range the relay pushes (state.properties), never norm * 100. `fallback` is the
// C++ range, used only until the properties arrive (or under a bridge that has
// none) — the inverse of scaledToNorm above.
const fmtScaledPercent = (state, fallback) => {
    const f = (n) => {
        const p = (state && state.properties && state.properties.end > state.properties.start)
            ? state.properties : fallback;
        const skew = p.skew > 0 ? p.skew : 1;
        const v = p.start + (p.end - p.start) * Math.pow(Math.min(1, Math.max(0, n)), 1 / skew);
        return Math.round(v) + '%';
    };
    f.parse = parseDirect;
    return f;
};

// Entry-only formatters for the three knobs whose readout renders blank.
// They read the live scaled value (GRAIN_SIZE is skewed, so norm -> ms needs
// the C++ range, which getScaledValue() applies).
const fmtGrainSizeEntry = (n, s) => `${s.getScaledValue().toFixed(1)} ms`;
fmtGrainSizeEntry.parse = (t) => {
    const v = numOf(t);
    if (v === null) return null;
    const str = String(t);
    return (/s/i.test(str) && !/ms/i.test(str)) ? v * 1000 : v;   // explicit "s" = seconds
};
const fmtDensityEntry = (n, s) => String(Math.round(s.getScaledValue()));
fmtDensityEntry.parse = parseDirect;   // snapped to the int step by setNormalisedValue
const fmtGainEntry = (n, s) => `${s.getScaledValue().toFixed(1)} dB`;
fmtGainEntry.parse = (t) => {
    const str = String(t).trim();
    if (/^-?\s*inf|^off$/i.test(str)) return -60;   // range start
    return numOf(str);
};
const fmtDb = (n) => {
    // Params have getNormalisedValue 0-1, but display needs scaled value
    // For -60..+12 range, use scaled
    return '';  // Value comes from propertiesChanged
};

// ===== File Browse =====
function setupFileBrowse() {
    const browseForFile = getNativeFunction('browseForFile');

    // Click on drop zone opens file browser
    const dropZone = document.getElementById('drop-zone');
    if (dropZone) {
        dropZone.style.cursor = 'pointer';
        dropZone.addEventListener('click', () => browseForFile());
    }

    // Click on scatter placeholder opens file browser
    const placeholder = document.querySelector('.scatter-placeholder');
    if (placeholder) {
        placeholder.style.cursor = 'pointer';
        placeholder.addEventListener('click', () => browseForFile());
    }
}

// ===== Initialization =====
document.addEventListener('DOMContentLoaded', () => {
    // Wait for JUCE bridge
    const initInterval = setInterval(() => {
        if (!window.__JUCE__) return;
        clearInterval(initInterval);

        // Import functions from JUCE bridge module (already loaded as module script)
        // The bridge auto-creates slider/combobox states from initialisationData

        // Setup macro knobs (right panel)
        setupKnob('energy', window.getSliderState('energy'), fmtPercent, 0.5);
        setupKnob('brightness', window.getSliderState('brightness'), fmtPercent, 0.5);
        setupKnob('texture', window.getSliderState('texture'), fmtPercent, 0.5);
        setupKnob('scatterX', window.getSliderState('scatterX'), fmtPercent, 0.5);
        setupKnob('scatterY', window.getSliderState('scatterY'), fmtPercent, 0.5);
        setupKnob('variation', window.getSliderState('variation'), fmtPercent, 0.2);

        // Setup bottom strip knobs
        setupKnob('position', window.getSliderState('position'), fmtPercent, 0.0);
        // GRAIN_SIZE 10..500 ms, skew 0.5: 50 ms -> sqrt(40/490) = 0.2857
        // (v1.5.1; was 0.08, the LINEAR position, which reset to ~13 ms).
        setupKnob('grainSize', window.getSliderState('grainSize'), (n) => '', 0.2857, fmtGrainSizeEntry);
        setupKnob('grainDensity', window.getSliderState('grainDensity'), (n) => '', 0.109, fmtDensityEntry);
        setupKnob('crossfade', window.getSliderState('crossfade'), fmtPercentScaled, 0.5);
        // OUTPUT_GAIN -60..+12 dB: -6 dB -> 54/72 = 0.75 (v1.5.1; was 0.833 = 0 dB).
        setupKnob('outputGain', window.getSliderState('outputGain'), (n) => '', 0.75, fmtGainEntry);

        // v1.8.0: steerable descriptor weights, 0..400 % with skew 0.5 (100 % =
        // norm 0.5, the dial's centre), and the pick controls, 0..100 % linear.
        for (const id of ['weightEnergy', 'weightBrightness', 'weightTexture', 'weightTimbre']) {
            const st = window.getSliderState(id);
            setupKnob(id, st, fmtScaledPercent(st, { start: 0, end: 400, skew: 0.5 }), 0.5);
        }
        setupKnob('pickSpread', window.getSliderState('pickSpread'), fmtPercentScaled, 0.0);
        setupKnob('repeatAvoid', window.getSliderState('repeatAvoid'), fmtPercentScaled, 0.0);

        // Setup MIDI mode dropdown
        setupMidiMode(window.getComboBoxState('midiMode'));

        // Track variation param for cursor radius
        const variationState = window.getSliderState('variation');
        if (variationState) {
            variationState.valueChangedEvent.addListener(() => {
                currentVariation = variationState.getNormalisedValue();
            });
        }

        // Initialize cursor overlay
        initCursorOverlay();

        // Setup file browse click handlers
        setupFileBrowse();

        // Listen for C++ events
        listenForEvents();

        // v1.9.0: the corpus reference (pull once; pushes follow)
        initCorpusStatus();

    }, 50);
});

// Export for potential external use
window.TextureForgeUI = {
    initScatterPlot,
    updateActiveGrains,
    transitionToUmap,
    updateUmapProgress,
};
