// W5 polish screenshot tool (from w5/tools/shoot.js). Kinds: sel = band 1 (Bell,
// live -5.2) selected AND listened (halo + selection ring + dyn ring r + 5.5 +
// ghost + static line); unsel = band 1 listened, band 4 (Low Cut) selected, so
// band 1 is an unselected listened dynamic node (ring r + 4.5). Band 2 (High
// Shelf, live +3.4) is an unselected moving band in both; band 3 idle (dashed).
// Also writes 4x crops of nodes 1 and 2 (crop-*.png).
// (original header follows)
// usage: node shoot.js <outDir> [--only 960x600:en:gain,...] [--kinds gain,gainless,auto,none] [--jpeg] [--repo <repoRoot>]
// Generic ui-stub (scripts/serve-ui.js), real ranges patched onto the neutral
// sliders, four bands (1 Bell 180 Hz +3 / range -9 live -5.2; 2 High Shelf
// 6.5 kHz 0 / range +6 live +3.4; 3 Bell 2.4 kHz -4 / range -6, Auto on, live
// -0.04 (no live keys, dashed ring); 4 Low Cut 40 Hz), one-section SVF packets
// with dyn / span / live keys in the DisplayModel schema. Kinds select band 1
// (gain type), 4 (gainless), 3 (Auto on) or none. Writes geometry.json (row 1 /
// row 2 rects, nowrap overflow probe, document scroll extent).
'use strict';
const fs = require('fs');
const path = require('path');
const argv = process.argv.slice(2);
const outDir = path.resolve(argv[0] || '.');
const val = (f) => { const i = argv.indexOf(f); return i >= 0 ? argv[i + 1] : null; };
const repoRoot = val('--repo') || '/Users/taylorbrook/Dev/VST-development';
const only = val('--only');
const S = require(path.join(repoRoot, 'scripts', 'serve-ui.js'));
fs.mkdirSync(outDir, { recursive: true });

const SIZES = [[800, 500], [960, 600]];
const LANGS = (val('--langs') || 'en').split(',');
const KINDS = (val('--kinds') || 'sel,unsel,sel-rm').split(',');
const JPEG = argv.includes('--jpeg');

// Runs in the page: real ranges on the neutral stub sliders, four bands, packets.
function setup(kind) {
    const S = window.__stubStates;
    const id = (b, k) => 'b' + String(b).padStart(2, '0') + '_' + k;
    const skewFor = (s, e, c) => Math.log(0.5) / Math.log((c - s) / (e - s));
    const real = (name, start, end, skew, value) => {
        const st = S.sliders.get(name);
        if (!st) return;
        Object.assign(st.properties, { start, end, skew, interval: 0 });
        st.scaledValue = value;
        st.valueChangedEvent.callListeners();
        st.propertiesChangedEvent.callListeners();
    };
    real('gain_scale', 0, 200, 1, 100);
    real('output_gain', -36, 36, 1, 0);
    const bands = [
        // b, type, f, gain, q, range, thr, auto, atk, rel
        [1, 0, 180, 3.0, 1.2, -9, -32, false, 10, 150],
        [2, 2, 6500, 0.0, 0.71, 6, -24, false, 2, 80],
        [3, 0, 2400, -4.0, 2.0, -6, -30, true, 1, 60],
        [4, 3, 40, 0, 0.71, 0, -30, false, 10, 150],
    ];
    for (const [b, type, f, g, q, r, t, au, a, rl] of bands) {
        S.toggles.get(id(b, 'enabled')).setValue(true);
        S.combos.get(id(b, 'type')).setChoiceIndex(type);
        const fs_ = S.sliders.get(id(b, 'freq')); fs_.scaledValue = f; fs_.valueChangedEvent.callListeners();
        const qs = S.sliders.get(id(b, 'q')); qs.scaledValue = q; qs.valueChangedEvent.callListeners();
        real(id(b, 'gain'), -30, 30, 1, g);
        real(id(b, 'dyn_range'), -30, 30, 1, r);
        real(id(b, 'dyn_threshold'), -60, 0, 1, t);
        real(id(b, 'dyn_attack'), 0.1, 500, skewFor(0.1, 500, 7.0711), a);
        real(id(b, 'dyn_release'), 5, 5000, skewFor(5, 5000, 158.11), rl);
        S.toggles.get(id(b, 'dyn_auto')).setValue(au);
    }
    // ── packets: one-section SVF designs (bell / shelves), 2nd-order HP ──
    const fsr = 48000;
    const design = (type, f, db, q) => {
        const A = Math.pow(10, db / 40), g = Math.tan(Math.PI * f / fsr);
        if (type === 0) return [[g, 1 / (q * A), 1, A / q, 1]];
        if (type === 2) return [[g * Math.sqrt(A), 1 / q, 1, A / q, A * A]];
        if (type === 1) return [[g / Math.sqrt(A), 1 / q, A * A, A / q, 1]];
        if (type === 3) return [[g, 1.4142, 0, 0, 1]];
        return [[g, 1, 1, 0, 1]];
    };
    const live = { 1: -5.2, 2: 3.4, 3: -0.04 };
    const list = [];
    for (const [b, type, f, g, q, r] of bands) {
        const pk = { band: b, type, placement: 0, active: true, sections: design(type, f, g, q), onePoles: [] };
        if (type !== 3 && r !== 0) {
            pk.dyn = { armed: true, rangeDb: r, liveDb: live[b] || 0, auto: b === 3 };
            pk.spanSections = design(type, f, g + r, q); pk.spanOnePoles = [];
            if (Math.abs(live[b] || 0) >= 0.05) { pk.liveSections = design(type, f, g + live[b], q); pk.liveOnePoles = []; }
        }
        list.push(pk);
    }
    window.__stubEmit('eqSections', { sampleRate: fsr, bands: list });
    document.querySelector('#chips .chip[data-b="1"]').click();
    const btn = document.getElementById('btn-listen');
    if (btn.getAttribute('aria-pressed') !== 'true') btn.click();
    if (kind.startsWith('unsel')) document.querySelector('#chips .chip[data-b="4"]').click();
    window.__hoverBand = 1;
}

