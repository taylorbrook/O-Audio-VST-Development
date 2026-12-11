/*
   This file is part of O-simpleDrumMachine, an Ouaricon Audio plugin.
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

    binding-probe.mjs
    O-simpleDrumMachine — page binding probe (Stage 3.1, PLAN-3.1 T9).

    Serves the shipping page through scripts/serve-ui.js with the generic JUCE
    stub seeded by tests/ui-stub/generic-overrides.json (real ranges, defaults,
    getPadInfo), drives it in headless Chromium at the editor size, and records
    every relay call the page makes (sliderDragStarted / sliderDragEnded /
    setNormalisedValue / setChoiceIndex / setValue, per parameter ID).

    On pad 1 AND pad 16:
      (a) each of the 9 pad knobs + master_level:
            drag        exactly one Started / Ended pair, >= 1 write, every
                        event on the right ID, value moved
            wheel       one burst -> exactly one pair, writes on the right ID
            value entry dblclick the readout, type, Enter -> one pair + one
                        write, committed scaled value == the typed value
            Alt-click   -> one pair, value == the stubbed getParameterDefaults
                        entry (asserted off-default beforehand)
      (b) Filter Type + Choke segments -> exactly one setChoiceIndex on the
          right ID with the clicked index; Reverse -> exactly one setValue.
      (c) host -> UI: the stub state's value changes behind the page and its
          valueChangedEvent fires (what a relay does on automation) -> the
          readout shows the expected getScaledValue() text, aria-valuetext
          matches, the index turns (the knob's --fd-rot moves, v1.0.1 fluted
          dial); segments / Reverse repaint. A host change
          on the OTHER pad leaves the visible knob alone.
    Once:
      (d) rebinding: drag #knob-level with pad 3 selected, then a stub
          getPadInfo with a bumped selectionEpoch selecting pad 5 (pulled via
          a uiTick infoRevision bump) -> exactly one sliderDragEnded on
          pad3_level, issued BEFORE the selection switched; zero events on
          pad5_level; later pointermoves write nothing.
      (e) non-vacuity: every assertion family must have observed >= 1 relay
          event; a family that saw none fails.

    Usage:
      node plugins/O-simpleDrumMachine/tests/ui-probes/binding-probe.mjs
      node plugins/O-simpleDrumMachine/tests/ui-probes/binding-probe.mjs --nc
           negative control: serves the pre-D1 page, built by removing the
           one D1 line `gestureEnders.push(() => onUp());` from bindKnob in the
           served copy (byte-identical to the page at f5695082). (d) MUST fail;
           (a)-(c) and (e) still pass. Works after D1 is committed.

    Exit: 0 = pass; n = number of failures (capped at 76); 77 = Playwright
    missing — NOTHING was verified, which is NOT a pass.

  ==============================================================================
*/

import { createRequire } from 'module';
import path from 'path';
import fs from 'fs';
import { fileURLToPath } from 'url';

const require = createRequire(import.meta.url);
const here = path.dirname(fileURLToPath(import.meta.url));
const pluginRoot = path.resolve(here, '..', '..');
const repoRoot = path.resolve(pluginRoot, '..', '..');
const S = require(path.join(repoRoot, 'scripts', 'serve-ui.js'));

const PLUGIN = 'O-simpleDrumMachine';
const NC = process.argv.includes('--nc');
const D1_LINE = '    gestureEnders.push(() => onUp());\n';

const KNOBS = ['master_level', 'start', 'tune', 'cutoff', 'reso', 'attack', 'decay', 'level', 'pan', 'velsens'];

// Value entry: typed text -> expected scaled value.
const ENTRY = {
    master_level: ['-6', -6], start: ['12.5', 12.5], tune: ['5', 5], cutoff: ['2.5k', 2500], reso: ['33', 33],
    attack: ['8', 8], decay: ['250', 250], level: ['-9', -9], pan: ['R40', 40], velsens: ['60', 60],
};
// Host -> UI: scaled value pushed behind the page -> expected readout text.
const HOST = {
    master_level: [3.5, '+3.5 dB'], start: [25, '25.0 %'], tune: [-7, '−7 st'], cutoff: [2500, '2.50 kHz'],
    reso: [40, '40 %'], attack: [20, '20 ms'], decay: [1500, '1.50 s'], level: [-12, '−12.0 dB'],
    pan: [-30, 'L30'], velsens: [50, '50 %'],
};

