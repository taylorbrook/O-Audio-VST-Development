/*
   This file is part of O-ReverseDelay, an Ouaricon Audio plugin.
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

    ui_tooltip_clamp_check.js
    O-ReverseDelay — tooltip edge-clamp verification AT THE SHIPPING VIEWPORT.

    Why this file exists separately from ui_frontend_check.js:

    ui_frontend_check.js is STATIC. It can prove that showTooltip() releases,
    measures and PINS its width before applying `left`, and that `left` is
    clamped into [MARGIN, innerWidth - width - MARGIN] — but it cannot prove the
    clamp actually fires, because whether it fires depends entirely on the
    viewport width. At a default 1280-wide browser there is room to the right of
    every control, the clamp never engages, and an assertion that "the tooltip
    fits" passes while the real 940 px window would overflow
    (pattern_tooltip_clamp_gate_viewport_sensitive).

    So this drives the REAL page — same HTML, same CSS, same app.js, with only
    js/juce/index.js swapped for the stub — in a browser resized to the exact
    shipping size, and measures the rendered tooltip rectangle.

    v1.1.0 resized the editor 940x484 -> 940x743, v1.7.0 to 940x972, and v1.7.1
    back down to 940x768. None of them changed the WIDTH, which is what the
    horizontal clamp depends on — but the tooltip layer is position:fixed and its
    vertical flip (above -> below) is a function of viewport HEIGHT, and every
    one of those resizes moved every anchor on the page. Row 3 is the case that
    matters most for the flip: it sits lowest, so its tips have the most room
    above them and the least below, which is the opposite of row 1's situation.
    Every earlier C5 verification is therefore invalid at the new height and this
    re-measures all of them.

    v1.7.1 is the first one that made the page SHORTER, and it moved every anchor
    UP: row 1 by ~32 px, row 3 by ~102 px. A shorter page cannot overflow a tip
    horizontally, but it can leave row 1 without the clearance to place a tip
    above its knob, and it lowers the bottom edge a row-3 tip must stay inside.
    Both are assertion 3, and it is the reason this file is re-run for a resize
    that only removed empty space.

    ── v1.9.0: THE SWEEP IS PARAMETERISED BY LANGUAGE ──────────────────────

    The whole anchor sweep now runs once for `en` and once for `fr`, in ONE
    process against ONE page load, driven through window.__setLanguage(). It is
    NOT a duplicated file: two copies of a 500-line gate would be free to drift
    from each other, and this repo has paid for that twice already.

    Assertion 3 is the one that is language-sensitive. French copy runs longer
    than English, and .tooltip's max-width is a hard cap — so a longer string
    does not get wider, it WRAPS TO MORE LINES. The tip's height grows,
    `top = anchor.top - height - MARGIN` moves further up, and the flip-to-below
    has to catch whatever no longer fits above. Assertion 2 is capped by
    max-width and cannot move. That is why this file is re-run for a change that
    added no control and moved no box: it changed how tall the tips are.

    Every failure is LABELLED with its language, because a French-only failure in
    an unlabelled run reads as a mysterious regression.

    Two vacuity guards, both required PER LANGUAGE: the clamp must engage at
    least once, and every anchor's copy must actually differ between en and fr.
    Without the second, a run in which __setLanguage silently did nothing would
    measure English twice and report a confident, meaningless pass.

    The settings popover added in v1.9.0 gets a third sweep pass of its own —
    #lang-select is a real anchor inside a panel that ships hidden, and it sits
    in the top-right corner where both the clamp and the flip bite hardest.

    What is asserted, for EVERY control carrying a tooltip, IN EACH LANGUAGE:
      1. The tip is at its natural width, not shrink-wrapped — a fixed-position
         box with `left` set and `width:auto` collapses to the space remaining
         to its right, turning a 230 px tip into a ~70 px ribbon
         (pattern_fixed_tooltip_shrink_to_fit_edge).
      2. left >= MARGIN  AND  right <= innerWidth - MARGIN. Asserting width
         alone is what let the O-MBC bug through; both edges must be checked.
      3. top >= 0 and bottom <= innerHeight — the flip actually keeps it on
         screen at the new height.
      4. The arrow still points inside the tip after clamping.
      5. The tip is no wider than .tooltip's own max-width (parsed from that
         plugin's CSS, never assumed) — the cap French has to wrap inside.

    The dwell delay is AWAITED rather than slept past by a fixed guess: the tip
    only renders after TOOLTIP_DELAY_MS, and polling for the .visible class is
    what keeps this from silently measuring an invisible element.

    Usage:  node plugins/O-ReverseDelay/tests/ui_tooltip_clamp_check.js
    Exit code = number of failed assertions (0 = all pass).
    Requires Playwright (`npx playwright install chromium` once).

  ==============================================================================
*/

'use strict';

const fs   = require('fs');
const os   = require('os');
const path = require('path');
const http = require('http');
const vm   = require('vm');   // v1.12.0 — the language list is derived from js/i18n.js

const pluginRoot = path.resolve(__dirname, '..');
const repoRoot   = path.resolve(pluginRoot, '..', '..');
const publicDir  = path.join(pluginRoot, 'Source', 'ui', 'public');

