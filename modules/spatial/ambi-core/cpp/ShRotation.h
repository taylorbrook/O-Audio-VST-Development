/*
   This file is part of the Ouaricon ambi-core module.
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

    ambi-core - ShRotation

    Real spherical-harmonic rotation matrices for orders 1-7, in double.

    PROVENANCE. Own transcription of the recursion of Ivanic & Ruedenberg,
    "Rotation Matrices for Real Spherical Harmonics. Direct Determination by
    Recursion", J. Phys. Chem. 100 (1996) 6342, with the 1998 erratum
    (J. Phys. Chem. A 102 (1998) 9099). It generalises the order-3 float
    transcription in O-simpleAmbisonics (ShRotator.h): the recurrence is
    order-generic, only the storage and the loop bound change. Third-party
    rotators were read for index conventions only; nothing is lifted.

    CONVENTIONS
      - Cartesian frame: x front, y left, z up (AmbiX). A source at
        (azimuth a, elevation e) has direction d = (cos e cos a, cos e sin a, sin e).
      - ACTIVE rotation. With y(d) the real SH vector (ACN order, SN3D or N3D)
        of a plane wave from direction d, the matrix built from R3 satisfies
            R_SH * y(d) = y(R3 * d)
        i.e. a source at d moves to R3 * d. There is NO transpose anywhere in
        this file.
      - Order-1 block in ACN order (Y = y, Z = z, X = x):
            R1[m][n] = R3[p(m + 1)][p(n + 1)],  p = (1, 2, 0).
      - Paper indices m, n in [-l, l]  <->  ACN l^2 + l + m.
        m is the ROW (output channel), n the COLUMN (input channel).
      - SN3D and N3D share the same matrices (a per-order scale commutes with
        each block).
      - fromYawPitchRoll: R3 = Rz(yaw) * Ry'(pitch) * Rx(roll), ShRotator's
        convention:
            Rz(psi)    = [[ c, -s, 0], [ s, c, 0], [ 0, 0, 1]]   +yaw:   front -> LEFT
            Ry'(theta) = [[ c, 0, -s], [ 0, 1, 0], [ s, 0, c]]   +pitch: front RISES
            Rx(phi)    = [[ 1, 0, 0], [ 0, c, -s], [ 0, s, c]]   +roll:  left RISES

    STORAGE. R_SH = diag (1, R1, ..., RN) is block-diagonal. The blocks live
    contiguously, each row-major, W (ACN 0) IMPLICIT 1 and never stored:
        blockOffset (l)   = l (4 l^2 - 1) / 3 - 1    -> 0, 9, 34, 83, 164, 285, 454
        rotIndex (l, m, n) = blockOffset (l) + (m + l) (2l + 1) + (n + l)
    Order N needs numRotElems (N) = blockOffset (N + 1) doubles; 679 for N = 7.
    Orders 1-3 occupy the same 83 slots as ShRotator's array.

    THREADING. Design-time / test-side in v1: build() calls std::sqrt for the
    u / v / w coefficients on every call. Nothing allocates, but there is no
    audio-thread contract.

    Header-only, <cmath> only, no JUCE dependency.

  ==============================================================================
*/

#pragma once

#include <cmath>

#include "AmbiOrder.h"

