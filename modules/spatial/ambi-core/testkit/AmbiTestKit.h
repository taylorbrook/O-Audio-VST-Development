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

    ambi-core - AmbiTestKit (1.0.0)

    TEST-SIDE ONLY. This header lives outside cpp/ and is therefore never
    globbed into a plugin target. It allocates (std::vector) and is all double.
    It includes nothing from cpp/ on purpose: it is the independent reference
    the module headers are tested against, so it carries its own constants
    under distinct names (kTkMaxOrder, shChannels, ...) and can be included
    next to them without ambiguity.

    CONVENTIONS (AmbiX)
      Channel order   ACN: acn = n*n + n + m, n = 0..7, m = -n..n.
      Normalisation   SN3D or N3D (N3D = SN3D * sqrt(2n+1)), selected per call.
      No Condon-Shortley phase. m > 0 carries cos(m*az), m < 0 sin(|m|*az).
      Axes            x = front, y = LEFT, z = up.
                      d = (cos el cos az, cos el sin az, sin el), radians.
                      Order 1 is therefore (ACN 1, 2, 3) = (y, z, x).
      Rotation        ACTIVE: a source at d moves to R3 * d, and an SH rotation
                      matrix M satisfies  M * y(d) = y(R3 * d).
      Quaternion      (w, x, y, z), Hamilton product, unit length.
                      quatToMatrix(a * b) = quatToMatrix(a) * quatToMatrix(b).

    SH EVALUATOR
      Written independently of ShEncoder.h. With c = x + iy (unit d):
          Y_n^{+m} = K_n^m * Q_n^m(z) * Re(c^m)
          Y_n^{-m} = K_n^m * Q_n^m(z) * Im(c^m)
      where Q_n^m(z) = P_n^m(z) / (1 - z^2)^{m/2} is a polynomial in z, built by
          Q_m^m = (2m-1)!!,  Q_{m+1}^m = (2m+1) z Q_m^m,
          Q_n^m = ((2n-1) z Q_{n-1}^m - (n+m-1) Q_{n-2}^m) / (n-m)
      and K_n^m = sqrt((2 - delta_m0) (n-m)! / (n+m)!)  [* sqrt(2n+1) for N3D].
      No trigonometric call; exact at the poles.

    BEAMS
      A beam is a per-order weight a_n (n = 0..N). Steered to a look direction
      u it reads  p = sum_q a_{n(q)} * Y_q^{N3D}(u) * x_q^{N3D}.  Every family is
      normalised to sum_n a_n (2n+1) = 1, i.e. a unit plane wave from u reads 1.
          Basic     a_n = 1 / (N+1)^2
          MaxRE     a_n ~ P_n(cos(137.9 deg / (N + 1.51)))
          InPhase   a_n ~ N! (N+1)! / ((N+n+1)! (N-n)!)
          Cardioid  a_0 = 1/2, a_1 = 1/6, rest 0   (first order, any N >= 1)
          Omni      a_0 = 1, rest 0
      (same definitions as beam_weights in the Stage 0 numerics script).

  ==============================================================================
