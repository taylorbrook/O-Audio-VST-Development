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

    Phase 3.1 scope: census only. Driving each state and reading the control
    back (both directions) is added at T15.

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

    const unused = [...registered].filter((n) => !staticNatives.has(n) && !asked.includes(n)).sort();
    if (unused.length)
        console.log(`  note  registered and not yet called by the page (${unused.length}): ${unused.join(', ')}`);

    console.log(`ui_binding_probe: census ${rowsOk}/19 rows; ${passed} checks passed, ${failed} failed`);
    console.log(failed === 0 ? 'ui_binding_probe: PASS' : 'ui_binding_probe: FAIL');
    process.exit(failed === 0 ? 0 : 1);
}

main().catch((e) => { console.error('ui_binding_probe: error —', e && e.stack ? e.stack : e); process.exit(1); });
