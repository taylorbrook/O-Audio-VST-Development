#!/usr/bin/env python3
# This file is part of the Ouaricon ambi-core module.
# Copyright (C) 2026  Ouaricon Audio
# SPDX-License-Identifier: AGPL-3.0-or-later
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU Affero General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU Affero General Public License for more details.
#
# You should have received a copy of the GNU Affero General Public License
# along with this program.  If not, see <https://www.gnu.org/licenses/>.
"""Golden SH rotation matrices for ambi-core (orders 1..7), by projection.

    python3 modules/spatial/ambi-core/tests/tools/gen_rotation_goldens.py \
        > modules/spatial/ambi-core/tests/RotationGoldens.h

Needs numpy and scipy only. Reads no file. Deterministic: no clock, no host
name, fixed seed, %.17g.

Oracle (independent of the Ivanic-Ruedenberg recursion in ShRotation.h and of
the hand-written recurrence in AmbiTestKit.h):
  * real SH, ACN order, no Condon-Shortley phase, from scipy.special.lpmv
    (lpmv carries the phase; it is removed with (-1)^m);
  * product quadrature: K = 8 Gauss-Legendre nodes in z = sin(el) (exact to
    degree 15) x J = 16 equally spaced azimuths (exact to degree 15), 128
    points, exact for products of two order-7 harmonics (degree 14);
  * M[i][j] = sum_p w_p * Y_i(R3 d_p) * Y_j(d_p)   (N3D, sum w = 1)
    so that  M . y(d) = y(R3 d): the ACTIVE convention. The self-check below
    pins it.

Any self-check outside its bound aborts with a non-zero exit and prints
nothing on stdout.
"""
import sys

import numpy as np
from scipy.special import lpmv

N = 7
Q = (N + 1) ** 2
K_NODES = 8
J_AZIMUTHS = 16
SEED = 20261208
N_CHECK_DIRS = 32

GRAM_BOUND = 1e-13
LEAK_BOUND = 1e-12
EQUIV_BOUND = 1e-12

# Five fixed rotations, (w, x, y, z), normalised below. None is about a
# coordinate axis; the last is a near-180 degree rotation (w ~ 0.01).
QUATS = (
    (0.82, 0.31, -0.37, 0.29),
    (0.36, -0.48, 0.59, 0.54),
    (-0.21, 0.67, 0.44, -0.56),
    (0.55, -0.62, -0.23, -0.51),
    (0.01, 0.58, -0.49, 0.65),
)


def fail(msg):
    sys.stderr.write("gen_rotation_goldens: SELF-CHECK FAILED: " + msg + "\n")
    sys.exit(1)


def boff(l):
    """blockOffset(l) = l (4 l^2 - 1) / 3 - 1."""
    return l * (4 * l * l - 1) // 3 - 1


def ridx(l, m, n):
    """rotIndex(l, m, n): row m (output), column n (input), row-major."""
    return boff(l) + (m + l) * (2 * l + 1) + (n + l)


def sh_n3d(d):
    """Real N3D SH, ACN, no Condon-Shortley phase. d: (P, 3) unit vectors -> (P, Q)."""
    d = np.atleast_2d(d)
    az = np.arctan2(d[:, 1], d[:, 0])
    z = np.clip(d[:, 2], -1.0, 1.0)
    Y = np.empty((d.shape[0], Q))
    for n in range(N + 1):
        for m in range(0, n + 1):
            ratio = 1.0
            for k in range(n - m + 1, n + m + 1):
                ratio /= k                                   # (n-m)! / (n+m)!
            norm = np.sqrt((2 * n + 1) * (1.0 if m == 0 else 2.0) * ratio)
            leg = (-1.0) ** m * lpmv(m, n, z)                # strip Condon-Shortley
            Y[:, n * n + n + m] = norm * leg * np.cos(m * az)
            if m > 0:
                Y[:, n * n + n - m] = norm * leg * np.sin(m * az)
    return Y


