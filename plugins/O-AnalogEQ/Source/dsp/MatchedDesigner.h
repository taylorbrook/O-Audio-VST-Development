/*
   This file is part of the Ouaricon Audio plugin suite.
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

    O-AnalogEQ - magnitude-matched design of the two high bands (HMF bell, HF
    shelf). Finding O-AnalogEQ-1.

    WHERE THIS CAME FROM. The arithmetic is copied from O-ParametricEQ v0.12.2,
    plugins/O-ParametricEQ/Source/dsp/ (EqTypes.h, Prototype.h, Designer.h,
    PolishConstants.h, Polish.h), on 2026-12-22, and cut down to the two shapes
    this plugin has: one bell and one second-order high shelf. Left out: every
    other band type and slope, the multi-section band, the policy template of
    the polish, and the shelf re-centre (it acts only on pairs with Q above
    1.5; the shelf here is fixed at Q 0.707). For these two shapes the results
    are the same bits as Designer::design. A fix there should be copied here.

    WHY. The cookbook (bilinear) sections this replaces are correct at the
    band's own frequency and wrong above it: they force the bell to 0 dB and
    the shelf to its full gain at Nyquist, so the top octave depended on the
    session's sample rate. The analog prototypes are the cookbook's own, with
    A = 10^(dB / 40):

      bell    (s^2 + s A/Q + 1) / (s^2 + s/(A Q) + 1)
      shelf   A (A s^2 + s sqrt(A)/Q + 1) / (s^2 + s sqrt(A)/Q + A)

    so a control means what it meant before; only the error is gone.

    HOW. One matched state-variable section and one corrector one-pole:

      SVF       H = (mL + mB s + mH s^2) / (1 + k s + s^2),  s = j tan (w/2) / g
      one-pole  H = (cL + cH s) / (1 + s),                   s = j tan (w/2) / G

    A closed form (mlr) matches the prototype at DC, at Nyquist and at the
    pole and zero pairs. From 44.1 kHz up a fixed number of Gauss-Newton steps
    then refines it (the polish). Below 44.1 kHz the closed form is used alone.
    A cut is the exact inverse of its boost. The band frequency may be above
    Nyquist (HF at 20 kHz in a 32 kHz session): the part of the curve below
    Nyquist is still the prototype's, and g, k, G stay positive, which is what
    keeps the section stable. So no Nyquist clamp is wanted here.

    Standard C++17 only; allocation-free, bounded, noexcept. Audio-thread safe.

  ==============================================================================
*/

#pragma once

#include <cmath>

namespace oaeq
{
namespace matched
{

inline constexpr double pi = 3.14159265358979323846;

/** An analog section, frequencies in rad/sample (may exceed pi):
      Ha = (wp^2 / wz^2) (s^2 + (wz/Qz) s + wz^2) / (s^2 + (wp/Qp) s + wp^2) */
struct AnalogSection
{
    double wz, Qz, wp, Qp;
};

/** The eight numbers of one realised section. The default is the identity. */
struct SectionParams
{
    double g = 1.0, k = 1.0, mL = 1.0, mB = 1.0, mH = 1.0;      // SVF
    double G = 1.0, cL = 1.0, cH = 1.0;                         // one-pole
};

//==============================================================================
// Constants of the polish. Part of the design, not tuning: every accuracy
// figure quoted for this file was measured with exactly these values.
//==============================================================================
namespace polish
{
    inline constexpr int fixedPoints = 16;
    inline constexpr int numTiedScales = 2;
    inline constexpr double tiedScales[numTiedScales] = { 0.5, 1.5 };
    inline constexpr int tiedPoints = 2 * (1 + 2 * numTiedScales);
    inline constexpr int numPoints = fixedPoints + tiedPoints;
    inline constexpr int steps = 2;
    inline constexpr int extraSteps = 2;
    inline constexpr int numFree = 6;
    inline constexpr double lambda = 1e-3;
    inline constexpr double mu = 0.1;
    inline constexpr double seedKeepRms = 0.002;
    inline constexpr double seedFullRms = 0.006;
    inline constexpr double extensionRms = 0.03;
    inline constexpr double acceptRamp = 0.1;
    inline constexpr double stepLimit = 0.35;
    inline constexpr double minSampleRateHz = 44100.0;
    inline constexpr double bandLowHz = 20.0;
    inline constexpr double bandHighHz = 20000.0;
    inline constexpr double bandTopFraction = 0.499;
}

namespace detail
{
    inline constexpr double p1Floor = 1.0e-12;
    inline constexpr double bellRecentre = 0.95;    // x pi
    inline constexpr double recentreQMin = 0.025;
    inline constexpr double recentreQMax = 160.0;

