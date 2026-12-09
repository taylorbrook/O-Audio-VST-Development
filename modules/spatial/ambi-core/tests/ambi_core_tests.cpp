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

    ambi-core module tests: AC-1 ... AC-8 of the O-AmbiComp architecture.

    Every AC runs the real check and then its NEGATIVE CONTROL: a deliberately
    wrong variant of the function under test, as an alternate code path in this
    same binary (no fault-flag binary that could go stale). A control must fail
    for its stated reason.

    Exit 0 iff all eight checks pass AND all eight controls fail.

    Thresholds are the ARCHITECTURE table's; AC-7 is 1e-12 (plan decision P1:
    the goldens come from a double-precision quadrature, not a float32 table).

    Build: see CMakeLists.txt.

  ==============================================================================
*/

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#include "AmbiBusLayout.h"
#include "AmbiOrder.h"
#include "AmbiWeights.h"
#include "FieldEnergy.h"
#include "ShRotation.h"

#include "AmbiTestKit.h"
#include "RotationGoldens.h"

#include "ShRotator.h"      // AC-4 oracle (O-simpleAmbisonics, read-only)

namespace
{

namespace ambi = ouaricon::ambi;
namespace tk   = ouaricon::ambi::testkit;

constexpr std::uint64_t kSeed = 0x0A3B1C0DE2026ull;

using Layout    = juce::AudioProcessor::BusesLayout;
using Predicate = bool (*) (const Layout&);

struct Outcome
{
    bool pass = false;           // the real check met its threshold
    bool controlFails = false;   // the negative control failed, for its stated reason
};

tk::SplitMix64 rngFor (int ac) noexcept
{
    return tk::SplitMix64 (kSeed + 0x1000ull * static_cast<std::uint64_t> (ac));
}

void report (const char* id, const char* what, double measured, double threshold, bool pass)
{
    std::printf ("%s  %s\n      measured %.3e   threshold %.1e   %s\n",
                 id, what, measured, threshold, pass ? "PASS" : "** FAIL **");
}

void reportControl (const char* what, bool fails, const char* detail)
{
    if (fails)
        std::printf ("      control [%s] FAILS as required (measured %s)\n\n", what, detail);
    else
        std::printf ("      ** control [%s] DID NOT FAIL (measured %s) **\n\n", what, detail);
}

//==============================================================================
// AC-1  orderForChannelCount and the bus-layout predicate

Layout makeLayout (const juce::AudioChannelSet& in, const juce::AudioChannelSet& out)
{
    Layout l;
    l.inputBuses.add (in);
    l.outputBuses.add (out);
    return l;
}

// "Bottom-N-bit" set: ChannelType 1..q added to an empty set (what a host that
// only knows a channel COUNT hands over). 1..25 are all defined ChannelTypes.
juce::AudioChannelSet bottomBits (int q)
{
    juce::AudioChannelSet s;

    for (int t = 1; t <= q; ++t)
        s.addChannel (static_cast<juce::AudioChannelSet::ChannelType> (t));

    return s;
}

enum class Kind { Ambisonic, Quad, Discrete, BottomBits, Other };

struct LayoutCase
{
    Layout layout;
    int    expectedOrder;   // 1..7, or -1 = must be rejected
    Kind   kind;
};

std::vector<LayoutCase> makeLayoutCases()
{
    using Set = juce::AudioChannelSet;
    std::vector<LayoutCase> c;

    const auto same = [&c] (const Set& s, int order, Kind k) { c.push_back ({ makeLayout (s, s), order, k }); };

    // accepted
    for (int n = 1; n <= 7; ++n)
        same (Set::ambisonic (n), n, Kind::Ambisonic);

    same (Set::quadraphonic(), 1, Kind::Quad);

    for (int n = 1; n <= 7; ++n)
        same (Set::discreteChannels ((n + 1) * (n + 1)), n, Kind::Discrete);

    for (int q : { 4, 9, 16, 25 })
        same (bottomBits (q), ambi::orderForChannelCount (q) > 0 ? static_cast<int> (std::lround (std::sqrt (q))) - 1 : -1,
              Kind::BottomBits);

    // same size, different type on each side: size only, so accepted
    c.push_back ({ makeLayout (Set::quadraphonic(), Set::ambisonic (1)), 1, Kind::Other });
    c.push_back ({ makeLayout (Set::discreteChannels (16), Set::ambisonic (3)), 3, Kind::Other });

    // rejected: in != out
    c.push_back ({ makeLayout (Set::ambisonic (1), Set::ambisonic (2)), -1, Kind::Other });
    c.push_back ({ makeLayout (Set::ambisonic (3), Set::ambisonic (2)), -1, Kind::Other });
    c.push_back ({ makeLayout (Set::discreteChannels (4), Set::discreteChannels (9)), -1, Kind::Other });
    c.push_back ({ makeLayout (Set::ambisonic (3), Set::stereo()), -1, Kind::Other });
    c.push_back ({ makeLayout (Set::stereo(), Set::ambisonic (1)), -1, Kind::Other });

    // rejected: 2 -> 2, mono, named non-squares, order 0, disabled
    same (Set::stereo(), -1, Kind::Other);
    same (Set::mono(), -1, Kind::Other);
    same (Set::createLCR(), -1, Kind::Other);
    same (Set::create5point1(), -1, Kind::Other);
    same (Set::create7point1(), -1, Kind::Other);
    same (Set::create7point1point4(), -1, Kind::Other);
    same (Set::ambisonic (0), -1, Kind::Other);
    same (Set::disabled(), -1, Kind::Other);
    c.push_back ({ makeLayout (Set::ambisonic (1), Set::disabled()), -1, Kind::Other });
    c.push_back ({ makeLayout (Set::disabled(), Set::ambisonic (1)), -1, Kind::Other });

    // rejected: every non-square discrete count in 1..128, and 81 / 100 / 121
    for (int q = 1; q <= 128; ++q)
        if (ambi::orderForChannelCount (q) < 0)
            same (Set::discreteChannels (q), -1, Kind::Other);

    return c;
}

// The module's predicate.
bool predicateReal (const Layout& l) { return ambi::isSupportedLayout (l); }

// CONTROL: the obvious-but-wrong predicate, built on getAmbisonicOrder().
bool predicateViaAmbisonicOrder (const Layout& l)
{
    const auto in  = l.getMainInputChannelSet();
    const auto out = l.getMainOutputChannelSet();

    if (in.isDisabled() || out.isDisabled() || in.size() != out.size())
        return false;

    const int a = in.getAmbisonicOrder(), b = out.getAmbisonicOrder();
    return a >= 1 && a <= ambi::kMaxOrder && a == b;
}

struct PredicateTally
{
    int mismatches = 0;
    int quadRejected = 0, discreteRejected = 0, discreteTotal = 0, bottomRejected = 0;
};

PredicateTally runPredicate (const std::vector<LayoutCase>& cases, Predicate p)
{
    PredicateTally t;

    for (const auto& c : cases)
    {
        const bool want = c.expectedOrder > 0;
        const bool got  = p (c.layout);

        if (got != want)
            ++t.mismatches;

        if (c.kind == Kind::Discrete)   { ++t.discreteTotal; if (! got) ++t.discreteRejected; }
        if (c.kind == Kind::Quad && ! got)        ++t.quadRejected;
        if (c.kind == Kind::BottomBits && ! got)  ++t.bottomRejected;
    }

    return t;
}

Outcome ac1()
{
    int mismatches = 0;

    // orderForChannelCount over 0..128 against an independent rule.
    for (int q = 0; q <= 128; ++q)
    {
        int want = -1;
        for (int n = 1; n <= 7; ++n)
            if ((n + 1) * (n + 1) == q)
                want = n;

        if (ambi::orderForChannelCount (q) != want)
            ++mismatches;
    }

    const auto cases = makeLayoutCases();
    const auto real  = runPredicate (cases, predicateReal);
    mismatches += real.mismatches;

    // orderForLayout agrees with the expected order on every case.
    for (const auto& c : cases)
        if (ambi::orderForLayout (c.layout) != c.expectedOrder)
            ++mismatches;

    // defaultBuses: one in, one out, ambisonic (order), enabled; order clamped to [1, 7].
    for (int order = -1; order <= 9; ++order)
    {
        const auto bp   = ambi::defaultBuses (order);
        const auto want = juce::AudioChannelSet::ambisonic (std::clamp (order, 1, 7));

        const bool ok = bp.inputLayouts.size() == 1 && bp.outputLayouts.size() == 1
                        && bp.inputLayouts.getReference (0).defaultLayout == want
                        && bp.outputLayouts.getReference (0).defaultLayout == want
                        && bp.inputLayouts.getReference (0).isActivatedByDefault
                        && bp.outputLayouts.getReference (0).isActivatedByDefault;
        if (! ok)
            ++mismatches;
    }

    Outcome o;
    o.pass = mismatches == 0;

    char what[160];
    std::snprintf (what, sizeof (what),
                   "orderForChannelCount 0..128 + bus predicate over %d layouts + defaultBuses (mismatches)",
                   static_cast<int> (cases.size()));
    report ("AC-1", what, static_cast<double> (mismatches), 0.0, o.pass);

    const auto ctl = runPredicate (cases, predicateViaAmbisonicOrder);
    o.controlFails = ctl.mismatches > 0 && ctl.quadRejected == 1
                     && ctl.discreteTotal == 7 && ctl.discreteRejected == 7;

    char detail[160];
    std::snprintf (detail, sizeof (detail),
                   "%d mismatches: quad rejected %d/1, discrete rejected %d/%d, bottom-N-bit rejected %d/4",
                   ctl.mismatches, ctl.quadRejected, ctl.discreteRejected, ctl.discreteTotal, ctl.bottomRejected);
    reportControl ("predicate on getAmbisonicOrder()", o.controlFails, detail);
    return o;
}

//==============================================================================
// AC-2  plane wave reads e = s^2 (float block path)

Outcome ac2()
{
    auto rng = rngFor (2);
    constexpr int kDirs = 200;
    constexpr double kThreshold = 1.0e-6;

    double worst = 0.0;          // real check, relative
    double ctlWorst = 0.0;       // control vs s^2, relative
    double ctlVsPrediction = 0.0; // control vs s^2 / (N + 1), relative

    for (int N = 1; N <= 7; ++N)
    {
        const int Q = tk::shChannels (N);

        tk::Block<double> xd (Q, kDirs);
        std::vector<double> s2 (static_cast<std::size_t> (kDirs));

        for (int i = 0; i < kDirs; ++i)
        {
            const double s = rng.uniform (0.05, 2.0) * (rng.uniform() < 0.5 ? -1.0 : 1.0);
            const auto frame = tk::planeWave (N, tk::randomDirection (rng), s, tk::Norm::SN3D);

            for (int q = 0; q < Q; ++q)
                xd.at (q, i) = frame[static_cast<std::size_t> (q)];

            s2[static_cast<std::size_t> (i)] = s * s;
        }

        const auto x     = tk::toFloat (xd);
        const auto xPtrs = x.readPointers();

        tk::Block<float> Pn (N + 1, kDirs);
        auto pnWrite = Pn.writePointers();
        ambi::accumulateOrderPowers (xPtrs.data(), N, kDirs, pnWrite.data());
        const auto pnRead = Pn.readPointers();

        std::vector<float> e (static_cast<std::size_t> (kDirs)), e2 (static_cast<std::size_t> (kDirs));

        for (int Ndet = 0; Ndet <= N; ++Ndet)
        {
            // detector gains: 1 up to Ndet, 0 above
            float d[ambi::kNumOrders] {};
            for (int n = 0; n <= Ndet; ++n)
                d[n] = 1.0f;

            const float* dConst = d;
            ambi::fieldEnergy (pnRead.data(), dConst, N, kDirs, e.data());

            // per-sample-gain overload with the same (constant) gains
            tk::Block<float> dRamp (N + 1, kDirs);
            for (int n = 0; n <= N; ++n)
                std::fill (dRamp.channel (n), dRamp.channel (n) + kDirs, d[n]);
            const auto dPtrs = dRamp.readPointers();
            ambi::fieldEnergy (pnRead.data(), dPtrs.data(), N, kDirs, e2.data());

            for (int i = 0; i < kDirs; ++i)
            {
                const auto   k    = static_cast<std::size_t> (i);
                const double want = s2[k];
                worst = std::max (worst, std::abs (static_cast<double> (e[k]) - want) / want);
                worst = std::max (worst, std::abs (static_cast<double> (e2[k]) - want) / want);
            }
        }

        // CONTROL: the (2n+1) weights removed - plain mean square over the Q channels.
        for (int i = 0; i < kDirs; ++i)
        {
            float acc = 0.0f;
            for (int q = 0; q < Q; ++q)
                acc += x.at (q, i) * x.at (q, i);

            const double eCtl = static_cast<double> (acc) / Q;
            const double want = s2[static_cast<std::size_t> (i)];

            ctlWorst        = std::max (ctlWorst, std::abs (eCtl - want) / want);
            ctlVsPrediction = std::max (ctlVsPrediction, std::abs (eCtl * (N + 1) - want) / want);
        }
    }

    Outcome o;
    o.pass = worst <= kThreshold;
    report ("AC-2", "plane wave e = s^2, 200 directions, orders 1-7, every N_det 0..N, float blocks (relative)",
            worst, kThreshold, o.pass);

    // Fails for the stated reason: off by far more than the threshold AND reading s^2 / (N + 1).
    o.controlFails = ctlWorst > kThreshold && ctlVsPrediction <= 1.0e-5;

    char detail[160];
    std::snprintf (detail, sizeof (detail), "relative error %.3e; reads s^2/(N+1) to %.1e",
                   ctlWorst, ctlVsPrediction);
    reportControl ("(2n+1) weights removed", o.controlFails, detail);
    return o;
}

//==============================================================================
// AC-3  e and every P_n invariant under rotation (double path)

// Worst relative change of P_0..P_N, of e (all orders) and of e with the
// detector gains d, between x and xRot. swap34: CONTROL - ACN 3 and ACN 4
// exchanged before the measure (one channel moved across orders 1 and 2).
double invarianceError (int N, std::vector<double> x, std::vector<double> xRot, const double* d, bool swap34)
{
    if (swap34)
    {
        std::swap (x[3], x[4]);
        std::swap (xRot[3], xRot[4]);
    }

    double P[ambi::kNumOrders], PR[ambi::kNumOrders];
    ambi::accumulateOrderPowers (x.data(), N, P);
    ambi::accumulateOrderPowers (xRot.data(), N, PR);

    double worst = 0.0;
    for (int n = 0; n <= N; ++n)
        worst = std::max (worst, std::abs (PR[n] - P[n]) / P[n]);

    const double* ones = nullptr;
    const double e  = ambi::fieldEnergy (P, ones, N),  eR  = ambi::fieldEnergy (PR, ones, N);
    const double eD = ambi::fieldEnergy (P, d, N),     eDR = ambi::fieldEnergy (PR, d, N);

    worst = std::max (worst, std::abs (eR - e) / e);
    worst = std::max (worst, std::abs (eDR - eD) / eD);
    return worst;
}

Outcome ac3()
{
    auto rng = rngFor (3);
    constexpr int kRotations = 50;
    constexpr double kThreshold = 1.0e-12;

    double worst = 0.0, ctlWorst = 0.0;

    for (int N = 1; N <= 7; ++N)
    {
        const auto Q = static_cast<std::size_t> (tk::shChannels (N));

        const std::vector<std::vector<double>> scenes {
            tk::randomMultiSource (N, 5, rng, tk::Norm::SN3D),
            tk::diffuse (N, rng, tk::Norm::SN3D)
        };

        double d[ambi::kNumOrders] {};
        d[0] = 1.0;
        for (int n = 1; n <= N; ++n)
            d[n] = rng.uniform();

        for (int r = 0; r < kRotations; ++r)
        {
            const auto R3 = tk::haarRotation (rng);
            double R[ambi::kNumRotElems];
            ambi::ShRotation::build (R3.m, N, R);

            for (const auto& x : scenes)
            {
                std::vector<double> xRot (Q);
                ambi::ShRotation::apply (R, N, x.data(), xRot.data());

                worst = std::max (worst, invarianceError (N, x, xRot, d, false));

                if (N >= 2)
                    ctlWorst = std::max (ctlWorst, invarianceError (N, x, xRot, d, true));
            }
        }
    }

    Outcome o;
    o.pass = worst <= kThreshold;
    report ("AC-3", "e and every P_n under 50 Haar rotations, multi-source + diffuse, orders 1-7 (relative)",
            worst, kThreshold, o.pass);

    o.controlFails = ctlWorst > kThreshold;
    char detail[64];
    std::snprintf (detail, sizeof (detail), "%.3e", ctlWorst);
    reportControl ("ACN 3 <-> ACN 4 swapped before the measure", o.controlFails, detail);
    return o;
}

//==============================================================================
// AC-4  blocks 1-3 against O-simpleAmbisonics' ShRotator (float oracle)

Outcome ac4()
{
    auto rng = rngFor (4);
    constexpr int kTuples = 200;
    constexpr double kThreshold = 1.0e-6;

    OSimpleAmbisonics::dsp::ShRotator oracle;
    oracle.prepare();

    static_assert (OSimpleAmbisonics::dsp::kNumRotElems == ambi::numRotElems (3));

    double worst = 0.0, ctlWorst = 0.0;

    for (int t = 0; t < kTuples; ++t)
    {
        const auto yaw   = static_cast<float> (rng.uniform (-180.0, 180.0));
        const auto pitch = static_cast<float> (rng.uniform (-90.0, 90.0));
        const auto roll  = static_cast<float> (rng.uniform (-180.0, 180.0));

        float Rf[OSimpleAmbisonics::dsp::kNumRotElems];
        float R3f[3][3];
        oracle.build (yaw, pitch, roll, Rf, R3f);

        tk::Mat3 R3;
        ambi::ShRotation::fromYawPitchRoll (static_cast<double> (yaw), static_cast<double> (pitch),
                                            static_cast<double> (roll), R3.m);

        double R[ambi::kNumRotElems];
        ambi::ShRotation::build (R3.m, 3, R);

        // CONTROL: transposed R3 into build.
        const auto R3t = tk::transposed (R3);
        double Rt[ambi::kNumRotElems];
        ambi::ShRotation::build (R3t.m, 3, Rt);

        for (int k = 0; k < ambi::numRotElems (3); ++k)
        {
            worst    = std::max (worst,    std::abs (R[k]  - static_cast<double> (Rf[k])));
            ctlWorst = std::max (ctlWorst, std::abs (Rt[k] - static_cast<double> (Rf[k])));
        }
    }

    Outcome o;
    o.pass = worst <= kThreshold;
    report ("AC-4", "blocks 1-3 vs ShRotator.h (float oracle), 200 (yaw, pitch, roll) tuples (absolute)",
            worst, kThreshold, o.pass);

    o.controlFails = ctlWorst > kThreshold;
    char detail[64];
    std::snprintf (detail, sizeof (detail), "%.3e", ctlWorst);
    reportControl ("transposed R3 into build", o.controlFails, detail);
    return o;
}

//==============================================================================
// AC-5  equivariance R y(d) = y(R3 d), orders 1-7

Outcome ac5()
{
    auto rng = rngFor (5);
    constexpr int kRotations = 200, kDirs = 8;
    constexpr double kThreshold = 1.0e-12;

    double worst = 0.0, worstOrder7 = 0.0, ctlWorst = 0.0;

    for (int r = 0; r < kRotations; ++r)
    {
        const auto R3   = tk::haarRotation (rng);
        const auto dirs = tk::randomDirections (kDirs, rng);

        for (int N = 1; N <= 7; ++N)
        {
            const int Q = tk::shChannels (N);

            double R[ambi::kNumRotElems];
            ambi::ShRotation::build (R3.m, N, R);

            std::vector<double> dense (static_cast<std::size_t> (Q * Q));
            ambi::ShRotation::toDense (R, N, dense.data());

            double err = 0.0;

            for (auto norm : { tk::Norm::SN3D, tk::Norm::N3D })
            {
                // dense path
                err = std::max (err, tk::equivarianceError (dense.data(), N, R3, dirs.data(), kDirs, norm));

                // apply() path
                for (const auto& d : dirs)
                {
                    double y[tk::kTkMaxChannels], ry[tk::kTkMaxChannels], want[tk::kTkMaxChannels];
                    tk::evalSh (N, d, norm, y);
                    tk::evalSh (N, tk::mul (R3, d), norm, want);
                    ambi::ShRotation::apply (R, N, y, ry);
                    err = std::max (err, tk::maxAbsDiff (ry, want, Q));
                }
            }

            worst = std::max (worst, err);
            if (N == 7)
                worstOrder7 = std::max (worstOrder7, err);

            // CONTROL: the transposed dense matrix.
            const auto denseT = tk::transposedDense (dense.data(), Q);
            ctlWorst = std::max (ctlWorst, tk::equivarianceError (denseT.data(), N, R3, dirs.data(), kDirs, tk::Norm::N3D));
        }
    }

    Outcome o;
    o.pass = worst <= kThreshold;

    char what[160];
    std::snprintf (what, sizeof (what),
                   "|R y(d) - y(R3 d)|max, orders 1-7, 200 rotations x 8 directions, SN3D + N3D (order 7: %.3e)",
                   worstOrder7);
    report ("AC-5", what, worst, kThreshold, o.pass);

    o.controlFails = ctlWorst > kThreshold;
    char detail[64];
    std::snprintf (detail, sizeof (detail), "%.3e", ctlWorst);
    reportControl ("transposed dense matrix", o.controlFails, detail);
    return o;
}

//==============================================================================
// AC-6  orthogonality, composition, identity

// A LOCAL COPY of ShRotation::build's recursion (the header carries no test
// hook). flipOneW = false reproduces the module bit for bit (asserted in
// ac6); flipOneW = true flips the sign of the single w coefficient at
// (l, m, n) = (3, 1, 0) - the CONTROL.
double localP (int i, int a, int b, int l, const double* R) noexcept
{
    using ambi::rotIndex;
    const int lp = l - 1;

    if (b < l && b > -l)
        return R[rotIndex (1, i, 0)] * R[rotIndex (lp, a, b)];

    if (b == l)
        return R[rotIndex (1, i, 1)] * R[rotIndex (lp, a, l - 1)]
             - R[rotIndex (1, i, -1)] * R[rotIndex (lp, a, -l + 1)];

    return R[rotIndex (1, i, 1)] * R[rotIndex (lp, a, -l + 1)]
         + R[rotIndex (1, i, -1)] * R[rotIndex (lp, a, l - 1)];
}

void localBuild (const double R3[3][3], int order, double* R, bool flipOneW) noexcept
{
    using ambi::rotIndex;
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

                const double u = std::sqrt (static_cast<double> ((l + m) * (l - m)) / denom);
                const double v = 0.5 * std::sqrt (static_cast<double> ((1 + delta) * (l + am - 1) * (l + am)) / denom)
                                     * static_cast<double> (1 - 2 * delta);

                const int wNum = (l - am - 1) * (l - am);
                double    w    = wNum <= 0 ? 0.0
                                           : -0.5 * std::sqrt (static_cast<double> (wNum) / denom)
                                                  * static_cast<double> (1 - delta);

                if (flipOneW && l == 3 && m == 1 && n == 0)
                    w = -w;

                double acc = 0.0;

                if (u != 0.0)
                    acc += u * localP (0, m, n, l, R);

                double V;
                if (m == 0)
                    V = localP (1, 1, n, l, R) + localP (-1, -1, n, l, R);
                else if (m > 0)
                    V = localP (1, m - 1, n, l, R) * (m == 1 ? sqrt2 : 1.0)
                      - localP (-1, -m + 1, n, l, R) * (m == 1 ? 0.0 : 1.0);
                else
                    V = localP (1, m + 1, n, l, R) * (m == -1 ? 0.0 : 1.0)
                      + localP (-1, -m - 1, n, l, R) * (m == -1 ? sqrt2 : 1.0);
                acc += v * V;

                if (w != 0.0)
                {
                    const double W = m > 0 ? localP (1, m + 1, n, l, R) + localP (-1, -m - 1, n, l, R)
                                           : localP (1, m - 1, n, l, R) - localP (-1, -m + 1, n, l, R);
                    acc += w * W;
                }

                R[rotIndex (l, m, n)] = acc;
            }
}

