/*
   This file is part of O-Emulator, an Ouaricon Audio plugin.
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

    O-Emulator — AgeModel (Stage 2, Task 16 — noise bed + video buzz, v1.12.0)

    Hardware-condition bed, HOST rate, wet path only (ARCHITECTURE "Age
    Model"): injected by the engine AFTER the pipeline/crossfader output so
    hiss and hum ride ON TOP of the signal (never dulled by the output LP,
    never doubled during a console crossfade — one bed, one wet path).

      noise: white -> one-pole LP 6 kHz, −78 dB (age just past 5 %) to
             −48 dB (100 %); OFF at age <= 5 % (the 20 ms control smoothing
             ramps the gate edge). The white-fed stage is NORMALIZED for the
             host rate (pattern_noise_bed_level_is_rate_dependent): a one-pole
             LP'd white stream has output variance sigma²·a/(2−a) with
             a = 1−exp(−2π·6k/fs) — rate-dependent — so the white input is
             scaled by sqrt of the 48 kHz reference ratio, computed in
             prepare(). Level calibration folds in the 48 kHz bed RMS
             (0.577 white RMS · sqrt(a48/(2−a48)) ≈ 0.353 -> kNoiseCal).

      buzz:  v1.12.0 — VIDEO buzz, not mains hum (consoles are crystal-
             clocked and their audio picks up the TV signal, not the wall):
               · frame-rate pulse at 59.94 Hz (NTSC field rate, 60/1.001),
                 harmonics k = 1..N weighted r^k, summed in CLOSED FORM —
                 Re[z(1 − z^N)/(1 − z)], z = r·e^{iθ} — so the train is
                 band-limited by construction (no harmonic above N·59.94 Hz,
                 N = 125 -> 7.49 kHz, fewer if 0.45·fs is lower) at O(1) per
                 sample. r^N = −40 dB: a peaky pulse, −16 dB by 3 kHz.
               · line whine at 15 734.264 Hz (4.5 MHz / 286, the NTSC line
                 rate), −15 dB in power re the pulse; dropped where it would
                 sit above 0.45·fs.
             The pair is RMS-normalized (prepare) so the dB map is the old
             one: −80 -> −54 dB across the age range, common to both
             channels. The ≤ 1.11.0 60/120/180 Hz mains stack survives only
             behind legacyHumForTest (negative control).

    v1.0.1: the bed is PROGRAM-DEPENDENT — the engine hands processChunk two
    envelope scales (hiss / hum, [0, 1]) that multiply the age-derived gains,
    so the bed breathes with the wet signal (companding-noise behaviour) and
    digital silence stays silent. The engine owns the follower; this class
    stays a pure gain stage over its own generators.

    RNG discipline (pattern_rng_stream_interleave_blocksize / L116): one
    xorshift32 stream PER PURPOSE — noiseL and noiseR here, drift owns its
    own stream in ConsoleEngine (≤ 1.11.0 / legacy only; v1.12.0 retires the
    drift) — each consumed UNCONDITIONALLY every sample
    from this phase's introduction, so the GENERATORS are a pure function of
    the absolute sample index (block-size invariant). The rendered bed is
    envelope-scaled since v1.0.1, so it no longer cancels in wet-minus-dry
    subtractions — harness probes measure it in a post-burst release window
    instead of under silence.

  ==============================================================================
*/

#pragma once

#include <juce_audio_basics/juce_audio_basics.h>   // juce::Decibels
#include <juce_core/juce_core.h>

#include <cmath>
#include <cstdint>

namespace oemu
{

class AgeModel
{
public:
    /** Negative control: the ≤ 1.11.0 60/120/180 Hz mains hum stack in place
        of the v1.12.0 video buzz. Set before prepare. */
    static inline bool legacyHumForTest = false;

    static constexpr double kFrameHz = 60.0 / 1.001;          // 59.94 Hz NTSC field rate
    static constexpr double kLineHz  = 4.5e6 / 286.0;          // 15 734.264 Hz NTSC line rate
    static constexpr int    kBuzzHarmonics = 125;              // 125 · 59.94 = 7.49 kHz
    static constexpr double kBuzzRolloffAtTop = 0.01;          // r^N = −40 dB
    static constexpr double kWhineDbRePulse = -15.0;           // power ratio, whine : pulse

