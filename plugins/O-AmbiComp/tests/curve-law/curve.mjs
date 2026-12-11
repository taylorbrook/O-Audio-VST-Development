// SPDX-License-Identifier: AGPL-3.0-or-later
//
// O-AmbiComp G-CURVE (Stage 3 plan T14, P16): the page's transfer law against
// numbers dumped from the engine's own header.
//
//   O-AmbiComp-render-test --dump-curve <curve.json>
//   node tests/curve-law/curve.mjs <curve.json> [<js dir>]
//   default js dir: Source/ui/public/js of this plugin
//
// The dump is GR(x) from Source/dsp/GainComputer.h on the plan's grid
// (x -80...+6 dB; T, R and k at their range ends and three interior points;
// R = 1 included), plus the auto makeup of each (T, R).
//
// PASS needs all of:
//   - vacuity: the grid is the plan's (125 sets x 345 points, the range ends
//     present, R = 1 present), and it holds points strictly inside a soft
//     knee with a reduction above 0.01 dB (what the negative control removes);
//   - LAW: js/curve.js gainReductionDb (x, T, 1 - 1/R, k) within 0.01 dB of
//     the dump on EVERY point;
//   - outDb: within 0.01 dB of x + 20 log10 ((1 - mix) + mix 10^((M - GR)/20))
//     formed from the DUMPED GR, at mix 1 / 0.5 / 0 and M = 0 and the dumped
//     auto makeup;
//   - the page's own curveParams() (lifted by name from js/app.js, its val()
//     and isOn() replaced by the grid values) gives s = the dumped slope and
//     M = output_gain + the dumped auto makeup (auto on) or output_gain alone
//     (auto off), within 1e-4;
//   - js/app.js imports and calls both gainReductionDb and outDb.
//
// The negative control is run.sh: the same file against a scratch copy of the
// js directory whose curve.js has the knee term removed. It must FAIL the LAW
// row.
//
// Exit 0 PASS, 1 FAIL, 2 usage.

import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const [, , dumpPath, jsDirArg] = process.argv;
if (!dumpPath) { console.error('usage: node curve.mjs <curve.json> [<js dir>]'); process.exit(2); }
const jsDir = path.resolve(jsDirArg || path.join(HERE, '..', '..', 'Source', 'ui', 'public', 'js'));

const TOL_DB = 0.01;        // plan T14: fixed

const failures = [];
const check = (ok, what) => { console.log(`  [${ok ? 'PASS' : 'FAIL'}] ${what}`); if (!ok) failures.push(what); };
const done = () => {
    console.log(failures.length ? `\nG-CURVE FAIL (${failures.length})` : '\nG-CURVE PASS');
    process.exit(failures.length ? 1 : 0);
};

console.log(`G-CURVE: ${path.join(jsDir, 'curve.js')} against ${dumpPath}`);

let dump, law;
try { dump = JSON.parse(fs.readFileSync(dumpPath, 'utf8')); }
catch (e) { console.error(`cannot read ${dumpPath}: ${e.message}`); process.exit(2); }
try { law = await import(pathToFileURL(path.join(jsDir, 'curve.js')).href); }
catch (e) { console.error(`cannot import curve.js: ${e.message}`); process.exit(2); }

const { gainReductionDb, outDb } = law;
check(typeof gainReductionDb === 'function' && typeof outDb === 'function', 'vacuity: curve.js exports gainReductionDb and outDb');
if (failures.length) done();

// ── The grid is the plan's ───────────────────────────────────────────────────
const sets = dump.sets || [];
const uniq = (k) => [...new Set(sets.map((s) => s[k]))].sort((a, b) => a - b);
const Ts = uniq('T'), Rs = uniq('R'), ks = uniq('k');
const xOf = (i) => dump.x0 + dump.dx * i;
const xLast = xOf(dump.nx - 1);
check(sets.length === 125 && sets.every((s) => s.gr.length === dump.nx) && dump.nx === 345,
      `vacuity: 125 sets x 345 points (${sets.length} sets, nx ${dump.nx})`);
check(dump.x0 === -80 && xLast === 6, `vacuity: x runs -80...+6 dB (${dump.x0}...${xLast})`);
check(Ts.length === 5 && Ts[0] === -60 && Ts[4] === 0, `vacuity: T at its range ends and three interior points (${Ts.join(', ')})`);
check(Rs.length === 5 && Rs[0] === 1 && Rs[4] === 20, `vacuity: R at its range ends and three interior points, R = 1 included (${Rs.join(', ')})`);
check(ks.length === 5 && ks[0] === 0 && ks[4] === 20, `vacuity: k at its range ends and three interior points (${ks.join(', ')})`);

let kneeInterior = 0, nonZero = 0;
for (const s of sets)
    for (let i = 0; i < dump.nx; i++) {
        const g = s.gr[i];
        if (g > TOL_DB) nonZero++;
        if (s.k > 0 && 2 * Math.abs(xOf(i) - s.T) < s.k && g > TOL_DB) kneeInterior++;
    }
check(kneeInterior > 1000 && nonZero > 10000,
      `vacuity: ${kneeInterior} points lie strictly inside a soft knee with a reduction above ${TOL_DB} dB; ${nonZero} points have one at all`);