// Kept in sync with PluginEditor.cpp's setSize and styles.css.
// v1.7.1: 972 -> 768 (the empty space rows 1 and 3 and .groups were carrying).
// Cross-checked against PluginEditor.cpp below, so a resize that forgets this
// file fails loudly rather than measuring a stale viewport
// (pattern_test_fixture_mirrors_drift_silently).
//
// This is the first resize in the plugin's history that made the page SHORTER,
// which inverts what the vertical assertions are guarding. Every earlier resize
// added room below a tip and the risk was a tip flipping down off the bottom;
// this one takes 204 px away, so the risk is the opposite — a tip on row 1 no
// longer having the clearance to sit ABOVE its knob, and a tip on row 3 pushed
// past a bottom edge that has moved up. Assertion 3 covers both directions and
// is re-run here rather than reasoned about.
const SHIP_W = 940;
const SHIP_H = 693;

// app.js constants — mirrored here, and cross-checked against the source below
// so this file cannot drift from the page it is measuring.
const TOOLTIP_MARGIN = 8;

// .tooltip's max-width. v1.9.0 PARSES this out of the plugin's own CSS rather
// than hard-coding it, because the cap differs per plugin — 230 here and in
// O-Bitrot and O-Tapestop, 240 in O-Octagon, 220 in O-Polystutter — and a file
// that mirrors one plugin's number would mis-assert the moment it is pointed at
// another. It is the cap French wraps INSIDE, so it is load-bearing for every
// assertion below.
//
// The literal survives as the drift guard, not as the source of truth: the
// parsed value drives the measurements, and the assertion below fails if the two
// disagree, so a silent change to the shipped cap is still loud
// (pattern_test_fixture_mirrors_drift_silently).
const DOCUMENTED_MAX_W = 230;

const MIME = {
    '.html': 'text/html; charset=utf-8',
    '.css':  'text/css; charset=utf-8',
    '.js':   'application/javascript; charset=utf-8',
    '.png':  'image/png',
    '.woff2': 'font/woff2',
};

let failed = 0;
function check(cond, desc) {
    console.log(`  ${cond ? 'PASS' : 'FAIL'}: ${desc}`);
    if (!cond) ++failed;
}

// ── Build the served tree: production page + the bridge stub ────────────────
// Byte-identical to Source/ui/public except js/juce/index.js, exactly as
// tests/ui-stub/serve-stub.sh does it — what renders here is what renders in
// the WebView.
function buildRoot() {
    const root = fs.mkdtempSync(path.join(os.tmpdir(), 'orvd-tip-'));
    fs.cpSync(publicDir, root, { recursive: true });
    fs.copyFileSync(path.join(pluginRoot, 'tests', 'ui-stub', 'juce-stub.js'),
                    path.join(root, 'js', 'juce', 'index.js'));
    // Not under Source/ui/public — CMake embeds it from the module tree and
    // getResource() serves it at /js/preset-manager.js.
    fs.copyFileSync(
        path.join(repoRoot, 'modules', 'persistence', 'preset-manager', 'js', 'preset-manager.js'),
        path.join(root, 'js', 'preset-manager.js'));
    // v1.22.0 — nor is the bundled EB Garamond face: CMake embeds the
    // stylesheet and the three woff2 files from modules/ui/eb-garamond and
    // getResource() serves them at /css/eb-garamond.css and /fonts/. Without
    // these copies the stylesheet 404s, every run falls back to Times, and the
    // WINDOW budget below would be measured on a face the WebView never paints.
    const ebg = path.join(repoRoot, 'modules', 'ui', 'eb-garamond');
    fs.copyFileSync(path.join(ebg, 'css', 'eb-garamond.css'), path.join(root, 'css', 'eb-garamond.css'));
    fs.mkdirSync(path.join(root, 'fonts'), { recursive: true });
    for (const f of fs.readdirSync(path.join(ebg, 'fonts')).filter(f => f.endsWith('.woff2')))
        fs.copyFileSync(path.join(ebg, 'fonts', f), path.join(root, 'fonts', f));
    // v1.23.1 — the shared fluted dial stylesheet is not under Source/ui/public
    // either: CMake embeds it from modules/ui/fluted-dial and getResource()
    // serves it at /css/fluted-dial.css. Without it the dials render unstyled
    // and "no console errors on load" fails on the 404.
    const dialCss = path.join(repoRoot, 'modules', 'ui', 'fluted-dial', 'css', 'fluted-dial.css');
    if (!fs.existsSync(dialCss)) throw new Error('missing ' + dialCss);
    fs.copyFileSync(dialCss, path.join(root, 'css', 'fluted-dial.css'));
    return root;
}

function serve(root) {
    const server = http.createServer((req, res) => {
        const rel = decodeURIComponent(req.url.split('?')[0]);
        const file = path.join(root, rel === '/' ? 'index.html' : rel);
        if (!file.startsWith(root) || !fs.existsSync(file) || fs.statSync(file).isDirectory()) {
            res.writeHead(404); res.end('not found'); return;
        }
        res.writeHead(200, { 'Content-Type': MIME[path.extname(file)] || 'application/octet-stream' });
        fs.createReadStream(file).pipe(res);
    });
    return new Promise(resolve => server.listen(0, '127.0.0.1',
        () => resolve({ server, port: server.address().port })));
}

