#!/usr/bin/env node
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
/*
  ==============================================================================

    O-AmbiComp - UI binding probe (Stage 3 plan, T9; bridge parity)

    The generic UI stub does not reject an unknown native-function name or an
    unknown state name, so a page rendered through it proves layout and text,
    not that a control is wired. This probe is the census the stub does not
    run. Three sides are compared:

      C++    Source/AmbiCompParamIds.h   kParams: the 19 (id, type) rows the
                                         editor builds its relays from
             Source/PluginEditor.cpp     one relay per row by type (the loop
                                         over kParams), every relay array
                                         registered and attached; the set of
                                         withNativeFunction names
      page   Source/ui/public            every state the page REQUESTS at
             (served, headless)          boot (getSliderState / getToggleState
                                         / getComboBoxState) and every native
                                         name it asks for; the [data-param]
                                         elements and their control kind

    Rows (19 + the structural ones): each kParams row has a page state of the
    matching type and a [data-param] control of the matching kind; the page
    requests no state and carries no control outside the 19; every native
    name the page calls (seen at boot, and every literal in its scripts) is
    registered in PluginEditor.cpp.

    Phase 3.2 (T15) adds, on the same served page at device pixel ratio 2:

      DRIVE    each of the 19 states is moved FROM THE STUB (what host
               automation and a preset load do) and the control is read back:
               dial angle, readout text, toggle face, select index. Each knob
               readout must equal getScaledValue() formatted by THIS file's
               own format table (not the page's).
      CONTROL  each control is moved BY THE USER GESTURE (arrow key, click,
               select) and the stub state is read back. Value entry: typed
               text lands as the scaled value; "off" and 0 on the two
               filters; Escape cancels; a press on another dial commits;
               Alt-click resets to the getParamDefaults value; double-click
               opens the field and does not reset.
      OFF      the two filter readouts: Off at 0, Off at 20 kHz on sc_lpf,
               and 0.1...0.4 Hz never read "0 Hz".
      HEADER   the three status forms from ambiStatus events, and the widest
               form (French, order 7, 64 channels, detector W) inside its
               pinned box.
      METERS   one ambiMeters frame from the stub: the four columns, their
               readouts, the ceiling marker and the dot position (pixels of
               the dot canvas) are read back; the idle frame hides the dot;
               limiter off idles its column.
      STATES   tests/i18n-states.json holds the expected states, in order
               (the state-count pin: a new state goes LAST and bumps it).

    usage: node tests/ui_binding_probe.js [--root <repo root>]
           --root: a scratch tree holding plugins/O-AmbiComp (negative
           controls); default is the repository this file sits in.
    Exit: 0 = every row passed; 1 = a row failed; 77 = Playwright could not be
    resolved and NOTHING was verified (not a pass).

  ==============================================================================
*/
'use strict';

const fs = require('fs');
const path = require('path');

const REAL_REPO = path.resolve(__dirname, '..', '..', '..');
const argv = process.argv.slice(2);
const rootArg = argv.indexOf('--root');
const repoRoot = rootArg >= 0 ? path.resolve(argv[rootArg + 1]) : REAL_REPO;

// The tooling always comes from the real repository; only the plugin tree
// under test moves with --root.
const S = require(path.join(REAL_REPO, 'scripts', 'serve-ui.js'));

const PLUGIN = 'O-AmbiComp';

// tests/i18n-states.json: the pin. check-ui-labels flips every toggle after
// each state and never restores it, so a state inserted mid-file breaks the
// ones after it. A new state is appended LAST and this list grows with it.
const EXPECTED_STATES = [
    'auto_gain ON', 'sc_listen ON', 'limiter OFF', 'bypass ON',
    'header: order 7 / 64 ch', 'header: clamped detector order', 'header: not ambisonic',
    'settings popover open', 'preset dropdown open',
    'factory preset names',
];
const pluginRoot = path.join(repoRoot, 'plugins', PLUGIN);
const read = (rel) => fs.readFileSync(path.join(pluginRoot, rel), 'utf8');

let failed = 0, passed = 0;
function check(ok, desc, detail) {
    if (ok) { passed++; console.log(`  ok    ${desc}`); }
    else    { failed++; console.log(`  FAIL  ${desc}${detail ? ' — ' + detail : ''}`); }
}

// ── C++ side ────────────────────────────────────────────────────────────────

