/*
   This file is part of O-MicrotonalSampler, an Ouaricon Audio plugin.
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

    aliasing_check.cpp
    O-MicrotonalSampler - band-limited read check (SincReader.h, VoiceDsp.h).

        ninja O-MicrotonalSampler_AliasingCheck \
          && ./build/plugins/O-MicrotonalSampler/O-MicrotonalSampler_AliasingCheck
    Exit code = number of failed checks.

    v1.30.0: replaces the Phase 2.1 placeholder, which always returned 0. Drives
    the real readers over the whole transposition range; the loader and the
    voice are covered end to end by tests/engine-gate.

      * a tone that lands above Nyquist after transposition must not come back
      * a tone that stays legal keeps its level
      * the cubic read (the control) must fail the first test
      * rates up to 3 semitones still use the cubic read, unchanged

  ==============================================================================
*/

#include "../VoiceDsp.h"

#include <cmath>
#include <cstdio>
#include <vector>

using namespace OMtsVoiceDsp;

namespace
{
    int failed = 0;
    void check (bool ok, const char* what, double st, double v)
    {
        std::printf ("  %s  +%4.1f st  %s: %.2f dB\n", ok ? "PASS" : "FAIL", st, what, v);
        if (! ok) ++failed;
    }

    // RMS level in dB of a unit sine at `cycles` per source sample read at `rate`.
    double level (double cycles, double rate, const SincTable* k)
    {
        constexpr int N = 65536;
        std::vector<float> src ((size_t) N);
        for (int i = 0; i < N; ++i)
            src[(size_t) i] = (float) std::sin (juce::MathConstants<double>::twoPi * cycles * i);

        double sum = 0.0;
        const int n = juce::jmin (6000, (int) ((N - 1200) / rate));
        for (int i = 0; i < n; ++i)
        {
            const float v = readVariantWithLoop (src.data(), N, 600.0 + i * rate, 0, 0, k);
            sum += (double) v * v;
        }
        return 10.0 * std::log10 (juce::jmax (1.0e-12, 2.0 * sum / n));
    }
}

int main()
{
    const auto& kernels = TransposeKernels::shared();

    for (double st : { 0.0, 0.5, 2.0, 3.0 })
    {
        const bool cubic = kernels.forRate (std::pow (2.0, st / 12.0)) == nullptr;
        check (cubic, "cubic read kept", st, 0.0);
    }

    for (double st : { 4.0, 5.0, 7.0, 9.3, 12.0, 16.0, 19.0, 24.0, 31.0, 36.0 })
    {
        const double rate = std::pow (2.0, st / 12.0);
        const auto*  k    = kernels.forRate (rate);
        double worstFold = -200.0, controlFold = -200.0, worstLegal = 0.0;

        // Output frequency as a fraction of the sample rate; source = out / rate.
        for (double out = 0.56; out / rate < 0.495; out += 0.013)
        {
            worstFold   = juce::jmax (worstFold,   level (out / rate, rate, k));
            controlFold = juce::jmax (controlFold, level (out / rate, rate, nullptr));
        }
        for (double out = 0.01; out <= 0.34; out += 0.03)
            worstLegal = juce::jmax (worstLegal, std::abs (level (out / rate, rate, k)));

        check (worstFold < -50.0,  "worst fold (< -50)", st, worstFold);
        check (controlFold > -20.0, "control: cubic read folds (> -20)", st, controlFold);
        check (worstLegal < 0.5,   "worst level error up to 0.34 fs (< 0.5)", st, worstLegal);
    }

    std::printf ("== aliasing_check: %s (%d failures) ==\n", failed == 0 ? "ALL PASS" : "FAIL", failed);
    return failed;
}
