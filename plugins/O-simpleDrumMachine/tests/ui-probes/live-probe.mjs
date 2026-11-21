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

    live-probe.mjs
    O-simpleDrumMachine — live-page probe (Stage 3.2, PLAN-3.2 T12).

    Serves the shipping page through scripts/serve-ui.js with the generic JUCE
    stub seeded by tests/ui-stub/generic-overrides.json, at the editor size
    (1060 x 640), prefers-reduced-motion (the pad flash then HOLDS its peak
    opacity for FLASH_MS instead of starting a CSS fade at once, so the peak
    is readable). uiTick payloads are driven through window.__stubEmit (the
    listener the page registered on window.__JUCE__.backend). Natives are read
    back from window.__stubNativeCalls. The waveform canvas is instrumented
    (CanvasRenderingContext2D.prototype, #wave-canvas only, reset at each
    drawWave clearRect): playhead stroke x, Start-marker stroke x, and the
    3.2 px envelope nodes (arc).

      (a) activity: a tick bumping triggers[0] / [15] with velocities 127 / 32
          flashes pad 1 and pad 16 at 0.10 + 0.55 * v / 127, pad 1 brighter;
          un-bumped pads stay dark. lastSeq bump -> #midi-value = ui.midiNote
          with the tick's note / vel; the same seq with another note -> no
          repaint.
      (b) audition: a pad click -> auditionPad (pad0, vel) recorded.
      (c) infoRevision: the same revision -> no getPadInfo pull; a bumped
          revision (pad 2 renamed, pad 3 -> missing) -> exactly one pull, the
          new name and the MISSING badge render within one tick (33 ms + 1
          frame budget 120 ms).
      (d) marker: a well drag on pad 1 and pad 16 -> exactly one
          sliderDragStarted / sliderDragEnded on padN_start, writes bracketed,
          no foreign IDs; a host padN_start change -> marker x = sF * w.
      (e) playhead: playheadPad = selected -> one cursor at round(pos * w);
          another pad -> none; -1 -> none.
      (f) envelope: A / D node x == realToX (a), realToX (a + d) for Tune 0,
          +12, -12 (Start 10 %, A 20 ms, D 300 ms); Decay Full -> #wave-d-label
          keyed ui.envDFull and no D node.
      (g) A10: the Missing pad 10 selected -> #wave-reset visible and
          elementFromPoint (its centre) hits it; a click records
          resetPadToFactory (9). An ok pad -> hidden.
      (h) O1: a synthetic .mp3 (and .ogg) drop on pad 5 -> ui.toastNotAudio
          at once and zero dropSession* calls. Positive control: a .wav drop on
          pad 5 commits midi 40; a .wav on the well with pad 16 selected
          commits midi 51.
      (i) non-vacuity: every family observed >= 1 event.

    Usage:
      node plugins/O-simpleDrumMachine/tests/ui-probes/live-probe.mjs
      node plugins/O-simpleDrumMachine/tests/ui-probes/live-probe.mjs --nc
           negative control: the served SCRATCH copy of index.html loses
           `pointer-events: auto;` from the .wave-msg-link rule (the link then
           sits in the pointer-events:none .wave-msg box). (g) MUST fail.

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
const NC_RULE = /(\.wave-msg-link\s*\{[^}]*?)pointer-events:\s*auto;\s*/;

const pw = S.resolvePlaywright();
if (!pw) {
    console.log('live-probe: Playwright could not be resolved — NOTHING verified (exit 77 is not a pass).');
    process.exit(77);
}

let failures = 0;
const fail = (msg) => { ++failures; console.log(`  FAIL ${msg}`); };
const pass = (msg) => console.log(`  ok   ${msg}`);
const check = (ok, msg, why) => (ok ? pass(msg) : fail(`${msg}${why ? ' — ' + why : ''}`));
const observed = { 'a-flash': 0, 'a-midi': 0, 'b-audition': 0, 'c-pull': 0, 'd-marker': 0, 'e-playhead': 0, 'f-envelope': 0, 'g-reset': 0, 'h-drop': 0 };