    void prepare (double hostRate)
    {
        humInc = 60.0 / hostRate;

        // ── Video buzz (v1.12.0) ────────────────────────────────────────────
        buzzInc  = kFrameHz / hostRate;
        whineInc = kLineHz / hostRate;

        buzzN = juce::jmin (kBuzzHarmonics,
                            (int) std::floor (0.45 * hostRate / kFrameHz));
        buzzN = juce::jmax (1, buzzN);
        buzzR = std::pow (kBuzzRolloffAtTop, 1.0 / (double) kBuzzHarmonics);
        buzzRN1 = std::pow (buzzR, (double) (buzzN + 1));
        buzzRN2 = buzzRN1 * buzzR;

        // Pulse power: Σ r^2k / 2 over k = 1..N (cosine partials).
        double pulsePow = 0.0;
        for (int k = 1; k <= buzzN; ++k)
            pulsePow += 0.5 * std::pow (buzzR, 2.0 * k);

        const bool whineFits = kLineHz < 0.45 * hostRate;
        const double whinePowWanted = pulsePow * std::pow (10.0, kWhineDbRePulse / 10.0);
        whineAmp = whineFits ? std::sqrt (2.0 * whinePowWanted) : 0.0;   // sine power = A²/2

        const double totalPow = pulsePow + (whineFits ? whinePowWanted : 0.0);
        buzzNorm = (float) (1.0 / std::sqrt (totalPow));

        lpCoeff = (float) (1.0 - std::exp (-juce::MathConstants<double>::twoPi
                                           * 6000.0 / hostRate));

        // Rate-invariant bed level: scale the WHITE input so the LP output
        // variance matches the 48 kHz reference (normalize ONLY the
        // white-fed stage).
        const double aRef = 1.0 - std::exp (-juce::MathConstants<double>::twoPi
                                            * 6000.0 / 48000.0);
        const double vRef = aRef / (2.0 - aRef);
        const double v    = (double) lpCoeff / (2.0 - (double) lpCoeff);
        noiseNorm = (float) std::sqrt (vRef / v);

        reset();
    }

    void reset() noexcept
    {
        // Fixed distinct seeds, re-seeded here and nowhere else.
        noiseStateL = 0x9E3779B9u;
        noiseStateR = 0x7F4A7C15u;
        lpL = lpR = 0.0f;
        humPhase = 0.0;
        buzzPhase = 0.0;
        whinePhase = 0.0;
    }

