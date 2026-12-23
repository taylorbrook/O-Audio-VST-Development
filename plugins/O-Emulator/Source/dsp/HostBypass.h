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

    O-Emulator — HostBypass (v1.12.2)

    The host bypass path: the input delayed by exactly the reported latency,
    so a bypassed track stays where the host's delay compensation put it.

    - The history ring is written by BOTH process callbacks, so a bypass that
      starts mid-signal already holds the samples it has to delay: no gap, and
      the first bypassed sample is already exact.
    - Coming back, the caller resets the engine and the dry/wet mixer (all of
      their state predates the bypass) and calls beginResume(). The output
      then stays on this path for one latency, while the empty engine fills,
      and crossfades over kFadeSeconds: no stale audio, no gap.

    DryWetMixer's own (aligned) dry delay cannot serve here: it can only be
    read through its 50 ms gain ramps, so the first 50 ms of a bypass would
    not be the plain delayed input.

    Do NOT clear the history from AudioProcessor::reset(): JUCE's AU wrapper
    calls reset() each time bypass is turned ON, so that would open a gap of
    one latency at every bypass (gate B9).

    Allocates in prepare() only. Any block size, 1 or 2 channels.

  ==============================================================================
*/

#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <cmath>

namespace oemu
{

class HostBypass
{
public:
    static constexpr double kFadeSeconds = 0.010;

    void prepare (double sampleRate, int latencySamples)
    {
        latency = juce::jmax (0, latencySamples);
        fade = juce::jmax (1, (int) std::lround (kFadeSeconds * sampleRate));

        history.setSize (2, juce::nextPowerOfTwo (latency + 1));
        resumeDry.setSize (2, latency + fade);
        resumeDry.clear();

        history.clear();
        writePos = 0;
        resumePos = latency + fade;   // no crossfade pending
    }

    /** Bypassed block, in place. `r` may be null (mono buffer). */
    void processBypassed (float* l, float* r, int numSamples) noexcept
    {
        float* h0 = history.getWritePointer (0);
        float* h1 = history.getWritePointer (1);
        const int mask = history.getNumSamples() - 1;

        for (int i = 0; i < numSamples; ++i)
        {
            const int readPos = (writePos - latency) & mask;

            h0[writePos] = l[i];
            h1[writePos] = r != nullptr ? r[i] : l[i];

            l[i] = h0[readPos];
            if (r != nullptr)
                r[i] = h1[readPos];

            writePos = (writePos + 1) & mask;
        }
    }

    /** First active block after a bypass, before pushActive(). */
    void beginResume() noexcept { resumePos = 0; }

    /** Active block, BEFORE the engine overwrites the input. */
    void pushActive (const float* l, const float* r, int numSamples) noexcept
    {
        float* h0 = history.getWritePointer (0);
        float* h1 = history.getWritePointer (1);
        float* d0 = resumeDry.getWritePointer (0);
        float* d1 = resumeDry.getWritePointer (1);
        const int mask = history.getNumSamples() - 1;
        const int resuming = getResuming (numSamples);

        for (int i = 0; i < numSamples; ++i)
        {
            h0[writePos] = l[i];
            h1[writePos] = r[i];

            if (i < resuming)
            {
                const int readPos = (writePos - latency) & mask;
                d0[resumePos + i] = h0[readPos];
                d1[resumePos + i] = h1[readPos];
            }

            writePos = (writePos + 1) & mask;
        }
    }

    /** The same block, AFTER the engine and the mixer. Never touches a sample
        unless a resume is in progress. */
    void mixResume (float* l, float* r, int numSamples) noexcept
    {
        const int resuming = getResuming (numSamples);
        if (resuming == 0)
            return;

        float* out[2] { l, r };

        for (int ch = 0; ch < 2; ++ch)
        {
            const float* dry = resumeDry.getReadPointer (ch) + resumePos;

            for (int i = 0; i < resuming; ++i)
            {
                const int fadePos = resumePos + i - latency;

                if (fadePos <= 0)
                {
                    out[ch][i] = dry[i];
                }
                else
                {
                    // smoothstep: no corner at either end of the ramp
                    const float t = (float) fadePos / (float) fade;
                    out[ch][i] = dry[i] + t * t * (3.0f - 2.0f * t) * (out[ch][i] - dry[i]);
                }
            }
        }

        resumePos += resuming;
    }

private:
    int getResuming (int numSamples) const noexcept
    {
        return juce::jlimit (0, numSamples, latency + fade - resumePos);
    }

    juce::AudioBuffer<float> history;     // power-of-two ring of the newest input
    juce::AudioBuffer<float> resumeDry;   // this path's output during a resume

    int latency = 0;
    int fade = 1;
    int writePos = 0;
    int resumePos = 1;                    // >= latency + fade: not resuming
};

} // namespace oemu
