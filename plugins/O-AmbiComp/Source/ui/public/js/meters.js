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
// ═══════════════════════════════════════════════════════════════════════
// O-AmbiComp meters: the ballistics step and the LED mapping (plan P12, P15).
//
// Pure functions, exports only: no DOM access and no state at module top
// level, so tests/meter-ballistics can import this file under node.
// ═══════════════════════════════════════════════════════════════════════

// Instant attack, linear-in-dB release. dtSeconds is the frame's own time
// delta, so a 60 Hz and a 120 Hz display decay at the same rate.
export function stepBallistics(current, target, dtSeconds, ratePerSecond) {
  return target >= current ? target : Math.max(target, current - ratePerSecond * dtSeconds);
}

// Level column, bottom-up: segment 0 is the lowest. Returns the colour class
// of segment `index` of `count` at level `db` on a minDb...maxDb scale, or ''
// when the segment is dark. A level at or under minDb (the idle floor
// included) lights nothing.
export function levelSegmentClass(index, count, db, minDb, maxDb) {
  const lower = minDb + index * (maxDb - minDb) / count;
  if (!(db > lower + 0.01)) return '';
  if (lower >= 0) return 'active-over';
  if (lower >= -6) return 'active-high';
  if (lower >= -18) return 'active-mid';
  return 'active-low';
}

// Reduction column, top-down: segment 0 is the top. True when segment
// `index` of `count` is lit at `gr` dB of reduction on a 0...rangeDb scale.
export function reductionSegmentLit(index, count, gr, rangeDb) {
  return gr > index * rangeDb / count + 0.05;
}
