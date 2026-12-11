// SPDX-License-Identifier: AGPL-3.0-or-later
//
// O-AmbiComp meter ballistics gate (Stage 3 plan T13, P15). Ported from
// plugins/O-ParametricEQ/tests/meter-ballistics/ballistics.mjs. The page's OWN
// step function is imported from the shipping js/meters.js (a pure module:
// no DOM, no state) and run as 60 Hz and 120 Hz frame trains.
//
//   node tests/meter-ballistics/ballistics.mjs [<path to meters.js>]
//   default: Source/ui/public/js/meters.js of this plugin
//
// PASS needs all of:
//   - vacuity: stepBallistics, levelSegmentClass, reductionSegmentLit are
//     exported functions;
//   - attack: one frame, at both rates, for a level (-60 -> -6 dB) and for a
//     reduction (0 -> 10 dB);
//   - release, levels at 20 dB/s: after a drop -6 -> -60 the shown level at
//     0.25 / 0.5 / 1 s is within 0.1 dB between 60 and 120 Hz and within
//     0.1 dB of -6 - 20 t;
//   - release, reductions at 12 dB/s: after 12 -> 0 dB, the same at
//     0.25 / 0.5 s against 12 - 12 t;
//   - the release never passes under its target, and lands on it exactly
//     (the idle floor -120 dB included);
//   - LED mapping: the idle floor lights nothing; a level column is bottom-up
//     over its range argument; a reduction column is top-down over its range
//     argument (compressor 0...24 dB and limiter 0...12 dB, 24 segments each).
//
// The negative control is run.sh: the same file against a scratch copy of
// meters.js whose release uses a per-frame constant instead of the frame's
// time delta. It must FAIL the 60 / 120 comparison.
//
// Exit 0 PASS, 1 FAIL, 2 usage.

import path from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const target = path.resolve(process.argv[2] || path.join(HERE, '..', '..', 'Source', 'ui', 'public', 'js', 'meters.js'));

const failures = [];
const check = (ok, what) => { console.log(`  [${ok ? 'PASS' : 'FAIL'}] ${what}`); if (!ok) failures.push(what); };
const done = () => {
    console.log(failures.length ? `\nmeter ballistics FAIL (${failures.length})` : '\nmeter ballistics PASS');
    process.exit(failures.length ? 1 : 0);
};

console.log(`meter ballistics: ${target}`);

let mod;
try { mod = await import(pathToFileURL(target).href); }
catch (e) { console.error(`cannot import ${target}: ${e.message}`); process.exit(2); }

const { stepBallistics, levelSegmentClass, reductionSegmentLit } = mod;
check(typeof stepBallistics === 'function' && stepBallistics.length === 4,
      'vacuity: stepBallistics (state, target, dtSeconds, ratePerSecond) is exported');
check(typeof levelSegmentClass === 'function' && typeof reductionSegmentLit === 'function',
      'vacuity: levelSegmentClass and reductionSegmentLit are exported');
if (failures.length) done();

// The rates and scales of plan P15. Fixed here, not read from the page.
const LEVEL_RATE = 20, GR_RATE = 12;
const LEVEL_MIN = -60, LEVEL_MAX = 6, LEVEL_SEGMENTS = 33;
const GR_SEGMENTS = 24, COMP_GR_RANGE = 24, LIM_GR_RANGE = 12;
const FLOOR = -120;

const near = (a, b, tol) => Math.abs(a - b) <= tol;
const fmt = (v) => v.toFixed(3);

// Settled at `from`, then `to` for `seconds` at `hz`: the shown value per frame.
function run(hz, from, to, seconds, rate) {
    const dt = 1 / hz;
    let s = from;
    const out = [];
    for (let i = 1; i <= Math.round(seconds * hz); i++) {
        s = stepBallistics(s, to, dt, rate);
        out.push({ t: i * dt, v: s });
    }
    return out;
}
const at = (seq, hz, t) => seq[Math.round(t * hz) - 1].v;

// Attack: one frame.
for (const hz of [60, 120]) {
    const lv = stepBallistics(-60, -6, 1 / hz, LEVEL_RATE);
    const gr = stepBallistics(0, 10, 1 / hz, GR_RATE);
    check(lv === -6 && gr === 10, `attack ${hz} Hz: level -60 -> ${fmt(lv)} (want -6), reduction 0 -> ${fmt(gr)} (want 10) in one frame`);
}

