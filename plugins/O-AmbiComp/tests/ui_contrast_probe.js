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

    O-AmbiComp - pixel-sampled contrast, canvas string fit, resolved face
    (Stage 3 T18)

    scripts/measure-ui.js --contrast reads computed styles: it cannot see text
    painted on a canvas, and it flags but does not sample text whose ground is
    paper-bg.jpg. This probe reads PIXELS of the real page at 900 x 560.

    [1] TEXT CONTRAST, sampled. Two screenshots of the same frozen frame:
        A as shipped, B with every glyph removed (DOM: -webkit-text-fill-color
        transparent, which touches the glyph fill only; canvas: fillText
        skipped) and nothing else changed. Inside each text box (DOM: the text node's own
        range rect; canvas: the box measureText gave at the fillText call) the
        INK pixels are those that differ between A and B. The ink colour is
        the mean of the 10 % that differ most (the cores of the strokes, least
        anti-aliased); the ground is read from B under the ink pixels, and the
        WORST one counts: the 5th percentile of luminance on the ink's side.
        WCAG 2.x ratio, AA: 4.5:1, or 3:1 for large text (>= 24 px, or
        >= 18.66 px at weight >= 700). Every visible text node and every
        canvas string, in en / fr / zh-Hans, in the normal state and with the
        limiter off (section dimmed: graphics dim, text ink is kept).

        The frame is rendered at device scale 2 (--dsf 1 to change): at scale
        1 a 9 px serif stroke is under one device pixel wide, no pixel is pure
        ink, and the sample would measure the rasteriser, not the ink. Scale 2
        is also what the plugin shows on the Macs it is built on.

    [2] GRAPHICS CONTRAST, sampled (WCAG 1.4.11, 3:1 against what it sits on):
        the three history inks (envelope line; compressor reduction, read by
        its edge line; limiter reduction, a fill, against the ground AND
        against the compressor fill it lies on), the transfer curve against
        what borders it (its cream casing, 2.25 px off the centre line, the
        darker of the two sides; the panel ground beyond the casing, which is
        the shell drawing there, is reported), the ceiling guide and the three
        legend swatches. Translucent fills that
        only tint (envelope wash, compressor fill against the ground) and
        everything in the dimmed state are REPORTED, not asserted: a dimmed
        graphic is meant to recede, and the text beside it keeps its ink.

    [3] CANVAS STRINGS FIT. The strings the page paints are recorded at the
        fillText call with ctx.measureText's own bounding box, in three
        languages and at the extremes of ceiling and threshold: every string
        inside its canvas; no two strings of a canvas intersect; none runs
        under the panel's DOM caption or legend; the ceiling caption clears
        the output numerals' gutter; the threshold caption's paper backing
        ends before the level numerals' backing.

    [4] RESOLVED FACE. DOM: CDP CSS.getPlatformFontsForNode on every visible
        text-bearing element (the face that drew the glyphs, not the declared
        stack): EB Garamond alone in en and fr (one exemption, named in ICONS
        below: the gear button's U+2699, an icon the face does not carry); in zh-Hans EB Garamond plus a
        system Han face, and EB Garamond alone wherever there is no Han
        character. Canvas: EB Garamond was loaded at every recorded fillText
        of the final frame, the context font names it first, and each painted
        Latin string measures the same under the page's stack as under
        'EB Garamond' alone and differently under the first fallback.

    Time is driven: requestAnimationFrame is replaced by a queue the probe
    steps, so frames A and B are the same frame (flat meter values held for a
    whole history window). The real render loop is covered by
    tests/ui_binding_probe.js and tests/meter-ballistics.

    usage: node tests/ui_contrast_probe.js [--root <repo root>] [--dsf 1|2] [--verbose]
    Exit: 0 = every row passed; 1 = a row failed; 77 = Playwright could not be
    resolved and NOTHING was measured (not a pass).

  ==============================================================================
*/
'use strict';

const fs = require('fs');
const path = require('path');

const REAL_REPO = path.resolve(__dirname, '..', '..', '..');
const argv = process.argv.slice(2);
const opt = (f) => { const i = argv.indexOf(f); return i >= 0 ? argv[i + 1] : null; };
const repoRoot = opt('--root') ? path.resolve(opt('--root')) : REAL_REPO;
const DSF = Number(opt('--dsf') || 2);
const VERBOSE = argv.includes('--verbose');
const S = require(path.join(REAL_REPO, 'scripts', 'serve-ui.js'));

const PLUGIN = 'O-AmbiComp';
const W = 900, H = 560;
const AA_TEXT = 4.5, AA_LARGE = 3.0, AA_GRAPHIC = 3.0;
const LANGS = ['en', 'fr', 'zh-Hans'];
// Icon glyphs, not text: drawn by a system face on every platform. Each is
// reported with the face that drew it.
const ICONS = { 'gear-btn': '\u2699' };

// Flat meter values held for the whole history window (tenths of a dB):
// level in, level out, compressor GR, limiter GR, envelope.
const METERS_ON  = [-100, -140, 120, 60, -120];
const METERS_OFF = [-100, -140, 120, 0, -120];        // limiter off: no limiter reduction
const LEVEL_MIN = -60, LEVEL_MAX = 6, COMP_GR_RANGE = 24;
const LANE = { levelTop: 24, levelBottom: 141, grTop: 150, grBottom: 224 };

let failed = 0, passed = 0;
function check(ok, desc, detail) {
    if (ok) { passed++; console.log(`  ok    ${desc}`); }
    else    { failed++; console.log(`  FAIL  ${desc}${detail ? ' — ' + detail : ''}`); }
}
const note = (s) => console.log(`  note  ${s}`);
const f2 = (x) => (Number.isFinite(x) ? x.toFixed(2) : String(x));
const hex = (c) => '#' + c.slice(0, 3).map((v) => Math.round(v).toString(16).padStart(2, '0')).join('').toUpperCase();

// Runs before any page script.
const INIT = `
(() => {
  const q = [];
  window.requestAnimationFrame = (cb) => { q.push(cb); return q.length; };
  window.cancelAnimationFrame = () => {};
  let clock = 0;
  window.__tick = (n, dtMs) => { for (let i = 0; i < n; i++) { clock += dtMs; q.splice(0).forEach((cb) => cb(clock)); } };

  const P = CanvasRenderingContext2D.prototype;
  const fillText = P.fillText, clearRect = P.clearRect;
  P.clearRect = function (x, y, w, h) {
    if (x === 0 && y === 0) this.canvas.__texts = [];
    return clearRect.apply(this, arguments);
  };
  P.fillText = function (text, x, y) {
    const m = this.measureText(text);
    (this.canvas.__texts = this.canvas.__texts || []).push({
      text: String(text), font: this.font, fill: String(this.fillStyle), width: m.width,
      l: x - m.actualBoundingBoxLeft, r: x + m.actualBoundingBoxRight,
      t: y - m.actualBoundingBoxAscent, b: y + m.actualBoundingBoxDescent,
      loaded: document.fonts.check("9px 'EB Garamond'"),
    });
    if (window.__noCanvasText) return undefined;
    return fillText.apply(this, arguments);
  };
})();
`;

// The analysis page: decodes the two screenshots and reads pixels.
const ANALYSIS = () => {
    const lin = (v) => { v /= 255; return v <= 0.04045 ? v / 12.92 : Math.pow((v + 0.055) / 1.055, 2.4); };
    const lum = (r, g, b) => 0.2126 * lin(r) + 0.7152 * lin(g) + 0.0722 * lin(b);
    const ratio = (a, b) => (Math.max(a, b) + 0.05) / (Math.min(a, b) + 0.05);
    const img = {};
    window.__load = async (name, b64) => {
        const im = new Image();
        im.src = 'data:image/png;base64,' + b64;
        await im.decode();
        const c = document.createElement('canvas');
        c.width = im.naturalWidth; c.height = im.naturalHeight;
        const x = c.getContext('2d', { willReadFrequently: true });
        x.drawImage(im, 0, 0);
        img[name] = x.getImageData(0, 0, c.width, c.height);
        return [c.width, c.height];
    };
    const px = (im, x, y) => { const i = (y * im.width + x) * 4; return [im.data[i], im.data[i + 1], im.data[i + 2]]; };

    // Text boxes (device px): ink = pixels that differ between A and B.
    window.__text = (boxes) => boxes.map((bx) => {
        const A = img.A, B = img.B;
        const x0 = Math.max(0, Math.floor(bx.l) - 1), x1 = Math.min(A.width - 1, Math.ceil(bx.r) + 1);
        const y0 = Math.max(0, Math.floor(bx.t) - 1), y1 = Math.min(A.height - 1, Math.ceil(bx.b) + 1);
        const ink = [];
        for (let y = y0; y <= y1; y++) for (let x = x0; x <= x1; x++) {
            const a = px(A, x, y), b = px(B, x, y);
            const d = Math.max(Math.abs(a[0] - b[0]), Math.abs(a[1] - b[1]), Math.abs(a[2] - b[2]));
            if (d > 24) ink.push({ d, a, b });
        }
        if (ink.length < 8) return { n: ink.length };
        ink.sort((p, q) => q.d - p.d);
        const core = ink.slice(0, Math.max(3, Math.round(ink.length * 0.10)));
        const mean = [0, 1, 2].map((k) => core.reduce((s, p) => s + p.a[k], 0) / core.length);
        const inkL = lum(mean[0], mean[1], mean[2]);
        const grounds = ink.map((p) => ({ c: p.b, L: lum(p.b[0], p.b[1], p.b[2]) })).sort((p, q) => p.L - q.L);
        const medianG = grounds[Math.floor(grounds.length / 2)];
        const darkInk = inkL < medianG.L;
        const worstG = grounds[Math.min(grounds.length - 1, Math.max(0, Math.round((darkInk ? 0.05 : 0.95) * (grounds.length - 1))))];
        return { n: ink.length, ink: mean, ground: worstG.c, ratio: ratio(inkL, worstG.L), ratioMedian: ratio(inkL, medianG.L) };
    });

    // Graphics: 'median' of a block, or the pixel of extreme luminance in it.
    window.__sample = (which, rects) => rects.map((r) => {
        const im = img[which];
        const list = [];
        for (let y = Math.round(r.t); y <= Math.round(r.b); y++) for (let x = Math.round(r.l); x <= Math.round(r.r); x++) {
            if (x < 0 || y < 0 || x >= im.width || y >= im.height) continue;
            const c = px(im, x, y);
            list.push({ c, L: lum(c[0], c[1], c[2]) });
        }
        list.sort((p, q) => p.L - q.L);
        const pick = r.mode === 'min' ? list[0] : r.mode === 'max' ? list[list.length - 1] : list[Math.floor(list.length / 2)];
        return { c: pick.c, L: pick.L, n: list.length };
    });
    window.__ratio = ratio;
};

const ratio = (a, b) => (Math.max(a, b) + 0.05) / (Math.min(a, b) + 0.05);

async function main() {
    console.log(`ui_contrast_probe: ${PLUGIN} (${repoRoot === REAL_REPO ? 'repository tree' : repoRoot}), ${W} x ${H} at device scale ${DSF}`);
    console.log(`   thresholds (WCAG 2.x AA): text ${AA_TEXT}:1, large text ${AA_LARGE}:1, graphics ${AA_GRAPHIC}:1`);

    const pw = S.resolvePlaywright();
    if (!pw) {
        console.log('  SKIP: playwright not resolvable (npx playwright install chromium). NOTHING was measured.');
        process.exit(77);
    }

    const built = S.buildRoot(PLUGIN, { repoRoot });
    const srv = await S.serve(built.root);
    const browser = await pw.chromium.launch();
    try {
        const context = await browser.newContext({ viewport: { width: W, height: H }, deviceScaleFactor: DSF });
        const page = await context.newPage();
        const lab = await context.newPage();
        await lab.evaluate(ANALYSIS);

        const pageErrors = [];
        page.on('pageerror', (e) => pageErrors.push(String(e && e.message ? e.message : e)));
        page.on('console', (m) => { if (m.type() === 'error') pageErrors.push('console: ' + m.text()); });
        await page.addInitScript(INIT);
        await page.goto(`http://127.0.0.1:${srv.port}/index.html`, { waitUntil: 'networkidle', timeout: 20000 });
        await page.evaluate(() => document.fonts.ready);
        // CSS transitions run on the compositor's clock, not on the stepped
        // one: a control caught mid-fade would differ between A and B for a
        // reason that is not its text. They are switched off for the whole
        // run; the resting appearance is what is measured.
        await page.addStyleTag({ content: '*, *::before, *::after { transition: none !important; animation: none !important; }' });
        await page.waitForTimeout(300);
        await page.evaluate(() => window.__tick(3, 16));

        const vp = await page.evaluate(() => ({ w: window.innerWidth, h: window.innerHeight, dpr: window.devicePixelRatio }));
        check(vp.w === W && vp.h === H && vp.dpr === DSF, `viewport is ${W} x ${H} at device scale ${DSF}`, JSON.stringify(vp));

        const hostSet = (v) => page.evaluate((v) => {
            const s = window.__stubStates, P = (st) => Object.getPrototypeOf(st);
            for (const [id, x] of Object.entries(v.sliders || {})) {
                const st = s.sliders.get(id), p = st.properties;
                P(st).setNormalisedValue.call(st, Math.pow((x - p.start) / (p.end - p.start), p.skew));
            }
            for (const [id, x] of Object.entries(v.toggles || {})) { const st = s.toggles.get(id); P(st).setValue.call(st, x); }
            window.__tick(2, 16);
        }, v);
        const fillHistory = (m) => page.evaluate((m) => { window.__stubEmit('ambiMeters', m); window.__tick(112, 100); }, m);
        const repaint = () => page.evaluate(() => {
            // The static curve layer is redrawn on a parameter event; the
            // history on the next history step.
            window.__stubStates.sliders.get('threshold').valueChangedEvent.callListeners();
            window.__tick(2, 100);
        });
        const HIDE_ID = 'contrast-probe-hide';
        const hideText = (on) => page.evaluate(([on, id]) => {
            window.__noCanvasText = on;
            let st = document.getElementById(id);
            if (on && !st) {
                st = document.createElement('style');
                st.id = id;
                st.textContent = '*, *::before, *::after { -webkit-text-fill-color: transparent !important; }';
                document.head.appendChild(st);
            } else if (!on && st) st.remove();
        }, [on, HIDE_ID]);
        const shoot = async (name) => { const buf = await page.screenshot({ type: 'png' }); return lab.evaluate(([n, b]) => window.__load(n, b), [name, buf.toString('base64')]); };

        const domBoxes = () => page.evaluate(() => {
            const out = [];
            const walker = document.createTreeWalker(document.body, NodeFilter.SHOW_TEXT);
            for (let n = walker.nextNode(); n; n = walker.nextNode()) {
                if (!n.nodeValue || !n.nodeValue.trim()) continue;
                const el = n.parentElement;
                if (!el || el.closest('script, style, option, #tooltip')) continue;
                if (!el.checkVisibility({ checkOpacity: true, checkVisibilityCSS: true })) continue;
                const r = document.createRange(); r.selectNodeContents(n);
                const b = r.getBoundingClientRect();
                if (b.width < 1 || b.height < 1 || b.right <= 0 || b.bottom <= 0 || b.left >= innerWidth || b.top >= innerHeight) continue;
                const cs = getComputedStyle(el);
                const fs = parseFloat(cs.fontSize), fw = Number(cs.fontWeight) || 400;
                const owner = el.id ? '#' + el.id : el.dataset.i18n ? '[' + el.dataset.i18n + ']'
                    : (el.closest('[id]') ? '#' + el.closest('[id]').id + ' ' : '') + '.' + (el.className && el.className.baseVal === undefined ? String(el.className).split(' ')[0] : el.tagName.toLowerCase());
                out.push({ name: `${owner} "${n.nodeValue.trim().slice(0, 18)}"`, l: b.left, r: b.right, t: b.top, b: b.bottom,
                           fs, fw, large: fs >= 24 || (fs >= 18.66 && fw >= 700), declared: cs.color,
                           dimmed: !!el.closest('.dimmed'), overCanvas: !!el.closest('.viz-panel') });
            }
            return out;
        });
        const canvasInfo = () => page.evaluate(() => Object.fromEntries(['transferCurveCanvas', 'historyCanvas'].map((id) => {
            const c = document.getElementById(id), r = c.getBoundingClientRect();
            return [id, { x: r.left, y: r.top, w: c.clientWidth, h: c.clientHeight, texts: (c.__texts || []).slice() }];
        })));
        const canvasBoxes = (info) => Object.entries(info).flatMap(([id, c]) => c.texts.map((t) => ({
            name: `canvas ${id === 'historyCanvas' ? 'history' : 'curve'} "${t.text}"`, l: c.x + t.l, r: c.x + t.r, t: c.y + t.t, b: c.y + t.b,
            fs: 9, fw: 400, large: false, declared: t.fill, canvas: true })));
        const toDev = (b) => ({ l: b.l * DSF, r: b.r * DSF, t: b.t * DSF, b: b.b * DSF });

        // ── [1] + [2] per state and language ───────────────────────────────
        const summary = [];
        for (const state of ['normal', 'limiter off']) {
            const dim = state !== 'normal';
            await hostSet({ toggles: { limiter_enabled: !dim } });
            await fillHistory(dim ? METERS_OFF : METERS_ON);
            const dimmedNow = await page.$eval('#sec-lim', (el) => el.classList.contains('dimmed'));
            check(dimmedNow === dim, `[${state}] the Limiter section is ${dim ? 'dimmed' : 'not dimmed'}`);

            for (const lang of LANGS) {
                await page.evaluate((l) => window.__setLanguage(l), lang);
                await hideText(false);
                await repaint();
                const info = await canvasInfo();
                const boxes = [...(await domBoxes()), ...canvasBoxes(info)];
                await shoot('A');
                await hideText(true);
                await repaint();
                await shoot('B');
                await hideText(false);
                await repaint();

                const res = await lab.evaluate((b) => window.__text(b), boxes.map(toDev));
                const rows = boxes.map((b, i) => ({ ...b, ...res[i], need: b.large ? AA_LARGE : AA_TEXT }));
                const unmeasured = rows.filter((r) => !(r.n >= 8));
                const measured = rows.filter((r) => r.n >= 8);
                const below = measured.filter((r) => r.ratio < r.need);
                const tag = `[${state}][${lang}]`;
                const nCanvas = measured.filter((r) => r.canvas).length;
                const nDim = measured.filter((r) => r.dimmed).length;

                check(unmeasured.length === 0, `${tag} every text box yielded ink pixels (${measured.length}/${rows.length}: ${measured.length - nCanvas} DOM text nodes, ${nCanvas} canvas strings)`,
                      unmeasured.map((r) => `${r.name} n=${r.n}`).join('; '));
                check(nCanvas >= 20, `${tag} the canvas strings are in the sample (${nCanvas}: axis numerals, time marks, the two captions)`);
                if (dim) check(nDim >= 8, `${tag} text inside the dimmed section is in the sample (${nDim} nodes)`);
                check(below.length === 0, `${tag} every sampled text ink clears AA against the WORST ground under it`,
                      below.map((r) => `${r.name} ${f2(r.ratio)}:1 < ${r.need} (ink ${hex(r.ink)} on ${hex(r.ground)}; median ground ${f2(r.ratioMedian)}:1)`).join('; '));

                const worst = (list) => list.slice().sort((a, b) => (a.ratio - a.need) - (b.ratio - b.need))[0];
                const groups = [
                    ['canvas strings', measured.filter((r) => r.canvas)],
                    ['DOM text in the two panels', measured.filter((r) => !r.canvas && r.overCanvas)],
                    ['DOM text in the dimmed section', measured.filter((r) => r.dimmed)],
                    ['all other DOM text (paper ground, lit toggles, popovers)', measured.filter((r) => !r.canvas && !r.overCanvas && !r.dimmed)],
                ];
                for (const [label, list] of groups) {
                    if (!list.length) continue;
                    const w = worst(list);
                    const line = `${tag} ${label}: ${list.length} sampled, lowest ${f2(w.ratio)}:1 (need ${w.need}) at ${w.name}, ink ${hex(w.ink)} on ${hex(w.ground)}; against the median ground ${f2(w.ratioMedian)}:1`;
                    note(line);
                    summary.push({ state, lang, label, n: list.length, min: w.ratio, need: w.need, at: w.name });
                }
                const caps = measured.filter((r) => r.canvas && !/^-?\d+( s)?$/.test(r.name.replace(/^canvas \w+ "/, '').replace(/"$/, '')));
                for (const c of caps) note(`${tag} ${c.name}: ${f2(c.ratio)}:1, ink ${hex(c.ink)} on ${hex(c.ground)} (declared ${c.declared})`);
                if (VERBOSE) for (const r of measured) console.log(`        ${f2(r.ratio).padStart(6)}:1  ${hex(r.ink)} on ${hex(r.ground)}  ${r.name}`);

                // ── [2] graphics, from B (no glyphs), once per state ───────
                if (lang !== 'en') continue;
                const hc = info.historyCanvas, cc = info.transferCurveCanvas;
                const yLevel = (d) => LANE.levelTop + (LEVEL_MAX - d) / (LEVEL_MAX - LEVEL_MIN) * (LANE.levelBottom - LANE.levelTop);
                const yGr = (g) => LANE.grTop + g / COMP_GR_RANGE * (LANE.grBottom - LANE.grTop);
                const M = dim ? METERS_OFF : METERS_ON;
                const env = M[4] / 10, comp = M[2] / 10, lim = M[3] / 10;
                const hx = hc.x + Math.round(hc.w * 0.5) + 3;                      // clear of the 2 s grid lines
                const H_ = (y0, y1, mode) => ({ l: hx * DSF, r: (hx + 4) * DSF, t: (hc.y + y0) * DSF, b: (hc.y + y1) * DSF, mode });
                const ty = (d) => cc.h - (d - LEVEL_MIN) / (LEVEL_MAX - LEVEL_MIN) * cc.h;
                const tx = (d) => (d - LEVEL_MIN) / (LEVEL_MAX - LEVEL_MIN) * cc.w;
                const st = await page.evaluate(() => ({ ceiling: window.__stubStates.sliders.get('ceiling').getScaledValue() }));
                const cy = Math.round(ty(st.ceiling)) + 0.5;
                const cxp = cc.x + tx(-30), cyp = cc.y + ty(-30);                    // below the knee the curve is the diagonal
                const C_ = (x0, y0, x1, y1, mode) => ({ l: x0 * DSF, r: x1 * DSF, t: y0 * DSF, b: y1 * DSF, mode });
                const legend = await page.evaluate(() => ['sw-env', 'sw-comp', 'sw-lim'].map((c) => {
                    const r = document.querySelector('.viz-legend .' + c).getBoundingClientRect();
                    const g = document.querySelector('.viz-legend').getBoundingClientRect();
                    return { l: r.left, r: r.right, t: r.top, b: r.bottom, gl: g.left, gt: g.top };
                }));
                const L_ = (s, mode, inset) => ({ l: (s.l + 2) * DSF, r: (s.r - 2) * DSF, t: (s.t + (inset || 0)) * DSF, b: (s.b - (inset ? 1 : 0)) * DSF - (inset ? 0 : 1), mode });

                const rects = {
                    laneGround: H_(42, 46, 'median'),
                    envLine:    H_(yLevel(env) - 3, yLevel(env) + 3, 'min'),
                    envWash:    H_(100, 106, 'median'),
                    grGround:   H_(196, 201, 'median'),
                    compFill:   H_(yGr(lim) + 5, yGr(comp) - 5, 'median'),
                    compLine:   H_(yGr(comp) - 2.5, yGr(comp) + 2.5, 'min'),
                    limFill:    lim > 2 ? H_(yGr(0) + 4, yGr(lim) - 4, 'median') : H_(196, 201, 'median'),   // no limiter reduction when it is off
                    curveLine:  C_(cxp - 0.5, cyp - 0.5, cxp + 0.5, cyp + 0.5, 'median'),
                    // The line runs up and to the right there (1, -1): its normal is (1, 1).
                    curveGndA:  C_(cxp + 1.6, cyp + 1.6, cxp + 1.6, cyp + 1.6, 'median'),   // 2.25 px off the centre line,
                    curveGndB:  C_(cxp - 1.6, cyp - 1.6, cxp - 1.6, cyp - 1.6, 'median'),   // along the normal, both sides
                    curveFarA:  C_(cxp - 2, cyp - 12, cxp + 2, cyp - 9, 'median'),
                    curveFarB:  C_(cxp - 2, cyp + 9, cxp + 2, cyp + 12, 'median'),
                    guide:      C_(cc.x + cc.w * 0.30, cc.y + cy - 0.5, cc.x + cc.w * 0.55, cc.y + cy + 0.5, 'min'),
                    guideGnd:   C_(cc.x + cc.w * 0.30, cc.y + cy - 7, cc.x + cc.w * 0.55, cc.y + cy - 5, 'median'),
                    swEnv:      L_(legend[0], 'min'),
                    swComp:     { l: (legend[1].l + 2) * DSF, r: (legend[1].r - 2) * DSF, t: (legend[1].t + 3) * DSF, b: (legend[1].b - 2) * DSF, mode: 'median' },
                    swCompEdge: { l: (legend[1].l + 2) * DSF, r: (legend[1].r - 2) * DSF, t: legend[1].t * DSF, b: (legend[1].t + 1) * DSF - 1, mode: 'min' },
                    swLim:      { l: (legend[2].l + 2) * DSF, r: (legend[2].r - 2) * DSF, t: (legend[2].t + 3) * DSF, b: (legend[2].b - 2) * DSF, mode: 'median' },
                    legendGnd:  { l: (legend[0].l - 5) * DSF, r: (legend[0].l - 2) * DSF, t: legend[0].gt * DSF + 4, b: legend[0].gt * DSF + 10, mode: 'median' },
                };
                const keys = Object.keys(rects);
                const got = await lab.evaluate((r) => window.__sample('B', r), keys.map((k) => rects[k]));
                const g = Object.fromEntries(keys.map((k, i) => [k, got[i]]));
                const R = (a, b) => ratio(g[a].L, g[b].L);
                const show = (a, b) => `${f2(R(a, b))}:1 (${hex(g[a].c)} on ${hex(g[b].c)})`;
                const curveGnd = g.curveGndA.L < g.curveGndB.L ? 'curveGndA' : 'curveGndB';     // the darker side is the worse one
                const graphic = (ok, desc, a, b) => {
                    if (dim && !ok.assertWhenDimmed) { note(`[${state}] ${desc}: ${show(a, b)} (reported; dimmed state)`); return; }
                    check(R(a, b) >= AA_GRAPHIC, `[${state}] ${desc}: ${show(a, b)}, need ${AA_GRAPHIC}:1`);
                };
                graphic({ assertWhenDimmed: true }, 'history, envelope line on the lane ground', 'envLine', 'laneGround');
                graphic({ assertWhenDimmed: true }, 'history, compressor reduction edge on the lane ground', 'compLine', 'grGround');
                if (!dim) {
                    graphic({}, 'history, limiter reduction fill on the lane ground', 'limFill', 'grGround');
                    graphic({}, 'history, limiter reduction fill on the compressor fill it lies on', 'limFill', 'compFill');
                }
                graphic({ assertWhenDimmed: true }, 'transfer curve against what borders it (the darker side)', 'curveLine', curveGnd);
                note(`[${state}] reported: transfer curve against the panel ground beyond its casing (the shell drawing at this point) ${show('curveLine', g.curveFarA.L < g.curveFarB.L ? 'curveFarA' : 'curveFarB')}`);
                graphic({}, 'ceiling guide on the panel ground', 'guide', 'guideGnd');
                graphic({ assertWhenDimmed: true }, 'legend swatch, envelope', 'swEnv', 'legendGnd');
                graphic({ assertWhenDimmed: true }, 'legend swatch, compressor (its edge line)', 'swCompEdge', 'legendGnd');
                graphic({ assertWhenDimmed: true }, 'legend swatch, limiter', 'swLim', 'legendGnd');
                note(`[${state}] reported, not asserted (tints): envelope wash on the lane ground ${show('envWash', 'laneGround')}; compressor fill on the lane ground ${show('compFill', 'grGround')}; legend compressor fill ${show('swComp', 'legendGnd')}`);
            }
        }

        // Summary table of the text minima.
        console.log('-- text contrast minima (sampled core ink against the worst ground under it)');
        for (const s of summary) console.log(`   ${s.state.padEnd(11)} ${s.lang.padEnd(8)} ${f2(s.min).padStart(6)}:1 (need ${s.need})  n=${String(s.n).padStart(3)}  ${s.label}  @ ${s.at}`);

        // ── [3] canvas strings fit ─────────────────────────────────────────
        console.log('-- canvas strings against their boxes (ctx.measureText at the fillText call)');
        await hostSet({ toggles: { limiter_enabled: true } });
        const overlays = await page.evaluate(() => Object.fromEntries(['panel-transfer', 'panel-history'].map((id) => {
            const c = document.querySelector('#' + id + ' canvas').getBoundingClientRect();
            return [id, [...document.querySelectorAll('#' + id + ' .viz-label, #' + id + ' .viz-legend')].map((el) => {
                const r = el.getBoundingClientRect();
                return { name: el.className, l: r.left - c.left, r: r.right - c.left, t: r.top - c.top, b: r.bottom - c.top };
            })];
        })));
        const hit = (a, b) => a.l < b.r - 0.25 && b.l < a.r - 0.25 && a.t < b.b - 0.25 && b.t < a.b - 0.25;
        const widths = {};
        const problems = [];
        let configs = 0;
        for (const lang of LANGS) {
            await page.evaluate((l) => window.__setLanguage(l), lang);
            for (const ceiling of [0, -1, -12, -24]) for (const threshold of [0, -18, -40, -60]) {
                await hostSet({ sliders: { ceiling, threshold } });
                await page.evaluate(() => window.__tick(4, 100));
                const info = await canvasInfo();
                configs++;
                for (const [id, panel] of [['transferCurveCanvas', 'panel-transfer'], ['historyCanvas', 'panel-history']]) {
                    const c = info[id], T = c.texts, where = `${lang} ceiling ${ceiling} threshold ${threshold} ${id}`;
                    for (const t of T) if (t.l < -0.5 || t.t < -0.5 || t.r > c.w + 0.5 || t.b > c.h + 0.5) problems.push(`${where}: "${t.text}" leaves the canvas (${f2(t.l)}..${f2(t.r)} x ${f2(t.t)}..${f2(t.b)} of ${c.w} x ${c.h})`);
                    for (let i = 0; i < T.length; i++) for (let j = i + 1; j < T.length; j++) if (hit(T[i], T[j])) problems.push(`${where}: "${T[i].text}" meets "${T[j].text}"`);
                    for (const t of T) for (const o of overlays[panel]) if (hit(t, o)) problems.push(`${where}: "${t.text}" runs under .${o.name}`);
                }
                // The two captions against their own boxes.
                const cc = info.transferCurveCanvas, hc = info.historyCanvas;
                const isNum = (t) => /^-?\d+( s)?$/.test(t.text);
                const cap = cc.texts.find((t) => !isNum(t)), thr = hc.texts.find((t) => !isNum(t));
                const gutter = Math.max(...cc.texts.filter((t) => isNum(t) && t.l < 12).map((t) => t.r));
                const ceilBox = (cc.w - 5) - (gutter + 2);
                const thrBox = (hc.w - 20) - 4;                                       // from the backing's left edge to the numerals' backing
                if (!cap || !thr) { problems.push(`${lang}: a caption was not painted`); continue; }
                if (cap.width > ceilBox) problems.push(`${lang}: ceiling caption ${f2(cap.width)} px > ${f2(ceilBox)} px`);
                if (thr.width + 8 > thrBox) problems.push(`${lang}: threshold caption backing ${f2(thr.width + 8)} px > ${f2(thrBox)} px`);
                widths[lang] = { ceil: cap.width, ceilText: cap.text, ceilBox, thr: thr.width, thrText: thr.text, thrBox, n: cc.texts.length + hc.texts.length };
            }
        }
        check(problems.length === 0, `no painted string leaves its canvas, meets another or runs under a DOM caption or the legend (${configs} settings: 3 languages x 4 ceilings x 4 thresholds)`,
              [...new Set(problems)].slice(0, 8).join(' | '));
        for (const lang of LANGS) {
            const w = widths[lang];
            check(w && w.ceil <= w.ceilBox && w.thr + 8 <= w.thrBox,
                  `[${lang}] "${w.ceilText}" ${f2(w.ceil)} px of ${f2(w.ceilBox)} px; "${w.thrText}" ${f2(w.thr)} px + 8 px backing of ${f2(w.thrBox)} px (${w.n} strings painted)`);
        }
        await hostSet({ sliders: { ceiling: -1, threshold: -18 } });

        // ── [4] resolved face ──────────────────────────────────────────────
        console.log('-- resolved face (CDP platform fonts; canvas metrics)');
        const cdp = await context.newCDPSession(page);
        await cdp.send('DOM.enable');
        await cdp.send('CSS.enable');
        const HAN = /[⺀-鿿豈-﫿＀-￯　-〿]/;
        for (const lang of LANGS) {
            await page.evaluate((l) => window.__setLanguage(l), lang);
            // The two floating panels are measured open.
            await page.evaluate(() => {
                if (document.getElementById('settings-popover').hidden) document.getElementById('gear-btn').click();
            });
            const els = await page.evaluate(() => {
                const out = [];
                let i = 0;
                for (const el of document.body.querySelectorAll('*')) {
                    if (el.closest('script, style, #tooltip')) continue;
                    const own = [...el.childNodes].filter((n) => n.nodeType === 3 && n.nodeValue.trim()).map((n) => n.nodeValue.trim()).join(' ');
                    if (!own) continue;
                    if (el.tagName !== 'OPTION' && !el.checkVisibility({ checkOpacity: true, checkVisibilityCSS: true })) continue;
                    if (el.tagName === 'OPTION') continue;              // drawn by the platform menu, not by the page
                    el.setAttribute('data-face-probe', String(i));
                    out.push({ i: i++, text: own, name: (el.id ? '#' + el.id : el.dataset.i18n ? '[' + el.dataset.i18n + ']' : '.' + String(el.className).split(' ')[0]) });
                }
                return out;
            });
            const { root } = await cdp.send('DOM.getDocument', { depth: 0 });
            const odd = [];
            const icons = [];
            const faces = new Map();
            let glyphs = 0;
            for (const e of els) {
                const { nodeId } = await cdp.send('DOM.querySelector', { nodeId: root.nodeId, selector: `[data-face-probe="${e.i}"]` });
                const { fonts } = await cdp.send('CSS.getPlatformFontsForNode', { nodeId });
                for (const f of fonts) { faces.set(f.familyName, (faces.get(f.familyName) || 0) + f.glyphCount); glyphs += f.glyphCount; }
                const other = fonts.filter((f) => f.familyName !== 'EB Garamond');
                const iconId = e.name.slice(1);
                if (ICONS[iconId] !== undefined) {
                    if (e.text !== ICONS[iconId]) odd.push(`${e.name}: the exempted icon is now "${e.text}"`);
                    else icons.push(`${e.name} U+${e.text.codePointAt(0).toString(16).toUpperCase()} drawn by ${fonts.map((f) => f.familyName).join(', ')}`);
                    for (const f of fonts) { faces.set(f.familyName, faces.get(f.familyName) - f.glyphCount); glyphs -= f.glyphCount; }
                    continue;
                }
                const custom = fonts.filter((f) => f.familyName === 'EB Garamond').every((f) => f.isCustomFont);
                if (!custom) odd.push(`${e.name} "${e.text.slice(0, 16)}": EB Garamond is not the bundled face`);
                if (fonts.length === 0) odd.push(`${e.name} "${e.text.slice(0, 16)}": no platform font reported`);
                if (other.length && !(lang === 'zh-Hans' && HAN.test(e.text)))
                    odd.push(`${e.name} "${e.text.slice(0, 16)}": ${other.map((f) => `${f.familyName} x${f.glyphCount}`).join(', ')}`);
            }
            await page.evaluate(() => document.querySelectorAll('[data-face-probe]').forEach((el) => el.removeAttribute('data-face-probe')));
            await page.keyboard.press('Escape');
            const list = [...faces].filter(([, v]) => v > 0).map(([k, v]) => `${k} ${v}`).join(', ');
            if (icons.length) note(`[${lang}] icon glyph, exempt: ${icons.join('; ')}`);
            check(odd.length === 0 && (faces.get('EB Garamond') || 0) > 0,
                  `[${lang}] DOM text, ${els.length} elements, ${glyphs} glyphs: ${list}` + (lang === 'zh-Hans' ? ' (a system face only where the text has Han characters)' : ''),
                  odd.slice(0, 8).join(' | '));
        }
        await page.evaluate(() => window.__setLanguage('en'));
        await repaint();
        {
            const r = await page.evaluate(() => {
                const out = { strings: [], notLoaded: 0, fonts: new Set(), check: document.fonts.check("9px 'EB Garamond'") };
                const probe = document.createElement('canvas').getContext('2d');
                for (const id of ['transferCurveCanvas', 'historyCanvas']) {
                    for (const t of document.getElementById(id).__texts || []) {
                        out.fonts.add(t.font);
                        if (!t.loaded) out.notLoaded++;
                        probe.font = t.font;                         const page_ = probe.measureText(t.text).width;
                        probe.font = "9px 'EB Garamond'";            const ebg = probe.measureText(t.text).width;
                        probe.font = "9px 'Times New Roman'";        const fallback = probe.measureText(t.text).width;
                        out.strings.push({ text: t.text, painted: t.width, page: page_, ebg, fallback });
                    }
                }
                out.fonts = [...out.fonts];
                return out;
            });
            const same = r.strings.filter((s) => Math.abs(s.page - s.ebg) < 1e-6 && Math.abs(s.painted - s.ebg) < 1e-6).length;
            const tells = r.strings.filter((s) => Math.abs(s.ebg - s.fallback) > 0.05).length;
            check(r.check && r.notLoaded === 0 && r.fonts.length === 1 && /^9px "?EB Garamond/.test(r.fonts[0].replace(/'/g, '"')),
                  `canvas: EB Garamond was loaded at each of the ${r.strings.length} fillText calls of the final frame; context font: ${r.fonts.join(' | ')}`,
                  `fonts.check ${r.check}, drawn before load ${r.notLoaded}`);
            check(same === r.strings.length && tells >= r.strings.length * 0.8,
                  `canvas: ${same}/${r.strings.length} painted strings measure as under 'EB Garamond' alone; ${tells} of them measure differently under Times New Roman (the comparison can tell the faces apart)`,
                  r.strings.filter((s) => Math.abs(s.page - s.ebg) >= 1e-6).map((s) => `"${s.text}" ${s.page} vs ${s.ebg}`).join('; '));
            const cap = r.strings.filter((s) => !/^-?\d+( s)?$/.test(s.text));
            note('canvas captions: ' + cap.map((s) => `"${s.text}" ${f2(s.painted)} px (Times New Roman would be ${f2(s.fallback)})`).join('; '));
        }

        check(pageErrors.length === 0, 'no uncaught error and no console error during the run', pageErrors.join(' | '));
    } finally {
        await browser.close();
        await srv.close();
        fs.rmSync(built.root, { recursive: true, force: true });
    }

    console.log(`ui_contrast_probe: ${passed} checks passed, ${failed} failed`);
    console.log(failed === 0 ? 'ui_contrast_probe: PASS' : 'ui_contrast_probe: FAIL');
    process.exit(failed === 0 ? 0 : 1);
}

main().catch((e) => { console.error(e); process.exit(1); });