function measure() {
    const r = (el) => { if (!el) return null; const b = el.getBoundingClientRect(); return { x: +b.left.toFixed(2), y: +b.top.toFixed(2), w: +b.width.toFixed(2), h: +b.height.toFixed(2), r: +b.right.toFixed(2), b: +b.bottom.toFixed(2) }; };
    const q = (s) => document.querySelector(s);
    const out = { strip: r(q('#strip')), display: r(q('#display')), stage: r(q('#stage')), legend: r(q('#legend')) };
    const cv = q('#curve'); out.plotH = cv ? cv.getBoundingClientRect().height - 12 - 22 : null;
    out.cells = {};
    for (const el of document.querySelectorAll('#strip .cell, #strip .field, #strip .sel-wrap, #strip .seg, #strip .tog, #strip .ibtn, #strip .cap, #strip .vr, #band-loz, #strip .dyn-cap')) {
        const key = (el.id || (el.className + '@' + (el.dataset.i18n || el.parentElement.id || ''))).replace(/\s+/g, '.');
        if (!(key in out.cells)) out.cells[key] = r(el);
    }
    // overflow probe: every element in the strip, nowrap forced on text-bearing nodes
    const over = [];
    for (const el of document.querySelectorAll('#strip *')) {
        if (el.tagName === 'svg' || el.closest('svg') || el.tagName === 'OPTION' || el.tagName === 'SELECT') continue;
        if (getComputedStyle(el).visibility === 'hidden' || el.offsetParent === null) continue;
        const ws = el.style.whiteSpace; el.style.whiteSpace = 'nowrap';
        if (el.scrollWidth > el.clientWidth + 0.5 && el.clientWidth > 0) over.push((el.id || el.className || el.tagName) + ' ' + el.scrollWidth + '/' + el.clientWidth);
        el.style.whiteSpace = ws;
    }
    out.overflow = over;
    out.docOverflow = { sw: document.documentElement.scrollWidth, cw: document.documentElement.clientWidth, strip: q('#strip').scrollWidth + '/' + q('#strip').clientWidth };
    return out;
}