namespace ouaricon::ambi
{

// 9 + 25 + 49 + 81 + 121 + 169 + 225 elements of blocks 1..7 (W implicit).
inline constexpr int kNumRotElems = 679;

// First element of block l (l >= 1) in the flat array. Closed form of sum_{k<l} (2k + 1)^2.
constexpr int blockOffset (int l) noexcept
{
    return l * (4 * l * l - 1) / 3 - 1;
}

// Element (row m, column n) of block l; m, n in [-l, l]; row-major within the block.
constexpr int rotIndex (int l, int m, int n) noexcept
{
    return blockOffset (l) + (m + l) * (2 * l + 1) + (n + l);
}

// Number of stored elements for a rotation of the given order (1..7): 9, 34, 83, 164, 285, 454, 679.
constexpr int numRotElems (int order) noexcept
{
    return blockOffset (order + 1);
}

static_assert (blockOffset (1) == 0 && blockOffset (2) == 9 && blockOffset (3) == 34
               && blockOffset (4) == 83 && blockOffset (5) == 164 && blockOffset (6) == 285
               && blockOffset (7) == 454, "ShRotation: block offsets 0 / 9 / 34 / 83 / 164 / 285 / 454");
static_assert (kNumRotElems == 679 && blockOffset (kMaxOrder + 1) == kNumRotElems
               && numRotElems (kMaxOrder) == kNumRotElems, "ShRotation: 679 elements for order 7");
static_assert (rotIndex (1, -1, -1) == 0 && rotIndex (1, 1, 1) == 8
               && rotIndex (3, 3, 3) == 82 && rotIndex (7, -7, -7) == 454
               && rotIndex (7, 7, 7) == kNumRotElems - 1, "ShRotation: rotIndex layout");

class ShRotation
{
public:
    // Fills R[0 .. numRotElems (order)) with blocks 1..order for the Cartesian
    // rotation R3 (row-major, R3[row][col], proper orthogonal). order in [1, 7];
    // order <= 0 writes nothing. R1 by the ACN permutation, then block l from
    // R1 and block l - 1, read back through rotIndex on R itself (no scratch).
    static void build (const double R3[3][3], int order, double* R) noexcept
    {
        if (order < 1)
            return;

        // R1[m][n] = R3[p(m+1)][p(n+1)], p = (1, 2, 0): ACN (Y, Z, X) = (y, z, x).
        constexpr int p[3] = { 1, 2, 0 };

        for (int m = -1; m <= 1; ++m)
            for (int n = -1; n <= 1; ++n)
                R[rotIndex (1, m, n)] = R3[p[m + 1]][p[n + 1]];

        const double sqrt2 = std::sqrt (2.0);

        for (int l = 2; l <= order; ++l)
            for (int m = -l; m <= l; ++m)
                for (int n = -l; n <= l; ++n)
                {
                    const int    am    = m < 0 ? -m : m;
                    const int    delta = m == 0 ? 1 : 0;
                    const double denom = (n == l || n == -l) ? static_cast<double> ((2 * l) * (2 * l - 1))
                                                             : static_cast<double> ((l + n) * (l - n));

                    // u = sqrt ((l+m)(l-m) / denom)
                    const double u = std::sqrt (static_cast<double> ((l + m) * (l - m)) / denom);

                    // v = 1/2 sqrt ((1+delta)(l+|m|-1)(l+|m|) / denom) (1 - 2 delta)
                    const double v = 0.5 * std::sqrt (static_cast<double> ((1 + delta) * (l + am - 1) * (l + am)) / denom)
                                         * static_cast<double> (1 - 2 * delta);

                    // w = -1/2 sqrt ((l-|m|-1)(l-|m|) / denom) (1 - delta); 0 at |m| >= l - 1
                    const int    wNum = (l - am - 1) * (l - am);
                    const double w    = wNum <= 0 ? 0.0
                                                  : -0.5 * std::sqrt (static_cast<double> (wNum) / denom)
                                                         * static_cast<double> (1 - delta);

                    double acc = 0.0;

                    // U - only when u != 0: at |m| = l, P would read block l-1 at a = +-l (outside it).
                    if (u != 0.0)
                        acc += u * P (0, m, n, l, R);

                    // V - never zero for l >= 2.
                    double V;
                    if (m == 0)
                        V = P (1, 1, n, l, R) + P (-1, -1, n, l, R);
                    else if (m > 0)
                        V = P (1, m - 1, n, l, R) * (m == 1 ? sqrt2 : 1.0)
                          - P (-1, -m + 1, n, l, R) * (m == 1 ? 0.0 : 1.0);
                    else
                        V = P (1, m + 1, n, l, R) * (m == -1 ? 0.0 : 1.0)
                          + P (-1, -m - 1, n, l, R) * (m == -1 ? sqrt2 : 1.0);
                    acc += v * V;

                    // W - only when w != 0: w = 0 at m = 0 and at |m| = l - 1 (P would read
                    // a = +-l). A guard, not an optimisation.
                    if (w != 0.0)
                    {
                        const double W = m > 0 ? P (1, m + 1, n, l, R) + P (-1, -m - 1, n, l, R)
                                               : P (1, m - 1, n, l, R) - P (-1, -m + 1, n, l, R);
                        acc += w * W;
                    }

                    R[rotIndex (l, m, n)] = acc;
                }
    }