    inline double minOf (double a, double b) noexcept   { return (b < a) ? b : a; }
    inline double maxOf (double a, double b) noexcept   { return (b > a) ? b : a; }

    inline double smoothStep (double x) noexcept
    {
        const double c = (x < 0.0) ? 0.0 : ((x > 1.0) ? 1.0 : x);
        return c * c * (3.0 - 2.0 * c);
    }
}

/** Digital image of the analog pair s^2 + (w/Q) s + w^2.
      P0 = 1 + a1 + a2,  P1 = 1 - a1 + a2,  Om = 1 - a2  (a1, a2 are never formed)
      g, k   the trapezoidal SVF parameters of the pair
      hN     magnitude of the analog 2-pole low-pass at Nyquist */
struct MatchedPair
{
    double P0, P1, Om, g, k, hN;
};

/** w in rad/sample (may exceed pi). Q may be +infinity (q = 0). */
inline MatchedPair matchedPair (double w, double Q) noexcept
{
    MatchedPair m;
    const double q = 1.0 / (2.0 * Q);
    const double qw = q * w;
    const double qq = q * q;
    double P0 = 0.0;
    double P1 = 0.0;

    if (q < 1.0)
    {
        const double r = std::exp (-qw);
        const double root = std::sqrt (1.0 - qq);
        const double th = detail::minOf (w * root, pi);
        const double s = std::sin (th / 2.0);
        const double s2 = s * s;
        const double em = std::expm1 (-qw);
        const double em2 = em * em;
        const double rs = 4.0 * r * s2;
        P0 = em2 + rs;                                  // = 1 + a1 + a2
        const double onePlusR = 1.0 + r;
        const double onePlusR2 = onePlusR * onePlusR;
        P1 = onePlusR2 - rs;                            // = 1 - a1 + a2
    }
    else
    {
        const double root = std::sqrt (qq - 1.0);
        const double d = w * root;
        const double e1 = -std::expm1 (-qw + d);        // 1 - p1
        const double e2 = -std::expm1 (-qw - d);        // 1 - p2
        P0 = e1 * e2;
        P1 = (2.0 - e1) * (2.0 - e2);
    }

    P1 = detail::maxOf (P1, detail::p1Floor);

    const double twoQw = 2.0 * q * w;
    m.P0 = P0;
    m.P1 = P1;
    m.Om = -std::expm1 (-twoQw);                        // = 1 - a2
    m.g = std::sqrt (P0 / P1);
    m.k = 2.0 * m.Om / std::sqrt (P0 * P1);

    const double f = w / pi;
    const double f2 = f * f;
    const double oneMinusF2 = 1.0 - f2;
    const double a = oneMinusF2 * oneMinusF2;
    const double b = f2 / (Q * Q);
    m.hN = f2 / std::sqrt (a + b);
    return m;
}

/** Matched low-pass ratio, unity gain at DC: SVF + corrector one-pole. */
inline SectionParams mlr (const AnalogSection& a) noexcept
{
    const MatchedPair N = matchedPair (a.wz, a.Qz);
    const MatchedPair D = matchedPair (a.wp, a.Qp);

    SectionParams p;
    p.g = D.g;
    p.k = D.k;
    p.mL = N.P0 / D.P0;
    p.mB = 2.0 * N.Om / std::sqrt (D.P0 * D.P1);
    p.mH = N.P1 / D.P1;
    p.G = N.g * N.g / N.hN;
    p.cL = D.P0 / N.P0;
    p.cH = (D.hN * D.P1) / (N.hN * N.P1);
    return p;
}

/** The exact algebraic inverse of a section. Needs mL, mH, cL, cH > 0, which
    holds for both shapes on the boost side. */
inline void invert (SectionParams& p) noexcept
{
    const double rt = std::sqrt (p.mL * p.mH);
    const double g = p.g * std::sqrt (p.mL / p.mH);
    const double k = p.mB / rt;
    const double mL = 1.0 / p.mL;
    const double mB = p.k / rt;
    const double mH = 1.0 / p.mH;
    p.g = g;
    p.k = k;
    p.mL = mL;
    p.mB = mB;
    p.mH = mH;

    const double G = p.G * p.cL / p.cH;
    const double cL = 1.0 / p.cL;
    const double cH = 1.0 / p.cH;
    p.G = G;
    p.cL = cL;
    p.cH = cH;
}

//==============================================================================
// Prototypes, boost side (gainDbAbs >= 0)
//==============================================================================

namespace detail
{
    /** |Ha|^2 of a second-order gain section at the analog frequency wa. */
    inline double analogSecondOrderMag2 (double wa, const AnalogSection& a) noexcept
    {
        const double wz2 = a.wz * a.wz;
        const double wp2 = a.wp * a.wp;
        const double wa2 = wa * wa;
        const double zn = wz2 - wa2;
        const double zd = a.wz * wa / a.Qz;
        const double znSq = std::pow (zn, 2.0);
        const double zdSq = std::pow (zd, 2.0);
        const double num = znSq + zdSq;
        const double pn = wp2 - wa2;
        const double pd = a.wp * wa / a.Qp;
        const double pnSq = std::pow (pn, 2.0);
        const double pdSq = std::pow (pd, 2.0);
        const double den = pnSq + pdSq;
        const double ratio4 = std::pow (a.wp / a.wz, 4.0);
        return ratio4 * num / den;
    }

