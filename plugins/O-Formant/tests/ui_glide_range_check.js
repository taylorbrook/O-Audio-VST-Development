/*
   This file is part of O-Formant, an Ouaricon Audio plugin.
   Copyright (C) 2026  Ouaricon Audio

   SPDX-License-Identifier: AGPL-3.0-or-later
*/
/*
    ui_glide_range_check.js — the Glide Range switch and the Glide readout
    (v1.36.0), on the page as shipped with JUCE's own front-end library and a
    small backend that holds the two parameters.

      node plugins/O-Formant/tests/ui_glide_range_check.js [--shots <dir>]

    Exit code = number of failed checks; 77 when Playwright is missing.
*/
const fs = require('fs'), path = require('path');
const REPO = path.resolve(__dirname, '..', '..', '..');
const S = require(path.join(REPO, 'scripts', 'serve-ui.js'));
const shots = process.argv.includes('--shots') ? process.argv[process.argv.indexOf('--shots') + 1] : null;

let failed = 0;
const check = (ok, msg) => { console.log(`${ok ? 'PASS' : 'FAIL'}  ${msg}`); if (!ok) ++failed; };

// Every relay the editor creates, read from its source, answers like the C++
// side: properties, then value. Only the two parameters under test get theirs.
const editor = fs.readFileSync(path.join(__dirname, '..', 'Source', 'PluginEditor.cpp'), 'utf8');
const relays = (type) => [...editor.matchAll(new RegExp(`make_unique<juce::${type}> \\("(\\w+)"\\)`, 'g'))].map(m => m[1]);
const names = { sliders: relays('WebSliderRelay'), toggles: relays('WebToggleButtonRelay'), combos: relays('WebComboBoxRelay') };

function installBackend(names) {
    const listeners = {};
    const values = { __juce__sliderpitchGlideSlider: 0, __juce__comboBoxglideRangeComboBox: 0 };
    const props = {
        __juce__sliderpitchGlideSlider: { start: 0, end: 1000, skew: 0.3, name: 'Pitch Glide', label: 'ms', numSteps: 0x7fffffff, interval: 0, parameterIndex: 0 },
        __juce__comboBoxglideRangeComboBox: { name: 'Glide Range', parameterIndex: 1, choices: ['1 s', '7 s'] },
    };
    const send = (id, e) => (listeners[id] || []).forEach(fn => fn(e));
    window.__host = { values, set(id, v) { values[id] = v; send(id, { eventType: 'valueChanged', value: v }); } };
    window.__JUCE__ = {
        initialisationData: {
            __juce__platform: ['macos'], __juce__functions: [], __juce__registeredGlobalEventIds: [],
            __juce__sliders: names.sliders, __juce__toggles: names.toggles, __juce__comboBoxes: names.combos,
        },
        postMessage() {},
        backend: {
            addEventListener(id, fn) { (listeners[id] = listeners[id] || []).push(fn); return [id, listeners[id].length - 1]; },
            removeEventListener() {},
            emitEvent(id, e) {
                if (!(id in values)) return;
                if (e.eventType === 'requestInitialUpdate')
                    setTimeout(() => { send(id, { eventType: 'propertiesChanged', ...props[id] }); send(id, { eventType: 'valueChanged', value: values[id] }); });
                else if (e.eventType === 'valueChanged') values[id] = e.value;
            },
        },
    };
}

const GLIDE = '__juce__sliderpitchGlideSlider', RANGE = '__juce__comboBoxglideRangeComboBox';