// Release, levels.
{
    const seq = { 60: run(60, -6, -60, 3, LEVEL_RATE), 120: run(120, -6, -60, 3, LEVEL_RATE) };
    for (const t of [0.25, 0.5, 1.0]) {
        const a = at(seq[60], 60, t), b = at(seq[120], 120, t), want = Math.max(-60, -6 - LEVEL_RATE * t);
        check(near(a, b, 0.1) && near(a, want, 0.1) && near(b, want, 0.1),
              `level release at ${t} s: 60 Hz ${fmt(a)}, 120 Hz ${fmt(b)}, want ${fmt(want)} (+- 0.1 dB)`);
    }
    for (const hz of [60, 120]) {
        const q = seq[hz];
        check(q.every((s) => s.v >= -60) && q[q.length - 1].v === -60,
              `level release ${hz} Hz: never under the target, lands on it exactly (${fmt(q[q.length - 1].v)} at 3 s)`);
    }
}

// Release, reductions.
{
    const seq = { 60: run(60, 12, 0, 2, GR_RATE), 120: run(120, 12, 0, 2, GR_RATE) };
    for (const t of [0.25, 0.5]) {
        const a = at(seq[60], 60, t), b = at(seq[120], 120, t), want = Math.max(0, 12 - GR_RATE * t);
        check(near(a, b, 0.1) && near(a, want, 0.1) && near(b, want, 0.1),
              `reduction release at ${t} s: 60 Hz ${fmt(a)}, 120 Hz ${fmt(b)}, want ${fmt(want)} (+- 0.1 dB)`);
    }
    for (const hz of [60, 120]) {
        const q = seq[hz];
        check(q.every((s) => s.v >= 0) && q[q.length - 1].v === 0,
              `reduction release ${hz} Hz: never under 0, lands on 0 exactly`);
    }
}

// To the idle floor: -6 -> -120 takes 5.7 s at 20 dB/s.
for (const hz of [60, 120]) {
    const q = run(hz, -6, FLOOR, 6, LEVEL_RATE);
    const a = at(q, hz, 1.0);
    check(near(a, -26, 0.1) && q[q.length - 1].v === FLOOR,
          `to the idle floor ${hz} Hz: ${fmt(a)} at 1 s (want -26), ${fmt(q[q.length - 1].v)} at 6 s (want ${FLOOR} exactly)`);
}

// LED mapping.
{
    const lit = (db) => { let n = 0; for (let i = 0; i < LEVEL_SEGMENTS; i++) if (levelSegmentClass(i, LEVEL_SEGMENTS, db, LEVEL_MIN, LEVEL_MAX)) n++; return n; };
    check(lit(FLOOR) === 0 && lit(LEVEL_MIN) === 0, `level column: the idle floor and the scale minimum light nothing (${lit(FLOOR)}, ${lit(LEVEL_MIN)})`);
    check(lit(LEVEL_MAX) === LEVEL_SEGMENTS, `level column: +6 dB lights all ${LEVEL_SEGMENTS} segments (${lit(LEVEL_MAX)})`);
    // 2 dB per segment on -60...+6: 0 dB lights the 30 segments under it.
    check(lit(0) === 30, `level column: 0 dB lights 30 of 33 (2 dB per segment; ${lit(0)})`);
    // Bottom-up: the lit ones are the LOWEST indices.
    const idx = []; for (let i = 0; i < LEVEL_SEGMENTS; i++) if (levelSegmentClass(i, LEVEL_SEGMENTS, -30, LEVEL_MIN, LEVEL_MAX)) idx.push(i);
    check(idx.length === 15 && idx.every((v, i) => v === i), `level column: bottom-up, -30 dB lights segments 0...14 (${idx.length} lit)`);
    // The range is an argument: the same level on a -60...0 scale lights more.
    let alt = 0; for (let i = 0; i < 30; i++) if (levelSegmentClass(i, 30, -30, -60, 0)) alt++;
    check(alt === 15, `level column: range is an argument (-60...0 in 30 segments at -30 dB lights ${alt}, want 15)`);

    const grLit = (gr, range) => { const out = []; for (let i = 0; i < GR_SEGMENTS; i++) if (reductionSegmentLit(i, GR_SEGMENTS, gr, range)) out.push(i); return out; };
    check(grLit(0, COMP_GR_RANGE).length === 0 && grLit(0, LIM_GR_RANGE).length === 0, 'reduction columns: 0 dB lights nothing');
    const c6 = grLit(6, COMP_GR_RANGE), l6 = grLit(6, LIM_GR_RANGE);
    check(c6.length === 6 && c6.every((v, i) => v === i), `compressor GR: top-down, 6 dB on 0...24 lights segments 0...5 (${c6.length} lit)`);
    check(l6.length === 12 && l6.every((v, i) => v === i), `limiter GR: top-down, 6 dB on 0...12 lights segments 0...11 (${l6.length} lit)`);
    check(grLit(40, COMP_GR_RANGE).length === GR_SEGMENTS, 'reduction column: a reduction over the range lights every segment');
}

done();