    /** Bell: the true prototype, and the design-side one (re-centred at
        0.95 pi when the centre is above it).

          Ge = |Ha (wL)|,  T = |Ha (wL / 2)|^2,
          Qe = sqrt (0.25 (Ge - T / Ge) / (0.5625 (T - 1)))

        Numerator or denominator <= 0 -> Qu; then clamp to [0.025, 160]. */
    inline void bellSection (double wc, double Qu, double gainDbAbs,
                             AnalogSection& trueSide, AnalogSection& designSide) noexcept
    {
        const double A = std::pow (10.0, gainDbAbs / 40.0);
        trueSide = AnalogSection { wc, Qu / A, wc, Qu * A };
        designSide = trueSide;
        const double wL = bellRecentre * pi;

        if (! (wc > wL))
            return;

        const double Ge = std::sqrt (analogSecondOrderMag2 (wL, trueSide));
        const double T = analogSecondOrderMag2 (wL / 2.0, trueSide);
        const double tOverGe = T / Ge;
        const double num = 0.25 * (Ge - tOverGe);
        const double den = 0.5625 * (T - 1.0);
        double Qe = (num > 0.0 && den > 0.0) ? std::sqrt (num / den) : Qu;
        Qe = minOf (maxOf (Qe, recentreQMin), recentreQMax);
        const double Ae = std::sqrt (Ge);                   // = 10^(Ge dB / 40)

        designSide = AnalogSection { wL, Qe / Ae, wL, Qe * Ae };
    }

    /** Second-order high shelf, half its gain (in dB) at wc. */
    inline AnalogSection shelfSection (double wc, double Q, double gainDbAbs) noexcept
    {
        const double Gl = std::pow (10.0, gainDbAbs / 20.0);
        const double r = std::pow (Gl, 0.25);
        return AnalogSection { wc / r, Q, wc * r, Q };
    }
}

//==============================================================================
// Accuracy polish. The closed form (the seed) is refined toward its analog
// section by a fixed number of anchored Gauss-Newton steps on six
// log-parameters, ln (g, k, mB, mH, G, cH). mL and cL are the seed's, so the DC
// gain stays exact. Every decision is a weight, never a switch, so the result
// is a continuous function of the controls. Where the fit does not improve the
// section, or any value is not finite, the seed is returned.
//==============================================================================

/** The fixed part of the match grid for one sample rate. */
struct PolishGrid
{
    PolishGrid() noexcept                                   { prepare (48000.0); }

