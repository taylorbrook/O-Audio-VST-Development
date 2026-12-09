/*
   This file is part of O-AnalogSaturation, an Ouaricon Audio plugin.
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

    O-AnalogSaturation - circuit-level saturation models (v2.0.0)

    Four solver structs, one per MODEL. No JUCE dependency, so the render
    harness and tests/render-harness/circuit-driver.cpp include this file
    directly.

    Every model has the same three calls:

        prepare (osRate)   constants for the rate the model runs at (the
                           oversampled rate), then reset(). Arithmetic only: no
                           allocation, no locks, so it may run on the audio
                           thread when QUALITY changes.
        reset()            back to the quiescent point. Silence in then gives
                           exactly 0 out.
        tick (x)           one sample. x is the DRIVEN input (input * drive
                           gain); the result is the pure wet signal on the same
                           scale the v1.9 curves used.

    State and arithmetic are double. None of the solvers has a stability clamp:
    each has a structural reason it cannot diverge, given at the struct.

    CIRCUIT_MODELS_COUNTERS=1 (defined by the test targets only) adds iteration
    counters. Without it they compile to nothing.

  ==============================================================================
*/

#pragma once

#include <algorithm>
#include <cmath>

namespace circuit
{

enum ModelIndex { kMagnetic = 0, kTube = 1, kTransformer = 2, kDiode = 3 };   // MODEL parameter order

#if CIRCUIT_MODELS_COUNTERS
struct Counters
{
    long solves = 0, iterations = 0, nonConverged = 0, fallbacks = 0;
    int maxIterations = 0, maxSubSteps = 0;

    void note (int it, bool converged) noexcept
    {
        ++solves;
        iterations += it;
        maxIterations = std::max (maxIterations, it);
        if (! converged) ++nonConverged;
    }
    void clear() noexcept { *this = Counters(); }
};
inline Counters counters[4];
#define CIRCUIT_COUNT(model, it, converged) ::circuit::counters[model].note ((it), (converged))
#define CIRCUIT_COUNT_FALLBACK(model)       (++::circuit::counters[model].fallbacks)
#define CIRCUIT_COUNT_SUBSTEPS(model, n)    (::circuit::counters[model].maxSubSteps = std::max (::circuit::counters[model].maxSubSteps, (n)))
/** Multiplies every Newton tolerance. The driver sets it far below 1 to render a
    tight reference and measure what the shipped tolerances cost. */
inline double toleranceScale = 1.0;
#define CIRCUIT_TOL(t) ((t) * ::circuit::toleranceScale)
#else
#define CIRCUIT_TOL(t) (t)
#define CIRCUIT_COUNT(model, it, converged) ((void) (it), (void) (converged))
#define CIRCUIT_COUNT_FALLBACK(model)       ((void) 0)
#define CIRCUIT_COUNT_SUBSTEPS(model, n)    ((void) (n))
#endif

constexpr double kPi = 3.14159265358979323846;

//==============================================================================
/** DIODE: series R into a shunt C with an antiparallel Shockley pair across it.

        C dv/dt = (Vin - v) / R - 2 Is sinh (v / nVt)

    Trapezoidal rule, scalar Newton on  g v + 2 Is sinh (v / nVt) = b.

    The root has the sign of b and is no larger than the linear (no diode)
    solution b / g, so it is bracketed by [0, b / g] for free. Two starts:

      fast   the last two solutions extrapolated. Used when it lies inside the
             bracket; given up as soon as an iterate leaves the bracket or
             kFastCap iterations have not converged.
      bound  the smaller in magnitude of the linear and the static (no linear
             term) solutions. Both lie on the far side of the root, where the
             residual is monotone and convex, so the iteration approaches from
             one side and cannot overshoot. This is the guarantee; the fast
             start only saves iterations.

    Germanium-range saturation current: a silicon pair has a far harder knee
    than the curve this model replaces. The ceiling is the diode's log law. */
struct Diode
{
    static constexpr double R = 2200.0, C = 4.7e-9, Is = 2.4e-6, nVt = 0.0453;
    static constexpr double Vs = 0.207;      // volts per driven unit
    static constexpr int kFastCap = 3, cap = 8;
    static constexpr int kIterationLimit = kFastCap + cap;
    // Step size at which the iteration stops. Newton converges quadratically, so
    // the error left after a step dv is about dv^2 / (2 nVt): 1e-11 V here.
    static constexpr double tol = 1.0e-6;    // volts

