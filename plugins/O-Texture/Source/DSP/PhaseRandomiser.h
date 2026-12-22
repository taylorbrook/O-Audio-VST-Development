/*
   This file is part of O-Texture, an Ouaricon Audio plugin.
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

    PhaseRandomiser.h
    O-Texture - Per-block phase randomisation of the decoder output
    Ouaricon Audio

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <complex>

/** The decoder is deterministic and its latents barely move between hops, so
    every block it returns is almost the same waveform: overlap-added as is, the
    output is a 43 ms loop. This keeps each block's magnitude spectrum (what the
    latents control) and replaces the phases, so consecutive blocks share a
    timbre but not a waveform.

    Both channels turn by the SAME angles, which leaves the phase difference
    between them, and so the stereo image, as decoded.

    Not thread-safe: one instance per calling thread. */
class PhaseRandomiser
{
public:
    static constexpr int kOrder = 12;
    static constexpr int kSize = 1 << kOrder;

    void process(float* left, float* right, juce::int64 seed)
    {
        juce::Random rng(scrambled(seed));
        for (auto& r : rotation)
            r = std::polar(1.0f, rng.nextFloat() * juce::MathConstants<float>::twoPi);

        rotate(left);
        rotate(right);
    }

private:
    /** juce::Random is a linear congruential generator: neighbouring seeds give
        sequences a constant apart, which would turn each bin by a fixed angle
        per hop, a steady tone. Hash the seed first (splitmix64). */
    static juce::int64 scrambled(juce::int64 seed) noexcept
    {
        auto z = static_cast<juce::uint64>(seed) + 0x9e3779b97f4a7c15ull;
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
        return static_cast<juce::int64>(z ^ (z >> 31));
    }

    void rotate(float* block)
    {
        std::copy(block, block + kSize, buffer.begin());
        std::fill(buffer.begin() + kSize, buffer.end(), 0.0f);

        fft.performRealOnlyForwardTransform(buffer.data(), true);

        // Interleaved re/im. DC and Nyquist are real, carry no phase to turn,
        // and are dropped.
        const auto at = [this](size_t bin) -> std::pair<float&, float&>
            { return { buffer[2 * bin], buffer[2 * bin + 1] }; };

        for (size_t bin = 1; bin < rotation.size(); ++bin)
        {
            auto [re, im] = at(bin);
            const auto turned = std::complex<float>(re, im) * rotation[bin];
            re = turned.real();
            im = turned.imag();
        }

        for (size_t bin : { size_t { 0 }, rotation.size() })
        {
            auto [re, im] = at(bin);
            re = im = 0.0f;
        }

        fft.performRealOnlyInverseTransform(buffer.data());
        std::copy(buffer.begin(), buffer.begin() + kSize, block);
    }

    juce::dsp::FFT fft { kOrder };
    std::array<float, 2 * kSize> buffer{};
    std::array<std::complex<float>, kSize / 2> rotation{};
};
