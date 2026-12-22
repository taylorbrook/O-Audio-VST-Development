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
#include "VBAPDataExchange.h"

extern "C" {
#include "saf.h"
}

namespace
{
    /** Gives every direction the same total power.

        SAF normalises with its dummy pole speakers included and then drops their
        gains, so a source faded out as it left the speakers' plane. Each row is
        scaled back to unit energy. A direction that only the dummies covered has
        no gains at all; it goes to the speaker nearest to it, or equally to all
        that are equally near (straight up over a ring: the whole ring). */
    void makeUnitEnergy (std::vector<float>& table, const std::vector<float>& dirsDeg, int aziRes, int elevRes)
    {
        const size_t numSpeakers = dirsDeg.size() / 2;
        const int numAzi = 360 / aziRes + 1;
        const double rad = juce::MathConstants<double>::pi / 180.0;
        std::vector<double> closeness (numSpeakers);

        for (size_t row = 0; row * numSpeakers < table.size(); ++row)
        {
            float* g = table.data() + row * numSpeakers;

            float energy = 0.0f;
            for (size_t s = 0; s < numSpeakers; ++s)
                energy += g[s] * g[s];

            if (energy > 1.0e-6f)
            {
                const float scale = 1.0f / std::sqrt (energy);
                for (size_t s = 0; s < numSpeakers; ++s)
                    g[s] *= scale;
                continue;
            }

            const double azi  = ((int) row % numAzi * aziRes - 180) * rad;
            const double elev = ((int) row / numAzi * elevRes - 90) * rad;
            for (size_t s = 0; s < numSpeakers; ++s)
            {
                const double e = dirsDeg[2 * s + 1] * rad;
                closeness[s] = std::sin (elev) * std::sin (e)
                             + std::cos (elev) * std::cos (e) * std::cos (azi - dirsDeg[2 * s] * rad);
            }
            const double nearest = *std::max_element (closeness.begin(), closeness.end());
            const auto isNear = [nearest] (double c) { return c > nearest - 1.0e-4; };
            const auto count = std::count_if (closeness.begin(), closeness.end(), isNear);
            for (size_t s = 0; s < numSpeakers; ++s)
                g[s] = isNear (closeness[s]) ? 1.0f / std::sqrt ((float) count) : 0.0f;
        }
    }
}

void VBAPComputeThread::run()
{
    while (! threadShouldExit())
    {
        wait (-1); // Wait for notification

        if (threadShouldExit())
            break;

        SpeakerLayout layout;
        bool shouldCompute = false;

        {
            const juce::ScopedLock lock (requestLock);
            if (hasRequest)
            {
                layout = pendingLayout;
                hasRequest = false;
                shouldCompute = true;
            }
        }

        if (shouldCompute)
            computeGainTable (layout);
    }
}

void VBAPComputeThread::computeGainTable (const SpeakerLayout& layout)
{
    int totalSpeakers = layout.getChannelCount();
    if (totalSpeakers < 4)
        return; // 2-3 speakers handled by pair-wise panning, no SAF needed

    // Build speaker direction array, excluding LFE
    std::vector<float> lsDirsDeg;
    std::vector<int> speakerToChannel;
    int numVBAPSpeakers = 0;

    for (int i = 0; i < totalSpeakers; ++i)
    {
        if (layout.speakers[(size_t) i].isLFE)
            continue;

        lsDirsDeg.push_back (layout.speakers[(size_t) i].azimuth);
        lsDirsDeg.push_back (layout.speakers[(size_t) i].elevation);
        speakerToChannel.push_back (i);
        ++numVBAPSpeakers;
    }

    if (numVBAPSpeakers < 4)
        return;

    float* gtable = nullptr;
    int nGtable = 0;
    int nTriangles = 0;

    int aziRes = 1;
    int elevRes = 1;

    // Flat layouts too: the dummy speakers at the poles close the hull.
    generateVBAPgainTable3D (
        lsDirsDeg.data(),
        numVBAPSpeakers,
        aziRes,    // azimuth resolution
        elevRes,   // elevation resolution
        1,         // omit large triangles
        1,         // enable dummy speakers
        0.0f,      // spread
        &gtable,
        &nGtable,
        &nTriangles
    );

    if (gtable == nullptr || nGtable <= 0)
        return;

    auto data = std::make_unique<VBAPData>();
    data->gainTable.assign (gtable, gtable + (size_t) (nGtable * numVBAPSpeakers));
    makeUnitEnergy (data->gainTable, lsDirsDeg, aziRes, elevRes);
    data->speakerToChannelMap = speakerToChannel;
    data->numVBAPSpeakers = numVBAPSpeakers;
    data->numOutputChannels = totalSpeakers;
    data->aziRes = aziRes;
    data->elevRes = elevRes;

    free (gtable);

    dataExchange.setNewData (std::move (data));
}