    void prepare (double osRate) noexcept
    {
        T = 1.0 / osRate;
        g = 2.0 * C / T + 1.0 / R;
        gm = 2.0 * C / T - 1.0 / R;
        invG = 1.0 / g;
        reset();
    }

    void reset() noexcept { v1 = v2 = u1 = i1 = 0.0; }

    double tick (double x) noexcept
    {
        constexpr double invR = 1.0 / R, invN = 1.0 / nVt;
        const double u = x * Vs;
        const double b = v1 * gm + (u + u1) * invR - i1;
        const double lin = b * invG;

        double v = 2.0 * v1 - v2, s = 0.0, c = 2.0 * Is, dv = 0.0;
        int it = 0;
        bool converged = false;

        if (v * lin >= 0.0 && std::abs (v) <= std::abs (lin))
        {
            while (it < kFastCap)
            {
                const double e = std::exp (v * invN), ei = 1.0 / e;
                s = Is * (e - ei); c = Is * (e + ei);
                dv = (g * v + s - b) / (g + c * invN);
                v -= dv;
                ++it;
                if (std::abs (dv) < CIRCUIT_TOL (tol)) { converged = true; break; }
                if (v * lin < 0.0 || std::abs (v) > std::abs (lin)) break;
            }
        }

        if (! converged)
        {
            const double sat = nVt * std::asinh (b / (2.0 * Is));
            v = std::abs (lin) < std::abs (sat) ? lin : sat;
            const int limit = it + cap;
            while (it < limit)
            {
                const double e = std::exp (v * invN), ei = 1.0 / e;
                s = Is * (e - ei); c = Is * (e + ei);
                dv = (g * v + s - b) / (g + c * invN);
                v -= dv;
                ++it;
                if (std::abs (dv) < CIRCUIT_TOL (tol)) { converged = true; break; }
            }
        }
        CIRCUIT_COUNT (kDiode, it, converged);

        // Diode current at the new v, from the last evaluation (one step dv back):
        // second-order Taylor, exact to (dv / nVt)^3.
        v2 = v1; v1 = v; u1 = u;
        i1 = s - c * invN * dv + 0.5 * s * invN * invN * dv * dv;
        return v * (1.0 / Vs);
    }

private:
    double T = 0.0, g = 0.0, gm = 0.0, invG = 0.0, v1 = 0.0, v2 = 0.0, u1 = 0.0, i1 = 0.0;
};

//==============================================================================
/** TRANSFORMER: bounded line driver into a flux-domain core.

        u = 0.8 tanh (x / 0.8)                         the amplifier driving the winding
        d(lam)/dt = u - wL lam (1 + (lam / lamS)^4)    core flux; output = d(lam)/dt

    The core saturates on FLUX, the integral of the winding voltage, so low
    frequencies saturate earlier than highs: a sine of driven amplitude 1 reaches
    saturation at kSatHz. The wL lam term is the magnetising leak, which also
    keeps the integrator from drifting. Trapezoidal rule, scalar Newton started
    from the smaller of the linear and the saturated solutions: an outer bound,
    so convergence is monotone.

    The core alone is not usable as the model (linear in the mid band, and
    unbounded): in hardware the amplifier in front of the transformer sets the
    ceiling, and that is what the driver stage is. */
struct Transformer
{
    static constexpr double kDriverCeiling = 0.8;
    static constexpr double kLeakHz = 10.0, kSatHz = 120.0;
    static constexpr int cap = 4;
    static constexpr double tol = 1.0e-12;   // flux units (lamS is 1.3e-3)

    void prepare (double osRate) noexcept
    {
        h = 0.5 / osRate;
        wL = 2.0 * kPi * kLeakHz;
        lamS = 1.0 / (2.0 * kPi * kSatHz);
        reset();
    }

    void reset() noexcept { lam = f1 = 0.0; }