(async () => {
    const pw = S.resolvePlaywright();
    if (!pw) { console.error('Playwright is not resolvable. NOTHING was verified.'); process.exit(77); }
    const size = S.readEditorSize('O-Formant', REPO);
    const built = S.buildRoot('O-Formant', { repoRoot: REPO, preamble: false });
    const own = path.join(__dirname, '..', 'Source', 'ui', 'public', 'js', 'juce');
    for (const f of fs.readdirSync(own)) fs.copyFileSync(path.join(own, f), path.join(built.root, 'js', 'juce', f));
    const { port, close } = await S.serve(built.root, () => {});
    const browser = await pw.chromium.launch();
    const page = await browser.newPage({ viewport: { width: size.w, height: size.h }, deviceScaleFactor: 2 });
    const errors = [];
    page.on('pageerror', e => errors.push(String(e)));
    await page.addInitScript(installBackend, names);
    await page.goto(`http://127.0.0.1:${port}/index.html`, { waitUntil: 'networkidle' });
    await page.waitForTimeout(500);

    const control = page.locator('#glide-range-control');
    const readout = page.locator('[data-param="pitchGlide"] .knob-value');
    const host = (id, v) => page.evaluate(([id, v]) => window.__host.set(id, v), [id, v]);
    const held = (id) => page.evaluate(id => window.__host.values[id], id);
    const active = () => control.evaluate(c => [...c.querySelectorAll('.active')].map(b => b.textContent).join());
    const dial = () => page.locator('[data-param="pitchGlide"] .knob').evaluate(k => k.style.getPropertyValue('--fd-rot'));
    const type = async (text) => { await readout.dblclick(); await page.keyboard.type(text); await page.keyboard.press('Enter'); };
    const near = (a, b) => Math.abs(a - b) < 0.01;

    if (await control.count() === 0) check(false, 'the Glide Range switch is on the page');
    else {
        await control.scrollIntoViewIfNeeded();
        check(await active() === '1 s' && await readout.textContent() === '0 ms', 'opens at 1 s, Glide 0 ms');
        await host(GLIDE, 500);
        const before = await dial();
        check(await readout.textContent() === '500 ms', '1 s: 500 ms reads 500 ms');

        await control.locator('button', { hasText: '7 s' }).click();
        check(await held(RANGE) === 1 && await active() === '7 s', 'a click on 7 s sets the parameter and lights the button');
        check(await readout.textContent() === '3.50 s', `the readout follows: ${await readout.textContent()}`);
        check(await dial() === before && near(await held(GLIDE), 500), 'the dial and the Glide parameter stay where they were');

        for (const [text, knob, reads] of [['7 s', 1000, '7.00 s'], ['2.1 s', 300, '2.10 s'], ['700 ms', 100, '700 ms'], ['350', 50, '350 ms'], ['9 s', 1000, '7.00 s'], ['0', 0, '0 ms']]) {
            await type(text);
            check(near(await held(GLIDE), knob) && await readout.textContent() === reads, `7 s: typing "${text}" sets ${knob} and reads ${reads} (got ${await held(GLIDE)}, ${await readout.textContent()})`);
        }
        await host(GLIDE, 200);
        check(await readout.textContent() === '1.40 s', '7 s: automation of Glide to 200 reads 1.40 s');
        await host(RANGE, 0);
        check(await active() === '1 s' && await readout.textContent() === '200 ms', 'automation of the switch back to 1 s: button and readout follow');
        await type('250');
        check(near(await held(GLIDE), 250) && await readout.textContent() === '250 ms', '1 s: typing "250" sets 250');

        // An open entry is committed in the range it was typed in
        await host(RANGE, 1); await readout.dblclick(); await page.keyboard.type('1.4 s');
        await control.locator('button', { hasText: '1 s' }).click();
        check(near(await held(GLIDE), 200) && await readout.textContent() === '200 ms', 'an open 7 s entry commits before a click on 1 s takes effect');
        await host(GLIDE, 500); await host(RANGE, 1);

        // Layout: on the knob grid, one line with Topology, inside the panel
        for (const lang of ['en', 'fr', 'zh-Hans']) {
            await page.evaluate(l => { const s = document.getElementById('lang-select'); s.value = l; s.dispatchEvent(new Event('change', { bubbles: true })); }, lang);
            await page.waitForTimeout(150);
            const g = await page.evaluate(() => {
                const r = q => document.querySelector(q).getBoundingClientRect();
                const c = r('#glide-range-control'), t = r('#topology-control'), l = r('[data-i18n="label.glideRange"]'), tl = r('[data-i18n="label.topology"]');
                const k = r('[data-param="transitionTime"]'), p = document.querySelector('#glide-range-control').closest('.param-group').getBoundingClientRect();
                return { col: c.left - k.left, label: l.left - c.left, line: c.top - t.top, height: c.height - t.height, cap: l.top - tl.top, room: p.right - l.right, lines: document.querySelector('[data-i18n="label.glideRange"]').getClientRects().length, gap: k.top - c.bottom };
            });
            check([g.col, g.label, g.line, g.height, g.cap].every(v => Math.abs(v) < 0.5) && g.room > 0 && g.lines === 1 && g.gap >= 4, `${lang}: on the knob grid and level with Topology ${JSON.stringify(g)}`);
            if (shots) {
                await control.evaluate(c => c.scrollIntoView({ block: 'center' }));
                await page.mouse.move(5, 5); await page.waitForTimeout(200);
                await page.screenshot({ path: path.join(shots, `panel-${lang}.png`) });
                const box = await control.boundingBox();
                await page.mouse.move(box.x + box.width / 2, box.y + box.height / 2); await page.waitForTimeout(900);
                await page.screenshot({ path: path.join(shots, `tip-range-${lang}.png`) });
                await page.locator('[data-param="pitchGlide"] .knob').hover(); await page.waitForTimeout(900);
                await page.screenshot({ path: path.join(shots, `tip-glide-${lang}.png`) });
            }
        }
    }
    check(errors.length === 0, `no page error ${errors.slice(0, 2).join(' | ')}`);
    await browser.close(); await close();
    fs.rmSync(built.root, { recursive: true, force: true });
    console.log(`\n${failed} failure(s)`);
    process.exit(failed);
})().catch(e => { console.error(e); process.exit(1); });