def quat_to_r3(q):
    w, x, y, z = q
    return np.array([
        [1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
        [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
        [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)],
    ])


def main():
    assert (boff(1), boff(2), boff(3), boff(4), boff(5), boff(6), boff(7), boff(8)) == \
        (0, 9, 34, 83, 164, 285, 454, 679)

    # Quadrature grid.
    zk, wk = np.polynomial.legendre.leggauss(K_NODES)        # sum wk = 2
    az = 2.0 * np.pi * np.arange(J_AZIMUTHS) / J_AZIMUTHS
    zz, aa = np.meshgrid(zk, az, indexing="ij")
    cc = np.sqrt(1.0 - zz * zz)
    grid = np.stack([cc * np.cos(aa), cc * np.sin(aa), zz], -1).reshape(-1, 3)
    wts = np.repeat(wk / (2.0 * J_AZIMUTHS), J_AZIMUTHS)     # sum = 1
    Yg = sh_n3d(grid)

    gram = float(np.abs(Yg.T @ (wts[:, None] * Yg) - np.eye(Q)).max())
    if not gram < GRAM_BOUND:
        fail("Gram error %.3e >= %.0e" % (gram, GRAM_BOUND))

    # Seeded test directions for the convention check.
    rng = np.random.default_rng(SEED)
    v = rng.standard_normal((N_CHECK_DIRS, 3))
    dirs = v / np.linalg.norm(v, axis=1, keepdims=True)
    Yd = sh_n3d(dirs)
    sn = np.array([1.0 / np.sqrt(2 * n + 1) for n in range(N + 1) for _ in range(2 * n + 1)])

    block_mask = np.zeros((Q, Q), dtype=bool)
    for l in range(N + 1):
        block_mask[l * l:(l + 1) ** 2, l * l:(l + 1) ** 2] = True

    quats, goldens = [], []
    worst_leak = worst_equiv = worst_orth = worst_w = 0.0
    for lit in QUATS:
        q = np.array(lit, dtype=float)
        q = q / np.linalg.norm(q)
        q = np.array([float("%.17g" % c) for c in q])        # exactly what the header carries
        R3 = quat_to_r3(q)
        # no rotation about a coordinate axis: the axis has no zero pair
        axis = q[1:] / np.linalg.norm(q[1:])
        if np.sum(np.abs(axis) < 1e-3) >= 2:
            fail("axis-aligned quaternion %r" % (lit,))

        Yr = sh_n3d(grid @ R3.T)                             # rows: y(R3 d_p)
        M = Yr.T @ (wts[:, None] * Yg)                       # M[i][j] = sum w Y_i(R3 d) Y_j(d)

        leak = float(np.abs(M[~block_mask]).max())
        worst_leak = max(worst_leak, leak)
        if not leak < LEAK_BOUND:
            fail("off-block leakage %.3e >= %.0e" % (leak, LEAK_BOUND))

        # Emit blocks only; every check below runs on what is emitted.
        blk = np.zeros(boff(N + 1))
        Mb = np.zeros((Q, Q))
        Mb[0, 0] = 1.0
        for l in range(1, N + 1):
            b = l * l + l
            for m in range(-l, l + 1):
                for n in range(-l, l + 1):
                    blk[ridx(l, m, n)] = M[b + m, b + n]
                    Mb[b + m, b + n] = M[b + m, b + n]
        worst_w = max(worst_w, abs(float(M[0, 0]) - 1.0))

        want = sh_n3d(dirs @ R3.T)                           # y(R3 d)
        e_n3d = float(np.abs(Yd @ Mb.T - want).max())        # M . y(d), N3D
        e_sn3d = float(np.abs((Yd * sn) @ Mb.T - want * sn).max())   # same blocks, SN3D
        equiv = max(e_n3d, e_sn3d)
        worst_equiv = max(worst_equiv, equiv)
        if not equiv < EQUIV_BOUND:
            fail("|M y(d) - y(R3 d)| = %.3e >= %.0e" % (equiv, EQUIV_BOUND))

        worst_orth = max(worst_orth, float(np.abs(Mb @ Mb.T - np.eye(Q)).max()))
        quats.append(q)
        goldens.append(blk)

    if not worst_w < LEAK_BOUND:
        fail("order-0 element off 1 by %.3e" % worst_w)

    angles = [np.degrees(2.0 * np.arccos(min(1.0, abs(q[0])))) for q in quats]

    o = []
    o.append("// GENERATED FILE - DO NOT EDIT. Regenerate with:")
    o.append("//   python3 modules/spatial/ambi-core/tests/tools/gen_rotation_goldens.py \\")
    o.append("//       > modules/spatial/ambi-core/tests/RotationGoldens.h")
    o.append("//")
    o.append("// This file is part of the Ouaricon ambi-core module.")
    o.append("// Copyright (C) 2026  Ouaricon Audio")
    o.append("// SPDX-License-Identifier: AGPL-3.0-or-later")
    o.append("//")
    o.append("// Golden spherical-harmonic rotation matrices, orders 1..7, for 5 fixed rotations.")
    o.append("//")
    o.append("// ORACLE      projection  M[i][j] = sum_p w_p Y_i(R3 d_p) Y_j(d_p)  on a %d-point" % (K_NODES * J_AZIMUTHS))
    o.append("//             product quadrature (%d Gauss-Legendre nodes in z x %d azimuths, exact" % (K_NODES, J_AZIMUTHS))
    o.append("//             to degree 15 >= 2N = 14); real SH from scipy.special.lpmv with the")
    o.append("//             Condon-Shortley phase removed. Independent of the Ivanic-Ruedenberg")
    o.append("//             recursion and of the test kit's SH evaluator.")
    o.append("// CONVENTION  ACTIVE:  M . y(d) = y(R3 d),  y = real SH in ACN order (AmbiX: x front,")
    o.append("//             y left, z up; no Condon-Shortley phase). The blocks are the same in")
    o.append("//             SN3D and N3D (a rotation block acts within one order).")
    o.append("// QUATERNION  kGoldenQuat[k] = { w, x, y, z }, unit, Hamilton; R3 = the usual")
    o.append("//             v' = q v q* matrix (R3[0][1] = 2 (x y - z w), ...).")
    o.append("//             Rotation angles (deg): " + ", ".join("%.3f" % a for a in angles) + ".")
    o.append("// LAYOUT      kGolden[k][rotIndex(l, m, n)],  l = 1..7,  m, n = -l..l,")
    o.append("//             rotIndex(l, m, n) = blockOffset(l) + (m + l) (2l + 1) + (n + l),")
    o.append("//             blockOffset(l) = l (4 l^2 - 1) / 3 - 1  ->  0, 9, 34, 83, 164, 285, 454;")
    o.append("//             679 elements. Row-major inside a block: row m = output channel")
    o.append("//             ACN l^2 + l + m, column n = input channel ACN l^2 + l + n. Order 0")
    o.append("//             (the scalar 1) is implicit. Identical to ridx() in the Stage 0")
    o.append("//             numerics script and to rotIndex() in cpp/ShRotation.h.")
    o.append("//")
    o.append("// SELF-CHECKS (the generator aborts outside a bound; figures of this run):")
    o.append("//   Gram error |Y^T W Y - I|max                    %.2e   (bound %.0e)" % (gram, GRAM_BOUND))
    o.append("//   off-block leakage, max over 5 rotations        %.2e   (bound %.0e)" % (worst_leak, LEAK_BOUND))
    o.append("//   |M y(d) - y(R3 d)|max, %d seeded directions     %.2e   (bound %.0e)" % (N_CHECK_DIRS, worst_equiv, EQUIV_BOUND))
    o.append("//   orthogonality |M M^T - I|max (informational)   %.2e" % worst_orth)
    o.append("//   seed %d (numpy default_rng; affects the check directions only, not the data)" % SEED)
    o.append("")
    o.append("#pragma once")
    o.append("")
    o.append("namespace ouaricon::ambi::goldens")
    o.append("{")
    o.append("")
    o.append("inline constexpr int kNumGoldens = %d;" % len(quats))
    o.append("inline constexpr int kGoldenOrder = %d;" % N)
    o.append("inline constexpr int kGoldenElems = %d;" % boff(N + 1))
    o.append("")
    o.append("// { w, x, y, z }")
    o.append("inline constexpr double kGoldenQuat[%d][4] = {" % len(quats))
    for q in quats:
        o.append("    { " + ", ".join("%.17g" % c for c in q) + " },")
    o.append("};")
    o.append("")
    o.append("inline constexpr double kGolden[%d][%d] = {" % (len(quats), boff(N + 1)))
    for k, blk in enumerate(goldens):
        o.append("    { // rotation %d" % k)
        for l in range(1, N + 1):
            o.append("        // order %d, offset %d" % (l, boff(l)))
            side = 2 * l + 1
            for r in range(side):
                row = blk[boff(l) + r * side: boff(l) + (r + 1) * side]
                o.append("        " + ", ".join("%.17g" % (0.0 if c == 0.0 else c) for c in row) + ",")
        o.append("    },")
    o.append("};")
    o.append("")
    o.append("} // namespace ouaricon::ambi::goldens")
    sys.stdout.write("\n".join(o) + "\n")


if __name__ == "__main__":
    main()