    void prepare (double sampleRateHz) noexcept
    {
        const double fLo = polish::bandLowHz;
        const double top = polish::bandTopFraction * sampleRateHz;
        const double fHi = (top < polish::bandHighHz) ? top : polish::bandHighHz;

        wLo = 2.0 * pi * fLo / sampleRateHz;
        wHi = 2.0 * pi * fHi / sampleRateHz;

        for (int i = 0; i < polish::fixedPoints; ++i)
        {
            const double f = fLo * std::pow (fHi / fLo, i / (polish::fixedPoints - 1.0));
            w[i] = 2.0 * pi * f / sampleRateHz;
            const double tn = std::tan (w[i] / 2.0);
            t[i] = tn * tn;
        }
    }

    double w[polish::fixedPoints];      // rad/sample
    double t[polish::fixedPoints];      // tan^2 (w/2)
    double wLo, wHi;                    // band edges, rad/sample
};

namespace detail
{
    inline constexpr double polishDbPerNeper = 4.342944819032518;   // 10 / ln 10

    struct PolishWork
    {
        double t[polish::numPoints];        // tan^2 (w/2) at the match points
        double target[polish::numPoints];   // ln |Ha|^2 at the match points
    };

    /** L = ln |H|^2 of the section e = (g, k, mL, mB, mH, G, cL, cH) at
        t = tan^2 (w/2), and, when J is given, dL / d ln (g, k, mB, mH, G, cH). */
    inline double polishEvalRow (const double* e, double t, double* J) noexcept
    {
        const double g = e[0], k = e[1], mL = e[2], mB = e[3], mH = e[4], G = e[5], cL = e[6], cH = e[7];
        const double X = t / (g * g);
        const double Y = t / (G * G);
        const double u = mL - mH * X;
        const double Nn = u * u + mB * mB * X;
        const double oneMinusX = 1.0 - X;
        const double Dn = oneMinusX * oneMinusX + k * k * X;
        const double N1 = cL * cL + cH * cH * Y;
        const double D1 = 1.0 + Y;

        if (J != nullptr)
        {
            const double iN = 1.0 / Nn;
            const double iD = 1.0 / Dn;
            const double i1 = 1.0 / N1;
            J[0] = -2.0 * X * ((-2.0 * mH * u + mB * mB) * iN - (-2.0 * oneMinusX + k * k) * iD);
            J[1] = -2.0 * k * k * X * iD;
            J[2] = 2.0 * mB * mB * X * iN;
            J[3] = -2.0 * mH * X * u * iN;
            J[4] = -2.0 * Y * (cH * cH * i1 - 1.0 / D1);
            J[5] = 2.0 * cH * cH * Y * i1;
        }

        return std::log ((Nn * N1) / (Dn * D1));
    }

    inline constexpr int polishFree[polish::numFree] = { 0, 1, 3, 4, 5, 7 };

    /** Sum of squared residuals (dB^2) of the log-parameters phi. */
    inline double polishObjective (const PolishWork& wk, const double* phi) noexcept
    {
        double e[8];

        for (int i = 0; i < 8; ++i)
            e[i] = std::exp (phi[i]);

        double S = 0.0;

        for (int j = 0; j < polish::numPoints; ++j)
        {
            const double r = polishDbPerNeper * (polishEvalRow (e, wk.t[j], nullptr) - wk.target[j]);
            S += r * r;
        }

        return S;
    }