Outcome ac6()
{
    auto rng = rngFor (6);
    constexpr int kRotations = 200;
    constexpr int N = 7, Q = 64;
    constexpr double kThreshold = 1.0e-13;

    double orthWorst = 0.0, compWorst = 0.0, ctlOrth = 0.0;
    int localCopyDiffers = 0;

    std::vector<double> dA (Q * Q), dB (Q * Q), dAB (Q * Q), dCtl (Q * Q);

    for (int r = 0; r < kRotations; ++r)
    {
        const auto qa = tk::haarQuaternion (rng);
        const auto qb = tk::haarQuaternion (rng);
        const auto qab = tk::normalised (tk::mul (qa, qb));

        tk::Mat3 A, B, AB;
        ambi::ShRotation::fromQuaternion (qa.w, qa.x, qa.y, qa.z, A.m);
        ambi::ShRotation::fromQuaternion (qb.w, qb.x, qb.y, qb.z, B.m);
        ambi::ShRotation::fromQuaternion (qab.w, qab.x, qab.y, qab.z, AB.m);

        double RA[ambi::kNumRotElems], RB[ambi::kNumRotElems], RAB[ambi::kNumRotElems];
        ambi::ShRotation::build (A.m, N, RA);
        ambi::ShRotation::build (B.m, N, RB);
        ambi::ShRotation::build (AB.m, N, RAB);

        ambi::ShRotation::toDense (RA, N, dA.data());
        ambi::ShRotation::toDense (RB, N, dB.data());
        ambi::ShRotation::toDense (RAB, N, dAB.data());

        orthWorst = std::max (orthWorst, tk::orthogonalityError (dA.data(), Q));
        orthWorst = std::max (orthWorst, tk::orthogonalityError (dB.data(), Q));

        const auto prod = tk::mulDense (dA.data(), dB.data(), Q);
        compWorst = std::max (compWorst, tk::maxAbsDiff (dAB.data(), prod.data(), Q * Q));

        // the local copy, unflipped, IS the module's recursion ...
        double RL[ambi::kNumRotElems];
        localBuild (A.m, N, RL, false);
        for (int k = 0; k < ambi::kNumRotElems; ++k)
            if (std::memcmp (&RL[k], &RA[k], sizeof (double)) != 0)
                ++localCopyDiffers;

        // ... and with one w sign flipped it is the CONTROL.
        double RC[ambi::kNumRotElems];
        localBuild (A.m, N, RC, true);
        ambi::ShRotation::toDense (RC, N, dCtl.data());
        ctlOrth = std::max (ctlOrth, tk::orthogonalityError (dCtl.data(), Q));
    }

    // identity: every stored element exactly 0 or 1, for every order.
    int identityInexact = 0;
    {
        const tk::Mat3 I;
        for (int order = 1; order <= 7; ++order)
        {
            double R[ambi::kNumRotElems];
            ambi::ShRotation::build (I.m, order, R);

            for (int l = 1; l <= order; ++l)
                for (int m = -l; m <= l; ++m)
                    for (int n = -l; n <= l; ++n)
                    {
                        const double want = m == n ? 1.0 : 0.0;
                        const double got  = R[ambi::rotIndex (l, m, n)];
                        if (! (got >= want && got <= want))
                            ++identityInexact;
                    }
        }
    }

    const double worst = std::max (orthWorst, compWorst);

    Outcome o;
    o.pass = worst <= kThreshold && identityInexact == 0;

    char what[200];
    std::snprintf (what, sizeof (what),
                   "order 7, 200 rotation pairs: |R R^T - I|max %.3e, |R(ab) - R(a)R(b)|max %.3e, identity inexact elements %d",
                   orthWorst, compWorst, identityInexact);
    report ("AC-6", what, worst, kThreshold, o.pass);

    // Stated reason: orthogonality breaks, and the only difference from the
    // module is the flipped sign (the unflipped copy is bit-identical).
    o.controlFails = ctlOrth > kThreshold && localCopyDiffers == 0;

    char detail[160];
    std::snprintf (detail, sizeof (detail), "|R R^T - I|max %.3e; unflipped local copy differs from the module in %d elements",
                   ctlOrth, localCopyDiffers);
    reportControl ("local recursion copy, w(3, 1, 0) sign flipped", o.controlFails, detail);
    return o;
}

