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

    tooltip-probe.mjs
    O-simpleDrumMachine — tooltip census + edge clamp (Stage 3.2, PLAN-3.2 T13).

    Playwright `viewport: { width: 1060, height: 640 }` (the SHIPPING frame,
    read from PluginEditor.cpp setSize and recorded in the output; MEMORY
    pattern_tooltip_clamp_gate_viewport_sensitive — at the default 1280 x 720
    viewport an edge clamp is never exercised). For en, fr, zh-Hans
    (window.__setLanguage):

      census  every button, select, input, [role=button], [role=radiogroup],
              [role=slider] (minus the segment buttons inside .seg, whose
              radiogroup carries the tip) resolves closest('[data-tip]') with a
              non-empty data-tip and data-tip-title. 100 % required.
      clamp   every TIP_BINDINGS target (imported from the served js/i18n.js)
              gets a real `mouseover`; after TOOLTIP_DELAY_MS + 100 ms the
              #tooltip must be .visible and its rect inside [0, 1060] x [0, 640].
              Targets that are hidden at rest are revealed first: the settings
              popover is opened for #lang-select / #tips-toggle, and the
              Missing pad 10 is selected for #wave-reset.

    Usage:
      node plugins/O-simpleDrumMachine/tests/ui-probes/tooltip-probe.mjs
      node plugins/O-simpleDrumMachine/tests/ui-probes/tooltip-probe.mjs --nc
           negative control: the served SCRATCH copy of index.html computes
           `left = anchorCentreX - width / 2` (horizontal clamp removed). The
           right-edge targets (gear, MIDI-in) MUST fail.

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
const LANGS = ['en', 'fr', 'zh-Hans'];
const CLAMP_LINE = 'const left = Math.max(TOOLTIP_MARGIN, Math.min(maxLeft, anchorCentreX - width / 2));';
const POPOVER_TARGETS = new Set(['#lang-select', '#tips-toggle']);

const pw = S.resolvePlaywright();
if (!pw) {
    console.log('tooltip-probe: Playwright could not be resolved — NOTHING verified (exit 77 is not a pass).');
    process.exit(77);
}

let failures = 0;
const fail = (msg) => { ++failures; console.log(`  FAIL ${msg}`); };
const pass = (msg) => console.log(`  ok   ${msg}`);

console.log(`== ${PLUGIN} tooltip-probe${NC ? ' (NEGATIVE CONTROL: horizontal clamp removed)' : ''} ==`);
const built = S.buildRoot(PLUGIN);
console.log(`   stub=${built.stubKind} seed=${built.seedFrom}${built.seedError ? ' ERROR ' + built.seedError : ''}`);
if (built.stubKind !== 'generic' || !/overrides/.test(built.seedFrom || '')) fail('stub is not the generic stub seeded with generic-overrides.json');

if (NC) {
    const p = path.join(built.root, 'index.html');
    const src = fs.readFileSync(p, 'utf8');
    if (!src.includes(CLAMP_LINE)) { console.log('  NC mutation did not apply (clamp line not found)'); process.exit(3); }
    fs.writeFileSync(p, src.replace(CLAMP_LINE, 'const left = anchorCentreX - width / 2;   // NC: clamp removed'));
}

const size = S.readEditorSize(PLUGIN) || { w: 1060, h: 640 };
if (size.w !== 1060 || size.h !== 640) fail(`editor size read as ${size.w} x ${size.h}, expected 1060 x 640`);
console.log(`   viewport ${size.w} x ${size.h} (Playwright viewport option)`);
const srv = await S.serve(built.root);
const browser = await pw.chromium.launch();
const page = await browser.newPage({ viewport: { width: size.w, height: size.h } });
const errors = [];
page.on('pageerror', (e) => errors.push(`pageerror: ${e.message}`));
page.on('console', (m) => { if (m.type() === 'error') errors.push(`console.error: ${m.text()}`); });