*/

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace ouaricon::ambi::testkit
{

// -- constants ----------------------------------------------------------------

inline constexpr int kTkMaxOrder    = 7;
inline constexpr int kTkMaxChannels = 64;
inline constexpr double kTkPi       = 3.14159265358979323846264338327950288;

enum class Norm { SN3D, N3D };

/** (N+1)^2. */
constexpr int shChannels (int order) noexcept { return (order + 1) * (order + 1); }

/** Order n of an ACN index (integer loop, no table, no sqrt). */
constexpr int shOrderOfAcn (int acn) noexcept
{
    int n = 0;
    while ((n + 1) * (n + 1) <= acn) ++n;
    return n;
}

/** sqrt(2n+1): the SN3D -> N3D factor of order n. */
inline double n3dFactor (int n) noexcept { return std::sqrt (2.0 * n + 1.0); }

// -- small linear algebra -----------------------------------------------------

struct Vec3 { double x = 0.0, y = 0.0, z = 0.0; };

/** Row-major 3x3. `m` converts to `const double[3][3]` for ShRotation::build. */
struct Mat3 { double m[3][3] = { { 1.0, 0.0, 0.0 }, { 0.0, 1.0, 0.0 }, { 0.0, 0.0, 1.0 } }; };

/** Unit quaternion, component order (w, x, y, z). */
struct Quat { double w = 1.0, x = 0.0, y = 0.0, z = 0.0; };

inline double dot (Vec3 a, Vec3 b) noexcept { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline double length (Vec3 a) noexcept { return std::sqrt (dot (a, a)); }
inline Vec3 negated (Vec3 a) noexcept { return { -a.x, -a.y, -a.z }; }

/** a / |a|; (1, 0, 0) for a zero vector. */
inline Vec3 normalised (Vec3 a) noexcept
{
    const double l = length (a);
    if (! (l > 0.0)) return { 1.0, 0.0, 0.0 };
    return { a.x / l, a.y / l, a.z / l };
}

/** Unit vector from azimuth / elevation in radians (az 0 = front, +pi/2 = left). */
inline Vec3 dirFromAzEl (double az, double el) noexcept
{
    return { std::cos (el) * std::cos (az), std::cos (el) * std::sin (az), std::sin (el) };
}

inline void azElFromDir (Vec3 d, double& az, double& el) noexcept
{
    d  = normalised (d);
    az = std::atan2 (d.y, d.x);
    el = std::asin (std::clamp (d.z, -1.0, 1.0));
}

inline Vec3 mul (const Mat3& a, Vec3 v) noexcept
{
    return { a.m[0][0] * v.x + a.m[0][1] * v.y + a.m[0][2] * v.z,
             a.m[1][0] * v.x + a.m[1][1] * v.y + a.m[1][2] * v.z,
             a.m[2][0] * v.x + a.m[2][1] * v.y + a.m[2][2] * v.z };
}

inline Mat3 mul (const Mat3& a, const Mat3& b) noexcept
{
    Mat3 r;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            r.m[i][j] = a.m[i][0] * b.m[0][j] + a.m[i][1] * b.m[1][j] + a.m[i][2] * b.m[2][j];
    return r;
}

inline Mat3 transposed (const Mat3& a) noexcept
{
    Mat3 r;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            r.m[i][j] = a.m[j][i];
    return r;
}

inline Quat normalised (Quat q) noexcept
{
    const double l = std::sqrt (q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z);
    if (! (l > 0.0)) return {};
    return { q.w / l, q.x / l, q.y / l, q.z / l };
}

/** Hamilton product a * b (apply b first, then a). */
inline Quat mul (Quat a, Quat b) noexcept
{
    return { a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z,
             a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
             a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
             a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w };
}

/** Active rotation matrix of a unit quaternion (v' = q v q*). The quaternion is
    NOT normalised here: pass a unit one. */
inline Mat3 quatToMatrix (Quat q) noexcept
{
    const double w = q.w, x = q.x, y = q.y, z = q.z;
    Mat3 r;
    r.m[0][0] = 1.0 - 2.0 * (y * y + z * z); r.m[0][1] = 2.0 * (x * y - z * w);       r.m[0][2] = 2.0 * (x * z + y * w);
    r.m[1][0] = 2.0 * (x * y + z * w);       r.m[1][1] = 1.0 - 2.0 * (x * x + z * z); r.m[1][2] = 2.0 * (y * z - x * w);
    r.m[2][0] = 2.0 * (x * z - y * w);       r.m[2][1] = 2.0 * (y * z + x * w);       r.m[2][2] = 1.0 - 2.0 * (x * x + y * y);
    return r;
}

// -- RNG ----------------------------------------------------------------------

/** splitmix64 (Steele, Lea, Flood 2014; public-domain reference constants). */
class SplitMix64
{
public:
    explicit constexpr SplitMix64 (std::uint64_t seed) noexcept : state (seed) {}

    constexpr std::uint64_t next() noexcept
    {
        std::uint64_t z = (state += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    }

    /** Uniform in [0, 1), 53 bits. */
    double uniform() noexcept { return static_cast<double> (next() >> 11) * (1.0 / 9007199254740992.0); }

    /** Uniform in [lo, hi). */
    double uniform (double lo, double hi) noexcept { return lo + (hi - lo) * uniform(); }

    /** Standard normal (Box-Muller, one value per call, no cached spare). */
    double normal() noexcept
    {
        const double u1 = 1.0 - uniform();          // (0, 1]
        const double u2 = uniform();
        return std::sqrt (-2.0 * std::log (u1)) * std::cos (2.0 * kTkPi * u2);
    }

private:
    std::uint64_t state;
};

/** Haar-uniform unit quaternion (four normals, normalised). */
inline Quat haarQuaternion (SplitMix64& rng) noexcept
{
    for (;;)
    {
        const double w = rng.normal(), x = rng.normal(), y = rng.normal(), z = rng.normal();
        const double l = std::sqrt (w * w + x * x + y * y + z * z);
        if (l > 1.0e-6) return { w / l, x / l, y / l, z / l };
    }
}

/** Haar-uniform rotation matrix. */
inline Mat3 haarRotation (SplitMix64& rng) noexcept { return quatToMatrix (haarQuaternion (rng)); }

/** Uniform direction on the sphere (z uniform in [-1, 1), az uniform). */
inline Vec3 randomDirection (SplitMix64& rng) noexcept
{
    const double z  = rng.uniform (-1.0, 1.0);
    const double az = rng.uniform (-kTkPi, kTkPi);
    const double c  = std::sqrt (std::max (0.0, 1.0 - z * z));
    return { c * std::cos (az), c * std::sin (az), z };
}

inline std::vector<Vec3> randomDirections (int count, SplitMix64& rng)
{
    std::vector<Vec3> d (static_cast<std::size_t> (count));
    for (auto& v : d) v = randomDirection (rng);
    return d;
}

/** Fibonacci (golden-angle) sphere grid: z_i = 1 - (2i+1)/n. Near-uniform, NOT an
    exact quadrature: use it for maxima and rE sums, not for integrals to 1e-12. */
inline std::vector<Vec3> fibonacciGrid (int count)
{
    std::vector<Vec3> g (static_cast<std::size_t> (count));
    const double golden = kTkPi * (3.0 - std::sqrt (5.0));
    for (int i = 0; i < count; ++i)
    {
        const double z  = 1.0 - (2.0 * i + 1.0) / count;
        const double c  = std::sqrt (std::max (0.0, 1.0 - z * z));
        const double az = golden * i;
        g[static_cast<std::size_t> (i)] = { c * std::cos (az), c * std::sin (az), z };
    }
    return g;
}

// -- spherical harmonics ------------------------------------------------------

/** Legendre polynomial P_n(x) by the three-term recurrence. */
inline double legendreP (int n, double x) noexcept
{
    if (n <= 0) return 1.0;
    double p0 = 1.0, p1 = x;
    for (int k = 2; k <= n; ++k)
    {
        const double p = ((2.0 * k - 1.0) * x * p1 - (k - 1.0) * p0) / k;
        p0 = p1; p1 = p;
    }
    return p1;
}

/** Real SH of direction d (normalised internally), ACN order, into
    out[0 .. (order+1)^2). order 0..7. */
inline void evalSh (int order, Vec3 d, Norm norm, double* out) noexcept
{
    d = normalised (d);
    double re = 1.0, im = 0.0;      // (x + iy)^m
    double dfact = 1.0;             // (2m-1)!!

    for (int m = 0; m <= order; ++m)
    {
        if (m > 0)
        {
            const double r = re * d.x - im * d.y;
            im = re * d.y + im * d.x;
            re = r;
            dfact *= 2.0 * m - 1.0;
        }

        double qm2 = 0.0, qm1 = 0.0;
        for (int n = m; n <= order; ++n)
        {
            double q;
            if (n == m)          q = dfact;
            else if (n == m + 1) q = (2.0 * m + 1.0) * d.z * dfact;
            else                 q = ((2.0 * n - 1.0) * d.z * qm1 - (n + m - 1.0) * qm2) / (n - m);
            qm2 = qm1; qm1 = q;

            double ratio = 1.0;     // (n-m)! / (n+m)!
            for (int k = n - m + 1; k <= n + m; ++k) ratio /= k;

            double k2 = (m == 0 ? 1.0 : 2.0) * ratio;
            if (norm == Norm::N3D) k2 *= 2.0 * n + 1.0;
            const double kq = std::sqrt (k2) * q;

            out[n * n + n + m] = kq * re;
            if (m > 0) out[n * n + n - m] = kq * im;
        }
    }
}

inline void evalSh (int order, double az, double el, Norm norm, double* out) noexcept
{
    evalSh (order, dirFromAzEl (az, el), norm, out);
}

inline std::vector<double> sh (int order, Vec3 d, Norm norm)
{
    std::vector<double> y (static_cast<std::size_t> (shChannels (order)));
    evalSh (order, d, norm, y.data());
    return y;
}

// -- scenes: one SH frame -----------------------------------------------------

/** s * y(d). */
inline std::vector<double> planeWave (int order, Vec3 d, double amplitude, Norm norm)
{
    auto y = sh (order, d, norm);
    for (auto& v : y) v *= amplitude;
    return y;
}

/** sum_k gains[k] * y(dirs[k]). */
inline std::vector<double> multiSource (int order, const std::vector<Vec3>& dirs,
                                        const std::vector<double>& gains, Norm norm)
{
    const auto q = static_cast<std::size_t> (shChannels (order));
    std::vector<double> x (q, 0.0), y (q);
    for (std::size_t k = 0; k < dirs.size(); ++k)
    {
        evalSh (order, dirs[k], norm, y.data());
        const double g = k < gains.size() ? gains[k] : 1.0;
        for (std::size_t i = 0; i < q; ++i) x[i] += g * y[i];
    }
    return x;
}

/** `count` uniform random directions with standard-normal gains. */
inline std::vector<double> randomMultiSource (int order, int count, SplitMix64& rng, Norm norm)
{
    const auto dirs = randomDirections (count, rng);
    std::vector<double> gains (static_cast<std::size_t> (count));
    for (auto& g : gains) g = rng.normal();
    return multiSource (order, dirs, gains, norm);
}

/** s * (y(a) - y(b)): two sources in antiphase. W cancels exactly. */
inline std::vector<double> antiphase (int order, Vec3 a, Vec3 b, double amplitude, Norm norm)
{
    return multiSource (order, { a, b }, { amplitude, -amplitude }, norm);
}

/** Antipodal antiphase pair s * (y(d) - y(-d)): every even order cancels. */
inline std::vector<double> antiphase (int order, Vec3 d, double amplitude, Norm norm)
{
    return antiphase (order, d, negated (d), amplitude, norm);
}

/** Diffuse-field frame: independent standard normals per channel in N3D, i.e.
    gain 1/sqrt(2n+1) per channel in SN3D. */
inline std::vector<double> diffuse (int order, SplitMix64& rng, Norm norm)
{
    const int q = shChannels (order);
    std::vector<double> x (static_cast<std::size_t> (q));
    for (int i = 0; i < q; ++i)
    {
        const double g = norm == Norm::SN3D ? 1.0 / n3dFactor (shOrderOfAcn (i)) : 1.0;
        x[static_cast<std::size_t> (i)] = g * rng.normal();
    }
    return x;
}

// -- scenes: multichannel blocks ----------------------------------------------

/** channels x samples, channel-contiguous. */
template <typename T>
struct Block
{
    int channels = 0;
    int samples  = 0;
    std::vector<T> data;

    Block() = default;
    Block (int numChannels, int numSamples)
        : channels (numChannels), samples (numSamples),
          data (static_cast<std::size_t> (numChannels) * static_cast<std::size_t> (numSamples), T (0)) {}

    T*       channel (int q) noexcept       { return data.data() + static_cast<std::size_t> (q) * static_cast<std::size_t> (samples); }
    const T* channel (int q) const noexcept { return data.data() + static_cast<std::size_t> (q) * static_cast<std::size_t> (samples); }

    T&       at (int q, int i) noexcept       { return channel (q)[i]; }
    const T& at (int q, int i) const noexcept { return channel (q)[i]; }

    /** Row pointers, valid while this Block is alive and not resized/moved.
        `.data()` is a `const T* const*` (the FieldEnergy.h input type). */
    std::vector<const T*> readPointers() const
    {
        std::vector<const T*> p (static_cast<std::size_t> (channels));
        for (int q = 0; q < channels; ++q) p[static_cast<std::size_t> (q)] = channel (q);
        return p;
    }

    std::vector<T*> writePointers()
    {
        std::vector<T*> p (static_cast<std::size_t> (channels));
        for (int q = 0; q < channels; ++q) p[static_cast<std::size_t> (q)] = channel (q);
        return p;
    }

    /** Sample i of every channel as one SH frame. */
    std::vector<T> frame (int i) const
    {
        std::vector<T> f (static_cast<std::size_t> (channels));
        for (int q = 0; q < channels; ++q) f[static_cast<std::size_t> (q)] = at (q, i);
        return f;
    }
};

inline Block<float> toFloat (const Block<double>& b)
{
    Block<float> f (b.channels, b.samples);
    for (std::size_t i = 0; i < b.data.size(); ++i) f.data[i] = static_cast<float> (b.data[i]);
    return f;
}

/** `numSamples` standard normals. */
inline std::vector<double> gaussianNoise (int numSamples, SplitMix64& rng)
{
    std::vector<double> s (static_cast<std::size_t> (numSamples));
    for (auto& v : s) v = rng.normal();
    return s;
}

/** x[q][i] = sum_k y_q(dirs[k]) * signals[k][i]. Every signal must hold at
    least numSamples values. */
inline Block<double> encodeSources (int order, const std::vector<Vec3>& dirs,
                                    const std::vector<std::vector<double>>& signals,
                                    int numSamples, Norm norm)
{
    const int q = shChannels (order);
    Block<double> b (q, numSamples);
    std::vector<double> y (static_cast<std::size_t> (q));
    for (std::size_t k = 0; k < dirs.size() && k < signals.size(); ++k)
    {
        evalSh (order, dirs[k], norm, y.data());
        for (int c = 0; c < q; ++c)
        {
            double* dst = b.channel (c);
            const double g = y[static_cast<std::size_t> (c)];
            for (int i = 0; i < numSamples; ++i) dst[i] += g * signals[k][static_cast<std::size_t> (i)];
        }
    }
    return b;
}

/** One plane wave carrying `signal` from d. */
inline Block<double> planeWaveBlock (int order, Vec3 d, const std::vector<double>& signal, Norm norm)
{
    return encodeSources (order, { d }, { signal }, static_cast<int> (signal.size()), norm);
}

/** `count` uniform random directions, each with independent Gaussian noise. */
inline Block<double> multiSourceBlock (int order, int count, int numSamples, SplitMix64& rng, Norm norm)
{
    const auto dirs = randomDirections (count, rng);
    std::vector<std::vector<double>> sig (static_cast<std::size_t> (count));
    for (auto& s : sig) s = gaussianNoise (numSamples, rng);
    return encodeSources (order, dirs, sig, numSamples, norm);
}

/** (y(a) - y(b)) * signal. */
inline Block<double> antiphaseBlock (int order, Vec3 a, Vec3 b, const std::vector<double>& signal, Norm norm)
{
    std::vector<double> inv (signal);
    for (auto& v : inv) v = -v;
    return encodeSources (order, { a, b }, { signal, inv }, static_cast<int> (signal.size()), norm);
}

/** Independent Gaussian noise on every channel, N3D unit variance
    (SN3D: gain 1/sqrt(2n+1)). */
inline Block<double> diffuseBlock (int order, int numSamples, SplitMix64& rng, Norm norm)
{
    const int q = shChannels (order);
    Block<double> b (q, numSamples);
    for (int c = 0; c < q; ++c)
    {
        const double g = norm == Norm::SN3D ? 1.0 / n3dFactor (shOrderOfAcn (c)) : 1.0;
        double* dst = b.channel (c);
        for (int i = 0; i < numSamples; ++i) dst[i] = g * rng.normal();
    }
    return b;
}

// -- beams --------------------------------------------------------------------

enum class Beam { Basic, MaxRE, InPhase, Cardioid, Omni };

inline constexpr std::array<Beam, 5> kAllBeams { Beam::Basic, Beam::MaxRE, Beam::InPhase, Beam::Cardioid, Beam::Omni };

constexpr const char* beamName (Beam b) noexcept
{
    switch (b)
    {
        case Beam::Basic:    return "basic";
        case Beam::MaxRE:    return "max-rE";
        case Beam::InPhase:  return "in-phase";
        case Beam::Cardioid: return "cardioid";
        case Beam::Omni:     return "omni";
    }
    return "?";
}

/** Per-order weights a_0..a_order (entries above `order` are 0), normalised to
    sum_n a_n (2n+1) = 1. */
inline std::array<double, kTkMaxOrder + 1> beamOrderWeights (Beam beam, int order) noexcept
{
    std::array<double, kTkMaxOrder + 1> a {};
    const auto fact = [] (int k) { double f = 1.0; for (int i = 2; i <= k; ++i) f *= i; return f; };

    switch (beam)
    {
        case Beam::Basic:
            for (int n = 0; n <= order; ++n) a[static_cast<std::size_t> (n)] = 1.0;
            break;
        case Beam::MaxRE:
        {
            const double c = std::cos ((137.9 / (order + 1.51)) * kTkPi / 180.0);
            for (int n = 0; n <= order; ++n) a[static_cast<std::size_t> (n)] = legendreP (n, c);
            break;
        }
        case Beam::InPhase:
            for (int n = 0; n <= order; ++n)
                a[static_cast<std::size_t> (n)] = fact (order) * fact (order + 1) / (fact (order + n + 1) * fact (order - n));
            break;
        case Beam::Cardioid:
            a[0] = 0.5;
            if (order >= 1) a[1] = 0.5 / 3.0;
            return a;       // already normalised for order >= 1 (0.5 + 3 * 1/6)
        case Beam::Omni:
            a[0] = 1.0;
            return a;
    }

    double sum = 0.0;
    for (int n = 0; n <= order; ++n) sum += a[static_cast<std::size_t> (n)] * (2.0 * n + 1.0);
    for (int n = 0; n <= order; ++n) a[static_cast<std::size_t> (n)] /= sum;
    return a;
}

/** Steering vector w (length (order+1)^2) such that the beam output for an SH
    frame x in normalisation `signalNorm` is the plain dot product sum_q w[q] x[q]. */
inline void beamSteeringVector (Beam beam, int order, Vec3 look, Norm signalNorm, double* w) noexcept
{
    const auto a = beamOrderWeights (beam, order);
    evalSh (order, look, Norm::N3D, w);
    const int q = shChannels (order);
    for (int i = 0; i < q; ++i)
    {
        const int n = shOrderOfAcn (i);
        w[i] *= a[static_cast<std::size_t> (n)] * (signalNorm == Norm::SN3D ? n3dFactor (n) : 1.0);
    }
}

/** Beam output for one frame. */
inline double beamOutput (Beam beam, int order, Vec3 look, const double* x, Norm signalNorm) noexcept
{
    double w[kTkMaxChannels];
    beamSteeringVector (beam, order, look, signalNorm, w);
    double p = 0.0;
    const int q = shChannels (order);
    for (int i = 0; i < q; ++i) p += w[i] * x[i];
    return p;
}

/** max over the grid of |beam output| for one frame. */
inline double maxBeamMagnitude (Beam beam, int order, const double* x, Norm signalNorm,
                                const std::vector<Vec3>& grid) noexcept
{
    double mx = 0.0;
    for (const auto& u : grid) mx = std::max (mx, std::abs (beamOutput (beam, order, u, x, signalNorm)));
    return mx;
}

// -- metrics ------------------------------------------------------------------

inline double maxAbs (const double* a, int n) noexcept
{
    double m = 0.0;
    for (int i = 0; i < n; ++i) m = std::max (m, std::abs (a[i]));
    return m;
}

inline double maxAbsDiff (const double* a, const double* b, int n) noexcept
{
    double m = 0.0;
    for (int i = 0; i < n; ++i) m = std::max (m, std::abs (a[i] - b[i]));
    return m;
}

/** out = M * in, M row-major q x q. in and out must not alias. */
inline void applyDense (const double* M, int q, const double* in, double* out) noexcept
{
    for (int r = 0; r < q; ++r)
    {
        double acc = 0.0;
        for (int c = 0; c < q; ++c) acc += M[r * q + c] * in[c];
        out[r] = acc;
    }
}

/** Row-major q x q transpose. */
inline std::vector<double> transposedDense (const double* M, int q)
{
    std::vector<double> t (static_cast<std::size_t> (q) * static_cast<std::size_t> (q));
    for (int r = 0; r < q; ++r)
        for (int c = 0; c < q; ++c)
            t[static_cast<std::size_t> (c * q + r)] = M[r * q + c];
    return t;
}

/** Row-major q x q product a * b. */
inline std::vector<double> mulDense (const double* a, const double* b, int q)
{
    std::vector<double> r (static_cast<std::size_t> (q) * static_cast<std::size_t> (q), 0.0);
    for (int i = 0; i < q; ++i)
        for (int k = 0; k < q; ++k)
        {
            const double v = a[i * q + k];
            if (v == 0.0) continue;
            for (int j = 0; j < q; ++j) r[static_cast<std::size_t> (i * q + j)] += v * b[k * q + j];
        }
    return r;
}

/** max |M M^T - I|. */
inline double orthogonalityError (const double* M, int q) noexcept
{
    double worst = 0.0;
    for (int i = 0; i < q; ++i)
        for (int j = 0; j < q; ++j)
        {
            double acc = 0.0;
            for (int k = 0; k < q; ++k) acc += M[i * q + k] * M[j * q + k];
            worst = std::max (worst, std::abs (acc - (i == j ? 1.0 : 0.0)));
        }
    return worst;
}

/** Equivariance error of a dense (order+1)^2-square SH rotation matrix M:
    max over the directions and channels of |M y(d) - y(R3 d)| (active
    convention). Valid for either normalisation (a rotation block acts within
    one order). */
inline double equivarianceError (const double* M, int order, const Mat3& R3,
                                 const Vec3* dirs, int numDirs, Norm norm) noexcept
{
    const int q = shChannels (order);
    double y[kTkMaxChannels], ry[kTkMaxChannels], want[kTkMaxChannels];
    double worst = 0.0;
    for (int k = 0; k < numDirs; ++k)
    {
        evalSh (order, dirs[k], norm, y);
        evalSh (order, mul (R3, dirs[k]), norm, want);
        applyDense (M, q, y, ry);
        worst = std::max (worst, maxAbsDiff (ry, want, q));
    }
    return worst;
}

/** |a.b| / (|a| |b|): 1 for collinear vectors (either sign), 0 if either is zero. */
inline double collinearity (const double* a, const double* b, int n) noexcept
{
    double ab = 0.0, aa = 0.0, bb = 0.0;
    for (int i = 0; i < n; ++i) { ab += a[i] * b[i]; aa += a[i] * a[i]; bb += b[i] * b[i]; }
    if (! (aa > 0.0) || ! (bb > 0.0)) return 0.0;
    return std::abs (ab) / std::sqrt (aa * bb);
}

/** Per-order power P_n = sum over the channels of order n of x_q^2, n = 0..order,
    in whatever normalisation x is in. */
inline void orderPowers (int order, const double* x, double* Pn) noexcept
{
    for (int n = 0; n <= order; ++n)
    {
        double acc = 0.0;
        for (int m = -n; m <= n; ++m) { const double v = x[n * n + n + m]; acc += v * v; }
        Pn[n] = acc;
    }
}

inline std::vector<double> orderPowers (int order, const double* x)
{
    std::vector<double> p (static_cast<std::size_t> (order + 1));
    orderPowers (order, x, p.data());
    return p;
}

/** Reference field energy of an SN3D frame with detector order detOrder <= order:
    e = sum_{n<=detOrder} (2n+1) P_n / sum_{n<=detOrder} (2n+1). A plane wave of
    amplitude s reads s^2 for every detOrder. */
inline double fieldEnergySn3d (int order, int detOrder, const double* xSn3d) noexcept
{
    double Pn[kTkMaxOrder + 1];
    orderPowers (order, xSn3d, Pn);
    double num = 0.0, den = 0.0;
    for (int n = 0; n <= std::min (order, detOrder); ++n) { num += (2.0 * n + 1.0) * Pn[n]; den += 2.0 * n + 1.0; }
    return num / den;
}

/** Per-order norm bound max_n sqrt(P_n) of an SN3D frame. */
inline double maxOrderNorm (int order, const double* xSn3d) noexcept
{
    double Pn[kTkMaxOrder + 1];
    orderPowers (order, xSn3d, Pn);
    double mx = 0.0;
    for (int n = 0; n <= order; ++n) mx = std::max (mx, Pn[n]);
    return std::sqrt (mx);
}

/** Energy vector rE of a frame, from a basic (unweighted) decode to the grid:
    rE = sum_g p_g^2 u_g / sum_g p_g^2. The direction is normalised(rE), its
    length is |rE|. Returns (0, 0, 0) for a silent frame. */
inline Vec3 rEVector (int order, const double* x, Norm signalNorm, const std::vector<Vec3>& grid) noexcept
{
    Vec3 acc; double den = 0.0;
    for (const auto& u : grid)
    {
        const double p  = beamOutput (Beam::Basic, order, u, x, signalNorm);
        const double p2 = p * p;
        acc.x += p2 * u.x; acc.y += p2 * u.y; acc.z += p2 * u.z; den += p2;
    }
    if (! (den > 0.0)) return {};
    return { acc.x / den, acc.y / den, acc.z / den };
}

/** Index of the first sample with |x| > threshold, or -1. */
template <typename T>
int firstIndexAbove (const T* x, int numSamples, T threshold) noexcept
{
    for (int i = 0; i < numSamples; ++i)
        if (std::abs (x[i]) > threshold) return i;
    return -1;
}

/** firstIndexAbove for every channel of a block. */
template <typename T>
std::vector<int> impulseIndices (const Block<T>& b, T threshold)
{
    std::vector<int> idx (static_cast<std::size_t> (b.channels));
    for (int q = 0; q < b.channels; ++q)
        idx[static_cast<std::size_t> (q)] = firstIndexAbove (b.channel (q), b.samples, threshold);
    return idx;
}

} // namespace ouaricon::ambi::testkit