    /** Adds the bed to one chunk in place. `agePct` is the engine's already
        chunk-rate-smoothed age value; `hissScale` / `buzzScale` are the
        engine's program-envelope scales in [0, 1] (v1.0.1 — the bed rides
        the signal, silence stays silent). The RNG streams and every
        oscillator phase advance UNCONDITIONALLY regardless of all three. */
    void processChunk (float* l, float* r, int n, float agePct,
                       float hissScale, float buzzScale) noexcept
    {
        // Gain targets, computed per chunk from the smoothed age (the 20 ms
        // smoothing upstream makes the <=5 % gate edge a ramp, not a step).
        float noiseGain = 0.0f;
        if (agePct > 5.0f)
        {
            const float db = -78.0f + (agePct - 5.0f) * (30.0f / 95.0f);
            noiseGain = juce::Decibels::decibelsToGain (db) * kNoiseCal * hissScale;
        }

        const float buzzDb = -80.0f + juce::jlimit (0.0f, 100.0f, agePct) * 0.26f;
        const float buzzGain = (agePct > 5.0f)
                                   ? juce::Decibels::decibelsToGain (buzzDb)
                                         * (legacyHumForTest ? kHumCal : buzzNorm) * buzzScale
                                   : 0.0f;

        for (int i = 0; i < n; ++i)
        {
            // Unconditional stream consumption (L116/L110).
            const float wl = nextWhite (noiseStateL) * noiseNorm;
            const float wr = nextWhite (noiseStateR) * noiseNorm;

            lpL += lpCoeff * (wl - lpL);
            lpR += lpCoeff * (wr - lpR);

            const float buzz = legacyHumForTest ? nextLegacyHum() : nextBuzz();

            l[i] += noiseGain * lpL + buzzGain * buzz;
            r[i] += noiseGain * lpR + buzzGain * buzz;
        }
    }

#if OUARICON_RENDER_HARNESS
    int getBuzzHarmonicsForTest() const noexcept { return buzzN; }
    bool hasWhineForTest() const noexcept { return whineAmp > 0.0; }
#endif

private:
    /** Band-limited 59.94 Hz pulse + 15.734 kHz line whine, unit RMS.
        Σ_{k=1..N} r^k cos kθ = [r cosθ − r² − r^{N+1} cos (N+1)θ
                                 + r^{N+2} cos Nθ] / (1 − 2r cosθ + r²).
        r < 1 keeps the denominator >= (1 − r)², so there is no singular
        point; N·phase is wrapped before the cosine so the high-order terms
        keep full double precision. */
    float nextBuzz() noexcept
    {
        buzzPhase += buzzInc;
        if (buzzPhase >= 1.0)
            buzzPhase -= 1.0;

        whinePhase += whineInc;
        if (whinePhase >= 1.0)
            whinePhase -= 1.0;

        constexpr double twoPi = juce::MathConstants<double>::twoPi;

        const double nPh  = (double) buzzN * buzzPhase;
        const double c1   = std::cos (twoPi * buzzPhase);
        const double cN   = std::cos (twoPi * (nPh - std::floor (nPh)));
        const double cN1  = std::cos (twoPi * (nPh + buzzPhase - std::floor (nPh + buzzPhase)));

        const double num = buzzR * c1 - buzzR * buzzR - buzzRN1 * cN1 + buzzRN2 * cN;
        const double den = 1.0 - 2.0 * buzzR * c1 + buzzR * buzzR;

        const double whine = whineAmp * std::sin (twoPi * whinePhase);

        return (float) (num / den + whine);
    }

    /** ≤ 1.11.0 mains stack (negative control), bit-identical to the old
        per-sample arithmetic: 60/120/180 Hz from one sin/cos pair. */
    float nextLegacyHum() noexcept
    {
        humPhase += humInc;
        if (humPhase >= 1.0)
            humPhase -= 1.0;

        //   sin2x = 2·sinx·cosx,  sin3x = sinx·(3 − 4·sin²x)
        const double w = juce::MathConstants<double>::twoPi * humPhase;
        const float s1 = (float) std::sin (w);
        const float c1 = (float) std::cos (w);
        const float s2 = 2.0f * s1 * c1;
        const float s3 = s1 * (3.0f - 4.0f * s1 * s1);
        return (s1 + 0.5f * s2 + 0.25f * s3);
    }

    /** xorshift32 -> [−1, 1). One stream per purpose, advanced per sample. */
    static float nextWhite (std::uint32_t& state) noexcept
    {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return (float) ((double) state / 2147483648.0 - 1.0);
    }

    /** 1 / (white RMS 0.577 · sqrt(a48/(2−a48)) = 0.353): calibrates the
        noise dB targets to the BED's output RMS at the 48 kHz reference. */
    static constexpr float kNoiseCal = 2.833f;

    /** ≤ 1.11.0: 1 / RMS of the 1/0.5/0.25 partial stack (sqrt(0.65625) = 0.810). */
    static constexpr float kHumCal = 1.234f;

    std::uint32_t noiseStateL = 0x9E3779B9u;
    std::uint32_t noiseStateR = 0x7F4A7C15u;
    float lpL = 0.0f, lpR = 0.0f;
    float lpCoeff = 0.5f;
    float noiseNorm = 1.0f;

    double humPhase = 0.0;
    double humInc = 60.0 / 48000.0;

    double buzzPhase = 0.0, buzzInc = kFrameHz / 48000.0;
    double whinePhase = 0.0, whineInc = kLineHz / 48000.0;
    int    buzzN = kBuzzHarmonics;
    double buzzR = 0.9638, buzzRN1 = 0.0, buzzRN2 = 0.0;
    double whineAmp = 0.0;
    float  buzzNorm = 1.0f;
};

} // namespace oemu
