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

    O-AmbiComp - tooltip edge clamp AT THE SHIPPING VIEWPORT (Stage 3 T16)

    Ported from plugins/O-ReverseDelay/tests/ui_tooltip_clamp_check.js (the
    gate of the canon tooltip renderer this page now carries). The REAL page
    is served at 900 x 560 with only js/juce/index.js swapped for the stub,
    hover help ON, and every tooltip is raised by a real hover and measured,
    once per language of js/i18n.js LANGUAGES.

    For EVERY [data-tip] anchor, IN EACH LANGUAGE (the five O-ReverseDelay
    assertions, unchanged):
      1. the tip is at its natural width, not shrink-wrapped to the space on
         its right;
      2. left >= MARGIN and right <= innerWidth - MARGIN;
      3. top >= 0 and bottom <= innerHeight (the above / below flip keeps it
         on screen: the language-sensitive one, because a longer string wraps
         to more lines inside the max-width cap);
      4. the arrow points inside the tip;
      5. the tip is no wider than .tooltip's own max-width (parsed from the
         page's CSS).
    Vacuity guards per language: the clamp engages at least once, and every
    anchor's copy differs from English.

    Differences from the O-ReverseDelay file, all forced by this page:
      - the tree is built by scripts/serve-ui.js (generic stub, module CSS
        and fonts placed as the editor serves them), not a per-plugin stub;
      - the CSS is inline in index.html, so the .tooltip rule is parsed there;
      - anchors are enumerated as ELEMENTS, not by id: most anchors here are
        the .control-group / .select-row around a control (TIP_BINDINGS
        wrapper column) and carry no id. Each is named by its own id or by
        the [data-param] control inside it, and the names must be unique, so
        none can be skipped silently;
      - no sync / free mode swap; the second pass is the open settings
        popover, as there.

    Added for this page (T16):
      COVERAGE  every one of the 19 [data-param] controls sits in a tip
                anchor, and the four meters (six zones), the two displays and
                the header readout carry tips, in every language;
      FIELD     no tip opens while a value-entry field is open, and tips
                return once it is closed;
      SWITCH    with hover help OFF a control's tip does not show and the
                gear's (data-tip-always) still does.

      ROWS      (WR-08) with the settings popover open, the Language and the
                Hover-help tip overlap neither .settings-row, in every
                language: the page moves them to the left of the popover.

    usage: node tests/ui_tooltip_clamp_check.js [--root <repo root>]
           --root: a scratch tree holding plugins/O-AmbiComp (negative
           controls); default is the repository this file sits in.
    Exit code = number of failed assertions (0 = all pass); 77 = Playwright
    could not be resolved and NOTHING was verified (not a pass).

  ==============================================================================
*/
'use strict';

const fs   = require('fs');
const path = require('path');
const vm   = require('vm');

const REAL_REPO = path.resolve(__dirname, '..', '..', '..');
const argv = process.argv.slice(2);
const rootArg = argv.indexOf('--root');
const repoRoot = rootArg >= 0 ? path.resolve(argv[rootArg + 1]) : REAL_REPO;
const S = require(path.join(REAL_REPO, 'scripts', 'serve-ui.js'));

const PLUGIN     = 'O-AmbiComp';
const pluginRoot = path.join(repoRoot, 'plugins', PLUGIN);
const publicDir  = path.join(pluginRoot, 'Source', 'ui', 'public');

// Mirrored from the page and the editor, and cross-checked against both below.
const SHIP_W = 900;
const SHIP_H = 560;
const TOOLTIP_MARGIN = 8;
const DOCUMENTED_MAX_W = 230;

// What T16 owes a tip besides the 19 controls.
const OWED_ANCHORS = [
    'status-line',
    'tipzone-in-upper', 'tipzone-in-lower', 'tipzone-out-upper', 'tipzone-out-lower',
    'tipzone-comp-gr', 'tipzone-lim-gr',
    'panel-transfer', 'panel-history',
];

let failed = 0;
function check(cond, desc) {
    console.log(`  ${cond ? 'PASS' : 'FAIL'}: ${desc}`);
    if (!cond) ++failed;
}

