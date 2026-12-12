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

    O-AmbiComp - preset bar probe (Stage 3 T17; factory rows Stage 4 T11 / T12)

    The generic UI stub answers the ten preset functions from a fixed list of
    three names that never changes, so it cannot show that save, load, delete
    and prev / next work. This probe serves the REAL page and puts a preset
    MODEL in front of the stub: js/juce/index.js becomes a thin wrapper that
    re-exports the generic stub and answers the ten preset names itself.

    The model follows modules/persistence/preset-manager/cpp/
    OuariconPresetManager.h as read on 2026-12-11. The page is loaded twice:
    first with NO factory presets (the rows of Stage 3, and the empty list),
    then with the factory names of the page's own ladder (the FACTORY rows).
      - names are sanitised as sanitizePresetName() does: "/", "\" and ":"
        become "_";
      - getPresetList() is the factory and the user presets together, sorted
        case-insensitively by the (English) file name;
      - savePreset() refuses a factory name; deletePreset() refuses a factory
        preset; isFactoryPreset() answers by name;
      - output_gain, bypass and sc_listen are excluded from presets (plan D1):
        a snapshot does not hold them, and a load neither resets nor applies
        them;
      - a factory preset's VALUES in the model are synthetic (a threshold by
        table position): the real table is the harness's G-PRESET-FILE row;
      - getNextPreset() / getPreviousPreset(): the current name's neighbour,
        wrapping; with an empty list, the current name (which then fails to
        load: nothing happens);
      - deletePreset() of the current preset sets the current name "Default";
      - loadPreset() applies the stored values after passing every relay
        but the three excluded ones through its default first, which is what
        a preset load does to the page (the transient no page hook may act
        on);
      - the two dialog functions take the "chosen file" from a queue the
        probe fills; an empty queue is a cancelled dialog.
    It is a model of the C++ side, not the C++ side: what it proves is the
    PAGE (bar, dropdown, delete row, the controls following a load). The
    C++ natives are covered by the static rows at the top and by pluginval.

    Rows:
      STATIC   PluginEditor.cpp saves through savePreset (name) (the form
               with the factory guard), never savePresetToFile(); the ten
               preset names are registered.
      NAMES    the name-set gate: the names in app.js's labelPreset() ladder
               equal the names parsed from Source/FactoryPresets.h; every
               ladder key is a LABELS key whose English face is the file
               name; the fallback branch deletes data-i18n before it writes.
      EMPTY    no presets: the bar reads Default, the list reads "No presets"
               in three languages, no delete row, prev / next move nothing.
      SAVE     Save writes the dialog's name; a name with "/" and ":" is shown
               sanitised in the bar and in the list, as one active row.
      NAV      next / prev walk the sorted list and wrap; every control
               follows (dial angle, readout, toggle face, select index);
               Makeup, Bypass and SC Listen stay as the user set them.
      LOAD     a click on a row loads it and closes the list; Load (file
               dialog) shows the file's name; cancelled dialogs change nothing.
      QUIET    during every load the page writes NO state and calls no native
               function besides the preset ones (no hook acts on a transient).
      DELETE   two clicks; the armed face times out; it fits its button in
               three languages; a language switch while armed keeps the armed
               face; closing the list disarms; after the delete the bar reads
               Default and the controls have not moved.
      LIST     opens on click and on Enter, closes on Escape, on a press on a
               dial (capture-phase pointerdown) and when the settings popover
               opens; the popover closes when the list opens.
      FACTORY  (second load) the list is the factory names in the English
               sort order with data-preset the English file name and the face
               translated in three languages; every face fits the bar and its
               row; no delete row on a factory preset; a row click and prev /
               next send the English name; factory -> user preset -> language
               change leaves the user's name (the data-i18n trap); a save
               onto a factory name changes nothing.

    usage: node tests/ui_preset_probe.js [--root <repo root>]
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
const S = require(path.join(REAL_REPO, 'scripts', 'serve-ui.js'));

const PLUGIN = 'O-AmbiComp';
const pluginRoot = path.join(repoRoot, 'plugins', PLUGIN);
const read = (rel) => fs.readFileSync(path.join(pluginRoot, rel), 'utf8');

const PRESET_NATIVES = ['savePreset', 'savePresetWithDialog', 'loadPreset', 'loadPresetFromFile', 'getPresetList',
                        'getCurrentPreset', 'selectNextPreset', 'selectPreviousPreset', 'deletePreset', 'isFactoryPreset'];

let failed = 0, passed = 0;
function check(ok, desc, detail) {
    if (ok) { passed++; console.log(`  ok    ${desc}`); }
    else    { failed++; console.log(`  FAIL  ${desc}${detail ? ' — ' + detail : ''}`); }
}

// ── static readers ──────────────────────────────────────────────────────────