console.log(`== ${PLUGIN} live-probe${NC ? ' (NEGATIVE CONTROL: .wave-msg-link pointer-events:auto removed)' : ''} ==`);
const built = S.buildRoot(PLUGIN);
console.log(`   stub=${built.stubKind} seed=${built.seedFrom}${built.seedError ? ' ERROR ' + built.seedError : ''}`);
if (built.stubKind !== 'generic' || !/overrides/.test(built.seedFrom || '')) fail('stub is not the generic stub seeded with generic-overrides.json');

if (NC) {
    const p = path.join(built.root, 'index.html');
    const src = fs.readFileSync(p, 'utf8');
    if (!NC_RULE.test(src)) { console.log('  NC mutation did not apply (.wave-msg-link pointer-events:auto not found)'); process.exit(3); }
    fs.writeFileSync(p, src.replace(NC_RULE, '$1'));
}

const size = S.readEditorSize(PLUGIN) || { w: 1060, h: 640 };
console.log(`   viewport ${size.w} x ${size.h}, reducedMotion=reduce`);
const srv = await S.serve(built.root);
const browser = await pw.chromium.launch();
const page = await browser.newPage({ viewport: { width: size.w, height: size.h }, reducedMotion: 'reduce' });
const errors = [];
page.on('pageerror', (e) => errors.push(`pageerror: ${e.message}`));
page.on('console', (m) => { if (m.type() === 'error') errors.push(`console.error: ${m.text()}`); });

// Canvas instrumentation, installed before any page script runs.
await page.addInitScript(() => {
    const log = window.__waveLog = { frames: 0, playheadX: [], markerX: [], nodes: [] };
    const canon = {};
    const norm = (s) => {
        if (!(s in canon)) { const c = document.createElement('canvas').getContext('2d'); c.strokeStyle = s; canon[s] = c.strokeStyle; }
        return canon[s];
    };
    const P = CanvasRenderingContext2D.prototype;
    const isWave = (ctx) => ctx.canvas && ctx.canvas.id === 'wave-canvas';
    const oClear = P.clearRect, oMove = P.moveTo, oArc = P.arc;
    P.clearRect = function (x, y, ...rest) {
        if (isWave(this) && x === 0 && y === 0) { log.frames++; log.playheadX = []; log.markerX = []; log.nodes = []; }
        return oClear.call(this, x, y, ...rest);
    };
    P.moveTo = function (x, y) {
        if (isWave(this)) {
            if (this.strokeStyle === norm('rgba(245,230,211,0.9)')) log.playheadX.push(x);
            else if (this.strokeStyle === norm('#D9AE3F') && y === 0) log.markerX.push(x);
        }
        return oMove.call(this, x, y);
    };
    P.arc = function (x, y, r, ...rest) {
        if (isWave(this) && r === 3.2) log.nodes.push({ x, y });
        return oArc.call(this, x, y, r, ...rest);
    };
});