(async () => {
    console.log('== O-AmbiComp ui_tooltip_clamp_check ==');
    console.log(`   viewport pinned to the SHIPPING size ${SHIP_W} x ${SHIP_H}\n`);

    const appJs     = fs.readFileSync(path.join(publicDir, 'js', 'app.js'), 'utf8');
    const indexHtml = fs.readFileSync(path.join(publicDir, 'index.html'), 'utf8');
    const editorCpp = fs.readFileSync(path.join(pluginRoot, 'Source', 'PluginEditor.cpp'), 'utf8');

    check(new RegExp(`TOOLTIP_MARGIN\\s*=\\s*${TOOLTIP_MARGIN}\\b`).test(appJs),
        `TOOLTIP_MARGIN in app.js is ${TOOLTIP_MARGIN} (this file mirrors it)`);
    // The .tooltip RULE specifically, not the first max-width on the page.
    const tipRule  = indexHtml.match(/\n\s*\.tooltip\s*\{[\s\S]*?\}/);
    const capMatch = tipRule && tipRule[0].match(/max-width:\s*(\d+(?:\.\d+)?)px/);
    const NATURAL_MAX_W = capMatch ? parseFloat(capMatch[1]) : NaN;
    check(Number.isFinite(NATURAL_MAX_W),
        `.tooltip max-width parsed from index.html: ${capMatch ? capMatch[1] + 'px' : 'NOTHING'}`);
    check(NATURAL_MAX_W === DOCUMENTED_MAX_W,
        `.tooltip max-width is the documented ${DOCUMENTED_MAX_W}px (parsed ${NATURAL_MAX_W}px). If the cap moved `
        + 'deliberately, move DOCUMENTED_MAX_W with it and re-read the sweep: every language wraps inside this cap');
    check(new RegExp(`setSize\\s*\\(\\s*${SHIP_W}\\s*,\\s*${SHIP_H}\\s*\\)`).test(editorCpp),
        `editor setSize is ${SHIP_W} x ${SHIP_H}: the viewport measured below`);

    // The language list is DERIVED from js/i18n.js; there is no default pair.
    const i18nSrc = fs.readFileSync(path.join(publicDir, 'js', 'i18n.js'), 'utf8')
        .replace(/(^|\n)(\s*)export\s+(const|let|function|class)\s/g, '$1$2$3 ');
    const i18nBox = { console: { warn() {}, error() {}, log() {} } };
    vm.createContext(i18nBox);
    vm.runInContext(`${i18nSrc}\n;globalThis.__x = { I18N, TIP_BINDINGS, LANGUAGES };`, i18nBox, { timeout: 5000 });
    const LANGS = i18nBox.__x.LANGUAGES;
    const BINDINGS = i18nBox.__x.TIP_BINDINGS;
    check(Array.isArray(LANGS) && LANGS.length >= 2 && LANGS[0] === 'en' && LANGS.every((l) => typeof l === 'string' && l),
        `LANGUAGES parsed from js/i18n.js and drives this sweep: ${JSON.stringify(LANGS)}`);
    if (!Array.isArray(LANGS) || LANGS.length < 2) {
        console.log('\n  ABORT: LANGUAGES is unreadable. Refusing to sweep a guessed language list.');
        process.exit(failed || 1);
    }

    const pw = S.resolvePlaywright();
    if (pw == null) {
        console.log('\n  SKIP: playwright not resolvable (npx playwright install chromium).');
        console.log('  The tooltip edge clamp is NOT verified without it.');
        process.exit(77);
    }

    const built = S.buildRoot(PLUGIN, { repoRoot });
    const srv = await S.serve(built.root);
    const browser = await pw.chromium.launch();
    try {
        // `viewport`, not `viewportSize` (silently ignored: 1280 x 720, where
        // the clamp never engages and everything passes).
        const page = await browser.newPage({ viewport: { width: SHIP_W, height: SHIP_H } });
        const consoleErrors = [];
        page.on('console', (m) => { if (m.type() === 'error') consoleErrors.push(m.text()); });
        page.on('pageerror', (e) => consoleErrors.push(String(e)));

        await page.goto(`http://127.0.0.1:${srv.port}/index.html`, { waitUntil: 'networkidle' });
        await page.evaluate(() => document.fonts.ready);
        const ebgFaces = await page.evaluate(() => [...document.fonts]
            .filter((f) => f.family.replace(/^["']|["']$/g, '') === 'EB Garamond').map((f) => f.status));
        check(ebgFaces.includes('loaded') && !ebgFaces.includes('error'),
            `bundled EB Garamond faces loaded (${ebgFaces.join(', ') || 'none'})`);

        // The page is alive: readouts are written by JS.
        const knobBlock = appJs.match(/const KNOB_IDS = \[([\s\S]*?)\];/);
        const expectedReadouts = knobBlock ? [...knobBlock[1].matchAll(/['"]([A-Za-z0-9_]+)['"]/g)].length : -1;
        const boundReadouts = await page.$$eval('.knob-value',
            (els) => els.filter((e) => e.textContent.trim() !== '' && e.textContent.trim() !== '—').length);
        check(expectedReadouts > 0, `KNOB_IDS parsed from app.js: expecting ${expectedReadouts} readouts`);
        check(boundReadouts === expectedReadouts,
            `app.js ran and bound the knobs: ${boundReadouts}/${expectedReadouts} readouts populated`);
        check(consoleErrors.length === 0, 'no console errors on load' + (consoleErrors.length ? `: ${consoleErrors[0]}` : ''));

        const vp = await page.evaluate(() => ({ w: window.innerWidth, h: window.innerHeight }));
        check(vp.w === SHIP_W && vp.h === SHIP_H, `viewport really is ${SHIP_W} x ${SHIP_H} (got ${vp.w} x ${vp.h})`);

        // HOVER HELP ON in this probe, stated and asserted, not assumed.
        const tipsOn = await page.evaluate(() => {
            const b = document.getElementById('tips-toggle');
            if (b && b.getAttribute('aria-pressed') !== 'true') b.click();
            return !!b && b.getAttribute('aria-pressed') === 'true';
        });
        check(tipsOn, 'hover help is ON for the sweep (#tips-toggle aria-pressed = true)');

        // Anchors as ELEMENTS. Each is tagged with an index for this run (a
        // data attribute the page does not read) and named for the report.
        const anchors = await page.evaluate(() => [...document.querySelectorAll('[data-tip]')].map((el, i) => {
            el.setAttribute('data-clamp-probe', String(i));
            const inner = el.matches('[data-param]') ? el : el.querySelector('[data-param]');
            return { i, name: el.id || (inner ? 'group:' + inner.dataset.param : ''), params: inner ? [inner.dataset.param] : [] };
        }));
        const names = anchors.map((a) => a.name);
        check(names.every((n) => n !== ''), 'every [data-tip] anchor can be named (its id, or the control inside it)'
            + (names.every((n) => n !== '') ? '' : `: ${names.filter((n) => n === '').length} unnamed`));
        check(new Set(names).size === names.length, `anchor names are unique, so none is skipped (${names.length})`);
        check(anchors.length === BINDINGS.length,
            `one anchor per TIP_BINDINGS row: ${anchors.length} anchors, ${BINDINGS.length} rows`);

        // ── COVERAGE (T16) ──────────────────────────────────────────────────
        const coverage = await page.evaluate(() => [...document.querySelectorAll('[data-param]')].map((el) => ({
            id: el.dataset.param, covered: el.closest('[data-tip]') !== null })));
        const bare = coverage.filter((c) => !c.covered).map((c) => c.id);
        check(coverage.length === 19 && bare.length === 0,
            `every one of the ${coverage.length} [data-param] controls sits in a tip anchor` + (bare.length ? `: NONE ON ${bare.join(', ')}` : ''));
        const owedMissing = OWED_ANCHORS.filter((id) => !names.includes(id));
        check(owedMissing.length === 0,
            `the header readout, the four meters (six zones) and the two displays carry tips (${OWED_ANCHORS.length})`
            + (owedMissing.length ? `: MISSING ${owedMissing.join(', ')}` : ''));

        const dwell = Number((appJs.match(/TOOLTIP_DELAY_MS\s*=\s*(\d+)/) || [])[1] || 350);
        const tipVisible = () => page.evaluate(() => document.getElementById('tooltip').classList.contains('visible'));
        const waitVisible = async () => {
            try {
                await page.waitForFunction(() => document.getElementById('tooltip').classList.contains('visible'),
                                           null, { timeout: dwell + 1500 });
                return true;
            } catch { return false; }
        };
        const leave = async () => {
            await page.mouse.move(2, 2);
            await page.waitForFunction(() => !document.getElementById('tooltip').classList.contains('visible'),
                                       null, { timeout: 2000 }).catch(() => {});
        };

        const tipTextByLang = new Map();
        const stats = new Map();

        for (const lang of LANGS) {
            const applied = await page.evaluate((l) => {
                if (typeof window.__setLanguage !== 'function') return '__MISSING__';
                window.__setLanguage(l);
                const sel = document.getElementById('lang-select');
                return sel ? sel.value : l;
            }, lang);
            check(applied === lang, `[${lang}] window.__setLanguage('${lang}') applied and synced the selector`
                + (applied === lang ? '' : ` (got "${applied}")`));

            const texts = await page.evaluate(() => Object.fromEntries(
                [...document.querySelectorAll('[data-tip]')].map((e) => [e.getAttribute('data-clamp-probe'), {
                    t: e.getAttribute('data-tip-title') || '', b: e.getAttribute('data-tip') || '' }])));
            tipTextByLang.set(lang, texts);
            const nameOf = (i) => names[Number(i)];
            const blank = Object.entries(texts).filter(([, v]) => !v.t || !v.b).map(([k]) => nameOf(k));
            check(blank.length === 0, `[${lang}] every anchor carries a non-empty title AND body`
                + (blank.length ? `: BLANK ${blank.join(', ')}` : ''));
            const unsub = Object.entries(texts).filter(([, v]) => /\{\w+\}/.test(v.t) || /\{\w+\}/.test(v.b)).map(([k]) => nameOf(k));
            check(unsub.length === 0, `[${lang}] no unsubstituted {token} placeholder survives into a tip`
                + (unsub.length ? `: ${unsub.join(', ')}` : ''));

            let clampedCount = 0, flippedCount = 0, worstRight = -1e9, worstRightId = '-', widest = 0, tallest = 0, tallestId = '-';
            const measured = new Set();
            let settingsTips = 0;

            const sweep = async (pass) => {
                for (const a of anchors) {
                    if (measured.has(a.i)) continue;
                    const sel = `[data-clamp-probe="${a.i}"]`;
                    const shown = await page.$eval(sel, (el) => {
                        const r = el.getBoundingClientRect();
                        return r.width > 0 && r.height > 0 && getComputedStyle(el).visibility !== 'hidden';
                    }).catch(() => false);
                    if (!shown) continue;            // inside the closed popover: the second pass takes it
                    measured.add(a.i);

                    let hovered = true;
                    try { await page.hover(sel, { timeout: 3000 }); } catch { hovered = false; }
                    if (!hovered) { check(false, `[${lang}] ${a.name} [${pass}]: the anchor can be hovered (nothing covers it)`); continue; }
                    if (!(await waitVisible())) {
                        check(false, `[${lang}] ${a.name} [${pass}]: tooltip became visible within the ${dwell} ms dwell`);
                        continue;
                    }

                    const m = await page.evaluate(() => {
                        const t = document.getElementById('tooltip');
                        const r = t.getBoundingClientRect();
                        const arrow = parseFloat(getComputedStyle(t).getPropertyValue('--arrow-x')) || 0;
                        // WR-08: the settings rows the tip lies on (any overlap of the two boxes).
                        const rows = [...document.querySelectorAll('.settings-popover:not([hidden]) .settings-row')].filter((row) => {
                            const q = row.getBoundingClientRect();
                            return q.width > 0 && q.height > 0 && r.left < q.right && r.right > q.left && r.top < q.bottom && r.bottom > q.top;
                        }).length;
                        const arrowY = parseFloat(getComputedStyle(t).getPropertyValue('--arrow-y')) || 0;
                        return { left: r.left, right: r.right, top: r.top, bottom: r.bottom, w: r.width, h: r.height, arrow, arrowY, rows,
                                 placement: t.getAttribute('data-placement') || '?', text: (t.textContent || '').trim().length };
                    });

                    const notShrunk = m.w > NATURAL_MAX_W * 0.5 || m.text < 40;
                    const insideX   = m.left >= TOOLTIP_MARGIN - 0.5 && m.right <= SHIP_W - TOOLTIP_MARGIN + 0.5;
                    const insideY   = m.top >= -0.5 && m.bottom <= SHIP_H + 0.5;
                    const arrowOk   = m.arrow >= 0 && m.arrow <= m.w && (m.placement !== 'left' || (m.arrowY >= 0 && m.arrowY <= m.h));
                    const withinCap = m.w <= NATURAL_MAX_W + 0.5;      // the page is border-box: the cap includes padding and border

                    if (m.right > worstRight) { worstRight = m.right; worstRightId = a.name; }
                    if (m.w > widest) widest = m.w;
                    if (m.h > tallest) { tallest = m.h; tallestId = a.name; }
                    if (m.left <= TOOLTIP_MARGIN + 0.5 || m.right >= SHIP_W - TOOLTIP_MARGIN - 0.5) ++clampedCount;
                    if (m.placement === 'below') ++flippedCount;

                    check(notShrunk && insideX && insideY && arrowOk && withinCap,
                        `[${lang}] ${a.name}: w=${m.w.toFixed(1)} h=${m.h.toFixed(1)} `
                        + `x=[${m.left.toFixed(1)}, ${m.right.toFixed(1)}] y=[${m.top.toFixed(1)}, ${m.bottom.toFixed(1)}] `
                        + `${m.placement} arrow=${m.arrow.toFixed(1)}`
                        + (notShrunk ? '' : ' — SHRINK-WRAPPED') + (insideX ? '' : ' — OVERFLOWS HORIZONTALLY')
                        + (insideY ? '' : ' — OVERFLOWS VERTICALLY') + (arrowOk ? '' : ' — ARROW OUTSIDE TIP')
                        + (withinCap ? '' : ' — WIDER THAN max-width'));
                    if (pass === 'settings') {
                        ++settingsTips;
                        check(m.rows === 0, `[${lang}] ${a.name}: the tip covers no settings row (${m.placement})`
                            + (m.rows === 0 ? '' : ` — COVERS ${m.rows} SETTINGS ROW(S)`));
                    }
                    await leave();
                }
            };

            await sweep('page');

            // Second pass with the settings popover open: #lang-select and
            // #tips-toggle are real anchors in a panel that ships hidden, in
            // the top-right corner where the clamp and the flip bite hardest.
            await page.click('#gear-btn');
            await page.waitForTimeout(50);
            const popoverOpen = await page.$eval('#settings-popover', (el) => !el.hidden).catch(() => false);
            check(popoverOpen, `[${lang}] the settings popover OPENS on a click`);
            await leave();
            await sweep('settings');
            await page.keyboard.press('Escape');
            await page.waitForTimeout(50);
            check(settingsTips === 2, `[${lang}] both settings tooltips (Language, Hover help) were measured against the settings rows: ${settingsTips}/2`);

            check(measured.size === anchors.length,
                `[${lang}] every tooltip anchor was measured (page + open settings popover): ${measured.size}/${anchors.length}`
                + (measured.size === anchors.length ? '' : ` — NEVER VISIBLE: ${anchors.filter((a) => !measured.has(a.i)).map((a) => a.name).join(', ')}`));
            check(clampedCount > 0, `[${lang}] the edge clamp actually engaged for ${clampedCount} anchor(s)`);

            stats.set(lang, { clamped: clampedCount, flipped: flippedCount, widest, tallest, tallestId, worstRight, worstRightId, measured: measured.size });
        }

        {
            const en = tipTextByLang.get('en') || {};
            for (const lang of LANGS.filter((l) => l !== 'en')) {
                const other = tipTextByLang.get(lang) || {};
                const same = Object.keys(en).filter((k) => other[k] && en[k].t === other[k].t && en[k].b === other[k].b);
                check(same.length === 0,
                    `[${lang}] every anchor's copy actually CHANGED between en and ${lang}: `
                    + `${Object.keys(en).length - same.length}/${Object.keys(en).length} differ`
                    + (same.length ? ` — UNCHANGED: ${same.map((k) => names[Number(k)]).join(', ')}` : ''));
            }
        }

        console.log(`\n   ── geometry per language, measured at ${SHIP_W} x ${SHIP_H} ──`);
        for (const lang of LANGS) {
            const st = stats.get(lang);
            if (!st) continue;
            console.log(`   ${lang}: ${st.measured} anchors  clamped ${st.clamped}  flipped-below ${st.flipped}  `
                + `widest ${st.widest.toFixed(1)}  tallest ${st.tallest.toFixed(1)} (${st.tallestId})  `
                + `right-most ${st.worstRightId} @ ${st.worstRight.toFixed(1)} of ${SHIP_W} (limit ${SHIP_W - TOOLTIP_MARGIN})`);
        }
        console.log('');

        // ── FIELD: no tip while a value-entry field is open ─────────────────
        await page.evaluate(() => window.__setLanguage('en'));
        {
            const grp = '[data-clamp-probe="' + anchors.find((a) => a.name === 'group:threshold').i + '"]';
            // Sanity first: the tip of this group shows on a plain hover.
            await leave();
            await page.hover('#threshold-knob .knob-visual');
            const before = await waitVisible();
            await leave();

            await page.dblclick('#threshold-value');
            const open = await page.evaluate(() => document.querySelector('.knob-value-input') !== null);
            // Walk the pointer across the group's children, as a hand does
            // after the double-click, and wait well past the dwell each time.
            let shownWhileOpen = false;
            for (const target of ['#threshold-knob .knob-visual', `${grp} .param-label`, '#threshold-value', '#ratio-knob .knob-visual', '#threshold-knob .knob-visual']) {
                const box = await (await page.$(target)).boundingBox();
                await page.mouse.move(box.x + box.width / 2, box.y + box.height / 2, { steps: 4 });
                await page.waitForTimeout(dwell + 250);
                if (await tipVisible()) shownWhileOpen = true;
            }
            const stillOpen = await page.evaluate(() => document.querySelector('.knob-value-input') !== null);
            check(before && open && stillOpen && !shownWhileOpen,
                'no tip opens while a value-entry field is open (pointer walked over its group and a neighbour, '
                + `${dwell + 250} ms at each stop)`
                + (before ? '' : ' — SANITY: the tip did not show before the field opened')
                + (open && stillOpen ? '' : ' — the field was not open throughout')
                + (shownWhileOpen ? ' — A TIP OPENED OVER THE FIELD' : ''));

            await page.keyboard.press('Escape');
            await leave();
            await page.hover('#threshold-knob .knob-visual');
            const after = await waitVisible();
            check(after, 'tips return once the field is closed (Escape, pointer out and back)');
            await leave();

            // A tip already on its way when the field opens is withdrawn.
            await page.hover('#knee-knob .knob-visual');
            await waitVisible();
            await page.dblclick('#knee-value');
            await page.waitForTimeout(dwell + 250);
            const overField = await tipVisible();
            check(!overField, 'a double-click that opens the field leaves no tip standing over it');
            await page.keyboard.press('Escape');
            await leave();
        }

        // ── SWITCH: hover help off ──────────────────────────────────────────
        {
            await page.click('#gear-btn');
            await page.click('#tips-toggle');
            const off = await page.$eval('#tips-toggle', (b) => b.getAttribute('aria-pressed') === 'false');
            await page.keyboard.press('Escape');
            await leave();
            await page.hover('#ratio-knob .knob-visual');
            await page.waitForTimeout(dwell + 400);
            const controlTip = await tipVisible();
            await leave();
            await page.hover('#gear-btn');
            const gearTip = await waitVisible();
            await leave();
            check(off && !controlTip && gearTip,
                'hover help OFF: a control shows no tip, and the gear (data-tip-always) still does'
                + (off ? '' : ' — the switch did not turn off') + (controlTip ? ' — A CONTROL TIP SHOWED' : '') + (gearTip ? '' : ' — the gear tip did not show'));
            await page.click('#gear-btn');
            await page.click('#tips-toggle');
            const on = await page.$eval('#tips-toggle', (b) => b.getAttribute('aria-pressed') === 'true');
            await page.keyboard.press('Escape');
            check(on, 'hover help switched back ON');
        }

        check(consoleErrors.length === 0, 'no console errors during the sweep' + (consoleErrors.length ? `: ${consoleErrors[0]}` : ''));
    } finally {
        await browser.close();
        await srv.close();
        fs.rmSync(built.root, { recursive: true, force: true });
    }

    console.log(`\n${failed === 0 ? 'ALL PASS' : failed + ' FAILED'}`);
    process.exit(failed);
})().catch((e) => { console.error(e); process.exit(1); });
