#!/usr/bin/env node
/*
   This file is part of the Ouaricon Audio fluted-dial module.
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
// Dev-time generator for the fluted dial's printed dot scale. Node built-ins
// only; nothing here ships or runs in a plugin. Paste the ONE line it prints
// into the dial's markup as its first child (see snippets/dial.html).
//
// Usage:
//   node modules/ui/fluted-dial/tools/dial-scale.js --size <px> --r <px>
//        [--dots <n>] [--big <px>] [--small <px>] [--omit <i,j,...>]
//   node modules/ui/fluted-dial/tools/dial-scale.js --selftest
//
//   --size   the dial's drawn diameter (picks the defaults below)
//   --r      scale radius: distance from the dial centre to each dot centre
//   --dots   default 11 when size >= 64, else 7
//   --big / --small   dot radii; defaults by size:
//              >= 80 -> 2.75 / 1.5     50-79 -> 2.2 / 1.3     40-49 -> 2 / 1.2
//              30-39 -> 1.6 / 1        below 30 -> 1.4 / 0.9
//   --omit   (1.2.0) comma list of dot indices to leave out, 0 = minimum,
//            (n - 1) / 2 = centre, n - 1 = maximum. The remaining dots and the
//            viewBox are exactly those of the full scale. For a dial with
//            something sitting directly on it (ROLLOUT decision 9).
//
// Angles run -135 to +135 deg in equal steps, clockwise from 12 o'clock. The
// first, middle and last dots are the big ones (minimum, centre, maximum).
//
// --selftest regenerates the four reference scales in O-AnalogSaturation and
// O-Marimba and compares the circle sequences byte for byte.
'use strict';

const fs = require('fs');
const path = require('path');

function fmt(v) { return String(Number(v.toFixed(2))); }

function defaultsFor(size) {
    if (size >= 80) return { big: 2.75, small: 1.5 };
    if (size >= 50) return { big: 2.2, small: 1.3 };
    if (size >= 40) return { big: 2, small: 1.2 };
    if (size >= 30) return { big: 1.6, small: 1 };
    return { big: 1.4, small: 0.9 };
}

function circles({ size, r, dots, big, small, omit }) {
    const d = defaultsFor(size);
    const n = dots || (size >= 64 ? 11 : 7);
    const B = big !== undefined ? big : d.big;
    const s = small !== undefined ? small : d.small;
    const mid = (n - 1) / 2;
    let out = '';
    for (let i = 0; i < n; i++) {
        if (omit && omit.includes(i)) continue;
        const a = (-135 + (270 * i) / (n - 1)) * Math.PI / 180;
        const isBig = i === 0 || i === n - 1 || i === mid;
        out += `<circle cx="${fmt(r * Math.sin(a))}" cy="${fmt(-r * Math.cos(a))}" r="${fmt(isBig ? B : s)}"/>`;
    }
    return { svg: out, big: B };
}

function scaleSvg(opts) {
    const c = circles(opts);
    const H = Math.ceil(opts.r + c.big) + 1;
    const W = 2 * H;
    return `<svg class="fluted-dial-scale" width="${W}" height="${W}" viewBox="-${H} -${H} ${W} ${W}" aria-hidden="true">`
        + c.svg + '</svg>';
}

function parseArgs(argv) {
    const o = {};
    for (let i = 0; i < argv.length; i++) {
        const k = argv[i];
        if (k === '--selftest') { o.selftest = true; continue; }
        if (k === '--omit') {
            const v = String(argv[++i] || '');
            if (!/^\d+(,\d+)*$/.test(v)) throw new Error('--omit needs a comma list of dot indices');
            o.omit = v.split(',').map(Number);
            continue;
        }
        const m = k.match(/^--(size|r|dots|big|small)$/);
        if (!m) throw new Error(`unknown argument ${k}`);
        const v = Number(argv[++i]);
        if (!Number.isFinite(v) || v <= 0) throw new Error(`${k} needs a positive number`);
        o[m[1]] = v;
    }
    return o;
}

function referenceCircles(file, viewBox, occurrence = 0) {
    const html = fs.readFileSync(file, 'utf8');
    const re = new RegExp(`<svg[^>]*viewBox="${viewBox}"[^>]*>([\\s\\S]*?)</svg>`, 'g');
    let m, i = 0;
    while ((m = re.exec(html))) {
        if (i++ === occurrence) return (m[1].match(/<circle[^>]*\/>/g) || []).join('');
    }
    return null;
}

function selftest() {
    const repo = path.resolve(__dirname, '..', '..', '..', '..');
    const sat = path.join(repo, 'plugins/O-AnalogSaturation/Source/ui/public/index.html');
    const mar = path.join(repo, 'plugins/O-Marimba/Source/ui/public/index.html');
    const cases = [
        { name: 'O-AnalogSaturation INTENSITY 90/54/11', file: sat, vb: '-59 -59 118 118', opts: { size: 90, r: 54, dots: 11 } },
        { name: 'O-AnalogSaturation DRIVE 50/31.5', file: sat, vb: '-35 -35 70 70', opts: { size: 50, r: 31.5 } },
        { name: 'O-Marimba small 48/29.5', file: mar, vb: '-32 -32 64 64', opts: { size: 48, r: 29.5 } },
        { name: 'O-Marimba OUTPUT 60/36', file: mar, vb: '-39 -39 78 78', opts: { size: 60, r: 36 } },
    ];
    let failed = 0;
    for (const c of cases) {
        const want = referenceCircles(c.file, c.vb);
        const got = circles(c.opts).svg;
        if (want === null) { console.log(`FAIL ${c.name}: no reference svg with viewBox "${c.vb}"`); failed++; continue; }
        if (want === got) { console.log(`PASS ${c.name}`); continue; }
        failed++;
        const w = want.match(/<circle[^>]*\/>/g) || [];
        const g = got.match(/<circle[^>]*\/>/g) || [];
        let k = 0; while (k < Math.max(w.length, g.length) && w[k] === g[k]) k++;
        console.log(`FAIL ${c.name}: circle ${k} differs\n  want ${w[k]}\n  got  ${g[k]}`);
    }
    // 1.2.0 --omit: the omitted scale is the full scale minus exactly those circles.
    const full = circles({ size: 42, r: 25 }).svg.match(/<circle[^>]*\/>/g);
    const cut = circles({ size: 42, r: 25, omit: [0, 3] }).svg.match(/<circle[^>]*\/>/g);
    if (cut.join('') === full.filter((c, i) => i !== 0 && i !== 3).join('')) console.log('PASS --omit 0,3 on 42/25');
    else { console.log('FAIL --omit 0,3 on 42/25'); failed++; }
    return failed ? 1 : 0;
}

function main() {
    let o;
    try { o = parseArgs(process.argv.slice(2)); }
    catch (e) { console.error(`dial-scale: ${e.message}`); return 2; }
    if (o.selftest) return selftest();
    if (!o.size || !o.r) { console.error('dial-scale: --size and --r are required (or --selftest)'); return 2; }
    const n = o.dots || (o.size >= 64 ? 11 : 7);
    if (o.omit && o.omit.some((i) => i >= n)) { console.error(`dial-scale: --omit index out of range 0..${n - 1}`); return 2; }
    console.log(scaleSvg(o));
    return 0;
}

if (require.main === module) process.exitCode = main();
module.exports = { circles, scaleSvg, defaultsFor };