(async () => {
    console.log('== O-ReverseDelay ui_tooltip_clamp_check ==');
    console.log(`   viewport pinned to the SHIPPING size ${SHIP_W} x ${SHIP_H}\n`);

    // Guard against this file's mirrored constants drifting from the page.
    const appJs = fs.readFileSync(path.join(publicDir, 'js', 'app.js'), 'utf8');
    const css   = fs.readFileSync(path.join(publicDir, 'css', 'styles.css'), 'utf8');
    const editorCpp = fs.readFileSync(path.join(pluginRoot, 'Source', 'PluginEditor.cpp'), 'utf8');

    check(new RegExp(`TOOLTIP_MARGIN\\s*=\\s*${TOOLTIP_MARGIN}\\b`).test(appJs),
        `TOOLTIP_MARGIN in app.js is ${TOOLTIP_MARGIN} (this file mirrors it)`);
    // Parsed from the .tooltip RULE specifically, not from the first max-width in
    // the file — .settings-popover and .preset-name carry widths of their own and
    // a loose scan would silently measure against one of those.
    const tipRule = css.match(/\.tooltip\s*\{[\s\S]*?\}/);
    const capMatch = tipRule && tipRule[0].match(/max-width:\s*(\d+(?:\.\d+)?)px/);
    const NATURAL_MAX_W = capMatch ? parseFloat(capMatch[1]) : NaN;

    check(Number.isFinite(NATURAL_MAX_W),
        `.tooltip max-width parsed from styles.css — got ${capMatch ? capMatch[1] + 'px' : 'NOTHING'}`);
    check(NATURAL_MAX_W === DOCUMENTED_MAX_W,
        `.tooltip max-width is the documented ${DOCUMENTED_MAX_W}px — parsed ${NATURAL_MAX_W}px. `
        + `If the cap moved deliberately, move DOCUMENTED_MAX_W with it and re-read the `
        + `French sweep below: French wraps INSIDE this cap, so changing it changes every `
        + `tip height and therefore every vertical-flip decision`);
    check(new RegExp(`setSize\\s*\\(\\s*${SHIP_W}\\s*,\\s*${SHIP_H}\\s*\\)`).test(editorCpp),
        `editor setSize is ${SHIP_W} x ${SHIP_H} — the viewport measured below`);

    // Resolve playwright from wherever it already lives: a local/global install,
    // or npx's cache (this repo carries no package.json, and `npx playwright`
    // leaves a usable copy under ~/.npm/_npx). Deliberately does NOT install
    // anything — a verification script that mutates the machine to make itself
    // pass is not a verification script.
    const resolvePlaywright = () => {
        const { execSync } = require('child_process');
        const candidates = ['playwright'];

        try { candidates.push(path.join(execSync('npm root -g', { encoding: 'utf8' }).trim(), 'playwright')); }
        catch { /* npm not on PATH — the other candidates still stand */ }

        const npxCache = path.join(os.homedir(), '.npm', '_npx');
        if (fs.existsSync(npxCache)) {
            for (const dir of fs.readdirSync(npxCache)) {
                const p = path.join(npxCache, dir, 'node_modules', 'playwright');
                if (fs.existsSync(p)) candidates.push(p);
            }
        }

        for (const c of candidates) {
            try { return require(c); } catch { /* next */ }
        }
        return null;
    };

    const pw = resolvePlaywright();
    if (pw == null) {
        console.log('\n  SKIP: playwright not resolvable. Install with');
        console.log('        npx playwright install chromium');
        console.log('  The tooltip edge clamp is NOT verified without it.');
        process.exit(77);   // distinct from 0: "could not verify" is not "passed"
    }
    const { chromium } = pw;

    const root = buildRoot();
    const { server, port } = await serve(root);
    const browser = await chromium.launch();
    // `viewport`, NOT `viewportSize` — the latter is the getter's name and is
    // silently IGNORED as a launch option, leaving Chromium's 1280x720 default.
    // That is not a cosmetic slip: at 1280 the `mix` tooltip lands at x=744..974
    // with the clamp never engaging, so every assertion passes while the real
    // 940 px window overflows by 42 px. This exact mistake is the failure the
    // whole file exists to catch (pattern_tooltip_clamp_gate_viewport_sensitive),
    // and the viewport assertion below is what makes it loud instead of silent.
    const page = await browser.newPage({ viewport: { width: SHIP_W, height: SHIP_H } });

    const consoleErrors = [];
    page.on('console', m => { if (m.type() === 'error') consoleErrors.push(m.text()); });
    page.on('pageerror', e => consoleErrors.push(String(e)));

    await page.goto(`http://127.0.0.1:${port}/index.html`, { waitUntil: 'networkidle' });
    // font-display: block — measure only once the bundled face is in, or every
    // width below is taken on invisible fallback metrics.
    await page.evaluate(() => document.fonts.ready);
    const ebgFaces = await page.evaluate(() => [...document.fonts]
        .filter(f => f.family.replace(/^["']|["']$/g, '') === 'EB Garamond').map(f => f.status));
    check(ebgFaces.includes('loaded') && !ebgFaces.includes('error'),
        `bundled EB Garamond faces loaded (${ebgFaces.join(', ') || 'none'})`);

    // The page must actually be alive: a TDZ throw out of module evaluation
    // kills every control while leaving the HTML looking correct
    // (pattern_module_toplevel_init_tdz). Readouts are written by JS, so a
    // populated readout is proof the module ran.
    const boundReadouts = await page.$$eval('.knob-value',
        els => els.filter(e => e.textContent.trim() !== '—' && e.textContent.trim() !== '').length);
    // Compared with === rather than >=: the loose form let this line print
    // "14/13" once grainCount landed, and a bound that can never fail upward
    // would also never notice a knob going missing while another was added.
    //
    // ── v1.6.0: the expected count is PARSED, not typed ──────────────────────
    // It was a literal through v1.5.0 — 13, then 14, then 15 — and it has now
    // failed three times for the same non-reason: a release added a knob and the
    // fixture still described the release before it. That is exactly
    // pattern_test_fixture_mirrors_drift_silently, and the third occurrence is
    // the argument for deriving it. KNOB_IDS in app.js is the list the page
    // actually binds, so it is the only honest source for how many readouts
    // should be populated — and if a knob is added there and nowhere else, this
    // check now fails for the RIGHT reason instead of needing a hand edit.
    const knobBlock = fs.readFileSync(path.join(publicDir, 'js', 'app.js'), 'utf8')
        .match(/const KNOB_IDS = \[([\s\S]*?)\];/);
    const expectedReadouts = knobBlock
        ? [...knobBlock[1].matchAll(/"([A-Za-z0-9_]+)"/g)].length
        : -1;

    check(expectedReadouts > 0,
        `KNOB_IDS parsed from app.js — expecting ${expectedReadouts} readouts`);
    check(boundReadouts === expectedReadouts,
        `app.js ran and bound the knobs — ${boundReadouts}/${expectedReadouts} readouts populated`);
    check(consoleErrors.length === 0,
        'no console errors on load' + (consoleErrors.length ? ` — ${consoleErrors[0]}` : ''));

    // Real viewport, not a guess.
    const vp = await page.evaluate(() => ({ w: window.innerWidth, h: window.innerHeight }));
    check(vp.w === SHIP_W && vp.h === SHIP_H,
        `viewport really is ${SHIP_W} x ${SHIP_H} — got ${vp.w} x ${vp.h}`);

    // Every [data-tip] element must carry an id, because this enumeration is
    // BY id — an anchor without one is silently skipped and its tip is never
    // measured. v1.3.0's grain-meter tip was added without an id and vanished
    // from this run without changing the 17/17 tally, which is exactly the kind
    // of coverage hole a filter(Boolean) hides.
    const idless = await page.$$eval('[data-tip]',
        els => els.filter(e => !e.id).map(e => e.className || e.tagName));
    check(idless.length === 0,
        'every [data-tip] anchor carries an id, so none is skipped below'
        + (idless.length ? ' — ID-LESS: ' + idless.join(', ') : ''));

    const anchors = await page.$$eval('[data-tip]', els => els.map(e => e.id).filter(Boolean));
    // v1.2.0 added two: the WINDOW panel's grainShape select and grainTilt knob.
    check(anchors.length >= 16, `found ${anchors.length} tooltip anchors (expected >= 16)`);

    const dwell = Number((appJs.match(/TOOLTIP_DELAY_MS\s*=\s*(\d+)/) || [])[1] || 350);

    // ══════════════════════════════════════════════════════════════════════
    // v1.9.0 — THE SWEEP IS PARAMETERISED BY LANGUAGE
    // ══════════════════════════════════════════════════════════════════════
    //
    // Not duplicated: one process, one page load, the whole anchor sweep run
    // once per language. Duplicating the file would have produced two copies
    // free to drift, which is the failure this repo has already paid for twice.
    //
    // WHY IT HAS TO BE RE-RUN AT ALL. Assertion 3 is the language-sensitive one.
    // French runs longer than English, and .tooltip's max-width is a hard cap —
    // so a longer string does not get wider, it WRAPS TO MORE LINES. `height`
    // grows, `top = anchor.top - height - MARGIN` moves further up, and the
    // flip-to-below in app.js has to catch what no longer fits above. Assertion
    // 2 is capped by max-width and cannot move; assertion 3 can, and this frame
    // is 940 x 768 rather than the 1100 x 720 where French was first measured.
    //
    // The language is driven through window.__setLanguage — applyI18n, exposed
    // by the canonical block for exactly this. It rewrites every anchor's two
    // attributes synchronously and fires NO `change` event, so the ui-stub needs
    // no promise contract and no native round-trip has to complete first.
    //
    // Every failure is LABELLED with its language. Without that a failure in one
    // language reads as a mysterious regression in a file that never names it.
    // ── v1.12.0 — THE LANGUAGE LIST IS DERIVED, AND FAILING IS THE FALLBACK ─
    //
    // Through v1.11.1 the line below was a two-element literal, and this file
    // opened js/i18n.js nowhere at all — no I18N, no TIP_BINDINGS, no loader,
    // no path to the table. So there was nothing to derive FROM, and a language
    // added to the table was swept by nothing here: the sweep would have gone
    // on driving two languages and reporting a confident pass over content it
    // never rendered.
    //
    // js/i18n.js is an ES module inside a package with no "type": "module", so
    // neither require() nor a synchronous import() can read it. It is evaluated
    // in a vm sandbox with the export keywords stripped, exactly as
    // scripts/check-i18n.js does it and exactly as the same-named gate on
    // O-Bitrot does.
    //
    // There is deliberately NO DEFAULT PAIR. A gate that falls back to a
    // two-language list when it cannot read LANGUAGES is a gate that goes green
    // on unchecked content, which is worse than one that fails: the failure is
    // visible and the silence is not.
    const i18nSrc = fs.readFileSync(path.join(publicDir, 'js', 'i18n.js'), 'utf8')
        .replace(/(^|\n)(\s*)export\s+(const|let|function|class)\s/g, '$1$2$3 ');
    const i18nBox = { console: { warn() {}, error() {}, log() {} } };
    vm.createContext(i18nBox);
    vm.runInContext(`${i18nSrc}\n;globalThis.__x = { I18N, TIP_BINDINGS, LANGUAGES };`,
                    i18nBox, { timeout: 5000 });
    const LANGS = i18nBox.__x.LANGUAGES;
    check(Array.isArray(LANGS) && LANGS.length >= 2 && LANGS[0] === 'en'
          && LANGS.every(l => typeof l === 'string' && l),
        `LANGUAGES parsed from js/i18n.js and drives this sweep — got `
        + `${JSON.stringify(LANGS)}. NOT defaulted: a gate that falls back to a `
        + `two-language list reports a pass over content it never rendered`);
    if (!Array.isArray(LANGS) || LANGS.length < 2) {
        console.log('\n  ABORT: LANGUAGES is unreadable, so nothing below would '
                  + 'mean anything. Refusing to sweep a guessed language list.');
        process.exit(failed || 1);
    }

    // lang -> the two tip attributes of every anchor, so "French actually
    // rendered" is asserted rather than assumed. A run where __setLanguage
    // silently did nothing would otherwise measure English twice and report a
    // reassuring, worthless pass.
    const tipTextByLang = new Map();

    // lang -> { clamped, flipped, widest, tallest, worstRight, worstRightId }
    const stats = new Map();

    for (const lang of LANGS) {
      const applied = await page.evaluate((l) => {
          if (typeof window.__setLanguage !== 'function') return '__MISSING__';
          window.__setLanguage(l);
          const sel = document.getElementById('lang-select');
          return sel ? sel.value : l;
      }, lang);

      check(applied === lang,
          `[${lang}] window.__setLanguage('${lang}') applied and synced the selector`
          + (applied === '__MISSING__' ? ' — window.__setLanguage IS NOT DEFINED' : ` — got "${applied}"`));

      const texts = await page.evaluate(() => Object.fromEntries(
          [...document.querySelectorAll('[data-tip]')].map(e => [e.id, {
              t: e.getAttribute('data-tip-title') || '',
              b: e.getAttribute('data-tip') || '',
          }])));
      tipTextByLang.set(lang, texts);

      const blank = Object.entries(texts).filter(([, v]) => !v.t || !v.b).map(([k]) => k);
      check(blank.length === 0,
          `[${lang}] every anchor carries a non-empty title AND body`
          + (blank.length ? ' — BLANK: ' + blank.join(', ') : ''));

      // An unsubstituted {token} is a tr() vars bug that renders as literal
      // braces in the shipped tip. O-ReverseDelay has no parameterised entry
      // today; this is what would notice if one were added wrongly.
      const unsub = Object.entries(texts)
          .filter(([, v]) => /\{\w+\}/.test(v.t) || /\{\w+\}/.test(v.b)).map(([k]) => k);
      check(unsub.length === 0,
          `[${lang}] no unsubstituted {token} placeholder survives into a tip`
          + (unsub.length ? ' — UNSUBSTITUTED: ' + unsub.join(', ') : ''));

      let clampedCount = 0;
      let flippedCount = 0;
      let worstRight = -1e9, worstRightId = '-';
      let widest = 0, tallest = 0;

      // UI-02 hides one of the two TIME controls at any moment: the delayTime
      // knob in Sync, the division select in Free. Measuring only the default
      // mode would leave one control's tooltip unverified forever, so both modes
      // are swept and coverage is asserted at the end — PER LANGUAGE.
      const measured = new Set();

      const sweep = async (modeLabel) => {
        for (const id of anchors) {
          if (measured.has(id)) continue;

          const shown = await page.$eval(`#${id}`, el => {
              const r = el.getBoundingClientRect();
              return r.width > 0 && r.height > 0 && getComputedStyle(el).visibility !== 'hidden';
          }).catch(() => false);

          if (!shown) continue;   // hidden by the mode swap — the other pass takes it
          measured.add(id);

          await page.hover(`#${id}`);

          // AWAIT the dwell rather than sleeping a fixed guess past it: measuring
          // before .visible lands reads a zero-size rect and passes vacuously.
          let visible = true;
          try {
              await page.waitForFunction(
                  () => document.getElementById('tooltip').classList.contains('visible'),
                  null, { timeout: dwell + 1500 });
          } catch { visible = false; }

          if (!visible) {
              check(false, `[${lang}] #${id} [${modeLabel}]: tooltip became visible within ${dwell} ms dwell`);
              continue;
          }

          const m = await page.evaluate(() => {
              const t = document.getElementById('tooltip');
              const r = t.getBoundingClientRect();
              const arrow = parseFloat(getComputedStyle(t).getPropertyValue('--arrow-x')) || 0;
              return { left: r.left, right: r.right, top: r.top, bottom: r.bottom,
                       w: r.width, h: r.height, arrow,
                       placement: t.getAttribute('data-placement') || '?',
                       text: (t.textContent || '').trim().length };
          });

          // 1. Not shrink-wrapped. A collapsed tip is ~70 px against a 230 px
          //    natural width; anything under half is the failure signature.
          const notShrunk = m.w > NATURAL_MAX_W * 0.5 || m.text < 40;

          // 2. BOTH edges inside the viewport — width alone is not enough.
          const insideX = m.left >= TOOLTIP_MARGIN - 0.5
                       && m.right <= SHIP_W - TOOLTIP_MARGIN + 0.5;

          // 3. The vertical flip keeps it on screen. THE LANGUAGE-SENSITIVE ONE.
          const insideY = m.top >= -0.5 && m.bottom <= SHIP_H + 0.5;

          // 4. The arrow still points within the (possibly clamped) tip.
          const arrowOk = m.arrow >= 0 && m.arrow <= m.w;

          // 5. The cap is a CAP. A tip wider than max-width means the CSS is not
          //    doing the wrapping this whole language sweep depends on.
          const withinCap = m.w <= NATURAL_MAX_W + 24 + 0.5;   // + horizontal padding/border

          if (m.right > worstRight) { worstRight = m.right; worstRightId = id; }
          if (m.w > widest)  widest  = m.w;
          if (m.h > tallest) tallest = m.h;
          if (m.left <= TOOLTIP_MARGIN + 0.5 || m.right >= SHIP_W - TOOLTIP_MARGIN - 0.5)
              ++clampedCount;
          if (m.placement === 'below') ++flippedCount;

          check(notShrunk && insideX && insideY && arrowOk && withinCap,
              `[${lang}] #${id}: w=${m.w.toFixed(1)} h=${m.h.toFixed(1)} `
              + `x=[${m.left.toFixed(1)}, ${m.right.toFixed(1)}] `
              + `y=[${m.top.toFixed(1)}, ${m.bottom.toFixed(1)}] `
              + `${m.placement} arrow=${m.arrow.toFixed(1)}`
              + (notShrunk ? '' : ' — SHRINK-WRAPPED')
              + (insideX ? '' : ' — OVERFLOWS HORIZONTALLY')
              + (insideY ? '' : ' — OVERFLOWS VERTICALLY')
              + (arrowOk ? '' : ' — ARROW OUTSIDE TIP')
              + (withinCap ? '' : ' — WIDER THAN max-width'));

          await page.mouse.move(2, 2);
          await page.waitForFunction(
              () => !document.getElementById('tooltip').classList.contains('visible'),
              null, { timeout: 2000 }).catch(() => {});
        }
      };

      await sweep('sync');                     // default mode: division select shown
      await page.click('#seg-free');           // UI-02 swap: delayTime knob shown
      await page.waitForTimeout(50);
      await sweep('free');
      await page.click('#seg-sync');           // leave the page as it loaded
      await page.waitForTimeout(50);

      // v1.9.0 — a THIRD pass with the settings popover open. #lang-select is an
      // anchor like any other, but it is inside a panel that ships hidden, so
      // without this it is never visible, never measured, and the coverage
      // assertion reports it forever.
      //
      // Excluding it instead would have been the wrong fix twice over: it is a
      // real tip a user can really raise, and it sits in the top-right corner of
      // a 940 px frame, which is precisely where the horizontal clamp and the
      // vertical flip both bite hardest. The panel is absolutely positioned and
      // changes no sibling's box, so opening it moves nothing already measured.
      // Swept LAST so the closed-state geometry above is measured against the
      // page exactly as it loads.
      await page.click('#gear-btn');
      await page.waitForTimeout(50);
      const popoverOpen = await page.$eval('#settings-popover', el => !el.hidden).catch(() => false);
      check(popoverOpen,
          `[${lang}] the settings popover OPENS on a click — a panel that renders `
          + `but does not open would leave its controls unmeasurable, and a panel `
          + `that is merely present has already shipped pointer-dead in this suite`);
      await sweep('settings');
      await page.keyboard.press('Escape');
      await page.waitForTimeout(50);

      check(measured.size === anchors.length,
          `[${lang}] every tooltip anchor was measured across both TIME modes `
          + `and the open settings popover — `
          + `${measured.size}/${anchors.length}`
          + (measured.size === anchors.length ? ''
             : ' — NEVER VISIBLE: ' + anchors.filter(a => !measured.has(a)).join(', ')));

      // The gate has to actually FIRE, or it proved nothing. If no control ever
      // reaches an edge, this test is passing vacuously and the clamp is untested
      // — which is precisely the state the v1.0.1 verification was in. Required
      // PER LANGUAGE: a French pass in which the clamp never engaged would say
      // nothing about French.
      check(clampedCount > 0,
          `[${lang}] the edge clamp actually engaged for ${clampedCount} control(s) — `
          + `a run where it never fires proves nothing about the clamp`);

      stats.set(lang, { clamped: clampedCount, flipped: flippedCount,
                        widest, tallest, worstRight, worstRightId,
                        measured: measured.size });
    }

    // Each non-English pass must actually BE that language. Without this the
    // sweep could run N times over identical English text and report a
    // confident, meaningless pass — the same class of vacuity assertion 2's
    // clamp counter guards against.
    //
    // v1.12.0: this reads the per-language map by a DERIVED key rather than by
    // a literal one. Deriving the list above and leaving this comparison
    // spelling two language codes by hand would have left a real hard-fail
    // assertion still comparing exactly two languages — the Chinese page would
    // have been driven, measured and never compared, and the gate would have
    // reported green having proved nothing about the language it just rendered.
    // A map read spells no list, so no grep for a two-element array would have
    // found it either.
    {
        const en = tipTextByLang.get('en') || {};
        for (const lang of LANGS.filter(l => l !== 'en')) {
            const other = tipTextByLang.get(lang) || {};
            const same = Object.keys(en).filter(id => other[id]
                && en[id].t === other[id].t && en[id].b === other[id].b);
            check(same.length === 0,
                `[${lang}] every anchor's copy actually CHANGED between en and ${lang} — `
                + `${Object.keys(en).length - same.length}/${Object.keys(en).length} differ`
                + (same.length ? ' — UNCHANGED: ' + same.join(', ') : ''));
        }
    }

    // ── The Stage D deliverable, printed rather than only asserted ───────────
    // What French costs this frame, measured: extra vertical flips, extra
    // horizontal clamps, and the tallest tip in each language.
    console.log('\n   ── en vs fr geometry, measured at ' + SHIP_W + ' x ' + SHIP_H + ' ──');
    for (const lang of LANGS) {
        const st = stats.get(lang);
        if (!st) continue;
        console.log(`   ${lang}: ${st.measured} anchors  clamped ${st.clamped}  `
            + `flipped-below ${st.flipped}  widest ${st.widest.toFixed(1)}  `
            + `tallest ${st.tallest.toFixed(1)}  right-most #${st.worstRightId} @ `
            + `${st.worstRight.toFixed(1)} of ${SHIP_W} (limit ${SHIP_W - TOOLTIP_MARGIN})`);
    }
    // v1.12.0: GENERALIZED RATHER THAN LEFT. This pair feeds a console.log and
    // nothing else, so leaving it would not have made any assertion vacuous —
    // but an unexamined print and an unexamined assertion look identical in a
    // diff, and a report that names only French under a three-language table is
    // a report that stops being true without ever failing. The direction is
    // REPORTED, never required: Chinese runs shorter than English here and its
    // tallest tip is smaller, which is a fact about the language, not a defect.
    {
        const e = stats.get('en');
        for (const lang of LANGS.filter(l => l !== 'en')) {
            const o = stats.get(lang);
            if (!e || !o) continue;
            const sign = (n) => (n >= 0 ? '+' : '') + n;
            console.log(`   ${lang} costs ${sign(o.flipped - e.flipped)} vertical flip(s) and `
                + `${sign(o.clamped - e.clamped)} clamp(s), `
                + `and is ${(o.tallest - e.tallest).toFixed(1)} px taller at its tallest.`);
        }
    }

    // ── v1.7.3 (IN-03): the WINDOW panel's height budget, MEASURED ───────────
    // styles.css carried this budget written down twice, 120 lines apart, and
    // the two disagreed. One said 214 px of content into a 213 px body ("already
    // 1 px over", itemising an 80 px knob-cell); the other said 212 of 213 ("one
    // px spare", itemising 78). Neither could fail a build, so the contradiction
    // survived three releases.
    //
    // Measured here, the 78/212 version is the correct one and the 80/214 one
    // was wrong. That direction matters more than the px: the wrong figure was
    // produced by RECOMPUTING the cell from the rules as written (gap 5 + knob
    // 46 + label + value at line-height:normal) instead of observing it, and
    // recomputation is exactly what put a second budget in the file to begin
    // with. Same lesson as pattern_flex1_container_slack_invisible_to_row_sum,
    // where five releases of "EXACTLY zero slack" sat above 204 px of real empty
    // space because the sum was computed rather than rendered.
    //
    // So the number now lives in ONE comment and ONE assertion that can fail.
    //
    // The body is display:flex/wrap with align-content:center, so the cells do
    // NOT stack one-per-row: the two knob-cells share a flex row. Grouping the
    // children by their top offset is what makes this a measurement of the real
    // layout rather than of an assumed one — a naive sum over all four children
    // double-counts the knob row and reports 290 into 213.
    //
    // WINDOW is the tightest panel on the page and it is what pins row 2 at
    // 245 px, so this is the assertion that notices if it silently gains
    // content. .group sets no overflow, so an overrun would not clip — it bleeds
    // into the panel's padding, invisible to the eye as well as to the build.
    //
    // ── The budget is measured against the PANEL, not the body ──────────────
    // The first version of this check compared the content sum with the body's
    // own clientHeight and was structurally incapable of failing. .group-body is
    // `flex: 1 1 0%` with the default min-height:auto, so it does not clip or
    // scroll when its content grows — it GROWS, and clientHeight grows with it.
    // Inflating the knob 46 -> 56 px moved content and clientHeight together
    // (213 -> 222) and the assertion happily reported "222 into 222, 0 px
    // spare". That is the same never-firing guard as
    // pattern_flex1_container_slack_invisible_to_row_sum, rebuilt by accident
    // while fixing its twin.
    //
    // What is actually fixed is the PANEL: `.group-row-2 .group { height: 245px }`.
    // Its content box — 245 − 2 − 2 border − 16 − 12 padding = 213 — is the real
    // ceiling, and the body silently overflowing it into the bottom padding is
    // exactly the failure worth catching. So the bound is derived from the
    // panel's own computed box here, not from the body and not from a literal.
    const win = await page.evaluate(() => {
        const body = document.querySelector('.group-window .group-body');
        if (!body) return null;
        const panel = document.querySelector('.group-window');
        const cs = getComputedStyle(body);
        const pcs = getComputedStyle(panel);
        const br = body.getBoundingClientRect();
        const px = (v) => parseFloat(v) || 0;

        // The panel's fixed content box: what the body is actually allowed.
        const panelBox = panel.getBoundingClientRect().height
                       - px(pcs.borderTopWidth) - px(pcs.borderBottomWidth)
                       - px(pcs.paddingTop)     - px(pcs.paddingBottom);

        // Group children into flex rows by top offset; a row's height is its
        // tallest child.
        const rows = new Map();
        for (const c of body.children) {
            const r = c.getBoundingClientRect();
            const key = Math.round(r.top - br.top);
            rows.set(key, Math.max(rows.get(key) ?? 0, r.height));
        }
        const rowHeights = [...rows.entries()].sort((a, b) => a[0] - b[0]).map(e => e[1]);
        const gap = parseFloat(cs.rowGap) || 0;
        const contentSum = rowHeights.reduce((a, b) => a + b, 0)
                         + gap * Math.max(0, rowHeights.length - 1);

        const cell = (sel) => {
            const el = document.querySelector(`.group-window ${sel}`);
            return el ? +el.getBoundingClientRect().height.toFixed(2) : -1;
        };

        return {
            clientHeight: body.clientHeight,
            scrollHeight: body.scrollHeight,
            bodyHeight:  +br.height.toFixed(2),
            panelBox:    +panelBox.toFixed(2),
            rowHeights, gap,
            contentSum:  +contentSum.toFixed(2),
            selectCell:  cell('.select-cell'),
            knobCell:    cell('.knob-cell'),
            envCell:     cell('.env-cell'),
            panelH:      panel.getBoundingClientRect().height,
        };
    });

    check(win !== null, 'the WINDOW panel body is present and measurable');

    if (win) {
        const slack = +(win.panelBox - win.contentSum).toFixed(2);

        // A CEILING, not an equality — content may shrink, it may not overrun.
        // This is the assertion the two prose budgets could never be.
        check(win.contentSum <= win.panelBox,
            `WINDOW panel content fits the panel's fixed content box — `
            + `${win.contentSum} into ${win.panelBox} px, ${slack} px spare `
            + `(rows ${win.rowHeights.join(' + ')} @ gap ${win.gap})`);

        // The body itself must not have been pushed past that box either. This
        // is the one that catches a flex:1 body silently growing into the
        // panel's bottom padding.
        check(win.bodyHeight <= win.panelBox,
            `WINDOW panel body stays inside the panel's content box — `
            + `body ${win.bodyHeight} <= ${win.panelBox} px `
            + `(panel ${win.panelH} less its border and padding)`);

        // The knob-cell is the exact figure the two dead budgets disagreed
        // about, so it is pinned rather than left to drift again.
        check(win.knobCell === 78,
            `WINDOW knob-cell renders at 78 px, matching the surviving styles.css `
            + `itemisation (the deleted budget claimed 80) — measured ${win.knobCell}`);

        console.log(`   WINDOW budget: select ${win.selectCell} + knob ${win.knobCell} `
            + `+ env ${win.envCell} + 2 gaps @ ${win.gap} = ${win.contentSum} `
            + `into body ${win.clientHeight} (panel ${win.panelH}) — ${slack} px spare`);
    }

    await browser.close();
    server.close();
    fs.rmSync(root, { recursive: true, force: true });

    console.log(failed === 0 ? '== ALL CHECKS PASSED ==' : `== ${failed} CHECK(S) FAILED ==`);
    process.exit(failed);
})().catch(e => { console.error(e); process.exit(1); });