    double tick (double x) noexcept
    {
        const double u = kDriverCeiling * std::tanh (x / kDriverCeiling);
        const double b = lam + h * (u + f1), kw = h * wL;       // l + kw l (1 + (l / lamS)^4) = b

        double l = b / (1.0 + kw);
        const double sat = lamS * std::pow (std::abs (b) / (kw * lamS), 0.2);
        if (sat < std::abs (l)) l = std::copysign (sat, b);

        int it = 0;
        bool converged = false;
        while (it < cap)
        {
            const double q = l / lamS, q2 = q * q, p = q2 * q2;
            const double dl = (l + kw * l * (1.0 + p) - b) / (1.0 + kw * (1.0 + 5.0 * p));
            l -= dl;
            ++it;
            if (std::abs (dl) < CIRCUIT_TOL (tol)) { converged = true; break; }
        }
        CIRCUIT_COUNT (kTransformer, it, converged);

        const double q = l / lamS, q2 = q * q;
        lam = l;
        f1 = u - wL * l * (1.0 + q2 * q2);
        return f1;
    }

private:
    double h = 0.0, wL = 0.0, lamS = 1.0, lam = 0.0, f1 = 0.0;
};

//==============================================================================
/** MAGNETIC: the complete Jiles-Atherton model in its algebraic-state form.

        M = (1 - c) Mirr + c Man (H + alpha M)
        dMirr/dH = gate * D / (delta k - alpha D),   D = Man - Mirr,   gate = (delta D > 0)

    Differentiating M gives the full J-A equation, including the
    1 / (1 - alpha c dMan/dH) factor. Only Mirr is a state.

    The model is rate-independent, so it is integrated along H, not time: up to
    kMaxSubSteps sub-steps per sample on linearly interpolated H, each a
    theta-method step with theta = max (1/2, 1 - k / |h|). That is trapezoidal
    while the step is short against k and slides toward backward Euler for longer
    steps, so the amplification factor never goes negative and Mirr stays inside
    the hull of its old value and Man. It therefore cannot leave +/-Ms, and there
    is no clamp on dH, on dM/dH or on M.

    The gate kink is resolved without iterating across it: gate-on candidate,
    else gate-off, else land on the anhysteretic curve. */
struct Magnetic
{
    static constexpr double Ms = 1.0, a = 0.319, alpha = 0.01, k = 0.230, c = 0.60;
    static constexpr int kMaxSubSteps = 8, cap = 3;
    static constexpr double hMax = 0.5 * k;
    static constexpr double tol = 1.0e-10;

    void prepare (double) noexcept { reset(); }
    void reset() noexcept { Mirr = M = Hp = 0.0; }

    double tick (double H) noexcept
    {
        const double dH = H - Hp;
        if (dH != 0.0)
        {
            const double d = dH > 0.0 ? 1.0 : -1.0;
            const int N = std::max (1, std::min (kMaxSubSteps, (int) std::ceil (std::abs (dH) / hMax)));
            CIRCUIT_COUNT_SUBSTEPS (kMagnetic, N);
            const double h = dH / N, th = std::max (0.5, 1.0 - k / std::abs (h));
            const double hk = h * th / (d * k);
            double H0 = Hp;

            for (int s = 0; s < N; ++s)
            {
                const double H1 = H0 + h;
                const double man0 = anhysteretic (H0), man1 = anhysteretic (H1);
                const double expl = Mirr + h * (1.0 - th) * rate (man0 - Mirr, d);

                // gate-on candidate: Newton on F(x) = x - expl - h th rate (man1 - x)
                double xg = (expl + hk * man1) / (1.0 + hk);
                int it = 0;
                bool converged = false;
                while (it < cap)
                {
                    const double D = man1 - xg, den = d * k - alpha * D;
                    const double dx = (xg - expl - h * th * D / den) / (1.0 + h * th * (d * k) / (den * den));
                    xg -= dx;
                    ++it;
                    if (std::abs (dx) < CIRCUIT_TOL (tol)) { converged = true; break; }
                }
                CIRCUIT_COUNT (kMagnetic, it, converged);

                if (d * (man1 - xg) > 0.0)        Mirr = xg;     // still chasing Man: accept
                else if (d * (man1 - expl) <= 0.0) Mirr = expl;   // gate closed over the whole step
                else                               Mirr = man1;   // crossed inside the step: land on Man
                H0 = H1;
            }
            M = (1.0 - c) * Mirr + c * anhysteretic (H);
        }
        Hp = H;
        return M;
    }

private:
    /** Man at field H, with the alpha M term taken from the last output sample
        (one fixed-point pass; three differ by 0.0003 dB). */
    double anhysteretic (double H) const noexcept
    {
        const double q = (H + alpha * M) / a;
        if (std::abs (q) < 1.0e-3) return Ms * (q / 3.0 - q * q * q / 45.0);
        return Ms * (1.0 / std::tanh (q) - 1.0 / q);
    }
    static double rate (double D, double d) noexcept { return d * D > 0.0 ? D / (d * k - alpha * D) : 0.0; }