    /** One anchored Gauss-Newton step, in place, with a smooth limit on its
        length. Returns false, leaving phi unspecified, when the system is not
        positive definite or the result is not finite. */
    inline bool polishStep (const PolishWork& wk, const double* phi0, double* phi) noexcept
    {
        constexpr int nf = polish::numFree;
        double e[8];

        for (int i = 0; i < 8; ++i)
            e[i] = std::exp (phi[i]);

        double A[nf][nf] = {};
        double b[nf] = {};

        for (int j = 0; j < polish::numPoints; ++j)
        {
            double J[nf];
            const double r = polishDbPerNeper * (polishEvalRow (e, wk.t[j], J) - wk.target[j]);

            for (int a = 0; a < nf; ++a)
            {
                const double ja = polishDbPerNeper * J[a];
                b[a] += ja * r;

                for (int c = 0; c <= a; ++c)
                    A[a][c] += ja * (polishDbPerNeper * J[c]);
            }
        }

        for (int a = 0; a < nf; ++a)
        {
            A[a][a] += polish::lambda * A[a][a] + polish::mu;
            b[a] += polish::mu * (phi[polishFree[a]] - phi0[polishFree[a]]);
        }

        // Cholesky, lower triangle in place.
        for (int a = 0; a < nf; ++a)
        {
            for (int c = 0; c <= a; ++c)
            {
                double s = A[a][c];

                for (int q = 0; q < c; ++q)
                    s -= A[a][q] * A[c][q];

                if (a == c)
                {
                    if (! (s > 0.0))
                        return false;

                    A[a][c] = std::sqrt (s);
                }
                else
                {
                    A[a][c] = s / A[c][c];
                }
            }
        }

        for (int a = 0; a < nf; ++a)
        {
            double s = b[a];

            for (int q = 0; q < a; ++q)
                s -= A[a][q] * b[q];

            b[a] = s / A[a][a];
        }

        for (int a = nf - 1; a >= 0; --a)
        {
            double s = b[a];

            for (int q = a + 1; q < nf; ++q)
                s -= A[q][a] * b[q];

            b[a] = s / A[a][a];
        }

        double n2 = 0.0;

        for (int a = 0; a < nf; ++a)
            n2 += b[a] * b[a];

        const double sc = polish::stepLimit / std::sqrt (polish::stepLimit * polish::stepLimit + n2);

        for (int a = 0; a < nf; ++a)
            b[a] *= sc;

        bool finite = true;

        for (int a = 0; a < nf; ++a)
        {
            phi[polishFree[a]] -= b[a];
            finite = finite && std::isfinite (phi[polishFree[a]]);
        }

        return finite;
    }

