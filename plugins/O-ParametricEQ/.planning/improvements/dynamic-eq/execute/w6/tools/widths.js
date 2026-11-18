// W6: row-2 text widths per language (Range.selectNodeContents) against the box
// each sits in, at 800 x 500 and 960 x 600; band 1 Bell selected, worst-case values
// (threshold raw 0 / -60 with Auto on and off, attack 0.10 ms, release 5000 ms).
'use strict';
const path = require('path');
const S = require('/Users/taylorbrook/Dev/VST-development/scripts/serve-ui.js');
(async () => {
    const pw = S.resolvePlaywright();
    const built = S.buildRoot('O-ParametricEQ', { repoRoot: '/Users/taylorbrook/Dev/VST-development' });
    const srv = await S.serve(built.root);
    const browser = await pw.chromium.launch();
    const out = [];
    for (const [w, h] of [[800, 500], [960, 600]]) for (const lang of ['en', 'fr', 'zh-Hans']) for (const [auto, thr, rng] of [[false, -60, -30], [true, 0, 30], [true, -60, -30]]) {
        const page = await browser.newPage({ viewport: { width: w, height: h } });
        await page.goto(`http://127.0.0.1:${srv.port}/`);
        await page.waitForFunction(() => typeof window.__setLanguage === 'function' && window.__stubStates, null, { timeout: 15000 });
        await page.evaluate(() => document.fonts.ready);
        await page.evaluate(([lang, auto, thr, rng]) => {
            const S = window.__stubStates;
            const real = (name, start, end, skew, value) => { const st = S.sliders.get(name); Object.assign(st.properties, { start, end, skew, interval: 0 }); st.scaledValue = value; st.valueChangedEvent.callListeners(); st.propertiesChangedEvent.callListeners(); };
            const sk = (s, e, c) => Math.log(0.5) / Math.log((c - s) / (e - s));
            S.toggles.get('b01_enabled').setValue(true); S.combos.get('b01_type').setChoiceIndex(0);
            real('b01_dyn_threshold', -60, 0, 1, thr); real('b01_dyn_range', -30, 30, 1, rng);
            real('b01_dyn_attack', 0.1, 500, sk(0.1, 500, 7.0711), 0.1); real('b01_dyn_release', 5, 5000, sk(5, 5000, 158.11), 5000);
            S.toggles.get('b01_dyn_auto').setValue(auto);
            document.querySelector('#chips .chip[data-b="1"]').click();
            window.__setLanguage(lang);
        }, [lang, auto, thr, rng]);
        await page.waitForTimeout(250);
        const r = await page.evaluate(() => {
            const tw = (el) => { const rg = document.createRange(); rg.selectNodeContents(el); return +rg.getBoundingClientRect().width.toFixed(2); };
            const cw = (el) => { const cs = getComputedStyle(el); return +(el.clientWidth - parseFloat(cs.paddingLeft) - parseFloat(cs.paddingRight)).toFixed(2); };
            const rows = [];
            for (const cap of document.querySelectorAll('#dyn-row .cap')) rows.push({ el: cap.dataset.i18n, text: cap.textContent, w: tw(cap), box: +cap.parentElement.getBoundingClientRect().width.toFixed(2) });
            const b = document.getElementById('btn-dyn-auto'); rows.push({ el: 'btn-dyn-auto', text: b.textContent, w: tw(b), box: cw(b) });
            for (const k of ['dyn_threshold', 'dyn_range', 'dyn_attack', 'dyn_release']) { const f = document.getElementById('field-' + k); rows.push({ el: 'field-' + k, text: f.textContent, w: +(tw(f.querySelector('.fv')) + tw(f.querySelector('.u'))).toFixed(2), box: cw(f) }); }
            return rows;
        });
        for (const x of r) out.push({ size: `${w}x${h}`, lang, auto, ...x, slack: +(x.box - x.w).toFixed(2) });
        await page.close();
    }
    await browser.close(); await srv.close();
    const worst = {};
    for (const x of out) { const k = x.size + ' ' + x.el; if (!worst[k] || x.slack < worst[k].slack) worst[k] = x; }
    for (const x of Object.values(worst)) console.log(x.size, x.el.padEnd(20), `"${x.text}"`.padEnd(18), x.lang.padEnd(8), 'text', x.w, 'box', x.box, 'slack', x.slack);
    require('fs').writeFileSync(process.argv[2] || 'widths.json', JSON.stringify(out, null, 1));
})().catch((e) => { console.error(e); process.exit(1); });