    double Mirr = 0.0, M = 0.0, Hp = 0.0;
};

//==============================================================================
/** TUBE: a Koren 12AX7 common-cathode stage.

    Grid stopper Rg with a fixed grid capacitance (Miller), smooth grid
    conduction, plate load Rp from B+, cathode Rk1 || Ck1 in series with
    Rk2 || Ck2 (the small section is the presence shelf), output coupling at
    kCouplingHz. The asymmetry (grid conduction one way, cutoff the other) and
    the bias shift on the cathode capacitor come from the circuit.

    The grid and cathode networks are linear, so trapezoidal companions reduce
    the stage to a 2x2 Newton on (Vgk, Vpk) with an analytic Jacobian,
    step-limited. Starts, in order:

      1. the last four solutions extrapolated (cubic), kFastCap iterations.
         (Driven hard the stage sits pinned in cutoff or grid conduction for most
         of each cycle while the input swings by hundreds of volts, and the
         solution barely moves: this start then lands in one iteration.)
      2. the previous solution, or when the no-current grid voltage has moved
         more than 0.5 V the best of three candidates (previous, cutoff,
         plate-bottomed), cap iterations.
      3. a nested bracketed solve (bisection-guarded Newton on a monotone
         residual), which always lands.

    So every sample ends on a converged solution. 3 is the guarantee; 1 and 2
    only save iterations.

    Newton stops on step size (tolGrid, tolPlate). The currents at the solution
    are then the last evaluation carried across that closing step by its own
    Jacobian, so a sample that converges at once costs one evaluation.

    Rg must stay large: with a small stopper the grid current at +36 dB lifts
    the cathode above B+ and the output collapses. */
struct Tube
{
    static constexpr double mu = 100.0, Ex = 1.4, Kg1 = 1060.0, Kp = 600.0, Kvb = 300.0;   // Koren 12AX7
    static constexpr double Vb = 300.0, Rp = 100.0e3, Rg = 68.0e3, Cm = 150.0e-12;
    static constexpr double Rk1 = 1200.0, Ck1 = 22.0e-6, Rk2 = 330.0, Ck2 = 220.0e-9;
    static constexpr double Rgi = 2000.0, Vgam = 0.0, wg = 0.15;                           // grid conduction
    static constexpr double kCouplingHz = 8.0;
    static constexpr double Vs = 3.32, Go = 0.0243;       // volts per driven unit at the grid; output gain
    static constexpr int kFastCap = 2, cap = 8;
    static constexpr int kIterationLimit = kFastCap + cap;                                 // before the nested solve
    static constexpr double gridStepLimit = 4.0, plateStepLimit = 60.0;
    // Step sizes at which the iteration stops. Newton converges quadratically, so
    // the error left after a grid step d is about d^2 / (2 wg): 3e-8 V here.
    static constexpr double tolGrid = 1.0e-4, tolPlate = 1.0e-2;                           // volts

    void prepare (double osRate) noexcept
    {
        T = 1.0 / osRate;
        Gg = 2.0 * Cm / T + 1.0 / Rg;   Ggm = 2.0 * Cm / T - 1.0 / Rg;   invGg = 1.0 / Gg;
        rk1 = 1.0 / (2.0 * Ck1 / T + 1.0 / Rk1); Gk1m = 2.0 * Ck1 / T - 1.0 / Rk1;
        rk2 = 1.0 / (2.0 * Ck2 / T + 1.0 / Rk2); Gk2m = 2.0 * Ck2 / T - 1.0 / Rk2;
        rk = rk1 + rk2;
        hpR = 1.0 - 2.0 * kPi * kCouplingHz / osRate;

        // DC operating point: capacitors open, input 0. Rate-independent.
        Vgk = -1.5; Vpk = 200.0;
        // Two passes: the second starts on the first's solution, so its closing
        // first-order correction is exact to rounding.
        int it = 0;
        double ip = 0.0, ig = 0.0;
        solve (0.0, Rg, Rk1 + Rk2, 0.0, 60, it, ip, ig);
        solve (0.0, Rg, Rk1 + Rk2, 0.0, 60, it, ip, ig);
        opVgk = Vgk; opVpk = Vpk;
        opIp = ip; opIg = ig;
        reset();
    }