try {
    await page.goto(`http://127.0.0.1:${srv.port}/index.html`);
    await page.waitForFunction(() => window.__stubStates && Array.isArray(window.__stubNativeCalls)
        && window.__stubNativeCalls.some((c) => c.name === 'getPadInfo')
        && window.__stubStates.sliders.size === 145
        && document.querySelector('#pad-1 .pad-name') && document.querySelector('#pad-1 .pad-name').textContent === 'Kick',
        null, { timeout: 15000 });
    await page.waitForTimeout(300);

    await page.evaluate(() => {
        const St = window.__stubStates;
        const log = window.__relayLog = [];
        for (const [id, st] of St.sliders) ['sliderDragStarted', 'sliderDragEnded', 'setNormalisedValue'].forEach((m) => {
            const orig = st[m];
            st[m] = function (...a) { log.push({ ev: m, id, arg: a[0] }); return orig.apply(this, a); };
        });
        const P = window.__probe = {};
        P.take = () => log.splice(0, log.length);
        P.calls = (name) => window.__stubNativeCalls.filter((c) => c.name === name);
        P.host = (id, v) => { const st = St.sliders.get(id); st.scaledValue = v; st.valueChangedEvent.callListeners(); };
        P.hostToggle = (id, v) => { const st = St.toggles.get(id); st.value = !!v; st.valueChangedEvent.callListeners(); };
        P.selected = () => { const e = document.querySelector('.pad.selected'); return e ? Number(e.dataset.pad) : -1; };
        P.waveW = () => document.getElementById('wave-canvas').clientWidth;
        P.waveH = () => document.getElementById('wave-canvas').clientHeight;
    });

    const frames = () => page.evaluate(() => new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(r))));
    const wave = () => page.evaluate(() => JSON.parse(JSON.stringify(window.__waveLog)));
    const calls = (name) => page.evaluate((n) => window.__probe.calls(n).map((c) => c.args), name);
    const takeRelay = () => page.evaluate(() => window.__probe.take());
    const center = async (sel) => {
        const b = await page.locator(sel).boundingBox();
        if (!b) throw new Error(`no box for ${sel}`);
        return { x: b.x + b.width / 2, y: b.y + b.height / 2, b };
    };
    const selectPad = async (p) => {
        await page.locator(`#pad-${p}`).click();
        await page.waitForFunction((p) => window.__probe.selected() === p, p, { timeout: 2000 });
        await frames();
        await page.waitForTimeout(60);       // getPadPeaks resolves -> markWave
        await frames();
    };

    // Level-triggered tick state, as the C++ timerCallback builds it.
    const tick = {
        infoRevision: await page.evaluate(() => window.__stubOverrides.natives.getPadInfo.revision),
        triggers: new Array(16).fill(0), velocities: new Array(16).fill(0),
        lastSeq: 0, lastNote: 0, lastVelocity: 0, playheadPad: -1, playheadPos: 0,
    };
    const emit = (patch = {}) => { Object.assign(tick, patch); return page.evaluate((t) => window.__stubEmit('uiTick', t), JSON.parse(JSON.stringify(tick))); };

    // ── (a) activity ────────────────────────────────────────────────────────
    console.log('-- (a) activity');
    {
        await emit();                                   // seeds lastTrig (the first tick never flashes)
        const op = await page.evaluate((t) => {
            window.__stubEmit('uiTick', t);             // emit + read in ONE task: the held peak
            return Array.from({ length: 16 }, (_, k) => document.querySelector(`#pad-${k + 1} .pad-flash`).style.opacity);
        }, { ...tick, triggers: tick.triggers.map((c, k) => (k === 0 || k === 15 ? c + 1 : c)),
             velocities: tick.velocities.map((v, k) => (k === 0 ? 127 : k === 15 ? 32 : v)) });
        tick.triggers[0] += 1; tick.triggers[15] += 1; tick.velocities[0] = 127; tick.velocities[15] = 32;
        const o1 = Number(op[0]), o16 = Number(op[15]);
        const want = (v) => 0.10 + 0.55 * v / 127;
        observed['a-flash'] += (o1 > 0 ? 1 : 0) + (o16 > 0 ? 1 : 0);
        check(Math.abs(o1 - want(127)) < 1e-6 && Math.abs(o16 - want(32)) < 1e-6 && o1 > o16,
            `(a) pad 1 flash ${o1.toFixed(4)} (v127), pad 16 flash ${o16.toFixed(4)} (v32), ordered by velocity`,
            `want ${want(127).toFixed(4)} / ${want(32).toFixed(4)}`);
        const others = op.filter((v, k) => k !== 0 && k !== 15 && Number(v || 0) > 0);
        check(others.length === 0, '(a) the 14 un-bumped pads did not flash', JSON.stringify(op));

        // a tick with the SAME counters flashes nothing
        await page.waitForTimeout(200);                 // > FLASH_MS: the held peak is cut to 0
        const op2 = await page.evaluate((t) => { window.__stubEmit('uiTick', t);
            return [document.querySelector('#pad-1 .pad-flash').style.opacity, document.querySelector('#pad-16 .pad-flash').style.opacity]; }, tick);
        check(op2.every((v) => Number(v || 0) === 0), '(a) unchanged counters -> no new flash', JSON.stringify(op2));

        await emit({ lastSeq: 7, lastNote: 36, lastVelocity: 90 });
        const m = await page.evaluate(() => { const e = document.getElementById('midi-value'); return { key: e.dataset.i18n, vars: e.dataset.i18nVars, text: e.textContent }; });
        const vars = m.vars ? JSON.parse(m.vars) : {};
        observed['a-midi'] += m.key === 'ui.midiNote' ? 1 : 0;
        check(m.key === 'ui.midiNote' && vars.note === '36' && vars.vel === '90' && /36/.test(m.text) && /90/.test(m.text),
            `(a) lastSeq 7 -> #midi-value "${m.text}"`, JSON.stringify(m));
        await page.evaluate(() => { document.getElementById('midi-value').textContent = 'SENTINEL'; });
        await emit({ lastNote: 51, lastVelocity: 1 });  // same seq 7
        const t2 = await page.evaluate(() => document.getElementById('midi-value').textContent);
        check(t2 === 'SENTINEL', '(a) same lastSeq -> no repaint', `text became "${t2}"`);
        await emit({ lastSeq: 8, lastNote: 51, lastVelocity: 127 });
        const t3 = await page.evaluate(() => document.getElementById('midi-value').textContent);
        observed['a-midi'] += t3 !== 'SENTINEL' ? 1 : 0;
        check(t3 !== 'SENTINEL' && /51/.test(t3) && /127/.test(t3), `(a) lastSeq 8 -> repaint "${t3}"`);
    }

    // ── (b) audition ────────────────────────────────────────────────────────
    console.log('-- (b) audition');
    {
        const n0 = (await calls('auditionPad')).length;
        await selectPad(1);
        const a = await calls('auditionPad');
        const last = a[a.length - 1];
        observed['b-audition'] += a.length - n0;
        check(a.length === n0 + 1 && last && last[0] === 0 && last[1] >= 1 && last[1] <= 127,
            `(b) pad 1 click -> auditionPad(${last ? last.join(', ') : '-'})`, `calls ${n0} -> ${a.length}`);
        await selectPad(16);
        const b = await calls('auditionPad');
        const lb = b[b.length - 1];
        observed['b-audition'] += b.length - a.length;
        check(b.length === a.length + 1 && lb && lb[0] === 15, `(b) pad 16 click -> auditionPad(${lb ? lb.join(', ') : '-'})`);
    }

    // ── (c) infoRevision ────────────────────────────────────────────────────
    console.log('-- (c) infoRevision');
    {
        const n0 = (await calls('getPadInfo')).length;
        await emit();                                   // same revision
        await page.waitForTimeout(120);
        const n1 = (await calls('getPadInfo')).length;
        check(n1 === n0, '(c) unchanged infoRevision -> no getPadInfo pull', `${n0} -> ${n1}`);

        const orig = await page.evaluate(() => JSON.stringify(window.__stubOverrides.natives.getPadInfo));
        await page.evaluate(() => {
            const n = window.__stubOverrides.natives;
            const info = JSON.parse(JSON.stringify(n.getPadInfo));
            info.pads[1].name = 'Rim Probe';
            info.pads[2].state = 'missing';
            info.revision += 1;
            n.getPadInfo = info;
        });
        const t0 = Date.now();
        await emit({ infoRevision: tick.infoRevision + 1 });
        let ok = true;
        try {
            await page.waitForFunction(() => document.querySelector('#pad-2 .pad-name').textContent === 'Rim Probe'
                && !document.querySelector('#pad-3 .pad-badge').hidden
                && document.querySelector('#pad-3 .pad-badge').dataset.i18n === 'ui.badgeMissing', null, { timeout: 120 });
        } catch { ok = false; }
        const dt = Date.now() - t0;
        const n2 = (await calls('getPadInfo')).length;
        observed['c-pull'] += n2 - n1;
        check(ok && n2 === n1 + 1, `(c) bumped infoRevision -> 1 pull, pad 2 "Rim Probe" + pad 3 MISSING badge in ${dt} ms`, `pulls ${n2 - n1}, rendered ${ok}`);

        // put the fixture back (revision +2) so the later families run on it
        await page.evaluate((o) => { const info = JSON.parse(o); info.revision += 2; window.__stubOverrides.natives.getPadInfo = info; }, orig);
        await emit({ infoRevision: tick.infoRevision + 2 });
        await page.waitForFunction(() => document.querySelector('#pad-2 .pad-name').textContent === 'Side Stick'
            && document.querySelector('#pad-3 .pad-badge').hidden, null, { timeout: 1000 });
    }

    // ── (d) marker ──────────────────────────────────────────────────────────
    console.log('-- (d) marker');
    for (const pad of [1, 16]) {
        await selectPad(pad);
        const pid = `pad${pad}_start`;
        const well = await center('#wave-well');
        await takeRelay();
        const y = well.y;
        await page.mouse.move(well.b.x + well.b.width * 0.30, y);
        await page.mouse.down();
        await page.mouse.move(well.b.x + well.b.width * 0.40, y, { steps: 4 });
        await page.mouse.move(well.b.x + well.b.width * 0.50, y, { steps: 4 });
        await page.mouse.up();
        await page.waitForTimeout(40);
        const evs = await takeRelay();
        observed['d-marker'] += evs.length;
        const cnt = (ev) => evs.filter((e) => e.ev === ev && e.id === pid).length;
        const foreign = evs.filter((e) => e.id !== pid);
        const fs0 = evs.findIndex((e) => e.ev === 'sliderDragStarted');
        const le = evs.map((e) => e.ev).lastIndexOf('sliderDragEnded');
        const bracketed = evs.every((e, i) => e.ev !== 'setNormalisedValue' || (i > fs0 && i < le));
        check(cnt('sliderDragStarted') === 1 && cnt('sliderDragEnded') === 1 && cnt('setNormalisedValue') >= 1 && foreign.length === 0 && bracketed,
            `(d) well drag pad ${pad}: 1 pair, ${cnt('setNormalisedValue')} write(s) on ${pid}`,
            `started ${cnt('sliderDragStarted')} ended ${cnt('sliderDragEnded')} foreign ${JSON.stringify(foreign.slice(0, 3))} bracketed ${bracketed}`);

        await page.evaluate((id) => window.__probe.host(id, 40), pid);
        await frames();
        const w = await page.evaluate(() => window.__probe.waveW());
        const lg = await wave();
        const want = Math.round(0.40 * w) + 0.5;
        observed['d-marker'] += lg.markerX.length;
        check(lg.markerX.length === 1 && Math.abs(lg.markerX[0] - want) < 1e-6, `(d) host ${pid} = 40 % -> marker x ${lg.markerX[0]} (want ${want})`);
        const relayEcho = await takeRelay();
        check(relayEcho.length === 0, `(d) host ${pid} change echoed no relay write`, JSON.stringify(relayEcho.slice(0, 3)));
    }

    // ── (e) playhead ────────────────────────────────────────────────────────
    console.log('-- (e) playhead');
    {
        // pad 16 is selected (last (d) pass)
        const w = await page.evaluate(() => window.__probe.waveW());
        await emit({ playheadPad: 15, playheadPos: 0.25 });
        await frames();
        let lg = await wave();
        const want = Math.round(0.25 * w) + 0.5;
        observed['e-playhead'] += lg.playheadX.length;
        check(lg.playheadX.length === 1 && Math.abs(lg.playheadX[0] - want) < 1e-6, `(e) playheadPad = selected (16), pos 0.25 -> cursor x ${lg.playheadX[0]} (want ${want})`);
        await emit({ playheadPad: 15, playheadPos: 0.75 });
        await frames();
        lg = await wave();
        const want2 = Math.round(0.75 * w) + 0.5;
        observed['e-playhead'] += lg.playheadX.length;
        check(lg.playheadX.length === 1 && Math.abs(lg.playheadX[0] - want2) < 1e-6, `(e) pos 0.75 -> cursor x ${lg.playheadX[0]} (want ${want2})`);
        const f0 = lg.frames;
        await emit({ playheadPad: 3, playheadPos: 0.5 });
        await frames();
        lg = await wave();
        check(lg.frames > f0 && lg.playheadX.length === 0, '(e) playheadPad = 4 (not selected) -> no cursor (frame redrawn)', JSON.stringify({ frames: [f0, lg.frames], x: lg.playheadX }));
        await emit({ playheadPad: 15, playheadPos: 0.5 });
        await frames();
        const f1 = (await wave()).frames;
        await emit({ playheadPad: -1, playheadPos: 0 });
        await frames();
        lg = await wave();
        check(lg.frames > f1 && lg.playheadX.length === 0, '(e) playheadPad = -1 -> no cursor (frame redrawn)');
    }

    // ── (f) envelope ────────────────────────────────────────────────────────
    console.log('-- (f) envelope (pad 1, Kick 1.2 s; Start 10 %, A 20 ms, D 300 ms)');
    {
        await selectPad(1);
        await page.evaluate(() => { const P = window.__probe; P.host('pad1_start', 10); P.host('pad1_attack', 20); P.host('pad1_decay', 300); });
        const dur = await page.evaluate(() => window.__stubOverrides.natives.getPadInfo.pads[0].lengthSeconds);
        for (const tune of [0, 12, -12]) {
            await page.evaluate((t) => window.__probe.host('pad1_tune', t), tune);
            await frames();
            const w = await page.evaluate(() => window.__probe.waveW());
            const lg = await wave();
            const ratio = Math.pow(2, tune / 12), sF = 0.10, a = 0.020, d = 0.300;
            const realToX = (t) => (sF + t * ratio / dur) * w;
            const xa = realToX(a), xd = realToX(a + d);
            const ys = lg.nodes.map((n) => n.y);
            observed['f-envelope'] += lg.nodes.length;
            check(lg.nodes.length === 2 && Math.abs(lg.nodes[0].x - xa) < 1e-6 && Math.abs(lg.nodes[1].x - xd) < 1e-6 && ys[0] < ys[1],
                `(f) Tune ${tune >= 0 ? '+' : ''}${tune}: A node ${lg.nodes[0] ? lg.nodes[0].x.toFixed(3) : '-'} (want ${xa.toFixed(3)}), D node ${lg.nodes[1] ? lg.nodes[1].x.toFixed(3) : '-'} (want ${xd.toFixed(3)})`,
                JSON.stringify(lg.nodes));
        }
        await page.evaluate(() => { window.__probe.host('pad1_tune', 0); window.__probe.host('pad1_decay', 5000); });
        await frames();
        const lg = await wave();
        const dl = await page.evaluate(() => { const e = document.getElementById('wave-d-label'); return { hidden: e.hidden, key: e.dataset.i18n }; });
        observed['f-envelope'] += lg.nodes.length;
        check(!dl.hidden && dl.key === 'ui.envDFull' && lg.nodes.length === 1, '(f) Decay Full -> ui.envDFull label, A node only', JSON.stringify({ dl, nodes: lg.nodes }));
        await page.evaluate(() => { window.__probe.host('pad1_start', 0); window.__probe.host('pad1_attack', 0); });
    }

    // ── (g) A10 reset link ──────────────────────────────────────────────────
    console.log('-- (g) A10 reset link');
    {
        await selectPad(10);
        const g = await page.evaluate(() => {
            const r = document.getElementById('wave-reset');
            const b = r.getBoundingClientRect();
            const cx = b.left + b.width / 2, cy = b.top + b.height / 2;
            const hit = document.elementFromPoint(cx, cy);
            return { hidden: r.hidden, display: getComputedStyle(r).display, w: b.width, h: b.height, cx, cy,
                     hits: !!hit && (hit === r || r.contains(hit)), hit: hit ? (hit.id || hit.className || hit.tagName) : null,
                     key: r.dataset.i18n, text: r.textContent };
        });
        check(!g.hidden && g.display !== 'none' && g.w > 0 && g.h > 0, `(g) Missing pad 10 -> #wave-reset visible "${g.text}" (${g.w.toFixed(1)} x ${g.h.toFixed(1)})`, JSON.stringify(g));
        check(g.hits, '(g) elementFromPoint (link centre) hits #wave-reset', `hit ${g.hit}`);
        const n0 = (await calls('resetPadToFactory')).length;
        await page.mouse.click(g.cx, g.cy);
        await page.waitForTimeout(40);
        const rc = await calls('resetPadToFactory');
        observed['g-reset'] += rc.length - n0;
        check(rc.length === n0 + 1 && rc[rc.length - 1][0] === 9, `(g) click -> resetPadToFactory(${rc.length ? rc[rc.length - 1].join(', ') : '-'})`, `calls ${n0} -> ${rc.length}`);
        await selectPad(1);
        const hid = await page.evaluate(() => { const r = document.getElementById('wave-reset'); return r.hidden || getComputedStyle(r).display === 'none'; });
        check(hid, '(g) ok pad 1 -> #wave-reset hidden');
        await selectPad(13);
        const hidEmpty = await page.evaluate(() => { const r = document.getElementById('wave-reset'); return r.hidden || getComputedStyle(r).display === 'none'; });
        check(hidEmpty, '(g) empty pad 13 -> #wave-reset hidden');
    }

    // ── (h) drops (O1) ──────────────────────────────────────────────────────
    console.log('-- (h) drops');
    {
        const drop = (sel, name) => page.evaluate(([sel, name]) => {
            const el = document.querySelector(sel);
            const b = el.getBoundingClientRect();
            const dt = new DataTransfer();
            dt.items.add(new File([new Uint8Array([82, 73, 70, 70, 0, 0, 0, 0])], name, { type: '' }));
            const ev = new DragEvent('drop', { bubbles: true, cancelable: true, dataTransfer: dt,
                clientX: b.left + b.width / 2, clientY: b.top + b.height / 2 });
            el.dispatchEvent(ev);
        }, [sel, name]);
        const sessionCalls = () => page.evaluate(() => window.__stubNativeCalls.filter((c) => /^dropSession/.test(c.name)).map((c) => ({ name: c.name, args: c.args.map((a) => (typeof a === 'string' && a.length > 40 ? '<b64>' : a)) })));
        const toast = () => page.evaluate(() => { const t = document.getElementById('toast'); return { key: t.dataset.i18n, show: t.classList.contains('show') }; });

        for (const name of ['beat.mp3', 'loop.ogg']) {
            await page.evaluate(() => { const t = document.getElementById('toast'); t.classList.remove('show'); delete t.dataset.i18n; });
            const n0 = (await sessionCalls()).length;
            await drop('#pad-5', name);
            const t = await toast();                    // read at once: no transfer happened first
            await page.waitForTimeout(80);
            const n1 = (await sessionCalls()).length;
            observed['h-drop'] += t.key === 'ui.toastNotAudio' ? 1 : 0;
            check(t.key === 'ui.toastNotAudio' && t.show && n1 === n0, `(h) ${name} on pad 5 -> not-audio toast at once, 0 dropSession calls`, JSON.stringify({ t, calls: n1 - n0 }));
        }

        // positive controls: the drop path is live, so the zero above means something
        const c0 = (await sessionCalls()).length;
        await drop('#pad-5', 'hit.wav');
        await page.waitForTimeout(150);
        let sc = (await sessionCalls()).slice(c0);
        let commit = sc.find((c) => c.name === 'dropSessionCommitFile');
        observed['h-drop'] += sc.length;
        check(sc.some((c) => c.name === 'dropSessionStart') && commit && commit.args[2] === 40, '(h) hit.wav on pad 5 -> session committed with midi 40', JSON.stringify(sc));

        await selectPad(16);
        const c1 = (await sessionCalls()).length;
        await drop('#wave-well', 'tail.wav');
        await page.waitForTimeout(150);
        sc = (await sessionCalls()).slice(c1);
        commit = sc.find((c) => c.name === 'dropSessionCommitFile');
        observed['h-drop'] += sc.length;
        check(commit && commit.args[2] === 51, '(h) tail.wav on the well (pad 16 selected) -> committed with midi 51', JSON.stringify(sc));
    }

    // ── (i) non-vacuity ─────────────────────────────────────────────────────
    console.log('-- (i) non-vacuity');
    for (const [fam, n] of Object.entries(observed)) {
        if (n >= 1) pass(`(i) ${fam}: ${n} event(s) observed`);
        else fail(`(i) ${fam}: observed ZERO events — vacuous`);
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
