/*
   This file is part of O-Orbit, an Ouaricon Audio plugin.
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
#include "VBAPRenderer.h"
#include "DownmixEngine.h"   // foldRearToFront

void VBAPRenderer::prepare (const LayoutSnapshot& layout)
{
    currentNumSpeakers = layout.numSpeakers;
    speakerAzimuths = layout.azimuth;
    speakerIsLFE = layout.isLFE;
    numLFE = (int) std::count (speakerIsLFE.begin(), speakerIsLFE.end(), true);

    useSAF = (currentNumSpeakers >= 4);

    // Reset external gain table
    externalGainTable = nullptr;
    externalTableSize = 0;
}

void VBAPRenderer::computeGains (float azimuth, float elevation, float* gains, int numSpeakers)
{
    numSpeakers = std::min (numSpeakers, kMaxSpeakers);
    if (numSpeakers <= 0)
        return;

    for (int i = 0; i < numSpeakers; ++i)
        gains[i] = 0.0f;

    if (numSpeakers == 2)
    {
        computeStereoGains (azimuth, gains);
    }
    else if (numSpeakers == 3 || ! useSAF)
    {
        computePairwiseGains (azimuth, gains, numSpeakers);
    }
    else
    {
        computeSAFGains (azimuth, elevation, gains, numSpeakers);
    }

    // Zero out LFE channels
    for (int i = 0; i < numSpeakers; ++i)
        if (speakerIsLFE[(size_t) i])
            gains[i] = 0.0f;

    if (centerDiverge > 0.0f)
        applyCenterDiverge (gains, numSpeakers);
}

void VBAPRenderer::computeStereoGains (float azimuth, float* gains)
{
    // Azimuth convention: 0=front, +counter-clockwise, -clockwise
    // Speakers at L=-30 (left), R=+30 (right)
    // Map azimuth to pan position [0, 1] where 0=L, 1=R
    // Behind the listener the pan mirrors the front, so 180 is centre again and a
    // source passing the rear crosses smoothly instead of jumping side to side.
    float panAngle = (foldRearToFront (azimuth) + 90.0f) / 180.0f;
    panAngle = std::clamp (panAngle, 0.0f, 1.0f);

    gains[0] = std::cos (panAngle * (float) M_PI * 0.5f);  // L
    gains[1] = std::sin (panAngle * (float) M_PI * 0.5f);  // R
}

void VBAPRenderer::computePairwiseGains (float azimuth, float* gains, int numSpeakers)
{
    // Find the two nearest speakers surrounding the source azimuth
    // and apply equal-power panning between them

    float bestDist1 = 999.0f, bestDist2 = 999.0f;
    int idx1 = 0, idx2 = 0;

    for (int i = 0; i < numSpeakers; ++i)
    {
        if (speakerIsLFE[(size_t) i]) continue;

        float diff = std::fmod (speakerAzimuths[(size_t) i] - azimuth + 540.0f, 360.0f) - 180.0f;
        float absDiff = std::abs (diff);

        if (absDiff < bestDist1)
        {
            bestDist2 = bestDist1;
            idx2 = idx1;
            bestDist1 = absDiff;
            idx1 = i;
        }
        else if (absDiff < bestDist2)
        {
            bestDist2 = absDiff;
            idx2 = i;
        }
    }

    if (idx1 == idx2)
    {
        gains[idx1] = 1.0f;
        return;
    }

    // Compute angle between the two speakers
    float span = std::fmod (speakerAzimuths[(size_t) idx2] - speakerAzimuths[(size_t) idx1] + 540.0f, 360.0f) - 180.0f;
    float relAz = std::fmod (azimuth - speakerAzimuths[(size_t) idx1] + 540.0f, 360.0f) - 180.0f;

    float t = 0.5f;
    if (std::abs (span) > 0.001f)
        t = std::clamp (relAz / span, 0.0f, 1.0f);

    gains[idx1] = std::cos (t * (float) M_PI * 0.5f);
    gains[idx2] = std::sin (t * (float) M_PI * 0.5f);
}

void VBAPRenderer::computeSAFGains (float azimuth, float elevation, float* gains, int numSpeakers)
{
    if (externalGainTable == nullptr || externalNumVBAPSpeakers <= 0)
    {
        // Fallback: equal gain to all non-LFE speakers
        int nonLFE = numSpeakers - numLFE;
        float equalGain = (nonLFE > 0) ? 1.0f / std::sqrt ((float) nonLFE) : 0.0f;
        for (int i = 0; i < numSpeakers; ++i)
            gains[i] = speakerIsLFE[(size_t) i] ? 0.0f : equalGain;
        return;
    }

    // Azimuth x elevation for every layout, flat ones included: the horizon is
    // the middle row, and row 0 is straight down.
    const int N_azi = (int) (360.0f / (float) externalAziRes + 0.5f) + 1;
    int aziIndex = (int) (std::fmod (azimuth + 180.0f, 360.0f) / (float) externalAziRes + 0.5f);
    int elevIndex = (int) ((elevation + 90.0f) / (float) externalElevRes + 0.5f);
    elevIndex = std::clamp (elevIndex, 0, 180 / externalElevRes);
    aziIndex = std::clamp (aziIndex, 0, N_azi - 1);
    const int idx = elevIndex * N_azi + aziIndex;

    if (idx * externalNumVBAPSpeakers + externalNumVBAPSpeakers <= externalTableSize)
    {
        for (int s = 0; s < externalNumVBAPSpeakers; ++s)
        {
            int outCh = (externalSpeakerToChannel != nullptr) ? externalSpeakerToChannel[s] : s;
            if (outCh >= 0 && outCh < numSpeakers)
                gains[outCh] = externalGainTable[idx * externalNumVBAPSpeakers + s];
        }
    }
}

void VBAPRenderer::applyCenterDiverge (float* gains, int numSpeakers)
{
    if (numSpeakers < 3 || currentNumSpeakers < numSpeakers)
        return;

    float diverge = centerDiverge;
    std::array<float, (size_t) kMaxSpeakers> newGains {};   // runs every block: no heap

    for (int i = 0; i < numSpeakers; ++i)
    {
        if (gains[i] <= 0.0f) continue;

        if (speakerIsLFE[(size_t) i]) continue;

        newGains[(size_t) i] += gains[i];

        for (int j = 0; j < numSpeakers; ++j)
        {
            if (j == i) continue;

            if (speakerIsLFE[(size_t) j]) continue;

            float angDiff = std::abs (std::fmod (speakerAzimuths[(size_t) j] - speakerAzimuths[(size_t) i] + 540.0f, 360.0f) - 180.0f);
            float proximity = std::max (0.0f, 1.0f - angDiff / 180.0f);
            newGains[(size_t) j] += diverge * proximity * gains[i];
        }
    }

    // Energy-preserving normalization
    float energy = 0.0f;
    for (int i = 0; i < numSpeakers; ++i)
        energy += newGains[(size_t) i] * newGains[(size_t) i];

    if (energy > 0.0f)
    {
        float originalEnergy = 0.0f;
        for (int i = 0; i < numSpeakers; ++i)
            originalEnergy += gains[i] * gains[i];

        float scale = (originalEnergy > 0.0f) ? std::sqrt (originalEnergy / energy) : 0.0f;
        for (int i = 0; i < numSpeakers; ++i)
            gains[i] = newGains[(size_t) i] * scale;
    }
}

void VBAPRenderer::setExternalGainTable (const float* table, int tableSize, int numSpkrs,
                                          int aziResolution, int elevResolution,
                                          const int* spkrToChannelMap, int numVBAPSpkrs)
{
    externalGainTable = table;
    externalTableSize = tableSize;
    externalNumVBAPSpeakers = numVBAPSpkrs;
    externalAziRes = aziResolution;
    externalElevRes = elevResolution;
    externalSpeakerToChannel = spkrToChannelMap;
    externalNumMappedSpeakers = numSpkrs;
}