    void reset() noexcept
    {
        Vgk = g1 = g2 = g3 = opVgk; Vpk = p1 = p2 = p3 = opVpk;
        Vk1 = Rk1 * (opIp + opIg); Vk2 = Rk2 * (opIp + opIg);
        Vg = -Rg * opIg; Ig1 = opIg; Ik1 = opIp + opIg; u1 = 0.0;
        Vp0 = Vb - Rp * opIp;
        vg0Prev = Vg - (Vk1 + Vk2);      // the no-current grid voltage at rest
        hpX = hpY = 0.0;
        atRest = true;
    }

    double tick (double x) noexcept
    {
        // At the quiescent point with no input the stage stays there. Returning
        // before the solve keeps silence exactly 0 (the solve would leave rounding
        // noise near 1e-15).
        if (atRest)
        {
            if (x == 0.0) return 0.0;
            atRest = false;
        }

        const double u = x * Vs;
        const double hg = Vg * Ggm + (u + u1) * (1.0 / Rg) - Ig1;
        const double hk1 = Vk1 * Gk1m + Ik1, hk2 = Vk2 * Gk2m + Ik1;
        const double bk = hk1 * rk1 + hk2 * rk2;

        // The no-current ("cutoff") grid voltage is an upper bound on Vgk.
        const double vg0 = hg * invGg - bk;
        const bool bigMove = std::abs (vg0 - vg0Prev) > 0.5;
        vg0Prev = vg0;

        const double lastG = Vgk, lastP = Vpk;
        int it = 0;
        double ip = 0.0, ig = 0.0;

        Vgk = 4.0 * (lastG + g2) - 6.0 * g1 - g3;   // cubic through the last four solutions
        Vpk = 4.0 * (lastP + p2) - 6.0 * p1 - p3;
        bool converged = solve (hg, invGg, rk, bk, kFastCap, it, ip, ig);
        g3 = g2; g2 = g1; g1 = lastG; p3 = p2; p2 = p1; p1 = lastP;

        if (! converged)
        {
            Vgk = lastG; Vpk = lastP;
            if (bigMove)
            {
                const double ips = (Vb - bk) / (Rp + rk), q = (invGg + rk) / Rgi;
                const double cg[3] = { lastG, vg0, (vg0 - rk * ips + Vgam * q) / (1.0 + q) };
                const double cp[3] = { lastP, Vb - bk, 2.0 };
                double best = 1.0e300;
                int bi = 0;
                for (int i = 0; i < 3; ++i)
                {
                    double ci, dg, dp, gi, di;
                    koren (cg[i], cp[i], ci, dg, dp);
                    grid (cg[i], gi, di);
                    const double r1 = cg[i] - ((hg - gi) * invGg - rk * (ci + gi) - bk);
                    const double r2 = cp[i] - (Vb - Rp * ci - rk * (ci + gi) - bk);
                    const double r = std::abs (r1) + std::abs (r2) / 60.0;
                    if (r < best) { best = r; bi = i; }
                }
                Vgk = cg[bi]; Vpk = cp[bi];
            }
            int more = 0;
            converged = solve (hg, invGg, rk, bk, cap, more, ip, ig);
            it += more;
        }

        if (! converged)
        {
            Vgk = lastG; Vpk = lastP;
            it += nested (hg, Gg, rk, bk);
            converged = true;
            CIRCUIT_COUNT_FALLBACK (kTube);
            double dg, dp, di;
            koren (Vgk, Vpk, ip, dg, dp);
            grid (Vgk, ig, di);
        }
        CIRCUIT_COUNT (kTube, it, converged);

        const double ik = ip + ig;
        Vk1 = (hk1 + ik) * rk1;
        Vk2 = (hk2 + ik) * rk2;
        Vg = (hg - ig) * invGg; Ig1 = ig; Ik1 = ik; u1 = u;

        const double vp = Vb - Rp * ip - Vp0;
        hpY = vp - hpX + hpR * hpY;
        hpX = vp;
        return -hpY * (Go / Vs);    // the stage inverts; back to input polarity
    }