    // Cartesian rotation of the quaternion (w, x, y, z), Hamilton convention,
    // active: v' = q v q*. The quaternion need not be normalised (the matrix is
    // scaled by 2 / |q|^2); a zero quaternion gives the identity.
    static void fromQuaternion (double w, double x, double y, double z, double R3[3][3]) noexcept
    {
        const double n = w * w + x * x + y * y + z * z;
        const double s = n > 0.0 ? 2.0 / n : 0.0;

        R3[0][0] = 1.0 - s * (y * y + z * z);
        R3[0][1] = s * (x * y - z * w);
        R3[0][2] = s * (x * z + y * w);

        R3[1][0] = s * (x * y + z * w);
        R3[1][1] = 1.0 - s * (x * x + z * z);
        R3[1][2] = s * (y * z - x * w);

        R3[2][0] = s * (x * z - y * w);
        R3[2][1] = s * (y * z + x * w);
        R3[2][2] = 1.0 - s * (x * x + y * y);
    }

    // R3 = Rz(yaw) * (Ry'(pitch) * Rx(roll)) from degrees (ShRotator's
    // buildCartesian in double). +yaw: front -> left; +pitch: front rises;
    // +roll: left rises.
    static void fromYawPitchRoll (double yawDeg, double pitchDeg, double rollDeg, double R3[3][3]) noexcept
    {
        constexpr double degToRad = 0.017453292519943295;

        const double cz = std::cos (yawDeg * degToRad),   sz = std::sin (yawDeg * degToRad);
        const double cy = std::cos (pitchDeg * degToRad), sy = std::sin (pitchDeg * degToRad);
        const double cx = std::cos (rollDeg * degToRad),  sx = std::sin (rollDeg * degToRad);

        const double Rz[3][3] = { {  cz, -sz, 0.0 }, {  sz,  cz, 0.0 }, { 0.0, 0.0, 1.0 } };
        const double Ry[3][3] = { {  cy, 0.0, -sy }, { 0.0, 1.0, 0.0 }, {  sy, 0.0,  cy } };
        const double Rx[3][3] = { { 1.0, 0.0, 0.0 }, { 0.0,  cx, -sx }, { 0.0,  sx,  cx } };

        double YX[3][3];
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
                YX[i][j] = Ry[i][0] * Rx[0][j] + Ry[i][1] * Rx[1][j] + Ry[i][2] * Rx[2][j];

        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
                R3[i][j] = Rz[i][0] * YX[0][j] + Rz[i][1] * YX[1][j] + Rz[i][2] * YX[2][j];
    }

    // out = R_SH * in over (order + 1)^2 ACN channels, W implicit (out[0] = in[0]).
    // The sum runs in double and is converted to T once per channel.
    // in and out MUST be distinct arrays.
    template <typename T>
    static void apply (const double* R, int order, const T* in, T* out) noexcept
    {
        out[0] = in[0];

        for (int l = 1; l <= order; ++l)
        {
            const int base = l * l + l;

            for (int m = -l; m <= l; ++m)
            {
                double acc = 0.0;

                for (int n = -l; n <= l; ++n)
                    acc += R[rotIndex (l, m, n)] * static_cast<double> (in[base + n]);

                out[base + m] = static_cast<T> (acc);
            }
        }
    }

    // Expands to the dense Q x Q matrix, Q = (order + 1)^2, row-major:
    // dense[row * Q + col], row = output ACN, col = input ACN. Every element
    // is written (zeros off the blocks, dense[0] = 1).
    static void toDense (const double* R, int order, double* dense) noexcept
    {
        const int Q = channelsForOrder (order);

        for (int k = 0; k < Q * Q; ++k)
            dense[k] = 0.0;

        dense[0] = 1.0;

        for (int l = 1; l <= order; ++l)
        {
            const int base = l * l + l;

            for (int m = -l; m <= l; ++m)
                for (int n = -l; n <= l; ++n)
                    dense[(base + m) * Q + (base + n)] = R[rotIndex (l, m, n)];
        }
    }

private:
    // P (i, a, b, l) - the paper's three cases. R1 is indexed by i in {-1, 0, +1}
    // and block l - 1 by the centred (a, b), both read from R through rotIndex.
    static double P (int i, int a, int b, int l, const double* R) noexcept
    {
        const int lp = l - 1;

        if (b < l && b > -l)
            return R[rotIndex (1, i, 0)] * R[rotIndex (lp, a, b)];

        if (b == l)
            return R[rotIndex (1, i, 1)] * R[rotIndex (lp, a, l - 1)]
                 - R[rotIndex (1, i, -1)] * R[rotIndex (lp, a, -l + 1)];

        // b == -l
        return R[rotIndex (1, i, 1)] * R[rotIndex (lp, a, -l + 1)]
             + R[rotIndex (1, i, -1)] * R[rotIndex (lp, a, l - 1)];
    }
};

} // namespace ouaricon::ambi