    /** Polishes one boost-side section toward its true analog section. */
    inline SectionParams polishSection (const PolishGrid& grid, const AnalogSection& trueProto,
                                        const SectionParams& seed) noexcept
    {
        constexpr int np = polish::numPoints;
        const double s[8] = { seed.g, seed.k, seed.mL, seed.mB, seed.mH, seed.G, seed.cL, seed.cH };
        double phi0[8];
        bool finite = true;

        for (int i = 0; i < 8; ++i)
        {
            phi0[i] = std::log (s[i]);
            finite = finite && std::isfinite (phi0[i]);
        }

        // 1. Match points and targets.
        PolishWork wk;
        double w[np];

        for (int i = 0; i < polish::fixedPoints; ++i)
        {
            w[i] = grid.w[i];
            wk.t[i] = grid.t[i];
        }

        {
            const double centre[2] = { trueProto.wz, trueProto.wp };
            const double quality[2] = { trueProto.Qz, trueProto.Qp };
            int n = polish::fixedPoints;

            for (int pair = 0; pair < 2; ++pair)
            {
                w[n++] = centre[pair];

                for (int i = 0; i < polish::numTiedScales; ++i)
                {
                    const double h = polish::tiedScales[i] / (2.0 * quality[pair]);
                    const double rt = std::sqrt (1.0 + h * h);
                    w[n++] = centre[pair] * (rt + h);
                    w[n++] = centre[pair] * (rt - h);
                }
            }
        }

        for (int j = polish::fixedPoints; j < np; ++j)
        {
            double x = w[j];
            x = (x < grid.wLo) ? grid.wLo : x;
            x = (x > grid.wHi) ? grid.wHi : x;
            w[j] = x;
            const double tn = std::tan (x / 2.0);
            wk.t[j] = tn * tn;
        }

        {
            const double wz2 = trueProto.wz * trueProto.wz;
            const double wp2 = trueProto.wp * trueProto.wp;
            const double kz = wz2 / (trueProto.Qz * trueProto.Qz);
            const double kp = wp2 / (trueProto.Qp * trueProto.Qp);
            const double sc = (wp2 * wp2) / (wz2 * wz2);

            for (int j = 0; j < np; ++j)
            {
                const double x = w[j] * w[j];
                const double dz = wz2 - x;
                const double dp = wp2 - x;
                wk.target[j] = std::log (sc * (dz * dz + kz * x) / (dp * dp + kp * x));
                finite = finite && std::isfinite (wk.target[j]);
            }
        }

        if (! finite)
            return seed;

        // 2. The seed's objective; the exact skip.
        const double S0 = polishObjective (wk, phi0);

        if (! std::isfinite (S0) || S0 / np <= polish::seedKeepRms * polish::seedKeepRms)
            return seed;

        // 3. The anchored steps.
        double phi[8];

        for (int i = 0; i < 8; ++i)
            phi[i] = phi0[i];

        for (int it = 0; it < polish::steps; ++it)
            if (! polishStep (wk, phi0, phi))
                return seed;

        // 4. The blended extension.
        const double S2 = polishObjective (wk, phi);

        if (! std::isfinite (S2))
            return seed;

        const double wx = smoothStep ((std::sqrt (S2 / np) - polish::extensionRms) / polish::extensionRms);

        if (wx > 0.0)
        {
            double phi4[8];
            bool ok = true;

            for (int i = 0; i < 8; ++i)
                phi4[i] = phi[i];

            for (int it = 0; it < polish::extraSteps; ++it)
                ok = ok && polishStep (wk, phi0, phi4);

            if (ok)
                for (int i = 0; i < 8; ++i)
                    phi[i] = phi[i] + wx * (phi4[i] - phi[i]);
        }

        // 5. The accept weight.
        const double S1 = polishObjective (wk, phi);
        finite = std::isfinite (S1);

        for (int i = 0; i < 8; ++i)
            finite = finite && std::isfinite (phi[i]);

        if (! finite)
            return seed;

        const double keep2 = polish::seedKeepRms * polish::seedKeepRms;
        const double full2 = polish::seedFullRms * polish::seedFullRms;
        const double a = smoothStep ((S0 / np - keep2) / (full2 - keep2))
                           * smoothStep ((1.0 - S1 / S0) / polish::acceptRamp);

        if (! (a > 0.0))
            return seed;

        SectionParams out = seed;       // mL and cL: the seed's own values
        out.g  = std::exp (phi0[0] + a * (phi[0] - phi0[0]));
        out.k  = std::exp (phi0[1] + a * (phi[1] - phi0[1]));
        out.mB = std::exp (phi0[3] + a * (phi[3] - phi0[3]));
        out.mH = std::exp (phi0[4] + a * (phi[4] - phi0[4]));
        out.G  = std::exp (phi0[5] + a * (phi[5] - phi0[5]));
        out.cH = std::exp (phi0[7] + a * (phi[7] - phi0[7]));

        const double free6[polish::numFree] = { out.g, out.k, out.mB, out.mH, out.G, out.cH };

        for (int i = 0; i < polish::numFree; ++i)
            if (! (std::isfinite (free6[i]) && free6[i] > 0.0))
                return seed;

        return out;
    }
}

//==============================================================================
// The designer
//==============================================================================

enum class Shape { bell, highShelf };

class Designer
{
public:
    /** Builds the match grid for the rate and decides, once per rate, whether
        design() polishes. Call before the first design at every rate change. */
    void prepare (double sampleRateHz) noexcept
    {
        sampleRate = sampleRateHz;
        grid.prepare (sampleRateHz);
        polishEnabled = sampleRateHz >= polish::minSampleRateHz;
    }

    SectionParams design (Shape shape, double freqHz, double q, double gainDb) const noexcept
    {
        const double wc = 2.0 * pi * freqHz / sampleRate;
        const double gainDbAbs = std::fabs (gainDb);

        AnalogSection trueSide, designSide;

        if (shape == Shape::bell)
            detail::bellSection (wc, q, gainDbAbs, trueSide, designSide);
        else
            designSide = trueSide = detail::shelfSection (wc, q, gainDbAbs);

        SectionParams p = mlr (designSide);

        if (polishEnabled)
            p = detail::polishSection (grid, trueSide, p);

        if (gainDb < 0.0)
            invert (p);

        return p;
    }

private:
    double sampleRate = 48000.0;
    PolishGrid grid;
    bool polishEnabled = true;
};

} // namespace matched
} // namespace oaeq