    // Read by the driver to print the operating point.
    double opGridVolts() const noexcept    { return opVgk; }
    double opPlateVolts() const noexcept   { return Vb - Rp * opIp; }
    double opPlateCurrent() const noexcept { return opIp; }

private:
    /** Koren plate current and its partial derivatives. One exp: the soft-plus
        and its slope share it, and far into cutoff the soft-plus is its series. */
    static void koren (double vgk, double vpk, double& ip, double& dg, double& dp) noexcept
    {
        // Deep cutoff, decided before the square root: for |vpk| < 400 V, z is below
        // Kp (1 / mu + vgk / 400), and under -40 the plate current is below 1e-27 A.
        if (vgk < -30.0 && std::abs (vpk) < 400.0) { ip = dg = dp = 0.0; return; }

        const double invS = 1.0 / std::sqrt (Kvb + vpk * vpk), z = Kp * (1.0 / mu + vgk * invS);
        double L, sig;
        if (z > 30.0) { L = z; sig = 1.0; }
        else if (z < -40.0) { ip = dg = dp = 0.0; return; }
        else
        {
            const double e = std::exp (z);
            L = e < 1.0e-3 ? e * (1.0 - e * (0.5 - e * (1.0 / 3.0))) : std::log (1.0 + e);   // series exact to e^3 / 4
            sig = e / (1.0 + e);
        }
        const double E1 = vpk * (1.0 / Kp) * L;
        if (E1 <= 0.0) { ip = dg = dp = 0.0; return; }
        const double p = std::exp ((Ex - 1.0) * std::log (E1)) * (2.0 / Kg1);                // E1^(Ex - 1)
        ip = p * E1;
        const double dIdE = Ex * p;
        dg = dIdE * vpk * sig * invS;
        dp = dIdE * (L * (1.0 / Kp) - vpk * vpk * sig * vgk * (invS * invS * invS));
    }

    /** Smooth grid-conduction diode: current and conductance. */
    static void grid (double vgk, double& ig, double& d) noexcept
    {
        const double z = (vgk - Vgam) * (1.0 / wg);
        if (z > 30.0)  { ig = (vgk - Vgam) * (1.0 / Rgi); d = 1.0 / Rgi; return; }
        if (z < -40.0) { ig = d = 0.0; return; }                                         // below 1e-21 A
        const double e = std::exp (z);
        if (e < 1.0e-3)                                                                  // series exact to e^3
        {
            ig = (wg / Rgi) * e * (1.0 - e * (0.5 - e * (1.0 / 3.0)));
            d = (1.0 / Rgi) * e * (1.0 - e * (1.0 - e));
            return;
        }
        ig = (wg / Rgi) * std::log (1.0 + e);
        d = e / (1.0 + e) * (1.0 / Rgi);
    }

    /** 2x2 Newton for companion values: Vg = (cg - Ig) rg, Vk = rkk (Ip + Ig) + bk
        (rg is the grid companion's resistance, 1 / gg).
        On convergence ip and ig are the currents at the solution: the last
        evaluation carried across the closing step by its own Jacobian (first
        order; the remainder is second order in a step already under tolerance). */
    bool solve (double cg, double rg, double rkk, double bk, int maxIt, int& itOut, double& ipOut, double& igOut) noexcept
    {
        int it = 0;
        bool converged = false;
        while (it < maxIt)
        {
            double ip, dg, dp, ig, di;
            koren (Vgk, Vpk, ip, dg, dp);
            grid (Vgk, ig, di);
            const double vk = rkk * (ip + ig) + bk;
            const double r1 = Vgk - ((cg - ig) * rg - vk);
            const double r2 = Vpk - (Vb - Rp * ip - vk);
            const double j11 = 1.0 + di * rg + rkk * (dg + di), j12 = rkk * dp;
            const double j21 = (Rp + rkk) * dg + rkk * di, j22 = 1.0 + (Rp + rkk) * dp;
            const double invDet = 1.0 / (j11 * j22 - j12 * j21);
            double d1 = (r1 * j22 - r2 * j12) * invDet, d2 = (j11 * r2 - j21 * r1) * invDet;
            const double lim = std::max (std::abs (d1) * (1.0 / gridStepLimit), std::abs (d2) * (1.0 / plateStepLimit));
            if (lim > 1.0) { d1 /= lim; d2 /= lim; }
            Vgk -= d1; Vpk -= d2;
            ++it;
            if (std::abs (d1) < CIRCUIT_TOL (tolGrid) && std::abs (d2) < CIRCUIT_TOL (tolPlate))
            {
                ipOut = ip - dg * d1 - dp * d2;
                igOut = ig - di * d1;
                converged = true;
                break;
            }
        }
        itOut = it;
        return converged;
    }

