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
#include "MotionEngine.h"

void MotionEngine::prepare (double newSampleRate)
{
    sampleRate = newSampleRate;
    phaseAccumulator = 0.0;
    noiseTime = 0.0;
    perlin.seed (42);
    currentState = { 0.0f, 0.0f, 1.0f };
}

float MotionEngine::getEffectiveSpeed() const
{
    if (tempoSyncIndex > 0 && tempoSyncIndex < 15)
        return (float) (hostBpm / 60.0) * tempoMultipliers[tempoSyncIndex];

    return speed;
}

void MotionEngine::advancePhase (float effSpeed, int numSamples)
{
    // floor, not one subtraction: a long step at a fast rate can cover more
    // than one cycle, and the remainder would otherwise grow without limit.
    phaseAccumulator += 2.0 * M_PI * (double) effSpeed * numSamples / sampleRate;
    phaseAccumulator -= 2.0 * M_PI * std::floor (phaseAccumulator / (2.0 * M_PI));
}

double MotionEngine::wrapNoiseTime (double t)
{
    // The permutation table repeats every 256 lattice points and every octave
    // runs at an integer multiple, so this changes no value. It keeps the time
    // small enough for the float the noise takes.
    return t - 256.0 * std::floor (t / 256.0);
}

void MotionEngine::advance (int numSamples)
{
    float effSpeed = getEffectiveSpeed();

    // PPQ lock (C1): tempoMultipliers[i] is cycles-per-beat (Hz = bpm/60 * mult),
    // so beat position * mult is the cycle phase directly. Derived in double —
    // a long timeline's ppq * mult would lose cycle precision in float.
    if (tempoSyncIndex > 0 && tempoSyncIndex < 15 && hostPpqValid)
    {
        double cycles = hostPpq * (double) tempoMultipliers[tempoSyncIndex];
        double phase01 = cycles - std::floor (cycles);
        phaseAccumulator = phase01 * 2.0 * M_PI;
        noiseTime = wrapNoiseTime (cycles);   // Drift bounces deterministically too
    }

    float phaseOffset = phase * (float) M_PI / 180.0f;
    float halfWidth = width * 0.5f;
    float baseDist = 1.0f; // Reference distance
    float depthFactor = depth * 0.01f;

    switch (pathIndex)
    {
        case 0: // Orbit (Elliptical)
        {
            float t = (float) phaseAccumulator + phaseOffset;
            if (orbitCircle)
            {
                // Once round per cycle, always the same way. Whole turns, so
                // Width has nothing to scale here.
                const float turns = t / (2.0f * (float) M_PI);
                currentState.azimuth = 360.0f * (turns - std::floor (turns + 0.5f));
            }
            else
            {
                currentState.azimuth = halfWidth * std::cos (t);
            }
            currentState.elevation = elevationEnabled
                ? elevationRange * std::sin (t)
                : tilt;
            currentState.distance = baseDist + depthFactor * baseDist * 0.5f * (std::sin (t) + 1.0f);

            advancePhase (effSpeed, numSamples);
            break;
        }

        case 1: // Pendulum (Single-Axis Swing)
        {
            currentState.azimuth = halfWidth * std::sin ((float) phaseAccumulator + phaseOffset);
            currentState.elevation = elevationEnabled ? tilt : 0.0f;
            currentState.distance = baseDist + depthFactor * baseDist;

            advancePhase (effSpeed, numSamples);
            break;
        }

        case 2: // Linear (Constant Velocity Sweep)
        {
            currentState.azimuth = width * (float) (phaseAccumulator / (2.0 * M_PI)) - halfWidth;
            currentState.elevation = elevationEnabled ? tilt : 0.0f;
            currentState.distance = baseDist + depthFactor * baseDist;

            advancePhase (effSpeed, numSamples);
            break;
        }

        case 4: // Ping-Pong (Linear that folds back — no saw-wrap discontinuity)
        {
            float t01 = (float) (phaseAccumulator / (2.0 * M_PI));
            float folded = t01 < 0.5f ? (2.0f * t01) : (2.0f - 2.0f * t01);
            currentState.azimuth = width * folded - halfWidth;
            currentState.elevation = elevationEnabled ? tilt : 0.0f;
            currentState.distance = baseDist + depthFactor * baseDist;

            advancePhase (effSpeed, numSamples);
            break;
        }

        case 3: // Drift (Perlin fBm)
        {
            const float nt = (float) noiseTime;
            float azNoise = perlin.fbm (nt, 4);
            float elNoise = perlin.fbm (nt + 1000.0f, 4);
            float distNoise = perlin.fbm (nt + 2000.0f, 3);

            currentState.azimuth = azNoise * halfWidth;
            currentState.elevation = elevationEnabled
                ? elNoise * elevationRange
                : tilt;
            currentState.distance = baseDist + distNoise * depthFactor * baseDist;

            noiseTime = wrapNoiseTime (noiseTime + (double) effSpeed * numSamples / sampleRate);
            break;
        }

        default:
            break;
    }

    // Clamp distance to safe range
    if (currentState.distance < 0.1f)
        currentState.distance = 0.1f;
}

void MotionEngine::setPath (int index)               { pathIndex = index; }
void MotionEngine::setOrbitCircle (bool circle)       { orbitCircle = circle; }
void MotionEngine::setSpeed (float hz)               { speed = hz; }
void MotionEngine::setWidth (float degrees)           { width = degrees; }
void MotionEngine::setDepth (float percent)           { depth = percent; }
void MotionEngine::setTilt (float degrees)            { tilt = degrees; }
void MotionEngine::setPhase (float degrees)           { phase = degrees; }
void MotionEngine::setElevationEnabled (bool enabled) { elevationEnabled = enabled; }
void MotionEngine::setElevationRange (float degrees)  { elevationRange = degrees; }
void MotionEngine::setTempoSync (int divisionIndex)   { tempoSyncIndex = divisionIndex; }
void MotionEngine::setHostBpm (double bpm)            { hostBpm = bpm; }

void MotionEngine::setHostPpq (double ppqPosition, bool transportPlaying)
{
    hostPpq = ppqPosition;
    hostPpqValid = transportPlaying;
}