function readKParams() {
    const text = read('Source/AmbiCompParamIds.h');
    const ids = {};
    for (const m of text.matchAll(/inline constexpr const char\* (\w+)\s*=\s*"([^"]+)";/g)) ids[m[1]] = m[2];
    const body = text.slice(text.indexOf('kParams\n{{'));
    const rows = [];
    for (const m of body.matchAll(/\{ ParamIDs::(\w+),\s*"[^"]*",\s*ParamType::(\w+),/g))
        rows.push({ id: ids[m[1]] || `?${m[1]}`, type: m[2] });
    return rows;
}

function stripCppComments(src) {
    return src.replace(/\/\*[\s\S]*?\*\//g, '').replace(/\/\/[^\n]*/g, '');
}

const KIND = {
    Float:  { relay: 'WebSliderRelay',       attachment: 'WebSliderParameterAttachment',       array: 'sliderRelays', state: 'sliders', control: 'knob' },
    Bool:   { relay: 'WebToggleButtonRelay', attachment: 'WebToggleButtonParameterAttachment', array: 'toggleRelays', state: 'toggles', control: 'toggle' },
    Choice: { relay: 'WebComboBoxRelay',     attachment: 'WebComboBoxParameterAttachment',     array: 'comboRelays',  state: 'combos',  control: 'select' },
};

function controlKind(el) {
    if (el.tag === 'select') return 'select';
    if (el.tag === 'button' && el.classes.includes('toggle-button')) return 'toggle';
    if (el.classes.includes('knob-container')) return 'knob';
    return `unknown (<${el.tag} class="${el.classes.join(' ')}">)`;
}

// ── Phase 3.2: drive, read back, meters ─────────────────────────────────────

// THIS FILE's format table: decimals and unit per ID, written from
// parameter-spec.md, not imported from the page. No negative zero.
const fx = (v, d) => { const t = v.toFixed(d); return /^-0(\.0+)?$/.test(t) ? t.slice(1) : t; };
const hz = (v) => (v < 9.95 ? fx(v, 1) : String(Math.min(Math.round(v), 19999))) + ' Hz';
const FMT = {
    threshold:       (v) => fx(v, 1) + ' dB',
    ratio:           (v) => fx(v, 1) + ':1',
    attack_time:     (v) => fx(v, 1) + ' ms',
    release_time:    (v) => fx(v, 0) + ' ms',
    knee:            (v) => fx(v, 1) + ' dB',
    output_gain:     (v) => { const t = fx(v, 1); return (t.startsWith('-') ? '' : '+') + t + ' dB'; },
    mix:             (v) => fx(v, 0) + '%',
    sc_hpf:          hz,
    sc_lpf:          hz,
    ceiling:         (v) => fx(v, 1) + ' dB',
    limiter_release: (v) => fx(v, 0) + ' ms',
    lookahead:       (v) => fx(v, 1) + ' ms',
};
// The engine's rule (Source/dsp/ScFilterBank.h setCorners): HPF on when
// hz > 0; LPF on when 0 < hz < 20000.
const ENGINE_OFF = {
    sc_hpf: (v) => !(v > 0.05),
    sc_lpf: (v) => !(v > 0.05 && v < 20000 - 0.05),
};
// Typed text -> the scaled value it must land on.
const ENTRY = {
    threshold: ['-24.5', -24.5], ratio: ['4.5', 4.5], attack_time: ['25', 25],
    release_time: ['0.25 s', 250], knee: ['9', 9], output_gain: ['+3.5 dB', 3.5],
    mix: ['40%', 40], sc_hpf: ['150', 150], sc_lpf: ['2.5k', 2500],
    ceiling: ['-3', -3], limiter_release: ['200 ms', 200], lookahead: ['4', 4],
};

async function driveAndReadBack(pw, params) {
    const overrides = JSON.parse(read('tests/ui-stub/generic-overrides.json'));
    const sliders = params.filter((p) => p.type === 'Float').map((p) => p.id);
    const toggles = params.filter((p) => p.type === 'Bool').map((p) => p.id);
    const combos  = params.filter((p) => p.type === 'Choice').map((p) => p.id);

    console.log('-- tests/i18n-states.json: the state pin');
    let states = [];
    try { states = JSON.parse(read('tests/i18n-states.json')); } catch (e) { states = []; }
    check(states.length === EXPECTED_STATES.length, `i18n-states.json holds ${EXPECTED_STATES.length} states`, `${states.length}`);
    EXPECTED_STATES.forEach((prefix, i) =>
        check(!!states[i] && states[i].name.startsWith(prefix), `state ${i + 1} is "${prefix}"`, states[i] ? states[i].name.slice(0, 40) : 'missing'));

    const built = S.buildRoot(PLUGIN, { repoRoot });
    const srv = await S.serve(built.root);
    const browser = await pw.chromium.launch();
    try {
        const ctx = await browser.newContext({ viewport: { width: 900, height: 560 }, deviceScaleFactor: 2 });
        const page = await ctx.newPage();
        const pageErrors = [];
        page.on('pageerror', (e) => pageErrors.push(String(e && e.message ? e.message : e)));
        await page.goto(`http://127.0.0.1:${srv.port}/index.html`, { waitUntil: 'load', timeout: 20000 });
        await page.waitForTimeout(700);

        // Helpers evaluated in the page.
        const readKnob = (id) => page.evaluate((id) => {
            const st = window.__stubStates.sliders.get(id);
            const knob = document.getElementById(id + '-knob');
            const value = document.getElementById(id + '-value');
            const num = document.getElementById(id + '-num');
            const off = document.getElementById(id + '-off');
            return {
                scaled: st.getScaledValue(), norm: st.getNormalisedValue(),
                rot: parseFloat(knob.querySelector('.knob-visual').style.getPropertyValue('--fd-rot')),
                text: num ? num.textContent : value.textContent,
                numHidden: num ? num.hidden : null, offHidden: off ? off.hidden : null,
                offText: off ? off.textContent : null,
                aria: knob.getAttribute('aria-valuetext'),
                editing: !!document.querySelector('.knob-value-input'),
            };
        }, id);
        const setScaled = (id, v) => page.evaluate(([id, v]) => {
            const st = window.__stubStates.sliders.get(id), p = st.properties;
            const t = Math.min(1, Math.max(0, (v - p.start) / (p.end - p.start)));
            st.setNormalisedValue(Math.pow(t, p.skew));
        }, [id, v]);
        const setNorm = (id, n) => page.evaluate(([id, n]) => window.__stubStates.sliders.get(id).setNormalisedValue(n), [id, n]);
        const near = (a, b, tol) => Math.abs(a - b) <= tol;
        const tolOf = (id) => { const r = overrides.sliders[id]; return (r.end - r.start) * 1e-6 + 1e-9; };

        // ── DRIVE: stub -> control ──────────────────────────────────────────
        console.log('-- drive: each of the 19 states moved from the stub, control read back');
        for (const id of sliders) {
            const bad = [];
            for (const n of [0.25, 0.5, 0.8]) {
                await setNorm(id, n);
                const k = await readKnob(id);
                const want = FMT[id](k.scaled);
                if (!near(k.rot, -135 + 270 * n, 0.01)) bad.push(`norm ${n}: dial at ${k.rot} deg, want ${-135 + 270 * n}`);
                if (k.text !== want) bad.push(`norm ${n}: readout "${k.text}", want "${want}" (scaled ${k.scaled})`);
                if (k.aria !== want) bad.push(`norm ${n}: aria-valuetext "${k.aria}", want "${want}"`);
                if (k.numHidden === true) bad.push(`norm ${n}: the number is hidden`);
            }
            check(bad.length === 0, `${id}: dial angle and readout follow the state; readout = getScaledValue() formatted`, bad.join('; '));
        }
        for (const id of toggles) {
            const bad = [];
            for (const v of [true, false, true, false]) {
                const got = await page.evaluate(([id, v]) => {
                    window.__stubStates.toggles.get(id).setValue(v);
                    const el = document.getElementById(id + '-toggle');
                    return { active: el.classList.contains('active'), pressed: el.getAttribute('aria-pressed'), key: el.dataset.i18n,
                             text: el.textContent, lit: el.classList.contains('lit'),
                             limDimmed: document.getElementById('sec-lim').classList.contains('dimmed') };
                }, [id, v]);
                if (got.active !== v || got.pressed !== String(v)) bad.push(`${v}: active ${got.active}, aria-pressed ${got.pressed}`);
                if (id === 'bypass') { if (got.key !== 'label.bypass') bad.push(`face key ${got.key}`); }
                else if (got.key !== (v ? 'label.on' : 'label.off') || got.text !== (v ? 'ON' : 'OFF')) bad.push(`${v}: face ${got.key} "${got.text}"`);
                if (id === 'limiter_enabled' && got.limDimmed !== !v) bad.push(`${v}: Limiter section dimmed = ${got.limDimmed}`);
                if (id === 'sc_listen' && !got.lit) bad.push('SC Listen has no lit class');
            }
            check(bad.length === 0, `${id}: toggle face follows the state` + (id === 'limiter_enabled' ? ', and the Limiter section dims with it' : ''), bad.join('; '));
        }
        for (const id of combos) {
            const count = overrides.combos[id].choices.length;
            const bad = [];
            for (let i = count - 1; i >= 0; i--) {
                const got = await page.evaluate(([id, i]) => {
                    window.__stubStates.combos.get(id).setChoiceIndex(i);
                    const el = document.getElementById(id + '-select');
                    return { index: el.selectedIndex, options: el.options.length };
                }, [id, i]);
                if (got.index !== i) bad.push(`index ${i}: select shows ${got.index}`);
                if (got.options !== count) bad.push(`${got.options} options, the host has ${count}`);
            }
            check(bad.length === 0, `${id}: select follows the state over all ${count} choices`, bad.join('; '));
        }

        // ── OFF readouts ────────────────────────────────────────────────────
        console.log('-- the two filter readouts: Off as the engine has it, and never "0 Hz"');
        for (const id of ['sc_hpf', 'sc_lpf']) {
            const end = overrides.sliders[id].end;
            const probes = [0, 0.1, 0.2, 0.3, 0.4, 1, 9.9, 10, 440, end - 0.1, end];
            const bad = [];
            for (const v of probes) {
                await setScaled(id, v);
                const k = await readKnob(id);
                const wantOff = ENGINE_OFF[id](k.scaled);
                if (k.offHidden !== !wantOff || k.numHidden !== wantOff) bad.push(`${v} Hz: Off shown = ${!k.offHidden}, engine off = ${wantOff}`);
                if (!wantOff && k.text !== FMT[id](k.scaled)) bad.push(`${v} Hz: reads "${k.text}", want "${FMT[id](k.scaled)}"`);
                if (!wantOff && /^(0|20000) Hz$/.test(k.text)) bad.push(`${v} Hz: reads "${k.text}" while the filter is on`);
                if (wantOff && k.aria !== k.offText) bad.push(`${v} Hz: aria-valuetext "${k.aria}", want "${k.offText}"`);
            }
            const low = [];
            for (const v of [0.1, 0.2, 0.3, 0.4]) { await setScaled(id, v); low.push((await readKnob(id)).text); }
            check(bad.length === 0 && low.join('|') === '0.1 Hz|0.2 Hz|0.3 Hz|0.4 Hz',
                  `${id}: Off exactly where the engine is off (0${id === 'sc_lpf' ? ' and 20 kHz' : ''}); 0.1...0.4 Hz read ${low.join(', ')}`, bad.join('; '));
        }

        // ── CONTROL: gesture -> stub ────────────────────────────────────────
        console.log('-- control: each control moved by the user gesture, state read back');
        for (const id of sliders) {
            const bad = [];
            await setNorm(id, 0.5);
            const before = await readKnob(id);
            await page.focus(`#${id}-knob`);
            await page.keyboard.press('ArrowUp');
            const up = await readKnob(id);
            if (!(up.norm > before.norm)) bad.push(`ArrowUp: ${before.norm} -> ${up.norm}`);
            if (up.text !== FMT[id](up.scaled)) bad.push(`after ArrowUp the readout is "${up.text}", want "${FMT[id](up.scaled)}"`);
            await page.keyboard.press('ArrowDown');
            await page.keyboard.press('ArrowDown');
            const down = await readKnob(id);
            if (!(down.norm < before.norm)) bad.push(`ArrowDown x2: ${before.norm} -> ${down.norm}`);

            // Value entry: double-click the readout, type, Enter.
            const [typed, want] = ENTRY[id];
            await page.dblclick(`#${id}-value`);
            if (!(await readKnob(id)).editing) bad.push('double-click on the readout opened no field');
            await page.keyboard.type(typed);
            await page.keyboard.press('Enter');
            const e = await readKnob(id);
            if (!near(e.scaled, want, tolOf(id))) bad.push(`typed "${typed}": state ${e.scaled}, want ${want}`);
            if (e.editing) bad.push('the field stayed open after Enter');
            if (e.text !== FMT[id](e.scaled)) bad.push(`after entry the readout is "${e.text}", want "${FMT[id](e.scaled)}"`);

            // Escape cancels.
            await page.dblclick(`#${id}-value`);
            await page.keyboard.type('1');
            await page.keyboard.press('Escape');
            const c = await readKnob(id);
            if (!near(c.scaled, want, tolOf(id)) || c.editing) bad.push(`Escape: state ${c.scaled} (want ${want} kept), field open = ${c.editing}`);

            // Double-click on the dial opens the field and does NOT reset.
            await page.dblclick(`#${id}-knob .knob-visual`);
            const d = await readKnob(id);
            if (!d.editing) bad.push('double-click on the dial opened no field');
            if (!near(d.scaled, want, tolOf(id))) bad.push(`double-click on the dial moved the state to ${d.scaled}`);
            await page.keyboard.press('Escape');

            // Alt-click resets to the getParamDefaults value.
            await page.click(`#${id}-knob .knob-visual`, { modifiers: ['Alt'] });
            const r = await readKnob(id);
            const def = overrides.natives.getParamDefaults[id];
            if (!near(r.scaled, def, tolOf(id))) bad.push(`Alt-click: state ${r.scaled}, default ${def}`);
            check(bad.length === 0, `${id}: arrow keys, value entry "${typed}" -> ${want}, Escape, double-click opens, Alt-click -> ${def}`, bad.join('; '));
        }
        // "off" and 0 on the two filters.
        for (const id of ['sc_hpf', 'sc_lpf']) {
            const bad = [];
            for (const typed of ['off', '0', 'OFF']) {
                await setScaled(id, 300);
                await page.dblclick(`#${id}-value`);
                await page.keyboard.type(typed);
                await page.keyboard.press('Enter');
                const k = await readKnob(id);
                if (!near(k.scaled, 0, 1e-9) || k.offHidden !== false || k.editing) bad.push(`"${typed}": state ${k.scaled}, Off shown = ${!k.offHidden}`);
            }
            // From Off, the field opens on the Off word and typing a number leaves Off.
            await page.dblclick(`#${id}-value`);
            const openText = await page.evaluate(() => { const i = document.querySelector('.knob-value-input'); return i ? i.value : null; });
            await page.keyboard.type('80');
            await page.keyboard.press('Enter');
            const k = await readKnob(id);
            if (openText !== 'Off') bad.push(`the field opened on "${openText}", want "Off"`);
            if (!near(k.scaled, 80, 1e-3) || k.text !== '80 Hz' || k.offHidden !== true) bad.push(`"80" from Off: state ${k.scaled}, readout "${k.text}"`);
            check(bad.length === 0, `${id}: value entry accepts "off", "OFF" and 0 as Off, and a number from Off`, bad.join('; '));
        }
        // A press on ANOTHER dial commits an open field (capture-phase pointerdown).
        {
            await setScaled('threshold', -18);
            await setScaled('ratio', 3);
            await page.dblclick('#threshold-value');
            await page.keyboard.type('-30');
            const box = await (await page.$('#ratio-knob .knob-visual')).boundingBox();
            await page.mouse.move(box.x + box.width / 2, box.y + box.height / 2);
            await page.mouse.down();
            const mid = await readKnob('threshold');
            await page.mouse.up();
            const ratio = await readKnob('ratio');
            check(near(mid.scaled, -30, 1e-4) && !mid.editing && mid.text === '-30.0 dB' && near(ratio.scaled, 3, 1e-6),
                  'an open value field commits when another dial is pressed (threshold -30 committed, ratio untouched)',
                  `threshold ${mid.scaled} "${mid.text}", field open = ${mid.editing}, ratio ${ratio.scaled}`);
        }
        // The press that NEEDS the capture-phase listener: an Alt-click on
        // another dial prevents default and stops propagation without taking
        // focus, so nothing else would blur the field. (The plain press above
        // focuses the dial, which blurs the field by itself: that row passes
        // with the listener removed, this one does not.)
        {
            await setScaled('threshold', -18);
            await setScaled('ratio', 7);
            await page.dblclick('#threshold-value');
            await page.keyboard.type('-33');
            await page.click('#ratio-knob .knob-visual', { modifiers: ['Alt'] });
            const t = await readKnob('threshold');
            const r = await readKnob('ratio');
            check(near(t.scaled, -33, 1e-4) && !t.editing && t.text === '-33.0 dB' && near(r.scaled, 3, 1e-6),
                  'an open value field commits on an Alt-click of another dial (capture-phase pointerdown; threshold -33 committed, ratio reset to 3)',
                  `threshold ${t.scaled} "${t.text}", field open = ${t.editing}, ratio ${r.scaled}`);
            await setScaled('threshold', -18);
        }
        // WR-06: a decimal comma and a typographic minus (French keypad, a
        // pasted readout). The old parser stopped at the comma ("2,5" -> 2)
        // and did not know U+2212 ("\u221218" -> 18, clamped to 0 dB).
        {
            await page.evaluate(() => window.__setLanguage('fr'));
            const entry = async (id, typed) => {
                await page.dblclick(`#${id}-value`);
                await page.keyboard.type(typed);
                await page.keyboard.press('Enter');
                return readKnob(id);
            };
            for (const [id, start, typed, want] of [
                ['ratio', 4, '2,5', 2.5],
                ['threshold', -6, '\u221218', -18],
                ['threshold', -6, '-18,5', -18.5],
                ['threshold', -6, '\u201318,5', -18.5],
            ]) {
                await setScaled(id, start);
                const k = await entry(id, typed);
                const shown = typed.replace('\u2212', 'U+2212 ').replace('\u2013', 'U+2013 ');
                check(near(k.scaled, want, 1e-4) && !k.editing,
                      `${id}: value entry "${shown}" in the French UI commits ${want} (decimal comma, typographic minus)`,
                      `state ${k.scaled}, field open = ${k.editing}`);
            }
            await page.evaluate(() => window.__setLanguage('en'));
            await setScaled('threshold', -18);
            await setScaled('ratio', 3);
        }
        for (const id of toggles) {
            const got = await page.evaluate((id) => {
                const st = window.__stubStates.toggles.get(id);
                st.setValue(false);
                const el = document.getElementById(id + '-toggle');
                el.click(); const a = st.getValue();
                el.click(); const b = st.getValue();
                return [a, b];
            }, id);
            check(got[0] === true && got[1] === false, `${id}: a click writes the state (off -> on -> off)`, JSON.stringify(got));
        }
        for (const id of combos) {
            const count = overrides.combos[id].choices.length;
            const bad = [];
            for (const i of [count - 1, 0, 1 % count]) {
                await page.selectOption(`#${id}-select`, { index: i });
                const got = await page.evaluate((id) => window.__stubStates.combos.get(id).getChoiceIndex(), id);
                if (got !== i) bad.push(`chose ${i}, state ${got}`);
            }
            check(bad.length === 0, `${id}: choosing an option writes the state`, bad.join('; '));
        }

        // ── HEADER ──────────────────────────────────────────────────────────
        console.log('-- header readout: three forms from ambiStatus, and the widest inside its box');
        const header = async (lang, order, channels, source, choice) => page.evaluate(([lang, order, channels, source, choice]) => {
            window.__setLanguage(lang);
            const s = window.__stubStates;
            s.combos.get('detector_source').setChoiceIndex(source);
            s.combos.get('detector_order').setChoiceIndex(choice);
            window.__stubEmit('ambiStatus', { order, channels, latency: 248, sampleRate: 48000 });
            const el = document.getElementById('status-line');
            const cs = getComputedStyle(el);
            return { text: el.textContent, key: el.dataset.i18n, label: el.dataset.label,
                     fits: el.scrollWidth <= el.clientWidth, scroll: el.scrollWidth, client: el.clientWidth,
                     nowrap: cs.whiteSpace === 'nowrap', width: el.getBoundingClientRect().width };
        }, [lang, order, channels, source, choice]);
        const forms = [
            ['plain, Auto',                 'en', 3, 16, 0, 0, 'status.plain',        'Order 3 · 16 ch'],
            ['plain, choice 2 under order 3', 'en', 3, 16, 0, 2, 'status.plain',      'Order 3 · 16 ch'],
            ['plain, order 7 / 64 ch',      'en', 7, 64, 0, 0, 'status.plain',        'Order 7 · 64 ch'],
            ['clamped, choice 7 on order 3', 'en', 3, 16, 0, 7, 'status.clamped',     'Order 3 · 16 ch · detector 3'],
            ['clamped, choice 2 on order 1', 'en', 1, 4, 0, 2, 'status.clamped',      'Order 1 · 4 ch · detector 1'],
            ['Omni (W)',                    'en', 3, 16, 1, 0, 'status.clamped',      'Order 3 · 16 ch · detector W'],
            ['not ambisonic',               'en', -1, 5, 0, 0, 'status.notAmbisonic', 'Not ambisonic · 5 ch'],
            ['French clamped',              'fr', 3, 16, 0, 7, 'status.clamped',      'Ordre 3 · 16\u00a0can. · détecteur 3'],   // no-break space before the unit, as the table has it
            ['Chinese clamped',             'zh-Hans', 3, 16, 0, 7, 'status.clamped', '3 阶 · 16 声道 · 检测器 3'],
        ];
        const widths = [];
        for (const [name, lang, order, ch, src, choice, key, text] of forms) {
            const h = await header(lang, order, ch, src, choice);
            widths.push(h.width);
            check(h.key === key && h.text === text && h.label === text && h.fits,
                  `header ${name}: "${text}"`, `key ${h.key}, text "${h.text}", scrollWidth ${h.scroll} / clientWidth ${h.client}`);
        }
        for (const lang of ['en', 'fr', 'zh-Hans']) {
            const w = await header(lang, 7, 64, 1, 0);
            widths.push(w.width);
            check(w.fits && w.nowrap, `header widest form in ${lang} (order 7, 64 channels, detector W) fits its box: "${w.text}"`,
                  `scrollWidth ${w.scroll} / clientWidth ${w.client}`);
        }
        check(new Set(widths.map((w) => w.toFixed(2))).size === 1, `header box is pinned: one width over every form and language (${widths[0]} px)`,
              [...new Set(widths.map((w) => w.toFixed(2)))].join(', '));
        await header('en', 3, 16, 0, 0);

        // ── CURVE TEXT: painted over the curve (WR-07) ──────────────────────
        // The "Ceiling" caption is read back as pixels inside the box
        // measureText gives at its fillText call: once with the curve parked
        // well below it, once with the curve and its cream casing running
        // through it. The caption's core ink (madder, near-opaque) must be
        // the same count in both; painted UNDER the curve it loses the part
        // the curve covers.
        console.log('-- transfer curve: the Ceiling caption is painted over the curve');
        {
            await page.evaluate(() => {
                const P = CanvasRenderingContext2D.prototype, orig = P.fillText;
                window.__captionBox = null;
                P.fillText = function (t, x, y) {
                    if (this.canvas.id === 'transferCurveCanvas' && this.textAlign === 'right') {
                        const m = this.measureText(t);
                        window.__captionBox = { text: String(t), x0: x - m.actualBoundingBoxLeft, x1: x + m.actualBoundingBoxRight,
                                                y0: y - m.actualBoundingBoxAscent, y1: y + m.actualBoundingBoxDescent };
                    }
                    return orig.apply(this, arguments);
                };
            });
            const caption = async (set) => {
                await page.evaluate(() => { const t = window.__stubStates.toggles; t.get('auto_gain').setValue(false); t.get('limiter_enabled').setValue(true); });
                for (const [id, v] of Object.entries(set)) await setScaled(id, v);
                return page.evaluate(() => {
                    const b = window.__captionBox;
                    if (!b) return null;
                    const c = document.getElementById('transferCurveCanvas');
                    const dpr = window.devicePixelRatio;
                    const x0 = Math.max(0, Math.floor(b.x0 * dpr) - 1), y0 = Math.max(0, Math.floor(b.y0 * dpr) - 1);
                    const x1 = Math.min(c.width, Math.ceil(b.x1 * dpr) + 1), y1 = Math.min(c.height, Math.ceil(b.y1 * dpr) + 1);
                    const d = c.getContext('2d').getImageData(x0, y0, x1 - x0, y1 - y0).data;
                    let ink = 0, curve = 0;
                    for (let o = 0; o < d.length; o += 4) {
                        if (d[o + 3] < 200) continue;
                        if (Math.hypot(d[o] - 0x8C, d[o + 1] - 0x3B, d[o + 2] - 0x2E) < 40) ink++;                 // madder
                        if (Math.hypot(d[o] - 0x6B, d[o + 1] - 0x8E, d[o + 2] - 0x4E) < 40
                            || Math.hypot(d[o] - 0xFF, d[o + 1] - 0xF8, d[o + 2] - 0xDC) < 40) curve++;            // sage line or cream casing
                    }
                    return { text: b.text, w: x1 - x0, h: y1 - y0, ink, curve };
                });
            };
            const parked  = await caption({ threshold: -18, ratio: 3, knee: 6, output_gain: 0, mix: 100, ceiling: -1 });
            const crossed = await caption({ threshold: -30, ratio: 2.4, knee: 6, output_gain: 12, mix: 100, ceiling: -1 });
            const tol = parked ? Math.max(4, Math.round(parked.ink * 0.05)) : 0;
            check(!!parked && !!crossed && parked.text === 'Ceiling' && parked.ink >= 60 && parked.curve === 0 && crossed.curve >= 60,
                  'the caption box is read in both states: curve clear of it when parked, through it at threshold -30, ratio 2.4, makeup +12, ceiling -1',
                  JSON.stringify({ parked, crossed }));
            check(!!parked && !!crossed && Math.abs(parked.ink - crossed.ink) <= tol,
                  `the Ceiling caption keeps its ink with the curve through it (${parked && parked.ink} px parked, ${crossed && crossed.ink} px crossed, tolerance ${tol})`,
                  JSON.stringify({ parked, crossed }));
        }

        // ── METERS: one ambiMeters frame ────────────────────────────────────
        console.log('-- ambiMeters: one frame from the stub, the four columns and the dot read back');
        const DEFAULTS = { threshold: -18, ratio: 3, knee: 6, output_gain: 0, mix: 100, ceiling: -1 };
        for (const [id, v] of Object.entries(DEFAULTS)) await setScaled(id, v);
        await page.evaluate(() => { const t = window.__stubStates.toggles; t.get('auto_gain').setValue(false); t.get('limiter_enabled').setValue(true); });

        const readMeters = () => page.evaluate(() => {
            const lit = (id) => [...document.getElementById(id).children].map((s, i) => (/active-/.test(s.className) ? i : -1)).filter((i) => i >= 0);
            const text = (id) => document.getElementById(id).textContent;
            const c = document.getElementById('transferDotCanvas');
            const dpr = window.devicePixelRatio;
            const img = c.getContext('2d').getImageData(0, 0, c.width, c.height).data;
            let n = 0, sx = 0, sy = 0, any = 0;
            for (let y = 0; y < c.height; y++)
                for (let x = 0; x < c.width; x++) {
                    const o = (y * c.width + x) * 4;
                    if (img[o + 3] > 0) any++;
                    if (img[o] === 0x3C && img[o + 1] === 0x2F && img[o + 2] === 0x2F && img[o + 3] === 255) { n++; sx += x + 0.5; sy += y + 0.5; }
                }
            const col = document.getElementById('meter-out').getBoundingClientRect();
            const mk = document.getElementById('ceiling-marker').getBoundingClientRect();
            const curve = document.getElementById('transferCurveCanvas');
            return {
                in: lit('meter-in'), out: lit('meter-out'), comp: lit('meter-comp-gr'), lim: lit('meter-lim-gr'),
                readIn: text('readout-in'), readOut: text('readout-out'), readComp: text('readout-comp-gr'), readLim: text('readout-lim-gr'),
                readoutClasses: ['readout-in', 'readout-out', 'readout-comp-gr', 'readout-lim-gr'].map((id) => document.getElementById(id).className),
                dot: { ink: n, x: n ? sx / n / dpr : null, y: n ? sy / n / dpr : null, painted: any, data: { ...c.dataset } },
                canvas: { w: c.clientWidth, h: c.clientHeight, bw: c.width, bh: c.height, dpr,
                          curveBw: curve.width, curveW: curve.clientWidth },
                marker: { centre: mk.top + mk.height / 2, colTop: col.top, colH: col.height,
                          dimmed: document.getElementById('ceiling-marker').classList.contains('dimmed') },
            };
        });
        const firstN = (a, n) => a.length === n && a.every((v, i) => v === i);

        const idle0 = await readMeters();
        check(idle0.in.length + idle0.out.length + idle0.comp.length + idle0.lim.length === 0 && idle0.dot.painted === 0,
              'before any frame: the four columns are empty and no dot is drawn',
              `lit ${idle0.in.length}/${idle0.out.length}/${idle0.comp.length}/${idle0.lim.length}, dot pixels ${idle0.dot.painted}`);
        check(idle0.canvas.bw === idle0.canvas.w * idle0.canvas.dpr && idle0.canvas.bh === idle0.canvas.h * idle0.canvas.dpr
              && idle0.canvas.curveBw === idle0.canvas.curveW * idle0.canvas.dpr && idle0.canvas.dpr === 2,
              `both transfer canvases are backed at devicePixelRatio (${idle0.canvas.bw} px for ${idle0.canvas.w} CSS px at ${idle0.canvas.dpr}x)`);
        check(idle0.readoutClasses.every((c) => c.split(/\s+/).includes('meter-readout') && !c.includes('knob-value')),
              'the four numeric meter readouts are .meter-readout, none is .knob-value');

        // level in -12.0, level out -18.0, compressor GR 6.0, limiter GR 3.0, envelope -15.0
        await page.evaluate(() => window.__stubEmit('ambiMeters', [-120, -180, 60, 30, -150]));
        await page.waitForTimeout(250);
        const m = await readMeters();
        // -60...+6 in 33 segments (2 dB each, bottom-up): -12 lights 24, -18 lights 21.
        check(firstN(m.in, 24) && m.readIn === '-12.0', 'level in -12.0 dB: 24 of 33 segments from the bottom, readout "-12.0"', `${m.in.length} lit, "${m.readIn}"`);
        check(firstN(m.out, 21) && m.readOut === '-18.0', 'level out -18.0 dB: 21 of 33 segments from the bottom, readout "-18.0"', `${m.out.length} lit, "${m.readOut}"`);
        check(firstN(m.comp, 6) && m.readComp === '-6.0 dB', 'compressor GR 6.0 dB: 6 of 24 segments from the top (0...24 dB), readout "-6.0 dB"', `${m.comp.length} lit, "${m.readComp}"`);
        check(firstN(m.lim, 6) && m.readLim === '-3.0 dB', 'limiter GR 3.0 dB: 6 of 24 segments from the top (0...12 dB), readout "-3.0 dB"', `${m.lim.length} lit, "${m.readLim}"`);

        // The dot: envelope -15 at T -18, R 3, k 6 sits at the knee's upper
        // edge: GR = (2/3) (3 + 3)^2 / 12 = 2 dB, output -17 dB. Axes -60...+6.
        const wantX = (-15 + 60) / 66 * m.canvas.w;
        const wantY = m.canvas.h - (-17 + 60) / 66 * m.canvas.h;
        check(m.dot.ink > 50 && near(m.dot.x, wantX, 0.75) && near(m.dot.y, wantY, 0.75),
              `dot at (envelope -15, output -17): pixels centred at (${m.dot.x && m.dot.x.toFixed(2)}, ${m.dot.y && m.dot.y.toFixed(2)}) CSS px, want (${wantX.toFixed(2)}, ${wantY.toFixed(2)}) +- 0.75`,
              `${m.dot.ink} ink pixels`);
        check(m.dot.data.dot === 'shown' && m.dot.data.env === '-15.0' && m.dot.data.gr === '2.00' && m.dot.data.out === '-17.00'
              && near(parseFloat(m.dot.data.x), m.dot.x, 0.75) && near(parseFloat(m.dot.data.y), m.dot.y, 0.75),
              'the dot canvas states what it shows (envelope -15.0, reduction 2.00, output -17.00) and agrees with its pixels', JSON.stringify(m.dot.data));

        // The dot follows a parameter with no new frame: Makeup +6 lifts it 6 dB.
        await setScaled('output_gain', 6);
        await page.waitForTimeout(150);
        const lifted = await readMeters();
        check(near(lifted.dot.x, wantX, 0.75) && near(lifted.dot.y, wantY - 6 / 66 * m.canvas.h, 0.75),
              'the dot rides the curve when a parameter moves (Makeup +6 dB lifts it 6 dB, same envelope)',
              `(${lifted.dot.x}, ${lifted.dot.y})`);
        await setScaled('output_gain', 0);

        // Ceiling marker from the ceiling slider state: column border 1 + padding 2.
        const markerWant = (c, r) => r.colTop + 3 + (6 - c) / 66 * (r.colH - 6);
        const bad = [];
        for (const c of [-1, -12, -24, 0]) {
            await setScaled('ceiling', c);
            const r = (await readMeters()).marker;
            if (!near(r.centre, markerWant(c, r), 0.6)) bad.push(`ceiling ${c}: marker at ${r.centre.toFixed(2)}, want ${markerWant(c, r).toFixed(2)}`);
        }
        check(bad.length === 0, 'ceiling marker on Out follows the ceiling slider state (-1, -12, -24, 0 dB) on the column scale', bad.join('; '));
        await setScaled('ceiling', -1);

        // Limiter off: its column and readout idle at once; marker dimmed.
        await page.evaluate(() => window.__stubStates.toggles.get('limiter_enabled').setValue(false));
        await page.waitForTimeout(120);
        const off = await readMeters();
        check(off.lim.length === 0 && off.readLim === '0.0 dB' && off.marker.dimmed && firstN(off.comp, 6),
              'limiter off: limiter GR column and readout idle at once, ceiling marker dimmed, compressor GR untouched',
              `${off.lim.length} lit, "${off.readLim}", marker dimmed ${off.marker.dimmed}, comp ${off.comp.length}`);
        await page.evaluate(() => window.__stubStates.toggles.get('limiter_enabled').setValue(true));

        // Idle frame: the dot goes; the columns release, they do not jump.
        await page.evaluate(() => window.__stubEmit('ambiMeters', [-1200, -1200, 0, 0, -1200]));
        await page.waitForTimeout(250);
        const idle = await readMeters();
        check(idle.dot.painted === 0 && idle.dot.data.dot === 'hidden', 'idle frame: the dot is hidden', `${idle.dot.painted} pixels, data ${JSON.stringify(idle.dot.data)}`);
        check(idle.in.length > 0 && idle.in.length < 24 && idle.comp.length > 0 && idle.comp.length < 6,
              'idle frame: the columns release from the frame time delta (0.25 s later: partly down, not empty)',
              `in ${idle.in.length}, comp ${idle.comp.length}`);
        await page.waitForTimeout(3200);
        const settled = await readMeters();
        check(settled.in.length + settled.out.length + settled.comp.length + settled.lim.length === 0 && settled.readComp === '0.0 dB',
              'idle frame, 3.4 s later: every column is empty', `lit ${settled.in.length}/${settled.out.length}/${settled.comp.length}/${settled.lim.length}`);

        check(pageErrors.length === 0, 'no uncaught page error during the drive, control, header and meter passes', pageErrors.join(' | '));
    } finally {
        await browser.close();
        await srv.close();
        fs.rmSync(built.root, { recursive: true, force: true });
    }
}

async function main() {
    console.log(`ui_binding_probe: ${PLUGIN} (${repoRoot === REAL_REPO ? 'repository tree' : 'root ' + repoRoot})`);

    const params = readKParams();
    const editor = stripCppComments(read('Source/PluginEditor.cpp'));

    console.log('-- C++: the parameter table and the editor');
    check(params.length === 19, 'kParams has 19 rows', `${params.length}`);
    const byType = (t) => params.filter((p) => p.type === t).map((p) => p.id);
    check(byType('Float').length === 12 && byType('Bool').length === 4 && byType('Choice').length === 3,
          'kParams is 12 Float / 4 Bool / 3 Choice',
          `${byType('Float').length} / ${byType('Bool').length} / ${byType('Choice').length}`);
    check(new Set(params.map((p) => p.id)).size === params.length, 'kParams IDs are distinct');

    check(/for\s*\(\s*const auto& def\s*:\s*AmbiComp::kParams\s*\)/.test(editor), 'the editor iterates AmbiComp::kParams');
    for (const [type, k] of Object.entries(KIND)) {
        // case ParamType::X: xRelays.push_back (make_unique<juce::XRelay> (def.id))
        const relayRe = new RegExp(`case AmbiComp::ParamType::${type}:\\s*${k.array}\\.push_back\\s*\\(std::make_unique<juce::${k.relay}>\\s*\\(def\\.id\\)\\)`);
        check(relayRe.test(editor), `${type}: one ${k.relay} per row, named def.id`);
        check(new RegExp(`for\\s*\\(auto& r\\s*:\\s*${k.array}\\)\\s*options = options\\.withOptionsFrom\\s*\\(\\*r\\)`).test(editor),
              `${type}: every ${k.array} entry is registered with withOptionsFrom`);
        const attRe = new RegExp(`case AmbiComp::ParamType::${type}:\\s*\\w+\\.push_back\\s*\\(std::make_unique<juce::${k.attachment}>\\s*\\(\\*param,\\s*\\*${k.array}\\[\\w\\+\\+\\],\\s*nullptr\\)\\)`);
        check(attRe.test(editor), `${type}: one ${k.attachment} per row, three arguments`);
    }
    // A relay built from a literal name would sit outside the table.
    const literalRelays = [...editor.matchAll(/Web(?:Slider|ToggleButton|ComboBox)Relay>\s*\(\s*"([^"]*)"/g)].map((m) => m[1]);
    check(literalRelays.length === 0, 'no relay is built from a literal name', literalRelays.join(', '));

    const registered = new Set([...editor.matchAll(/withNativeFunction\s*\(\s*"(\w+)"/g)].map((m) => m[1]));
    check(registered.size > 0, `the editor registers native functions (${registered.size}: ${[...registered].join(', ')})`);

    // ── page side: static literals ─────────────────────────────────────────
    console.log('-- page: native names written in its scripts');
    const jsDir = path.join(pluginRoot, 'Source', 'ui', 'public', 'js');
    const scripts = fs.readdirSync(jsDir).filter((f) => f.endsWith('.js')).sort();
    check(scripts.includes('app.js'), `page scripts scanned: ${scripts.join(', ')}`);
    const index = read('Source/ui/public/index.html');
    const sources = scripts.map((f) => [f, fs.readFileSync(path.join(jsDir, f), 'utf8')]);
    sources.push(['index.html', index]);
    // The preset bar module counts once the page loads it.
    const loadsPresetModule = sources.some(([, code]) => /modules\/preset-manager\.js/.test(code));
    if (loadsPresetModule)
        sources.push(['modules/preset-manager.js', read('Source/ui/public/modules/preset-manager.js')]);

    const staticNatives = new Map();
    for (const [file, code] of sources)
        for (const m of code.matchAll(/getNativeFunction\s*\(\s*['"`](\w+)['"`]\s*\)/g))
            staticNatives.set(m[1], file);
    check(staticNatives.size > 0, `native names found in the page scripts (${staticNatives.size})`);
    for (const [name, file] of [...staticNatives].sort())
        check(registered.has(name), `native "${name}" (${file}) is registered in PluginEditor.cpp`);
    // A name passed as a variable would escape the literal scan above.
    // (The page's own scripts only: the shared preset module is not ours to
    // restyle, and its names are still caught at boot below.)
    const dynamic = sources.filter(([file]) => !file.startsWith('modules/')).flatMap(([file, code]) =>
        [...code.matchAll(/getNativeFunction\s*\(\s*(?!['"`])([^)\s][^)]*)\)/g)].map((m) => `${file}: ${m[1]}`));
    check(dynamic.length === 0, 'no native name is passed as a variable in the page scripts', dynamic.join('; '));

    // ── page side: served, headless ────────────────────────────────────────
    const pw = S.resolvePlaywright();
    if (!pw) {
        console.log('  SKIP: playwright not resolvable (npx playwright install chromium). NOTHING below was verified.');
        process.exit(77);
    }

    console.log('-- page: states requested and controls present at boot (served through the generic stub)');
    const built = S.buildRoot(PLUGIN, { repoRoot });
    const srv = await S.serve(built.root);
    const browser = await pw.chromium.launch();
    let boot;
    try {
        const page = await browser.newPage({ viewport: { width: 900, height: 560 } });
        const pageErrors = [];
        page.on('pageerror', (e) => pageErrors.push(String(e && e.message ? e.message : e)));
        await page.goto(`http://127.0.0.1:${srv.port}/index.html`, { waitUntil: 'load', timeout: 20000 });
        await page.waitForTimeout(700);
        boot = await page.evaluate(() => ({
            report: window.__stubReport ? JSON.parse(JSON.stringify(window.__stubReport)) : null,
            calls: (window.__stubNativeCalls || []).map((c) => c.name),
            controls: [...document.querySelectorAll('[data-param]')].map((el) => ({
                id: el.dataset.param, tag: el.tagName.toLowerCase(), classes: [...el.classList], elementId: el.id,
            })),
        }));
        boot.pageErrors = pageErrors;
    } finally {
        await browser.close();
        await srv.close();
        fs.rmSync(built.root, { recursive: true, force: true });
    }

    check(boot.pageErrors.length === 0, 'the page boots with no uncaught error', boot.pageErrors.join(' | '));
    check(!!boot.report && boot.report.mode === 'generic', 'the generic stub served the page (its report is present)');
    if (!boot.report) { console.log(`ui_binding_probe: FAIL (${failed} failed)`); process.exit(1); }

    console.log('-- the 19 rows: C++ type = page state type = control kind');
    let rowsOk = 0;
    for (const p of params) {
        const k = KIND[p.type];
        const inState = boot.report[k.state].includes(p.id);
        const elsewhere = Object.values(KIND).filter((o) => o !== k && boot.report[o.state].includes(p.id)).map((o) => o.state);
        const controls = boot.controls.filter((c) => c.id === p.id);
        const kind = controls.length === 1 ? controlKind(controls[0]) : `${controls.length} controls`;
        const ok = inState && elsewhere.length === 0 && kind === k.control;
        if (ok) rowsOk++;
        check(ok, `${p.id}: ${p.type} -> ${k.relay} / ${k.state} state / ${k.control}`,
              `${inState ? '' : 'page requests no ' + k.state + ' state of this name; '}`
              + `${elsewhere.length ? 'requested as ' + elsewhere.join(', ') + '; ' : ''}`
              + `${kind === k.control ? '' : 'control: ' + kind}`);
    }

    console.log('-- nothing outside the 19');
    const known = new Set(params.map((p) => p.id));
    const requested = [...boot.report.sliders, ...boot.report.toggles, ...boot.report.combos];
    const extraStates = requested.filter((id) => !known.has(id));
    check(extraStates.length === 0, 'the page requests no state outside kParams', extraStates.join(', '));
    check(requested.length === 19 && new Set(requested).size === 19, 'the page requests 19 distinct states', `${requested.length}`);
    const extraControls = boot.controls.filter((c) => !known.has(c.id)).map((c) => c.id);
    check(extraControls.length === 0, 'no [data-param] control outside kParams', extraControls.join(', '));
    check(boot.controls.length === 19, 'the page carries 19 [data-param] controls', `${boot.controls.length}`);

    console.log('-- native names the page asked for at boot');
    const asked = [...new Set([...boot.report.nativeKnown, ...boot.report.nativeUnknown, ...boot.calls])].sort();
    check(asked.length > 0, `the page asked for native functions at boot (${asked.join(', ')})`);
    for (const name of asked)
        check(registered.has(name), `native "${name}" (asked at boot) is registered in PluginEditor.cpp`);
    check(boot.report.nativeUnknown.length === 0, 'the stub had to invent no native value', boot.report.nativeUnknown.join(', '));

    await driveAndReadBack(pw, params);

    const unused = [...registered].filter((n) => !staticNatives.has(n) && !asked.includes(n)).sort();
    if (unused.length)
        console.log(`  note  registered and not yet called by the page (${unused.length}): ${unused.join(', ')}`);

    console.log(`ui_binding_probe: census ${rowsOk}/19 rows; ${passed} checks passed, ${failed} failed`);
    console.log(failed === 0 ? 'ui_binding_probe: PASS' : 'ui_binding_probe: FAIL');
    process.exit(failed === 0 ? 0 : 1);
}

main().catch((e) => { console.error('ui_binding_probe: error —', e && e.stack ? e.stack : e); process.exit(1); });