    /** Plate voltage for a given Vgk. The residual is monotone in Vpk, so a
        bracketed Newton always lands. Also returns dIp/dVgk along that curve. */
    double plate (double vgk, double ig, double di, double rkk, double bk, double& ip, double& dTot, int& n) const noexcept
    {
        double lo = -50.0, hi = Vb + 50.0, v = std::min (hi, std::max (lo, Vpk)), dg = 0.0, dp = 0.0;
        for (int i = 0; i < 40; ++i)
        {
            koren (vgk, v, ip, dg, dp);
            ++n;
            const double r = v - (Vb - (Rp + rkk) * ip - rkk * ig - bk);
            if (r > 0.0) hi = v; else lo = v;
            double vn = v - r / (1.0 + (Rp + rkk) * dp);
            if (! (vn > lo && vn < hi)) vn = 0.5 * (lo + hi);
            if (std::abs (vn - v) < 1.0e-6) { v = vn; break; }
            v = vn;
        }
        koren (vgk, v, ip, dg, dp);
        const double dv = -((Rp + rkk) * dg + rkk * di) / (1.0 + (Rp + rkk) * dp);
        dTot = dg + dp * dv;
        return v;
    }

    /** Fallback: bracketed Newton on Vgk with the plate solved inside. */
    int nested (double cg, double gg, double rkk, double bk) noexcept
    {
        int n = 0;
        double hi = cg / gg - bk, lo = hi - 1.0, ig = 0.0, di = 0.0, ip = 0.0, dT = 0.0, vp = Vpk, dr = 1.0;
        const auto residual = [&] (double v)
        {
            grid (v, ig, di);
            vp = plate (v, ig, di, rkk, bk, ip, dT, n);
            dr = 1.0 + di / gg + rkk * (dT + di);
            return v - ((cg - ig) / gg - rkk * (ip + ig) - bk);
        };
        double step = 1.0;
        for (int i = 0; i < 60 && residual (lo) > 0.0; ++i) { step *= 2.0; lo = hi - step; }
        double v = std::min (hi, std::max (lo, Vgk));
        for (int i = 0; i < 60; ++i)
        {
            const double r = residual (v);
            if (r > 0.0) hi = v; else lo = v;
            double vn = v - r / dr;
            if (! (vn > lo && vn < hi)) vn = 0.5 * (lo + hi);
            if (std::abs (vn - v) < 1.0e-7) { v = vn; break; }
            v = vn;
        }
        residual (v);
        Vgk = v; Vpk = vp;
        return n;
    }

    double T = 0.0, Gg = 0.0, Ggm = 0.0, invGg = 0.0, rk1 = 0.0, Gk1m = 0.0, rk2 = 0.0, Gk2m = 0.0, rk = 0.0, hpR = 0.0;
    double opVgk = 0.0, opVpk = 0.0, opIp = 0.0, opIg = 0.0;
    double Vg = 0.0, Vk1 = 0.0, Vk2 = 0.0, Ig1 = 0.0, Ik1 = 0.0, u1 = 0.0, Vgk = 0.0, Vpk = 0.0, Vp0 = 0.0;
    double g1 = 0.0, g2 = 0.0, g3 = 0.0, p1 = 0.0, p2 = 0.0, p3 = 0.0;   // the solutions before the last, for the extrapolated start
    double vg0Prev = 0.0, hpX = 0.0, hpY = 0.0;
    bool atRest = true;
};

} // namespace circuit
