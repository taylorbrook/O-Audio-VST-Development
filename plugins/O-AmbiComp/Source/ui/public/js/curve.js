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
// O-AmbiComp transfer law (plan P12, P16; RESEARCH section 2).
//
// The shape of Source/dsp/GainComputer.h, gated against it by G-CURVE.
// Pure functions, exports only: no DOM access and no state at module top
// level, so tests/curve-law can import this file under node.
// ═══════════════════════════════════════════════════════════════════════

// Gain reduction in dB (positive) at detector level x dB.
//   T threshold (dB), s = 1 - 1 / ratio, k knee width (dB).
export function gainReductionDb(x, T, s, k) {
  const d = x - T;
  if (2 * d < -k) return 0;
  if (k > 0 && 2 * Math.abs(d) <= k) return s * (d + k / 2) * (d + k / 2) / (2 * k);
  return s * d;
}

// Output level in dB at detector level x dB.
//   p = { T, s, k, M, mix }: M = output_gain + (auto_gain ? -T * s * 0.5 : 0)
//   in dB, mix as 0...1.
export function outDb(x, p) {
  const g = gainReductionDb(x, p.T, p.s, p.k);
  return x + 20 * Math.log10((1 - p.mix) + p.mix * Math.pow(10, (p.M - g) / 20));
}
