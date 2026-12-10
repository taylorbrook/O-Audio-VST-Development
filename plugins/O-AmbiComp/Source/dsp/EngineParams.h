/*
   This file is part of O-AmbiComp, an Ouaricon Audio plugin.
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

    O-AmbiComp - engine parameter and meter structs
    Ouaricon Audio
    Developer: Taylor Brook

    Params is what the engine reads: the 19 parameters of ARCHITECTURE.md ->
    Parameter Mapping, DENORMALISED, as plain values. The processor fills one
    per host block; the render harness fills one directly.

    Two fields are not the raw parameter value (plan decision P10):
      outputGainDb   snapped to the 0.1 dB grid by the caller, so a state load
                     that leaves the default a few 1e-7 dB off zero still gives
                     a makeup factor of exactly 1
      mix            0..1, computed as percent / 100.0f (exact at both ends)

    Plain C++, no JUCE.

  ==============================================================================
*/

#pragma once

namespace AmbiComp
{

// Half length of the limiter's interpolator in base-rate samples (Phase 2.3).
// It is here from Phase 2.1 because the latency floor is D + 8.
inline constexpr int kFirHalfLength = 12;

// Detector-side ceiling margin (user decision 2026-12-09). The limiter aims
// kCeilingMarginDb below the set ceiling:
//     req = clamp (c * m / max (pk, 1e-9), 2^-20, 1),  m = 10^(-0.02 / 20).
// It covers the residue of interpolating x * g while g moves inside the 4x
// kernel (measured up to +0.0102 dB at a 1.5 ms lookahead without it).
// kCeilingMarginGain is m rounded to float: 0.997700063822...
inline constexpr float kCeilingMarginDb   = 0.02f;
inline constexpr float kCeilingMarginGain = 0.99770006f;

// Meter floor in dB. Separate from the detector floor.
inline constexpr float kMeterFloorDb = -120.0f;

struct Params
{
    float thresholdDb      = -18.0f;    //  1  threshold        -60..0 dB
    float ratio            = 3.0f;      //  2  ratio            1..20
    float attackMs         = 10.0f;     //  3  attack_time      0.1..100 ms
    float releaseMs        = 120.0f;    //  4  release_time     10..1000 ms
    float kneeDb           = 6.0f;      //  5  knee             0..20 dB
    float outputGainDb     = 0.0f;      //  6  output_gain      -12..+24 dB, on the 0.1 grid
    bool  autoGain         = false;     //  7  auto_gain
    float mix              = 1.0f;      //  8  mix              0..1 (percent / 100.0f)
    int   detectorSource   = 0;         //  9  detector_source  0 field energy, 1 omni (W)
    int   detectorMode     = 0;         // 10  detector_mode    0 RMS, 1 peak
    int   detectorOrder    = 0;         // 11  detector_order   0 auto, 1..7
    float scHpfHz          = 0.0f;      // 12  sc_hpf           0 = off
    float scLpfHz          = 0.0f;      // 13  sc_lpf           0 or >= 20 kHz = off
    bool  scListen         = false;     // 14  sc_listen
    bool  limiterEnabled   = true;      // 15  limiter_enabled
    float ceilingDb        = -1.0f;     // 16  ceiling          -24..0 dB
    float limiterReleaseMs = 100.0f;    // 17  limiter_release  10..1000 ms
    float lookaheadMs      = 3.0f;      // 18  lookahead        1.5..5 ms
    bool  bypass           = false;     // 19  bypass
};

// Accumulated since the last resetMeters(), except envDb.
//   levelInDb    peak of sqrt (e) of the RAW INPUT at the full track order
//                with every d_n = 1, in dB (0 dB = one full-scale plane
//                wave). Never the detector feed: the sidechain filters,
//                Omni (W) and detector_order do not reach it (0.4.1; until
//                0.4.0 it was the peak of the detector feed).
//   levelOutDb   peak of sqrt (e) of the output at the full track order, dB
//   compGrDb / limGrDb       largest reduction in dB, positive
//   envDb        the level the gain computer read at the LAST sample
//                processed since resetMeters() (the envelope, after the
//                detector floor): a last value, not a maximum.
//                kMeterFloorDb when nothing was processed since the reset,
//                or the compressor did not run (delay-only path).
struct Meters
{
    float levelInDb  = kMeterFloorDb;
    float levelOutDb = kMeterFloorDb;
    float compGrDb   = 0.0f;
    float limGrDb    = 0.0f;
    float envDb      = kMeterFloorDb;
};

} // namespace AmbiComp