const pidOf = (pad, id) => (id === 'master_level' ? id : `pad${pad}_${id}`);

const pw = S.resolvePlaywright();
if (!pw) {
    console.log('binding-probe: Playwright could not be resolved — NOTHING verified (exit 77 is not a pass).');
    process.exit(77);
}

let failures = 0;
const fail = (msg) => { ++failures; console.log(`  FAIL ${msg}`); };
const pass = (msg) => console.log(`  ok   ${msg}`);
const observed = { 'a-drag': 0, 'a-wheel': 0, 'a-entry': 0, 'a-alt': 0, 'b-seg': 0, 'b-toggle': 0, 'c-host': 0, 'd-rebind': 0 };

console.log(`== ${PLUGIN} binding-probe${NC ? ' (NEGATIVE CONTROL: pre-D1 page, knob ender removed)' : ''} ==`);
const built = S.buildRoot(PLUGIN);
console.log(`   stub=${built.stubKind} seed=${built.seedFrom}${built.seedError ? ' ERROR ' + built.seedError : ''}`);
if (built.stubKind !== 'generic' || !/overrides/.test(built.seedFrom || '')) fail('stub is not the generic stub seeded with generic-overrides.json — the probe would run under-seeded');

if (NC) {
    const p = path.join(built.root, 'index.html');
    const src = fs.readFileSync(p, 'utf8');
    if (!src.includes(D1_LINE)) { console.log('  NC mutation did not apply (D1 line not found)'); process.exit(3); }
    fs.writeFileSync(p, src.replace(D1_LINE, ''));
}

const size = S.readEditorSize(PLUGIN) || { w: 1060, h: 640 };
const srv = await S.serve(built.root);
const browser = await pw.chromium.launch();
const page = await browser.newPage({ viewport: { width: size.w, height: size.h } });
const errors = [];
page.on('pageerror', (e) => errors.push(`pageerror: ${e.message}`));
page.on('console', (m) => { if (m.type() === 'error') errors.push(`console.error: ${m.text()}`); });