//==============================================================================
// AC-7  against RotationGoldens.h

double goldenError (int goldenIndex, int rotationIndex)
{
    const auto& q = ambi::goldens::kGoldenQuat[rotationIndex];

    double R3[3][3];
    ambi::ShRotation::fromQuaternion (q[0], q[1], q[2], q[3], R3);

    double R[ambi::kNumRotElems];
    ambi::ShRotation::build (R3, ambi::goldens::kGoldenOrder, R);

    return tk::maxAbsDiff (R, ambi::goldens::kGolden[goldenIndex], ambi::kNumRotElems);
}

Outcome ac7()
{
    constexpr double kThreshold = 1.0e-12;
    static_assert (ambi::goldens::kGoldenElems == ambi::kNumRotElems && ambi::goldens::kGoldenOrder == ambi::kMaxOrder);

    double worst = 0.0;
    double ctlBest = 1.0e300;   // the SMALLEST mismatch over the five wrong pairings

    for (int k = 0; k < 5; ++k)
    {
        worst   = std::max (worst, goldenError (k, k));
        ctlBest = std::min (ctlBest, goldenError (k, (k + 1) % 5));   // CONTROL: golden k vs rotation k + 1
    }

    Outcome o;
    o.pass = worst <= kThreshold;
    report ("AC-7", "5 golden rotations, 679 elements each, orders 1-7 (absolute)", worst, kThreshold, o.pass);

    o.controlFails = ctlBest > kThreshold;
    char detail[96];
    std::snprintf (detail, sizeof (detail), "%.3e, the smallest of the 5 wrong pairings", ctlBest);
    reportControl ("golden k vs rotation k+1", o.controlFails, detail);
    return o;
}