let censusTotal = 0, clampTotal = 0;
try {
    await page.goto(`http://127.0.0.1:${srv.port}/index.html`);
    await page.waitForFunction(() => typeof window.__setLanguage === 'function'
        && document.querySelector('#pad-1 .pad-name') && document.querySelector('#pad-1 .pad-name').textContent === 'Kick',
        null, { timeout: 15000 });
    await page.waitForTimeout(300);

    const vp = await page.evaluate(() => ({ w: window.innerWidth, h: window.innerHeight }));
    console.log(`   window.inner ${vp.w} x ${vp.h}`);
    if (vp.w !== size.w || vp.h !== size.h) fail(`window.inner ${vp.w} x ${vp.h} != ${size.w} x ${size.h}`);

    const bindings = await page.evaluate(async () => (await import('./js/i18n.js')).TIP_BINDINGS.map((r) => r[0]));
    const delay = await page.evaluate(() => {
        const m = Array.from(document.scripts).map((s) => s.textContent).join('\n').match(/const TOOLTIP_DELAY_MS\s*=\s*(\d+)/);
        return m ? Number(m[1]) : null;
    });
    console.log(`   TIP_BINDINGS ${bindings.length} rows; TOOLTIP_DELAY_MS ${delay}; wait ${delay + 100} ms per target`);
    if (bindings.length !== 37) fail(`TIP_BINDINGS has ${bindings.length} rows (pin 37 after Stage 3.2 T8)`);
    if (!(delay > 0)) fail('TOOLTIP_DELAY_MS not found in the page');

    const popoverOpen = () => page.evaluate(() => document.getElementById('gear-btn').getAttribute('aria-expanded') === 'true');
    const setPopover = async (open) => {
        if ((await popoverOpen()) !== open) { await page.locator('#gear-btn').click(); await page.waitForTimeout(120); }
    };
    const selectPad = async (p) => {
        await page.locator(`#pad-${p}`).click();
        await page.waitForFunction((p) => document.querySelector('.pad.selected') && Number(document.querySelector('.pad.selected').dataset.pad) === p, p, { timeout: 2000 });
        await page.evaluate(() => new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(r))));
        await page.waitForTimeout(80);
    };

    for (const lang of LANGS) {
        console.log(`-- ${lang}`);
        await page.evaluate((l) => window.__setLanguage(l), lang);
        await page.waitForTimeout(80);

        // ── census ──────────────────────────────────────────────────────────
        const census = await page.evaluate(() => {
            const sel = 'button, select, input, [role=button], [role=radiogroup], [role=slider]';
            const out = [];
            for (const el of document.querySelectorAll(sel)) {
                if (el.closest('.seg') && el.closest('.seg') !== el) continue;     // segment buttons: the radiogroup carries the tip
                const t = el.closest('[data-tip]');
                const id = el.id ? `#${el.id}` : `${el.tagName.toLowerCase()}.${el.className}`;
                out.push({ id, ok: !!t && (t.getAttribute('data-tip') || '').trim().length > 0 && (t.getAttribute('data-tip-title') || '').trim().length > 0,
                           via: t ? (t.id ? `#${t.id}` : t.className) : null });
            }
            return out;
        });
        censusTotal += census.length;
        const missing = census.filter((c) => !c.ok);
        if (census.length < 30) fail(`(census ${lang}) only ${census.length} controls found — selector matched too little`);
        if (missing.length === 0) pass(`(census ${lang}) ${census.length}/${census.length} controls resolve a non-empty tip`);
        else fail(`(census ${lang}) ${missing.length} control(s) without a tip: ${missing.map((m) => m.id).join(', ')}`);

        // ── clamp ───────────────────────────────────────────────────────────
        let inside = 0;
        for (const selector of bindings) {
            const needPopover = POPOVER_TARGETS.has(selector);
            await setPopover(needPopover);
            if (selector === '#wave-reset') await selectPad(10);

            const r = await page.evaluate(async ([selector, wait]) => {
                const el = document.querySelector(selector);
                if (!el) return { err: 'not found' };
                const b = el.getBoundingClientRect();
                if (b.width === 0 || b.height === 0) return { err: 'target not rendered' };
                document.body.dispatchEvent(new MouseEvent('mouseout', { bubbles: true }));
                el.dispatchEvent(new MouseEvent('mouseout', { bubbles: true, relatedTarget: null }));
                el.dispatchEvent(new MouseEvent('mouseover', { bubbles: true, clientX: b.left + b.width / 2, clientY: b.top + b.height / 2 }));
                await new Promise((res) => setTimeout(res, wait));
                const tip = document.getElementById('tooltip');
                const t = tip.getBoundingClientRect();
                const res = { visible: tip.classList.contains('visible'), l: t.left, t: t.top, r: t.right, b: t.bottom, text: tip.textContent.slice(0, 40) };
                el.dispatchEvent(new MouseEvent('mouseout', { bubbles: true, relatedTarget: null }));
                return res;
            }, [selector, delay + 100]);

            if (selector === '#wave-reset') await selectPad(1);

            if (r.err) { fail(`(clamp ${lang}) ${selector}: ${r.err}`); continue; }
            const ok = r.visible && r.l >= 0 && r.t >= 0 && r.r <= size.w && r.b <= size.h;
            if (ok) ++inside;
            else fail(`(clamp ${lang}) ${selector}: visible ${r.visible}, rect [${r.l.toFixed(1)}, ${r.t.toFixed(1)}, ${r.r.toFixed(1)}, ${r.b.toFixed(1)}] outside [0, 0, ${size.w}, ${size.h}] — "${r.text}"`);
        }
        await setPopover(false);
        clampTotal += bindings.length;
        if (inside === bindings.length) pass(`(clamp ${lang}) ${inside}/${bindings.length} tooltips shown inside ${size.w} x ${size.h}`);
        else console.log(`  ..   (clamp ${lang}) ${inside}/${bindings.length} inside`);
    }
    await page.evaluate(() => window.__setLanguage('en'));
} catch (e) {
    fail(`probe aborted: ${e && e.stack ? e.stack.split('\n').slice(0, 3).join(' | ') : e}`);
} finally {
    if (errors.length) { errors.forEach((e) => fail(`page console: ${e}`)); }
    await browser.close();
    await srv.close();
    fs.rmSync(built.root, { recursive: true, force: true });
}

if (censusTotal === 0 || clampTotal === 0) fail('vacuous: no census or clamp rows ran');
console.log(`TALLY ${failures === 0 ? 'PASS' : 'FAIL'} — ${failures} failure(s); census rows ${censusTotal}, clamp rows ${clampTotal}${NC ? ' [negative control]' : ''}`);
process.exit(failures === 0 ? 0 : Math.min(failures, 76));