const stripComments = (t) => t.replace(/\/\*[\s\S]*?\*\//g, '').replace(/\/\/[^\n]*/g, '');

function ladderBody(app) {
    const a = app.indexOf('function labelPreset('), b = app.indexOf('function buildPresetList(');
    return a >= 0 && b > a ? stripComments(app.slice(a, b)) : '';
}

// One entry per literal line of the ladder: { name, key }.
function readLadder(app) {
    return [...ladderBody(app).matchAll(/name === '([^']+)'\)\s*setLabel\(el, '(preset\.\w+)'\)/g)].map((m) => ({ name: m[1], key: m[2] }));
}

function readParamIds() {
    return new Set([...read('Source/AmbiCompParamIds.h').matchAll(/inline constexpr const char\* \w+\s*=\s*"([^"]+)";/g)].map((m) => m[1]));
}

// The quoted preset names of FactoryPresets.h, in table order: comments and
// preprocessor lines removed; a string literal that is a parameter ID is not
// a name. The same rule as tests/ui-stub/gen-overrides.py.
function readFactoryNames(text, paramIds) {
    const code = stripComments(text).split('\n').filter((l) => !l.trimStart().startsWith('#')).join('\n');
    const names = [];
    for (const m of code.matchAll(/"((?:[^"\\]|\\.)*)"/g)) if (!paramIds.has(m[1]) && !names.includes(m[1])) names.push(m[1]);
    return names;
}

// The wrapper served as js/juce/index.js. Runs in the page.
const MODEL_SRC = String.raw`
export * from './index-generic.js';
import * as G from './index-generic.js';

const sanitize = (n) => String(n).replace(/[\/\\:]/g, '_');
const stem = (file) => String(file).replace(/\.json$/i, '');
// Plan D1: not saved, not reset, not applied.
const EXCLUDED = new Set(['output_gain', 'bypass', 'sc_listen']);
const M = {
  factory: new Map(),       // English file name -> snapshot (synthetic values)
  user: new Map(),          // sanitised name -> snapshot
  files: new Map(),         // a file outside the preset folder: name -> snapshot
  current: 'Default',
  lastListIndex: -1,
  dialog: { save: [], load: [] },
  calls: [],                // every native call made by the page: { name, args }
  loads: 0,
};
window.__presetModel = M;
// The probe names the factory presets before the page loads (an init script);
// without it the model has none. Values: a threshold by table position, so a
// load is visible in a dial and a readout.
(window.__probeFactory || []).forEach((name, i) =>
  M.factory.set(name, { sliders: { threshold: -12 - 3 * i }, toggles: {}, combos: {} }));

const proto = (st) => Object.getPrototypeOf(st);
const hostSetScaled = (st, v) => {
  const p = st.properties;
  const t = Math.min(1, Math.max(0, (v - p.start) / (p.end - p.start)));
  proto(st).setNormalisedValue.call(st, Math.pow(t, p.skew));
};
function snapshot() {
  const s = window.__stubStates, out = { sliders: {}, toggles: {}, combos: {} };
  for (const [id, st] of s.sliders) if (!EXCLUDED.has(id)) out.sliders[id] = st.getScaledValue();
  for (const [id, st] of s.toggles) if (!EXCLUDED.has(id)) out.toggles[id] = st.getValue();
  for (const [id, st] of s.combos)  if (!EXCLUDED.has(id)) out.combos[id]  = st.getChoiceIndex();
  return out;
}
// What a preset load does to the relays: every one but the excluded three
// through its DEFAULT, then the stored value where the preset holds one. An
// excluded ID is skipped in both passes, also when a file carries it.
// Host-side writes go through the prototype, so the probe's own-property
// wrappers (page writes) do not count them.
function apply(snap) {
  const s = window.__stubStates, ov = window.__stubOverrides;
  const holds = (group, id) => !EXCLUDED.has(id) && snap[group] && id in snap[group];
  for (const [id, st] of s.sliders) if (!EXCLUDED.has(id)) hostSetScaled(st, ov.sliders[id].def);
  for (const [id, st] of s.toggles) if (!EXCLUDED.has(id)) proto(st).setValue.call(st, !!ov.toggles[id]);
  for (const [id, st] of s.combos)  if (!EXCLUDED.has(id)) proto(st).setChoiceIndex.call(st, ov.combos[id].def);
  for (const [id, st] of s.sliders) if (holds('sliders', id)) hostSetScaled(st, snap.sliders[id]);
  for (const [id, st] of s.toggles) if (holds('toggles', id)) proto(st).setValue.call(st, snap.toggles[id]);
  for (const [id, st] of s.combos)  if (holds('combos', id))  proto(st).setChoiceIndex.call(st, snap.combos[id]);
  M.loads++;
}
const list = () => [...M.factory.keys(), ...[...M.user.keys()].filter((n) => !M.factory.has(n))]
  .sort((a, b) => a.toLowerCase().localeCompare(b.toLowerCase()));
function neighbour(step) {
  const l = list();
  if (l.length === 0) return M.current;
  const i = l.indexOf(M.current);
  if (i >= 0) M.lastListIndex = i;
  else if (M.lastListIndex < 0) return l[0];
  const base = Math.min(l.length - 1, Math.max(0, M.lastListIndex));
  return l[(base + step + l.length) % l.length];
}
function save(name) {
  if (!name) return false;
  const safe = sanitize(name);
  if (M.factory.has(safe)) return false;                    // savePreset refuses a factory name
  M.user.set(safe, snapshot());
  M.current = safe;
  return true;
}
function load(name) {
  if (!name) return false;
  const safe = sanitize(name);
  const snap = M.factory.get(safe) || M.user.get(safe);
  if (!snap) return false;
  apply(snap);
  M.current = safe;
  return true;
}
const FNS = {
  savePreset: (name) => save(name),
  savePresetWithDialog: () => {
    const chosen = M.dialog.save.shift();
    if (chosen === undefined) return { success: false, name: '' };          // cancelled
    const ok = save(stem(chosen));
    return { success: ok, name: M.current };
  },
  loadPreset: (name) => load(name),
  loadPresetFromFile: () => {
    const chosen = M.dialog.load.shift();
    if (chosen === undefined) return { success: false, name: '' };          // cancelled
    const name = stem(chosen);
    const snap = M.files.get(name) || M.user.get(name);
    if (!snap) return { success: false, name: '' };
    apply(snap);
    M.current = name;
    return { success: true, name };
  },
  getPresetList: () => list(),
  getCurrentPreset: () => M.current,
  selectNextPreset: () => neighbour(1),
  selectPreviousPreset: () => neighbour(-1),
  deletePreset: (name) => {
    const safe = sanitize(name || '');
    if (!M.user.has(safe)) return false;
    M.user.delete(safe);
    if (M.current === safe) M.current = 'Default';
    return true;
  },
  isFactoryPreset: (name) => M.factory.has(sanitize(name || '')),
};

export function getNativeFunction(name) {
  if (Object.prototype.hasOwnProperty.call(FNS, name))
    return (...args) => { M.calls.push({ name, args }); return Promise.resolve(FNS[name](...args)); };
  const inner = G.getNativeFunction(name);
  return (...args) => { M.calls.push({ name, args }); return inner(...args); };
}
`;

async function main() {
    console.log(`ui_preset_probe: ${PLUGIN} (${repoRoot === REAL_REPO ? 'repository tree' : repoRoot})`);

    // ── STATIC: the C++ side of the bar ────────────────────────────────────
    console.log('-- PluginEditor.cpp: the ten preset functions, and the save form');
    const editor = read('Source/PluginEditor.cpp').replace(/\/\*[\s\S]*?\*\//g, '').replace(/\/\/[^\n]*/g, '');
    const registered = new Set([...editor.matchAll(/withNativeFunction\s*\(\s*"(\w+)"/g)].map((m) => m[1]));
    const missing = PRESET_NATIVES.filter((n) => !registered.has(n));
    check(missing.length === 0, 'the ten preset native functions are registered', missing.join(', '));
    const dlg = editor.slice(editor.indexOf('"savePresetWithDialog"'), editor.indexOf('"loadPreset"'));
    // WR-05: the folder the user picked is honoured. savePresetToFile() has
    // no factory guard, so it may appear ONCE, as the last arm of the
    // three-way branch: user folder -> savePreset (name); factory folder or
    // a child of it -> refused; anywhere else -> savePresetToFile (file).
    check((editor.match(/savePresetToFile\s*\(/g) || []).length === 1 && /savePresetToFile\s*\(/.test(dlg),
          'the editor calls savePresetToFile() (no factory guard) once, inside savePresetWithDialog');
    check(/if\s*\(\s*dir\s*==\s*pm\.getUserPresetsDirectory\s*\(\)\s*\)\s*success\s*=\s*pm\.savePreset\s*\(\s*name\s*\)\s*;\s*else\s+if\s*\(\s*dir\s*==\s*factoryDir\s*\|\|\s*dir\.isAChildOf\s*\(\s*factoryDir\s*\)\s*\)\s*success\s*=\s*false\s*;\s*else\s+success\s*=\s*pm\.savePresetToFile\s*\(\s*file\s*\)\s*;/.test(dlg)
          && /factoryDir\s*=\s*pm\.getFactoryPresetsDirectory\s*\(\)/.test(dlg) && /dir\s*=\s*file\.getParentDirectory\s*\(\)/.test(dlg),
          'savePresetWithDialog honours the chosen folder: user folder -> savePreset (name); factory folder or a child -> refused; elsewhere -> savePresetToFile (file)');
    check(/getFileNameWithoutExtension\s*\(\)/.test(dlg) && /getCurrentPresetName\s*\(\)/.test(dlg),
          'savePresetWithDialog names the preset by the file stem and answers with getCurrentPresetName() (the sanitised name)');
    check(/userDir\.createDirectory\s*\(\)\s*;[\s\S]*?FileChooser>\s*\(\s*"Save Preset"\s*,\s*userDir/.test(dlg),
          'the user presets folder is created before the Save chooser is built (the first dialog opens in it)');
    const app = read('Source/ui/public/js/app.js');
    check(/import\(\s*['"]\.\.\/modules\/preset-manager\.js['"]\s*\)/.test(app), 'the page loads PresetManager from /modules/preset-manager.js');
    // ── NAMES: the ladder against Source/FactoryPresets.h ───────────────────
    console.log('-- name-set gate: the labelPreset() ladder, Source/FactoryPresets.h and LABELS');
    const ladder = readLadder(app);
    const i18nText = read('Source/ui/public/js/i18n.js');
    const headerPath = path.join(pluginRoot, 'Source', 'FactoryPresets.h');
    const headerNames = fs.existsSync(headerPath) ? readFactoryNames(fs.readFileSync(headerPath, 'utf8'), readParamIds()) : null;
    check(headerNames !== null && headerNames.length >= 8 && headerNames.length <= 10,
          `Source/FactoryPresets.h names 8 to 10 factory presets${headerNames ? ` (${headerNames.length}: ${headerNames.join(', ')})` : ''}`,
          headerNames === null ? 'the file does not exist' : `${headerNames.length} parsed: ${headerNames.join(', ')}`);
    {
        const inLadder = new Set(ladder.map((l) => l.name)), inHeader = new Set(headerNames || []);
        const onlyHeader = [...inHeader].filter((n) => !inLadder.has(n)), onlyLadder = [...inLadder].filter((n) => !inHeader.has(n));
        check(headerNames !== null && ladder.length > 0 && inLadder.size === ladder.length && onlyHeader.length === 0 && onlyLadder.length === 0,
              `the ladder's ${ladder.length} names are the header's names, each once`,
              `in the header only: [${onlyHeader.join(', ')}]; in the ladder only: [${onlyLadder.join(', ')}]`);
        const faces = Object.fromEntries([...i18nText.matchAll(/'(preset\.\w+)':\s*\{\s*en:\s*\{\s*t:\s*'([^']*)'\s*\}/g)].map((m) => [m[1], m[2]]));
        const badFace = ladder.filter((l) => faces[l.key] !== l.name).map((l) => `${l.key} "${faces[l.key]}" for "${l.name}"`);
        const orphan = Object.keys(faces).filter((k) => !ladder.some((l) => l.key === k));
        check(ladder.length > 0 && new Set(ladder.map((l) => l.key)).size === ladder.length && badFace.length === 0 && orphan.length === 0,
              'every ladder key is a LABELS key whose English face is the file name, each key once, and LABELS has no other preset.* key',
              `${badFace.join('; ')} orphan [${orphan.join(', ')}]`);
        const fn = ladderBody(app);
        const del = fn.indexOf('delete el.dataset.i18n;'), write = fn.indexOf('el.textContent = name;');
        check(del >= 0 && write > del && fn.lastIndexOf('setLabel(') < del,
              'the fallback branch deletes data-i18n BEFORE it writes the plain name');
        check(/set textContent\s*\(\s*name\s*\)\s*\{\s*labelPreset\s*\(\s*presetNameEl\s*,\s*name\s*\)\s*;?\s*\}/.test(app) && /displayElement:\s*presetNameFace\b/.test(app)
              && /labelPreset\s*\(\s*item\s*,\s*name\s*\)\s*;\s*item\.dataset\.preset\s*=\s*name\s*;/.test(app),
              'the bar is written through the displayElement adapter and every list row through labelPreset (); data-preset is the file name');
    }

    const moduleYaml = fs.readFileSync(path.join(REAL_REPO, 'modules', 'persistence', 'preset-manager', 'module.yaml'), 'utf8');
    const ver = (moduleYaml.match(/^version:\s*["']?([\d.]+)/m) || [])[1];
    console.log(`  note  preset-manager module version at this checkout: ${ver || 'unreadable'}`);

    const pw = S.resolvePlaywright();
    if (!pw) {
        console.log('  SKIP: playwright not resolvable (npx playwright install chromium). NOTHING below was verified.');
        process.exit(77);
    }

    const built = S.buildRoot(PLUGIN, { repoRoot });
    const juceDir = path.join(built.root, 'js', 'juce');
    fs.renameSync(path.join(juceDir, 'index.js'), path.join(juceDir, 'index-generic.js'));
    fs.writeFileSync(path.join(juceDir, 'index.js'), MODEL_SRC);

    const srv = await S.serve(built.root);
    const browser = await pw.chromium.launch();
    try {
        // `page` is reassigned for the second load (the FACTORY rows); every
        // helper below reads it at call time.
        const pageErrors = [];
        const openPage = async (factoryNames) => {
            const ctx = await browser.newContext({ viewport: { width: 900, height: 560 } });
            await ctx.addInitScript((names) => { window.__probeFactory = names; }, factoryNames);
            const pg = await ctx.newPage();
            pg.on('pageerror', (e) => pageErrors.push(String(e && e.message ? e.message : e)));
            pg.on('console', (m) => { if (m.type() === 'error') pageErrors.push('console: ' + m.text()); });
            await pg.goto(`http://127.0.0.1:${srv.port}/index.html`, { waitUntil: 'load', timeout: 20000 });
            await pg.waitForTimeout(700);
            // Page writes: own-property wrappers on every state. The model
            // writes through the prototype and is not counted.
            await pg.evaluate(() => {
                const W = window.__pageWrites = [];
                const s = window.__stubStates;
                const wrap = (st, id, fn) => { const p = Object.getPrototypeOf(st)[fn]; st[fn] = function (...a) { W.push(id + '.' + fn); return p.apply(this, a); }; };
                for (const [id, st] of s.sliders) ['setNormalisedValue', 'sliderDragStarted', 'sliderDragEnded'].forEach((fn) => wrap(st, id, fn));
                for (const [id, st] of s.toggles) wrap(st, id, 'setValue');
                for (const [id, st] of s.combos)  wrap(st, id, 'setChoiceIndex');
            });
            return pg;
        };
        let page = await openPage([]);

        const bar = () => page.evaluate(() => {
            const dd = document.getElementById('preset-dropdown');
            const footer = document.getElementById('preset-footer');
            const del = document.getElementById('preset-delete');
            return {
                name: document.getElementById('preset-name').textContent,
                nameKey: document.getElementById('preset-name').dataset.i18n || null,
                open: dd.classList.contains('open'),
                expanded: document.getElementById('preset-name').getAttribute('aria-expanded'),
                items: [...dd.querySelectorAll('.preset-dropdown-item')].map((i) => ({ text: i.textContent, active: i.classList.contains('active'), key: i.dataset.i18n || null, preset: i.dataset.preset || null })),
                header: (dd.querySelector('.preset-dropdown-header') || {}).textContent || null,
                footerShown: !footer.hidden && dd.classList.contains('open') && footer.getBoundingClientRect().height > 0,
                footerHidden: footer.hidden,
                delText: del.textContent, delArmed: del.dataset.armed, delKey: del.dataset.i18n,
                model: { current: window.__presetModel.current, list: [...window.__presetModel.user.keys()], loads: window.__presetModel.loads },
            };
        });
        const controls = () => page.evaluate(() => {
            const s = window.__stubStates, out = {};
            for (const [id, st] of s.sliders) {
                const num = document.getElementById(id + '-num'), off = document.getElementById(id + '-off');
                out[id] = {
                    scaled: st.getScaledValue(),
                    rot: parseFloat(document.querySelector('#' + id + '-knob .knob-visual').style.getPropertyValue('--fd-rot')),
                    wantRot: -135 + 270 * st.getNormalisedValue(),
                    text: num ? (off.hidden ? num.textContent : off.textContent) : document.getElementById(id + '-value').textContent,
                };
            }
            for (const [id, st] of s.toggles) {
                const el = document.getElementById(id + '-toggle');
                out[id] = { value: st.getValue(), pressed: el.getAttribute('aria-pressed'), active: el.classList.contains('active') };
            }
            for (const [id, st] of s.combos) out[id] = { index: st.getChoiceIndex(), shown: document.getElementById(id + '-select').selectedIndex };
            out.__limDimmed = document.getElementById('sec-lim').classList.contains('dimmed');
            return out;
        });
        const setStates = (v) => page.evaluate((v) => {
            const s = window.__stubStates;
            const P = (st) => Object.getPrototypeOf(st);
            for (const [id, x] of Object.entries(v.sliders || {})) {
                const st = s.sliders.get(id), p = st.properties;
                P(st).setNormalisedValue.call(st, Math.pow((x - p.start) / (p.end - p.start), p.skew));
            }
            for (const [id, x] of Object.entries(v.toggles || {})) { const st = s.toggles.get(id); P(st).setValue.call(st, x); }
            for (const [id, x] of Object.entries(v.combos || {}))  { const st = s.combos.get(id);  P(st).setChoiceIndex.call(st, x); }
        }, v);
        const queue = (kind, name) => page.evaluate(([kind, name]) => window.__presetModel.dialog[kind].push(name), [kind, name]);
        const settle = () => page.waitForTimeout(250);
        const resetWatch = () => page.evaluate(() => { window.__pageWrites.length = 0; window.__presetModel.calls.length = 0; });
        const watch = () => page.evaluate((allowed) => ({
            writes: window.__pageWrites.slice(),
            natives: window.__presetModel.calls.map((c) => c.name).filter((n) => !allowed.includes(n)),
            calls: window.__presetModel.calls.map((c) => c.name),
        }), PRESET_NATIVES);
        const follows = (c, want) => {
            const bad = [];
            for (const [id, x] of Object.entries(want.sliders || {})) {
                if (Math.abs(c[id].scaled - x) > 1e-3) bad.push(`${id} state ${c[id].scaled}, want ${x}`);
                if (Math.abs(c[id].rot - c[id].wantRot) > 0.01) bad.push(`${id} dial ${c[id].rot} deg, state says ${c[id].wantRot}`);
            }
            for (const [id, x] of Object.entries(want.text || {})) if (c[id].text !== x) bad.push(`${id} readout "${c[id].text}", want "${x}"`);
            for (const [id, x] of Object.entries(want.toggles || {}))
                if (c[id].value !== x || c[id].pressed !== String(x) || c[id].active !== x) bad.push(`${id} ${JSON.stringify(c[id])}, want ${x}`);
            for (const [id, x] of Object.entries(want.combos || {})) if (c[id].index !== x || c[id].shown !== x) bad.push(`${id} ${JSON.stringify(c[id])}, want ${x}`);
            if ('limiter_enabled' in (want.toggles || {}) && c.__limDimmed !== !want.toggles.limiter_enabled) bad.push(`Limiter section dimmed = ${c.__limDimmed}`);
            return bad;
        };

        // Two settings that differ from the defaults and from each other in
        // every control kind a preset holds. Neither is a factory preset.
        const A = { sliders: { threshold: -30, ratio: 6, sc_hpf: 150, ceiling: -3 }, toggles: { auto_gain: true, limiter_enabled: false }, combos: { detector_order: 3, detector_mode: 1 },
                    text: { threshold: '-30.0 dB', ratio: '6.0:1', sc_hpf: '150 Hz', ceiling: '-3.0 dB' } };
        const B = { sliders: { threshold: -12, ratio: 2, sc_hpf: 0, ceiling: -0.5 }, toggles: { auto_gain: false, limiter_enabled: true }, combos: { detector_order: 0, detector_mode: 0 },
                    text: { threshold: '-12.0 dB', ratio: '2.0:1', sc_hpf: 'Off', ceiling: '-0.5 dB' } };
        // The three a preset does not hold (plan D1), set by the user to
        // values that are not their defaults: every load must leave them.
        const HELD = { sliders: { output_gain: 6 }, toggles: { bypass: true, sc_listen: true }, text: { output_gain: '+6.0 dB' } };
        const withHeld = (w) => ({ sliders: { ...w.sliders, ...HELD.sliders }, toggles: { ...w.toggles, ...HELD.toggles }, combos: { ...w.combos }, text: { ...w.text, ...HELD.text } });
        const NAME_A_TYPED = 'Drums / Room: A.json', NAME_A = 'Drums _ Room_ A';
        const NAME_B = 'bus glue';

        // ── EMPTY ───────────────────────────────────────────────────────────
        console.log('-- empty list (no factory presets, nothing saved)');
        let b = await bar();
        check(b.name === 'Default' && b.model.list.length === 0 && !b.open, 'the bar reads "Default"; the list is closed', JSON.stringify(b));
        await page.click('#preset-name');
        const emptyFaces = {};
        for (const lang of ['en', 'fr', 'zh-Hans']) {
            await page.evaluate((l) => window.__setLanguage(l), lang);
            const e = await bar();
            emptyFaces[lang] = e.items.map((i) => i.text).join('|') + (e.items.length === 1 && e.items[0].key === 'label.noPresets' ? '' : ' (WRONG SHAPE)');
        }
        await page.evaluate(() => window.__setLanguage('en'));
        b = await bar();
        check(b.open && b.expanded === 'true' && emptyFaces.en === 'No presets' && emptyFaces.fr === 'Aucun préréglage' && emptyFaces['zh-Hans'] === '无预设' && !b.footerShown && b.header === null,
              `the open list reads "${emptyFaces.en}" / "${emptyFaces.fr}" / "${emptyFaces['zh-Hans']}", with no heading and no delete row`, JSON.stringify(b));
        await page.keyboard.press('Escape');
        const before = await controls();
        await resetWatch();
        await page.click('#preset-next'); await settle();
        await page.click('#preset-prev'); await settle();
        b = await bar();
        const w0 = await watch();
        check(b.name === 'Default' && b.model.loads === 0 && JSON.stringify(await controls()) === JSON.stringify(before) && w0.writes.length === 0,
              'prev / next on an empty list change nothing (no load, no control moved)', `${JSON.stringify(b.model)} writes ${w0.writes.join(',')}`);

        // ── SAVE ────────────────────────────────────────────────────────────
        console.log('-- save (file dialog), and the sanitised name');
        await resetWatch();
        await page.click('#preset-save'); await settle();                 // dialog cancelled: nothing queued
        b = await bar();
        check(b.name === 'Default' && b.model.list.length === 0, 'a cancelled save dialog changes nothing', JSON.stringify(b.model));

        await setStates(A);
        await queue('save', NAME_A_TYPED);
        await page.click('#preset-save'); await settle();
        b = await bar();
        check(b.name === NAME_A && b.model.current === NAME_A && b.model.list.join('|') === NAME_A,
              `saved as "${NAME_A_TYPED.replace('.json', '')}": the bar shows the sanitised name "${NAME_A}"`, JSON.stringify(b));
        await page.click('#preset-name');
        b = await bar();
        check(b.items.length === 1 && b.items[0].text === NAME_A && b.items[0].active && b.header === 'Presets' && b.footerShown && b.delText === 'Delete',
              'the list shows it as ONE row, active, under the "Presets" heading, with the delete row', JSON.stringify(b));
        check(!/[\/\\:]/.test(b.name) && b.items.every((i) => i.text === i.preset),
              'no "/", "\\" or ":" reaches the bar or a row; a row\'s text is the name it loads');
        await page.keyboard.press('Escape');

        await setStates(B);
        await queue('save', NAME_B + '.json');
        await page.click('#preset-save'); await settle();
        b = await bar();
        await page.click('#preset-name');
        const two = await bar();
        check(b.name === NAME_B && two.items.map((i) => i.text).join('|') === `${NAME_B}|${NAME_A}` && two.items[0].active && !two.items[1].active,
              `a second save: the list is sorted without regard to case ("${NAME_B}", "${NAME_A}") and the new one is active`, JSON.stringify(two.items));
        await page.keyboard.press('Escape');

        // ── NAV + QUIET ─────────────────────────────────────────────────────
        console.log('-- next / prev: the controls follow, Makeup / Bypass / SC Listen stay, and the page writes nothing during a load');
        await setStates(HELD);
        const quiet = [];
        const step = async (sel, wantName, want, label) => {
            await resetWatch();
            await page.click(sel); await page.waitForTimeout(450);
            const s = await bar(), c = await controls(), w = await watch();
            const bad = follows(c, withHeld(want));
            if (s.name !== wantName) bad.push(`bar "${s.name}", want "${wantName}"`);
            if (w.writes.length) quiet.push(`${label}: page wrote ${w.writes.join(', ')}`);
            if (w.natives.length) quiet.push(`${label}: page called ${w.natives.join(', ')}`);
            check(bad.length === 0, `${label}: "${wantName}" loaded; dials, readouts, toggles and selects follow; Makeup +6.0 dB, Bypass and SC Listen stay on`, bad.join('; '));
        };
        await step('#preset-next', NAME_A, A, 'next');
        await step('#preset-next', NAME_B, B, 'next (wraps)');
        await step('#preset-prev', NAME_A, A, 'prev (wraps)');
        await step('#preset-prev', NAME_B, B, 'prev');

        // ── LOAD from the list, and from a file ─────────────────────────────
        console.log('-- load: a row of the list, and the file dialog');
        await page.click('#preset-name');
        await resetWatch();
        await page.click(`.preset-dropdown-item[data-preset="${NAME_A}"]`); await page.waitForTimeout(450);
        {
            const s = await bar(), c = await controls(), w = await watch();
            const bad = follows(c, withHeld(A));
            if (w.writes.length) quiet.push(`row click: page wrote ${w.writes.join(', ')}`);
            if (w.natives.length) quiet.push(`row click: page called ${w.natives.join(', ')}`);
            check(bad.length === 0 && s.name === NAME_A && !s.open, `a click on the "${NAME_A}" row loads it and closes the list`, bad.join('; ') + ` open=${s.open}`);
        }
        await page.click('#preset-name');
        b = await bar();
        check(b.items.find((i) => i.preset === NAME_A).active && !b.items.find((i) => i.preset === NAME_B).active, 'the active row follows the loaded preset');
        await page.keyboard.press('Escape');

        await page.evaluate((snap) => window.__presetModel.files.set('From a file', snap), {
            sliders: Object.fromEntries(Object.entries(await controls()).filter(([, v]) => v !== null && typeof v === 'object' && 'scaled' in v).map(([k, v]) => [k, k === 'threshold' ? -45 : v.scaled])),
            toggles: { auto_gain: false, sc_listen: false, limiter_enabled: true, bypass: false },
            combos: { detector_source: 1, detector_mode: 0, detector_order: 0 },
        });
        await resetWatch();
        await page.click('#preset-load'); await settle();                 // cancelled
        b = await bar();
        check(b.name === NAME_A, 'a cancelled load dialog changes nothing', b.name);
        await queue('load', 'From a file.json');
        await resetWatch();
        await page.click('#preset-load'); await page.waitForTimeout(450);
        {
            const s = await bar(), c = await controls(), w = await watch();
            if (w.writes.length) quiet.push(`file load: page wrote ${w.writes.join(', ')}`);
            await page.click('#preset-name');
            const o = await bar();
            const held = follows(c, HELD);
            check(s.name === 'From a file' && c.threshold.text === '-45.0 dB' && c.detector_source.shown === 1 && c.limiter_enabled.value === true && !c.__limDimmed
                  && !o.footerShown && o.items.every((i) => !i.active) && held.length === 0,
                  'Load (file dialog): the bar shows the file\'s name, the controls follow, no row is active and there is no delete row (it is not in the list); the file\'s Bypass and SC Listen (off) are not applied',
                  `${s.name} / ${c.threshold.text} / footer ${o.footerShown} / ${held.join('; ')}`);
            await page.keyboard.press('Escape');
        }
        check(quiet.length === 0, 'during every load the page wrote no state and called no native function besides the preset ones', quiet.join(' | '));

        // ── DELETE ──────────────────────────────────────────────────────────
        console.log('-- delete: two clicks, the armed face, and what it leaves alone');
        await page.click('#preset-next'); await page.waitForTimeout(450);  // from an out-of-list name: the list's first entry
        b = await bar();
        check(b.name === NAME_B, `next from a preset that is not in the list goes to the first entry ("${NAME_B}")`, b.name);
        await page.click('#preset-name');
        const fit = {};
        for (const lang of ['en', 'fr', 'zh-Hans']) {
            await page.evaluate((l) => window.__setLanguage(l), lang);
            fit[lang] = await page.evaluate(() => {
                const btn = document.getElementById('preset-delete');
                const measure = () => { const r = document.createRange(); r.selectNodeContents(btn); return r.getBoundingClientRect().width; };
                const cs = getComputedStyle(btn);
                const box = btn.clientWidth - parseFloat(cs.paddingLeft) - parseFloat(cs.paddingRight);
                const idle = { text: btn.textContent, w: measure() };
                btn.click();                                              // arm
                const armed = { text: btn.textContent, w: measure(), state: btn.dataset.armed };
                return { box, idle, armed, rect: btn.getBoundingClientRect().width };
            });
            // disarm by closing and reopening the list
            await page.keyboard.press('Escape');
            const closed = await bar();
            fit[lang].disarmedOnClose = closed.delArmed === '0' && closed.delKey === 'label.delete';
            await page.click('#preset-name');
        }
        await page.evaluate(() => window.__setLanguage('en'));
        const fitOk = Object.values(fit).every((f) => f.idle.w <= f.box + 0.5 && f.armed.w <= f.box + 0.5 && f.armed.state === '1' && f.disarmedOnClose);
        check(fitOk && fit.en.idle.text === 'Delete' && fit.en.armed.text === 'Confirm?' && fit.fr.armed.text === 'Confirmer ?' && fit['zh-Hans'].armed.text === '确认？',
              'both faces of the delete button fit its box in three languages, and closing the list disarms it: '
              + Object.entries(fit).map(([l, f]) => `${l} "${f.idle.text}" ${f.idle.w.toFixed(1)} / "${f.armed.text}" ${f.armed.w.toFixed(1)} of ${f.box.toFixed(1)} px`).join('; '));
        b = await bar();
        check(b.model.list.length === 2 && b.name === NAME_B, 'arming and closing deleted nothing', JSON.stringify(b.model));

        // Armed, then a language switch: the armed face is re-rendered from its key.
        await page.click('#preset-delete');
        await page.evaluate(() => window.__setLanguage('fr'));
        const armedFr = await bar();
        await page.evaluate(() => window.__setLanguage('en'));
        check(armedFr.delArmed === '1' && armedFr.delText === 'Confirmer ?', 'a language switch while armed keeps the armed face, in the new language', `${armedFr.delArmed} "${armedFr.delText}"`);
        // The armed state times out.
        await page.waitForTimeout(3300);
        b = await bar();
        check(b.delArmed === '0' && b.delText === 'Delete' && b.model.list.length === 2, 'the armed state times out after 3 s and nothing is deleted', `${b.delArmed} "${b.delText}"`);

        const beforeDelete = await controls();
        await resetWatch();
        await page.click('#preset-delete');
        await page.click('#preset-delete'); await settle();
        b = await bar();
        const wd = await watch();
        check(b.model.list.join('|') === NAME_A && b.name === 'Default' && b.items.map((i) => i.text).join('|') === NAME_A && !b.footerShown && b.items.every((i) => !i.active)
              && wd.calls.includes('deletePreset') && JSON.stringify(await controls()) === JSON.stringify(beforeDelete) && wd.writes.length === 0,
              `two clicks delete "${NAME_B}": the list drops it, the bar reads "Default", the delete row goes, and no control moved`,
              `${JSON.stringify(b.model)} bar "${b.name}" footer ${b.footerShown} calls ${wd.calls.join(',')}`);
        const delArg = await page.evaluate(() => (window.__presetModel.calls.find((c) => c.name === 'deletePreset') || { args: [] }).args[0]);
        check(delArg === NAME_B, 'deletePreset was called with the current preset\'s name', String(delArg));
        await page.keyboard.press('Escape');

        // ── LIST mechanics ──────────────────────────────────────────────────
        console.log('-- the list: open, close, and the settings popover');
        await page.focus('#preset-name');
        await page.keyboard.press('Enter');
        b = await bar();
        const openedByKey = b.open;
        await page.keyboard.press('Escape');
        b = await bar();
        const focusBack = await page.evaluate(() => document.activeElement && document.activeElement.id);
        check(openedByKey && !b.open && b.expanded === 'false' && focusBack === 'preset-name', 'Enter on the name opens the list; Escape closes it and returns focus to the name');

        await page.click('#preset-name');
        const kb = await (await page.$('#ratio-knob .knob-visual')).boundingBox();
        const ratioBefore = (await controls()).ratio.scaled;
        await page.mouse.move(kb.x + kb.width / 2, kb.y + kb.height / 2);
        await page.mouse.down();
        const during = await bar();
        await page.mouse.up();
        check(!during.open && Math.abs((await controls()).ratio.scaled - ratioBefore) < 1e-9,
              'a press on a dial closes the list (capture-phase pointerdown; the dial prevents the default) and does not move the dial');

        await page.click('#preset-name');
        await page.click('#gear-btn');
        const s1 = await page.evaluate(() => ({ list: document.getElementById('preset-dropdown').classList.contains('open'), pop: !document.getElementById('settings-popover').hidden }));
        await page.click('#preset-name');
        const s2 = await page.evaluate(() => ({ list: document.getElementById('preset-dropdown').classList.contains('open'), pop: !document.getElementById('settings-popover').hidden }));
        check(!s1.list && s1.pop && s2.list && !s2.pop, 'the list and the settings popover are never open together', `${JSON.stringify(s1)} ${JSON.stringify(s2)}`);
        await page.keyboard.press('Escape');

        // The dropdown stays inside the frame.
        await page.click('#preset-name');
        const ddRect = await page.$eval('#preset-dropdown', (el) => { const r = el.getBoundingClientRect(); return { l: r.left, r: r.right, t: r.top, b: r.bottom }; });
        check(ddRect.l >= 0 && ddRect.r <= 900 && ddRect.t >= 0 && ddRect.b <= 560, `the open list lies inside the 900 x 560 frame (x ${ddRect.l.toFixed(0)}...${ddRect.r.toFixed(0)}, y ${ddRect.t.toFixed(0)}...${ddRect.b.toFixed(0)})`);
        await page.keyboard.press('Escape');

        // ── FACTORY: the second load, with the ladder's names as factory presets ──
        console.log('-- factory presets: translated faces over English file names');
        await page.context().close();
        const NAMES = ladder.map((l) => l.name);
        const KEY = Object.fromEntries(ladder.map((l) => [l.name, l.key]));
        const SORTED = NAMES.slice().sort((x, y) => x.toLowerCase().localeCompare(y.toLowerCase()));
        const THRESHOLD = Object.fromEntries(NAMES.map((n, i) => [n, -12 - 3 * i]));     // the model's synthetic value
        page = await openPage(NAMES);
        // The faces, read from the table the page serves.
        const FACE = await page.evaluate(async (keys) => {
            const m = await import('/js/i18n.js');
            return Object.fromEntries(keys.map((k) => [k, m.LABELS[k] ? { en: m.LABELS[k].en.t, fr: m.LABELS[k].fr.t, 'zh-Hans': m.LABELS[k]['zh-Hans'].t } : {}]));
        }, Object.values(KEY));
        const face = (name, lang) => FACE[KEY[name]][lang];
        const LANGS = ['en', 'fr', 'zh-Hans'];
        const setLang = (l) => page.evaluate((l) => window.__setLanguage(l), l);
        const lastCall = (fn) => page.evaluate((fn) => { const c = window.__presetModel.calls.filter((c) => c.name === fn); return c.length ? c[c.length - 1].args[0] : null; }, fn);

        b = await bar();
        check(NAMES.length >= 8 && b.name === 'Default' && b.nameKey === 'preset.default' && b.model.current === 'Default',
              'nothing loaded: the bar reads "Default" through its key (preset.default)', JSON.stringify({ name: b.name, key: b.nameKey }));
        await page.click('#preset-name');
        b = await bar();
        check(b.items.map((i) => i.preset).join('|') === SORTED.join('|') && b.items.every((i) => i.text === i.preset && i.key === KEY[i.preset])
              && b.items.filter((i) => i.active).map((i) => i.preset).join('|') === 'Default' && b.header === 'Presets',
              `the list is the ${NAMES.length} factory presets in the English sort order (${SORTED.join(', ')}); in English a face is its file name; "Default" is the active row`,
              JSON.stringify(b.items));
        check(b.footerHidden && !b.footerShown, 'no delete row under a factory preset ("Default")', `hidden=${b.footerHidden}`);

        const faces = {};
        for (const lang of LANGS) {
            await setLang(lang);
            const l = await bar();
            const bad = [];
            if (l.items.map((i) => i.preset).join('|') !== SORTED.join('|')) bad.push(`data-preset order ${l.items.map((i) => i.preset).join('|')}`);
            for (const i of l.items) if (i.text !== face(i.preset, lang)) bad.push(`row ${i.preset}: "${i.text}", want "${face(i.preset, lang)}"`);
            if (l.name !== face('Default', lang)) bad.push(`bar "${l.name}"`);
            if (lang !== 'en' && l.items.some((i) => i.text === i.preset)) bad.push('a face equals its English file name');
            faces[lang] = bad;
        }
        check(LANGS.every((l) => faces[l].length === 0),
              `in French and Chinese every row and the bar show the translated face (bar: "${face('Default', 'fr')}" / "${face('Default', 'zh-Hans')}"); data-preset and the row order stay English`,
              LANGS.map((l) => faces[l].join('; ')).filter(Boolean).join(' | '));
        await page.keyboard.press('Escape');

        // Every factory preset, in every language: loaded by a click on its
        // row, measured in the bar and in the open list.
        const fitBad = [], sendBad = [], delBad = [], quietF = [], scrollBad = [];
        const widest = { bar: { w: 0 }, row: { w: 0 } };
        let barBox = 0;
        for (const lang of LANGS) {
            await setLang(lang);
            for (const name of SORTED) {
                await page.click('#preset-name');
                await resetWatch();
                await page.click(`.preset-dropdown-item[data-preset="${name}"]`); await page.waitForTimeout(350);
                const s = await bar(), w = await watch(), sent = await lastCall('loadPreset'), c = await controls();
                if (sent !== name || s.model.current !== name) sendBad.push(`${lang} ${name}: loadPreset ("${sent}"), current "${s.model.current}"`);
                if (s.name !== face(name, lang) || s.nameKey !== KEY[name] || s.open) sendBad.push(`${lang} ${name}: bar "${s.name}" key ${s.nameKey} open ${s.open}`);
                if (Math.abs(c.threshold.scaled - THRESHOLD[name]) > 1e-3) sendBad.push(`${lang} ${name}: threshold ${c.threshold.scaled}, want ${THRESHOLD[name]}`);
                if (w.writes.length) quietF.push(`${lang} ${name}: page wrote ${w.writes.join(', ')}`);
                if (w.natives.length) quietF.push(`${lang} ${name}: page called ${w.natives.join(', ')}`);
                await page.click('#preset-name');
                const m = await page.evaluate(() => {
                    const width = (el) => { const r = document.createRange(); r.selectNodeContents(el); return r.getBoundingClientRect().width; };
                    const inner = (el) => { const cs = getComputedStyle(el); return el.clientWidth - parseFloat(cs.paddingLeft) - parseFloat(cs.paddingRight); };
                    const el = document.getElementById('preset-name'), dd = document.getElementById('preset-dropdown').getBoundingClientRect();
                    const listEl = document.getElementById('preset-list');
                    return {
                        bar: { w: width(el), box: inner(el), scroll: el.scrollWidth, client: el.clientWidth, nowrap: getComputedStyle(el).whiteSpace === 'nowrap' },
                        rows: [...document.querySelectorAll('.preset-dropdown-item')].map((i) => ({ preset: i.dataset.preset, w: width(i), box: inner(i), active: i.classList.contains('active'),
                                                                                                 nowrap: getComputedStyle(i).whiteSpace === 'nowrap', scroll: i.scrollWidth, client: i.clientWidth })),
                        dd: { l: dd.left, r: dd.right, t: dd.top, b: dd.bottom }, listScroll: listEl.scrollHeight - listEl.clientHeight,
                        footerHidden: document.getElementById('preset-footer').hidden,
                    };
                });
                barBox = m.bar.box;
                if (!m.bar.nowrap || m.bar.w > m.bar.box + 0.5 || m.bar.scroll > m.bar.client) fitBad.push(`${lang} bar "${s.name}" ${m.bar.w.toFixed(1)} of ${m.bar.box.toFixed(1)} px`);
                if (m.bar.w > widest.bar.w) widest.bar = { w: m.bar.w, text: s.name, lang };
                for (const r of m.rows) {
                    if (!r.nowrap || r.w > r.box + 0.5 || r.scroll > r.client) fitBad.push(`${lang} row ${r.preset}${r.active ? ' (active)' : ''} ${r.w.toFixed(1)} of ${r.box.toFixed(1)} px`);
                    if (r.w > widest.row.w) widest.row = { w: r.w, box: r.box, text: face(r.preset, lang), lang, active: r.active };
                }
                if (m.dd.l < 0 || m.dd.r > 900 || m.dd.t < 0 || m.dd.b > 560) fitBad.push(`${lang} ${name}: the list leaves the frame (${JSON.stringify(m.dd)})`);
                if (m.rows.filter((r) => r.active).map((r) => r.preset).join('|') !== name) fitBad.push(`${lang} ${name}: active row ${m.rows.filter((r) => r.active).map((r) => r.preset).join('|')}`);
                if (!m.footerHidden) delBad.push(`${lang} ${name}`);
                if (m.listScroll > 0) scrollBad.push(`${lang} ${name}: ${m.listScroll} px`);
                await page.keyboard.press('Escape');
            }
        }
        check(sendBad.length === 0, `a click on a factory row sends the English file name to loadPreset, shows the translated face in the bar and closes the list (${SORTED.length} presets x ${LANGS.length} languages)`, sendBad.join(' | '));
        check(fitBad.length === 0 && widest.bar.w > 0,
              `every factory face fits the bar and its row, the loaded one in bold, in three languages; widest in the bar "${widest.bar.text}" (${widest.bar.lang}) ${widest.bar.w.toFixed(1)} of ${barBox.toFixed(1)} px; widest row "${widest.row.text}" (${widest.row.lang}) ${widest.row.w.toFixed(1)} of ${(widest.row.box || 0).toFixed(1)} px`,
              fitBad.join(' | '));
        check(delBad.length === 0, 'no delete row under any factory preset, in any language', delBad.join(', '));
        // A row is 19 px in every language (line-height 11 px in index.html): a
        // Chinese row at the font's own line height is 22 px and nine pass 200 px.
        check(scrollBad.length === 0, `the open list shows the ${SORTED.length} factory presets without scrolling, in three languages`, scrollBad.join(' | '));

        // prev / next: the English sort order, in French.
        await setLang('fr');
        await setStates(HELD);
        const walk = async (sel, stepBy) => {
            const bad = [];
            let at = SORTED.indexOf((await bar()).model.current);
            for (let k = 0; k < SORTED.length; k++) {
                at = (at + stepBy + SORTED.length) % SORTED.length;
                const name = SORTED[at];
                await resetWatch();
                await page.click(sel); await page.waitForTimeout(350);
                const s = await bar(), c = await controls(), w = await watch(), sent = await lastCall('loadPreset');
                if (s.model.current !== name || sent !== name) bad.push(`step ${k + 1}: "${s.model.current}" (sent "${sent}"), want "${name}"`);
                if (s.name !== face(name, 'fr')) bad.push(`step ${k + 1}: bar "${s.name}", want "${face(name, 'fr')}"`);
                if (!s.footerHidden) bad.push(`step ${k + 1}: delete row not hidden`);
                bad.push(...follows(c, { sliders: { threshold: THRESHOLD[name], ...HELD.sliders }, toggles: HELD.toggles, text: HELD.text }));
                if (w.writes.length) quietF.push(`${sel} ${name}: page wrote ${w.writes.join(', ')}`);
                if (w.natives.length) quietF.push(`${sel} ${name}: page called ${w.natives.join(', ')}`);
            }
            return bad;
        };
        const fwd = await walk('#preset-next', 1);
        check(fwd.length === 0, `next, ${SORTED.length} times in French: the English sort order, wrapping; the bar shows each French face, the controls follow, Makeup / Bypass / SC Listen stay`, fwd.join(' | '));
        const back = await walk('#preset-prev', -1);
        check(back.length === 0, `prev, ${SORTED.length} times in French: the same order backwards, wrapping`, back.join(' | '));
        check(quietF.length === 0, 'during every factory load the page wrote no state and called no native function besides the preset ones', quietF.join(' | '));

        // The data-i18n trap: factory -> user preset -> language change.
        console.log('-- factory -> user preset -> language change (the data-i18n trap)');
        await setLang('en');
        await page.click('#preset-name');
        await page.click('.preset-dropdown-item[data-preset="Field Gentle"]'); await page.waitForTimeout(350);
        const USER = 'My Field';
        await queue('save', USER + '.json');
        await page.click('#preset-save'); await settle();
        b = await bar();
        check(b.name === USER && b.nameKey === null && b.model.current === USER,
              `after the factory preset "Field Gentle", a save as "${USER}": the bar shows the user's name and carries no key`, JSON.stringify({ name: b.name, key: b.nameKey }));
        const kept = {};
        await page.click('#preset-name');
        for (const lang of ['fr', 'zh-Hans', 'en']) {
            await setLang(lang);
            const l = await bar();
            const row = l.items.find((i) => i.preset === USER) || {};
            kept[lang] = { bar: l.name, row: row.text, rowKey: row.key, active: row.active, footer: l.footerShown,
                           factoryOk: l.items.filter((i) => i.preset !== USER).every((i) => i.text === face(i.preset, lang)),
                           order: l.items.map((i) => i.preset).join('|') };
        }
        const wantOrder = [...SORTED, USER].sort((x, y) => x.toLowerCase().localeCompare(y.toLowerCase())).join('|');
        check(Object.values(kept).every((k) => k.bar === USER),
              `a language change leaves the user's name in the bar ("${kept.fr.bar}" in French, "${kept['zh-Hans'].bar}" in Chinese)`, JSON.stringify(kept));
        check(Object.values(kept).every((k) => k.row === USER && k.rowKey === null && k.active && k.footer && k.factoryOk && k.order === wantOrder),
              'its row keeps the plain name beside the translated factory rows, sorted with them by the English names, active, with the delete row', JSON.stringify(kept));
        await page.keyboard.press('Escape');

        // Back to a factory preset: the key returns and follows the language.
        await setLang('fr');
        await page.click('#preset-next'); await page.waitForTimeout(350);
        b = await bar();
        const afterUser = SORTED.concat(USER).sort((x, y) => x.toLowerCase().localeCompare(y.toLowerCase()));
        const nextName = afterUser[(afterUser.indexOf(USER) + 1) % afterUser.length];
        await setLang('zh-Hans');
        const zh = await bar();
        await setLang('en');
        check(b.model.current === nextName && b.name === face(nextName, 'fr') && b.nameKey === KEY[nextName] && zh.name === face(nextName, 'zh-Hans') && b.footerHidden,
              `next from the user preset loads "${nextName}": the bar is keyed again ("${b.name}", then "${zh.name}" in Chinese) and the delete row is gone`,
              JSON.stringify({ current: b.model.current, name: b.name, key: b.nameKey, zh: zh.name, footerHidden: b.footerHidden }));

        // A save onto a factory name is refused by savePreset (); the page shows no change.
        const usersBefore = (await bar()).model.list.join('|');
        await queue('save', 'Peak Catch.json');
        await page.click('#preset-save'); await settle();
        b = await bar();
        check(b.model.current === nextName && b.name === face(nextName, 'en') && b.model.list.join('|') === usersBefore,
              'a save onto a factory name ("Peak Catch") is refused: the bar and the list do not change', JSON.stringify(b.model));

        check(pageErrors.length === 0, 'no uncaught error and no console error during the run', pageErrors.join(' | '));
    } finally {
        await browser.close();
        await srv.close();
        fs.rmSync(built.root, { recursive: true, force: true });
    }

    console.log(`ui_preset_probe: ${passed} checks passed, ${failed} failed`);
    console.log(failed === 0 ? 'ui_preset_probe: PASS' : 'ui_preset_probe: FAIL');
    process.exit(failed === 0 ? 0 : 1);
}

main().catch((e) => { console.error(e); process.exit(1); });