(async () => {
    const pw = S.resolvePlaywright();
    const built = S.buildRoot('O-ParametricEQ', { repoRoot });
    const srv = await S.serve(built.root);
    const browser = await pw.chromium.launch();
    const report = {};
    for (const [w, h] of SIZES) for (const lang of LANGS) for (const kind of KINDS) {
        const tag = `${w}x${h}-${lang}-${kind}`;
        if (only && !only.split(',').some((o) => tag.startsWith(o.replace(/:/g, '-')))) continue;
        const page = await browser.newPage({ viewport: { width: w, height: h }, deviceScaleFactor: 2, reducedMotion: kind.endsWith('-rm') ? 'reduce' : 'no-preference' });
        const errors = [];
        page.on('pageerror', (e) => errors.push(e.message));
        page.on('console', (m) => { if (m.type() === 'error') errors.push('console: ' + m.text()); });
        await page.goto(`http://127.0.0.1:${srv.port}/`);
        await page.waitForFunction(() => typeof window.__setLanguage === 'function' && window.__stubStates, null, { timeout: 15000 });
        await page.evaluate(() => document.fonts.ready);
        await page.evaluate(() => Promise.all([document.fonts.load('11px "EB Garamond"'), document.fonts.load('italic 11px "EB Garamond"')]));
        await page.evaluate(setup, kind);
        await page.evaluate((l) => window.__setLanguage(l), lang);
        await page.waitForTimeout(250);
        // hover the selected band's node for the readout
        if (kind.startsWith('sel')) {
            const pos = await page.evaluate(() => { const c = document.getElementById('curve').getBoundingClientRect(); return { x: c.left, y: c.top }; });
            // pointermove at the node: the page exposes no nodePos, so dispatch at the computed x from the axis
            await page.evaluate((b) => {
                const c = document.getElementById('curve'), r = c.getBoundingClientRect();
                const M = { l: 38, r: 14, t: 12, b: 22 }, plotW = r.width - M.l - M.r, plotH = r.height - M.t - M.b;
                const S = window.__stubStates, id = (k) => 'b' + String(b).padStart(2, '0') + '_' + k;
                const f = S.sliders.get(id('freq')).getScaledValue(), g = S.sliders.get(id('gain')).getScaledValue();
                const x = M.l + (Math.log(f) - Math.log(10)) / Math.log(3000) * plotW;
                const y = M.t + (12 - g) / 24 * plotH;
                c.dispatchEvent(new PointerEvent('pointermove', { bubbles: true, clientX: r.left + x, clientY: r.top + y }));
            }, 1);
            void pos;
            await page.waitForTimeout(120);
        }
        report[tag] = await page.evaluate(measure);
        report[tag].errors = errors;
        await page.screenshot(JPEG ? { path: path.join(outDir, `${tag}.jpg`), type: 'jpeg', quality: 88 } : { path: path.join(outDir, `${tag}.png`) });
        report[tag].listen = await page.evaluate(() => document.getElementById('btn-listen').getAttribute('aria-pressed'));
        // 4x crops around nodes 1 and 2 (the page's geometry restated: log axis, +-12 dB)
        const cr = await page.evaluate(() => {
            const c = document.getElementById('curve').getBoundingClientRect(), S = window.__stubStates;
            const M = { l: 38, r: 14, t: 12, b: 22 }, pw = c.width - M.l - M.r, ph = c.height - M.t - M.b;
            const at = (b) => { const id = (k) => 'b' + String(b).padStart(2, '0') + '_' + k;
                const f = S.sliders.get(id('freq')).getScaledValue(), g = S.sliders.get(id('gain')).getScaledValue();
                return { x: c.left + M.l + (Math.log(f) - Math.log(10)) / Math.log(3000) * pw, y: c.top + M.t + (12 - g) / 24 * ph }; };
            return [at(1), at(2)];
        });
        for (const [i, p] of cr.entries()) {
            const s = await browser.newPage({ viewport: { width: w, height: h }, deviceScaleFactor: 4 });
            void s; await s.close();
            const frames = i === 0 && !kind.endsWith('-rm') ? 4 : 1;   // the listened node: the halo at 4 phases
            for (let k = 0; k < frames; k++) {
                if (k) await page.waitForTimeout(90);
                await page.screenshot({ path: path.join(outDir, `crop-${tag}-b${i + 1}${frames > 1 ? '-f' + k : ''}.png`), clip: { x: p.x - 40, y: p.y - 40, width: 80, height: 130 } });
            }
        }
        await page.close();
    }
    fs.writeFileSync(path.join(outDir, 'geometry.json'), JSON.stringify(report, null, 1));
    await browser.close();
    await srv.close();
    fs.rmSync(built.root, { recursive: true, force: true });
    for (const [k, v] of Object.entries(report))
        console.log(k.padEnd(28), 'strip', v.strip && v.strip.h, 'display', v.display && v.display.h, 'plotH', v.plotH && v.plotH.toFixed(1), 'overflow', v.overflow.length, 'doc', v.docOverflow.sw + '/' + v.docOverflow.cw, 'err', v.errors.length);
})().catch((e) => { console.error(e); process.exit(1); });