// ── LAW: every point ─────────────────────────────────────────────────────────
{
    let worst = 0, worstAt = '', bad = 0, n = 0;
    for (const s of sets) {
        const slope = 1 - 1 / s.R;                 // as the page forms it
        for (let i = 0; i < dump.nx; i++) {
            const x = xOf(i);
            const err = Math.abs(gainReductionDb(x, s.T, slope, s.k) - s.gr[i]);
            n++;
            if (!(err <= TOL_DB)) bad++;
            if (!(err <= worst)) { worst = err; worstAt = `x ${x}, T ${s.T}, R ${s.R}, k ${s.k}`; }
        }
    }
    check(bad === 0, `LAW: gainReductionDb within ${TOL_DB} dB of GainComputer.h on every point `
          + `(${n} points, ${bad} outside, worst ${worst.toExponential(3)} dB at ${worstAt})`);
}

// ── outDb from the DUMPED reduction ──────────────────────────────────────────
{
    let worst = 0, bad = 0, n = 0;
    for (const s of sets) {
        const slope = 1 - 1 / s.R;
        for (const mix of [1, 0.5, 0])
            for (const M of [0, s.autoMakeupDb])
                for (let i = 0; i < dump.nx; i += 4) {
                    const x = xOf(i);
                    const want = x + 20 * Math.log10((1 - mix) + mix * Math.pow(10, (M - s.gr[i]) / 20));
                    const err = Math.abs(outDb(x, { T: s.T, s: slope, k: s.k, M, mix }) - want);
                    n++;
                    if (!(err <= TOL_DB)) bad++;
                    if (!(err <= worst)) worst = err;
                }
    }
    check(bad === 0, `outDb within ${TOL_DB} dB of x + 20 log10 ((1 - mix) + mix 10^((M - GR) / 20)) from the dumped GR, `
          + `mix 1 / 0.5 / 0, M 0 and auto (${n} points, ${bad} outside, worst ${worst.toExponential(3)} dB)`);
    // Two fixed points: mix 0 is the diagonal; R = 1 with M = 0 is the diagonal.
    check(outDb(-12, { T: -18, s: 2 / 3, k: 6, M: 4, mix: 0 }) === -12, 'outDb: mix 0 is the unity diagonal exactly');
    check(outDb(-12, { T: -18, s: 0, k: 6, M: 0, mix: 1 }) === -12, 'outDb: R = 1 with no makeup is the unity diagonal exactly');
}

// ── The page's own curveParams() ─────────────────────────────────────────────
{
    const app = fs.readFileSync(path.join(jsDir, 'app.js'), 'utf8');
    const needle = 'function curveParams(';
    const first = app.indexOf(needle);
    const once = first >= 0 && app.indexOf(needle, first + 1) < 0;
    check(once, 'vacuity: function curveParams found exactly once in app.js');
    if (once) {
        const j = app.indexOf('{', first);
        let d = 0, end = -1;
        for (let k = j; k < app.length; k++) {
            if (app[k] === '{') d++;
            else if (app[k] === '}' && --d === 0) { end = k; break; }
        }
        const text = app.slice(first, end + 1);
        const build = new Function('val', 'isOn', `${text}\nreturn curveParams;`);
        let worstS = 0, worstM = 0, bad = 0, n = 0;
        for (const s of sets)
            for (const auto of [false, true])
                for (const gain of [0, 3.5, -12])
                    for (const mixPct of [100, 37.5]) {
                        const values = { threshold: s.T, ratio: s.R, knee: s.k, output_gain: gain, mix: mixPct };
                        const p = build((id) => values[id], (id) => (id === 'auto_gain' ? auto : false))();
                        const wantM = gain + (auto ? s.autoMakeupDb : 0);
                        const eS = Math.abs(p.s - s.slope), eM = Math.abs(p.M - wantM);
                        n++;
                        if (!(eS <= 1e-4 && eM <= 1e-4 && p.T === s.T && p.k === s.k && Math.abs(p.mix - mixPct / 100) <= 1e-12)) bad++;
                        if (!(eS <= worstS)) worstS = eS;
                        if (!(eM <= worstM)) worstM = eM;
                    }
        check(bad === 0, `app.js curveParams(): s = the engine's slope and M = output_gain + makeupDb's auto term `
              + `(${n} cases, ${bad} outside 1e-4; worst s ${worstS.toExponential(2)}, worst M ${worstM.toExponential(2)} dB)`);
    }

    const imports = /import\s*\{[^}]*\bgainReductionDb\b[^}]*\boutDb\b[^}]*\}\s*from\s*'\.\/curve\.js'/.test(app)
                 || /import\s*\{[^}]*\boutDb\b[^}]*\bgainReductionDb\b[^}]*\}\s*from\s*'\.\/curve\.js'/.test(app);
    const body = app.replace(/import\s*\{[^}]*\}\s*from[^\n]*\n/g, '').replace(/\/\/[^\n]*/g, '');
    const uses = (name) => (body.match(new RegExp(`\\b${name}\\s*\\(`, 'g')) || []).length;
    check(imports && uses('gainReductionDb') >= 1 && uses('outDb') >= 1,
          `app.js imports both from ./curve.js and calls both (gainReductionDb x${uses('gainReductionDb')}, outDb x${uses('outDb')})`);
    check(!/function\s+(gainReductionDb|outDb)\s*\(/.test(app), 'app.js defines no transfer law of its own');
}

done();