//==============================================================================
// AC-8  per-order norm bound

Outcome ac8()
{
    auto rng = rngFor (8);
    constexpr int kTrials = 20;
    constexpr double kTolerance = 1.0e-9;

    const auto grid = tk::fibonacciGrid (480);

    // worst (quantity - bound); <= tolerance means the bound holds.
    double worstExcess = -1.0e300;
    // CONTROL: sqrt (e) as the bound - worst excess of each beam family over it.
    double ctlExcess[5] = { -1.0e300, -1.0e300, -1.0e300, -1.0e300, -1.0e300 };
    int frames = 0;

    for (int N = 1; N <= 7; ++N)
    {
        const int Q = tk::shChannels (N);

        for (int t = 0; t < kTrials; ++t)
        {
            const std::vector<std::vector<double>> scenes {
                tk::randomMultiSource (N, 1 + t % 6, rng, tk::Norm::SN3D),
                tk::antiphase (N, tk::randomDirection (rng), tk::randomDirection (rng), rng.uniform (0.1, 2.0), tk::Norm::SN3D),
                tk::antiphase (N, tk::randomDirection (rng), rng.uniform (0.1, 2.0), tk::Norm::SN3D),
                tk::diffuse (N, rng, tk::Norm::SN3D)
            };

            for (const auto& x : scenes)
            {
                ++frames;

                double P[ambi::kNumOrders];
                ambi::accumulateOrderPowers (x.data(), N, P);

                const double* ones  = nullptr;
                const double  bound = std::sqrt (ambi::maxOrderPower (P, N));
                const double  rootE = std::sqrt (ambi::fieldEnergy (P, ones, N));

                worstExcess = std::max (worstExcess, tk::maxAbs (x.data(), Q) - bound);
                worstExcess = std::max (worstExcess, rootE - bound);

                for (std::size_t b = 0; b < tk::kAllBeams.size(); ++b)
                {
                    const double beam = tk::maxBeamMagnitude (tk::kAllBeams[b], N, x.data(), tk::Norm::SN3D, grid);
                    worstExcess  = std::max (worstExcess, beam - bound);
                    ctlExcess[b] = std::max (ctlExcess[b], beam - rootE);
                }
            }
        }
    }

    Outcome o;
    o.pass = worstExcess <= kTolerance;

    char what[200];
    std::snprintf (what, sizeof (what),
                   "max_n sqrt(P_n) >= |x_q|, sqrt(e), 5 beam families on 480 points; %d frames, orders 1-7 (worst excess over the bound)",
                   frames);
    report ("AC-8", what, worstExcess, kTolerance, o.pass);

    // kAllBeams order: Basic, MaxRE, InPhase, Cardioid, Omni.
    static_assert (tk::kAllBeams[3] == tk::Beam::Cardioid && tk::kAllBeams[4] == tk::Beam::Omni);
    o.controlFails = ctlExcess[3] > kTolerance && ctlExcess[4] > kTolerance;

    char detail[160];
    std::snprintf (detail, sizeof (detail), "omni exceeds sqrt(e) by %.3e, cardioid by %.3e",
                   ctlExcess[4], ctlExcess[3]);
    reportControl ("sqrt(e) used as the bound", o.controlFails, detail);
    return o;
}

} // namespace

//==============================================================================
int main()
{
    std::printf ("ambi-core module tests (AC-1 ... AC-8), seed 0x%llX\n\n",
                 static_cast<unsigned long long> (kSeed));

    const Outcome results[] = { ac1(), ac2(), ac3(), ac4(), ac5(), ac6(), ac7(), ac8() };

    int passed = 0, controlsFailing = 0;
    for (const auto& r : results)
    {
        passed          += r.pass ? 1 : 0;
        controlsFailing += r.controlFails ? 1 : 0;
    }

    const bool ok = passed == 8 && controlsFailing == 8;
    std::printf ("RESULT: %d/8 checks met their threshold, %d/8 negative controls failed -> %s\n",
                 passed, controlsFailing, ok ? "OK" : "NOT OK");
    return ok ? 0 : 1;
}