try {
    await page.goto(`http://127.0.0.1:${srv.port}/index.html`);
    await page.waitForFunction(() => window.__stubStates && Array.isArray(window.__stubNativeCalls)
        && window.__stubNativeCalls.some((c) => c.name === 'getPadInfo')
        && window.__stubNativeCalls.some((c) => c.name === 'getParameterDefaults')
        && window.__stubStates.sliders.size === 145 && window.__stubStates.combos.size === 32
        && window.__stubStates.toggles.size === 16
        && document.querySelector('#pad-1 .pad-name') && document.querySelector('#pad-1 .pad-name').textContent === 'Kick',
        null, { timeout: 15000 });
    await page.waitForTimeout(300);

    // ── in-page recorder ────────────────────────────────────────────────────
    await page.evaluate(() => {
        const St = window.__stubStates;
        const log = window.__log = [];
        const wrap = (id, st, m) => {
            const orig = st[m];
            st[m] = function (...a) { log.push({ ev: m, id, arg: a[0] }); return orig.apply(this, a); };
        };
        for (const [id, st] of St.sliders) ['sliderDragStarted', 'sliderDragEnded', 'setNormalisedValue'].forEach((m) => wrap(id, st, m));
        for (const [id, st] of St.combos) wrap(id, st, 'setChoiceIndex');
        for (const [id, st] of St.toggles) wrap(id, st, 'setValue');
        const P = window.__probe = {};
        P.reset = () => { log.length = 0; };
        P.take = () => log.splice(0, log.length);
        P.scaled = (id) => St.sliders.get(id).getScaledValue();
        P.choice = (id) => St.combos.get(id).getChoiceIndex();
        P.toggle = (id) => St.toggles.get(id).getValue();
        P.hostSlider = (id, v) => { const st = St.sliders.get(id); st.scaledValue = v; st.valueChangedEvent.callListeners(); };
        P.hostCombo = (id, i) => { const st = St.combos.get(id); st.choiceIndex = i; st.valueChangedEvent.callListeners(); };
        P.hostToggle = (id, v) => { const st = St.toggles.get(id); st.value = !!v; st.valueChangedEvent.callListeners(); };
        P.text = (id) => { const e = document.getElementById(`val-${id}`); return e ? e.textContent : null; };
        P.aria = (id) => { const k = document.getElementById(`knob-${id}`); return k ? k.getAttribute('aria-valuetext') : null; };
        // v1.0.1 fluted dial: the index angle is the knob's --fd-rot (only .fluted-dial-pointer turns).
        P.index = (id) => { const k = document.getElementById(`knob-${id}`); return k ? k.style.getPropertyValue('--fd-rot') : null; };
        P.selected = () => { const e = document.querySelector('.pad.selected'); return e ? Number(e.dataset.pad) : -1; };
        P.defaults = () => window.__stubOverrides.natives.getParameterDefaults;
    });

    const center = async (sel) => {
        const b = await page.locator(sel).boundingBox();
        if (!b) throw new Error(`no box for ${sel}`);
        return { x: b.x + b.width / 2, y: b.y + b.height / 2 };
    };
    const take = () => page.evaluate(() => window.__probe.take());
    const reset = () => page.evaluate(() => window.__probe.reset());
    const count = (evs, ev, id) => evs.filter((e) => e.ev === ev && (id === undefined || e.id === id)).length;
    const foreign = (evs, id) => evs.filter((e) => e.id !== id);
    const near = (a, b, span) => Math.abs(a - b) <= Math.max(1e-6, span * 1e-6);

    const selectPadByClick = async (p) => {
        await page.locator(`#pad-${p}`).click();
        await page.waitForFunction((p) => window.__probe.selected() === p, p, { timeout: 2000 });
        await page.waitForTimeout(60);
    };

    const checkPair = (tag, evs, id, family, { minWrites = 1, exactWrites = null } = {}) => {
        observed[family] += evs.length;
        const st = count(evs, 'sliderDragStarted', id), en = count(evs, 'sliderDragEnded', id), w = count(evs, 'setNormalisedValue', id);
        const f = foreign(evs, id);
        const firstStart = evs.findIndex((e) => e.ev === 'sliderDragStarted');
        const lastEnd = evs.map((e) => e.ev).lastIndexOf('sliderDragEnded');
        const writesInside = evs.every((e, i) => e.ev !== 'setNormalisedValue' || (i > firstStart && i < lastEnd));
        const okW = exactWrites !== null ? w === exactWrites : w >= minWrites;
        if (st === 1 && en === 1 && okW && f.length === 0 && writesInside) pass(`${tag}: 1 pair, ${w} write(s) on ${id}`);
        else fail(`${tag}: started ${st}, ended ${en}, writes ${w}, foreign ${JSON.stringify(f.slice(0, 3))}, writes bracketed ${writesInside}`);
    };

    for (const pad of [1, 16]) {
        console.log(`-- pad ${pad}`);
        await selectPadByClick(pad);
        await reset();

        // ── (a) knobs ───────────────────────────────────────────────────────
        for (const id of KNOBS) {
            const pid = pidOf(pad, id);
            const knob = `#knob-${id}`;
            const c = await center(knob);
            const span = await page.evaluate((pid) => { const p = window.__stubStates.sliders.get(pid).properties; return p.end - p.start; }, pid);

            // drag 60 px away from the nearer end, then 20 px back (decay
            // boots at its top, "Full": an upward drag would clamp and not move)
            const v0 = await page.evaluate((pid) => window.__probe.scaled(pid), pid);
            const n0 = await page.evaluate((pid) => window.__stubStates.sliders.get(pid).getNormalisedValue(), pid);
            const dir = n0 > 0.5 ? 1 : -1;          // +1 = drag DOWN (screen y grows)
            await reset();
            await page.mouse.move(c.x, c.y);
            await page.mouse.down();
            await page.mouse.move(c.x, c.y + dir * 30, { steps: 4 });
            await page.mouse.move(c.x, c.y + dir * 60, { steps: 4 });
            await page.mouse.move(c.x, c.y + dir * 40, { steps: 3 });
            await page.mouse.up();
            await page.waitForTimeout(30);
            let evs = await take();
            checkPair(`(a) drag ${id}`, evs, pid, 'a-drag');
            const v1 = await page.evaluate((pid) => window.__probe.scaled(pid), pid);
            if (near(v0, v1, span)) fail(`(a) drag ${id}: value did not move (${v0})`);

            // wheel burst
            await page.mouse.move(c.x, c.y);
            await reset();
            await page.mouse.wheel(0, -120);
            await page.waitForTimeout(30);
            await page.mouse.wheel(0, -120);
            await page.waitForTimeout(500);     // > WHEEL_GESTURE_MS (250)
            evs = await take();
            checkPair(`(a) wheel ${id}`, evs, pid, 'a-wheel');

            // value entry on the readout
            const [typed, want] = ENTRY[id];
            await reset();
            await page.locator(`#val-${id}`).dblclick();
            const input = page.locator(`#val-${id} .knob-value-input`);
            if (await input.count() !== 1) { fail(`(a) entry ${id}: no input opened`); }
            else {
                await page.keyboard.press('Meta+A');
                await page.keyboard.type(typed);
                await page.keyboard.press('Enter');
                await page.waitForTimeout(40);
                evs = await take();
                checkPair(`(a) entry ${id} "${typed}"`, evs, pid, 'a-entry', { exactWrites: 1 });
                const got = await page.evaluate((pid) => window.__probe.scaled(pid), pid);
                if (!(Math.abs(got - want) <= Math.max(1e-6, span * 1e-6))) fail(`(a) entry ${id}: committed ${got}, want ${want}`);
                if (await page.locator(`#val-${id} .knob-value-input`).count() !== 0) fail(`(a) entry ${id}: input still open after Enter`);
            }

            // Alt-click -> default
            const def = await page.evaluate((pid) => window.__probe.defaults()[pid], pid);
            const before = await page.evaluate((pid) => window.__probe.scaled(pid), pid);
            if (typeof def !== 'number') fail(`(a) alt ${id}: no stubbed default for ${pid}`);
            if (near(before, def, span)) fail(`(a) alt ${id}: value already at default before the Alt-click (vacuous)`);
            await page.mouse.move(c.x, c.y);
            await reset();
            await page.keyboard.down('Alt');
            await page.mouse.down();
            await page.mouse.up();
            await page.keyboard.up('Alt');
            await page.waitForTimeout(30);
            evs = await take();
            checkPair(`(a) alt ${id}`, evs, pid, 'a-alt', { exactWrites: 1 });
            const after = await page.evaluate((pid) => window.__probe.scaled(pid), pid);
            if (!near(after, def, span)) fail(`(a) alt ${id}: value ${after}, want default ${def}`);
        }

        // ── (b) segments + toggle ───────────────────────────────────────────
        for (const [suffix, k] of [['filter_type', 2], ['choke', pad === 1 ? 3 : 2]]) {
            const pid = `pad${pad}_${suffix}`;
            const cur = await page.evaluate((pid) => window.__probe.choice(pid), pid);
            if (cur === k) fail(`(b) ${suffix}: already at ${k} (vacuous)`);
            await reset();
            await page.locator(`#seg-${suffix} button[data-i="${k}"]`).click();
            await page.waitForTimeout(30);
            const evs = await take();
            observed['b-seg'] += evs.length;
            const n = count(evs, 'setChoiceIndex', pid);
            const f = foreign(evs, pid);
            const got = await page.evaluate((pid) => window.__probe.choice(pid), pid);
            if (n === 1 && f.length === 0 && got === k && evs[0].arg === k) pass(`(b) ${suffix}: 1 setChoiceIndex(${k}) on ${pid}`);
            else fail(`(b) ${suffix}: setChoiceIndex on ${pid} x${n}, value ${got}, foreign ${JSON.stringify(f.slice(0, 3))}`);
        }
        {
            const pid = `pad${pad}_reverse`;
            const cur = await page.evaluate((pid) => window.__probe.toggle(pid), pid);
            await reset();
            await page.locator('#toggle-reverse').click();
            await page.waitForTimeout(30);
            const evs = await take();
            observed['b-toggle'] += evs.length;
            const n = count(evs, 'setValue', pid);
            const got = await page.evaluate((pid) => window.__probe.toggle(pid), pid);
            if (n === 1 && foreign(evs, pid).length === 0 && got === !cur) pass(`(b) reverse: 1 setValue(${got}) on ${pid}`);
            else fail(`(b) reverse: setValue on ${pid} x${n}, value ${cur} -> ${got}, events ${JSON.stringify(evs.slice(0, 3))}`);
        }

        // ── (c) host -> UI ──────────────────────────────────────────────────
        const other = pad === 1 ? 16 : 1;
        for (const id of KNOBS) {
            const pid = pidOf(pad, id);
            const [v, want] = HOST[id];
            await reset();
            const s0 = await page.evaluate((id) => window.__probe.index(id), id);
            await page.evaluate(([pid, v]) => window.__probe.hostSlider(pid, v), [pid, v]);
            await page.waitForTimeout(10);
            const r = await page.evaluate((id) => ({ t: window.__probe.text(id), a: window.__probe.aria(id), s: window.__probe.index(id) }), id);
            const echo = await take();                      // a host change must not echo a write back
            observed['c-host'] += 1;                        // one relay valueChangedEvent delivered
            if (r.t === want && r.a === want && r.s !== s0 && echo.length === 0) pass(`(c) host ${pid} = ${v}: readout "${r.t}", index moved`);
            else fail(`(c) host ${pid} = ${v}: readout "${r.t}" aria "${r.a}" (want "${want}"), index moved ${r.s !== s0}, echoed ${echo.length}`);

            if (id !== 'master_level') {
                const opid = pidOf(other, id);
                const t0 = await page.evaluate((id) => window.__probe.text(id), id);
                await page.evaluate(([opid, v]) => window.__probe.hostSlider(opid, v), [opid, HOST[id][0] === 0 ? 1 : HOST[id][0] * 0.5]);
                const t1 = await page.evaluate((id) => window.__probe.text(id), id);
                if (t1 !== t0) fail(`(c) host ${opid} (other pad) moved the visible ${id} readout "${t0}" -> "${t1}"`);
            }
        }
        for (const [suffix, k] of [['filter_type', 1], ['choke', 4]]) {
            const pid = `pad${pad}_${suffix}`;
            await page.evaluate(([pid, k]) => window.__probe.hostCombo(pid, k), [pid, k]);
            const on = await page.evaluate((s) => Array.from(document.querySelectorAll(`#seg-${s} button[data-i]`)).filter((b) => b.classList.contains('on')).map((b) => b.dataset.i), suffix);
            observed['c-host'] += 1;
            if (on.length === 1 && on[0] === String(k)) pass(`(c) host ${pid} = ${k}: segment ${k} on`);
            else fail(`(c) host ${pid} = ${k}: segments on ${JSON.stringify(on)}`);
        }
        {
            const pid = `pad${pad}_reverse`;
            for (const v of [false, true]) {
                await page.evaluate(([pid, v]) => window.__probe.hostToggle(pid, v), [pid, v]);
                const ap = await page.locator('#toggle-reverse').getAttribute('aria-pressed');
                observed['c-host'] += 1;
                if (ap === String(v)) pass(`(c) host ${pid} = ${v}: aria-pressed ${ap}`);
                else fail(`(c) host ${pid} = ${v}: aria-pressed ${ap}`);
            }
        }
    }

    // ── (d) rebinding mid-drag ──────────────────────────────────────────────
    console.log('-- (d) rebinding: drag on pad 3, restore-driven select of pad 5');
    {
        await selectPadByClick(3);
        const c = await center('#knob-level');
        const p5Before = await page.evaluate(() => window.__probe.scaled('pad5_level'));
        await reset();
        await page.mouse.move(c.x, c.y);
        await page.mouse.down();
        await page.mouse.move(c.x, c.y - 25, { steps: 4 });
        const pre = await take();
        const preWrites = count(pre, 'setNormalisedValue', 'pad3_level');
        if (count(pre, 'sliderDragStarted', 'pad3_level') !== 1 || preWrites < 1) fail(`(d) the drag on pad3_level did not start (${JSON.stringify(pre.slice(0, 3))})`);

        // Restore-driven selection: bump selectionEpoch, select pad 5 (index 4), pull via uiTick.
        await page.evaluate(() => {
            const n = window.__stubOverrides.natives;
            const old = n.getPadInfo;
            n.getPadInfo = Object.assign({}, old, { selected: 4, selectionEpoch: old.selectionEpoch + 1, revision: old.revision + 1 });
            window.__stubEmit('uiTick', { infoRevision: n.getPadInfo.revision });
        });
        try { await page.waitForFunction(() => window.__probe.selected() === 5, null, { timeout: 2000 }); }
        catch { fail('(d) the stub getPadInfo did not move the selection to pad 5 (stimulus never landed)'); }
        const atSwitch = await take();
        await page.mouse.move(c.x, c.y - 45, { steps: 4 });
        await page.mouse.move(c.x, c.y - 70, { steps: 4 });
        const afterMoves = await take();
        await page.mouse.up();
        await page.waitForTimeout(30);
        const afterUp = await take();
        const all = pre.concat(atSwitch, afterMoves, afterUp);
        observed['d-rebind'] += all.length;

        const endedAtSwitch = count(atSwitch, 'sliderDragEnded', 'pad3_level');
        const endedTotal = count(all, 'sliderDragEnded', 'pad3_level');
        const p5Events = all.filter((e) => e.id === 'pad5_level');
        const lateWrites = afterMoves.concat(afterUp).filter((e) => e.ev === 'setNormalisedValue');
        const p5After = await page.evaluate(() => window.__probe.scaled('pad5_level'));

        if (endedTotal === 1 && endedAtSwitch === 1) pass('(d) exactly one sliderDragEnded on pad3_level, issued at the selection switch');
        else fail(`(d) sliderDragEnded on pad3_level: ${endedTotal} total, ${endedAtSwitch} at the switch (want 1 / 1)`);
        if (p5Events.length === 0 && p5After === p5Before) pass('(d) zero events on pad5_level');
        else fail(`(d) pad5_level received ${p5Events.length} event(s), value ${p5Before} -> ${p5After}`);
        if (lateWrites.length === 0) pass('(d) pointermoves after the switch wrote nothing');
        else fail(`(d) pointermoves after the switch wrote ${lateWrites.length} time(s) (to ${[...new Set(lateWrites.map((e) => e.id))].join(', ')})`);
    }

    // ── (e) non-vacuity ─────────────────────────────────────────────────────
    console.log('-- (e) non-vacuity');
    for (const [fam, n] of Object.entries(observed)) {
        if (n >= 1) pass(`(e) ${fam}: ${n} event(s) observed`);
        else fail(`(e) ${fam}: observed ZERO events — vacuous`);
    }
    const unknown = await page.evaluate(() => window.__stubUnknownNativeFns.slice());
    console.log(`   natives unknown to the stub (benign defaults, info): ${unknown.join(', ') || 'none'}`);
} catch (e) {
    fail(`probe aborted: ${e && e.stack ? e.stack.split('\n').slice(0, 3).join(' | ') : e}`);
} finally {
    if (errors.length) { errors.forEach((e) => fail(`page console: ${e}`)); }
    await browser.close();
    await srv.close();
    fs.rmSync(built.root, { recursive: true, force: true });
}

console.log(`TALLY ${failures === 0 ? 'PASS' : 'FAIL'} — ${failures} failure(s)${NC ? ' [negative control]' : ''}`);
process.exit(failures === 0 ? 0 : Math.min(failures, 76));
