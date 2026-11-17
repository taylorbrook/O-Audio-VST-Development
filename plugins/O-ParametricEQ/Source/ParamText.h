/*
   This file is part of O-ParametricEQ, an Ouaricon Audio plugin.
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
    ParamText.h — host text for the float parameters (Stage 4, PLAN-4.1 P2).

    JUCE's default text for an interval-0 float is seven decimals and no unit
    (a host showed "B3 Freq 999.9998779"). These are the strings a host shows
    and the parsers for what a user types into it. Free functions on
    juce::String only, so the render harness gates them directly (HT1).

    The unit is IN the string, so no parameter carries withLabel (a host would
    print the unit twice). Text never changes a value: the layout golden
    (--dump-params) has no text column and stays byte-identical (HT1g).

    Parsers: leading / trailing space trimmed; a leading '+' or minus (ASCII or
    U+2212); a decimal point or comma; then an optional unit, any case:
    k / kHz (x 1000), Hz, dB, %, ms, rel. A string with no leading number
    returns the parameter's DEFAULT, never 0 or the minimum. JUCE clamps the
    result to the range (convertTo0to1).

    dynamic-eq (0.12.0), the hint-2 kinds:
      ms            bNN_dyn_attack / bNN_dyn_release: "0.10 ms" below 1 ms,
                    "10.0 ms" below 100 ms, "150 ms" above (on the value as shown).
      dynThreshold  bNN_dyn_threshold. The text READS the band's bNN_dyn_auto
                    raw value through a pointer the processor fills after the
                    APVTS exists (null reads as Off). Off: absolute, "-30.0 dB".
                    On: relative to the running average, value + 30: "0.0 dB rel".
                    Parse: "rel" in the unit is always relative (value - 30);
                    a bare number or "dB" is read in the CURRENT mode. Nothing
                    here writes a parameter (the VST3 nested-write trap). A host
                    may cache the text until the parameter's next change.
      dyn_range uses the dB kind.
*/

#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <cmath>

namespace opeq::paramtext
{
    /** Round to `dp` decimals, as the text will show it. */
    inline double roundTo (double v, int dp)
    {
        const double s = std::pow (10.0, dp);
        return std::round (v * s) / s;
    }

    /** "42.5 Hz" below 100 Hz, "440 Hz" below 1 kHz, "1.20 kHz" below 10 kHz,
        "12.0 kHz" above. Each threshold is taken on the value AS SHOWN, so
        999.7 reads "1.00 kHz", never "1000 Hz". */
    inline juce::String freqToText (float value)
    {
        const double v = (double) value;

        if (roundTo (v, 1) < 100.0)
            return juce::String (v, 1) + " Hz";

        // Integer formatting: String (double, 0) is the shortest repr, not 0 dp.
        if (roundTo (v, 0) < 1000.0)
            return juce::String ((juce::int64) std::llround (v)) + " Hz";

        const double k = v / 1000.0;

        if (roundTo (k, 2) < 10.0)
            return juce::String (k, 2) + " kHz";

        return juce::String (k, 1) + " kHz";
    }

    /** Signed, one decimal: "+3.0 dB", "-2.5 dB", "0.0 dB" (never "-0.0"). */
    inline juce::String dbToText (float value)
    {
        const double r = roundTo ((double) value, 1);

        if (std::abs (r) < 0.05)
            return "0.0 dB";

        return (r > 0.0 ? "+" : "-") + juce::String (std::abs (r), 1) + " dB";
    }

    /** Two decimals: "0.71", "30.00". */
    inline juce::String qToText (float value)
    {
        return juce::String ((double) value, 2);
    }

    /** No decimals: "100 %". */
    inline juce::String percentToText (float value)
    {
        return juce::String ((juce::int64) std::llround ((double) value)) + " %";
    }

    /** "0.10 ms" below 1 ms, "10.0 ms" below 100 ms, "150 ms" above. Each
        threshold is taken on the value AS SHOWN (0.996 reads "1.0 ms"). */
    inline juce::String msToText (float value)
    {
        const double v = (double) value;

        if (roundTo (v, 2) < 1.0)
            return juce::String (v, 2) + " ms";

        if (roundTo (v, 1) < 100.0)
            return juce::String (v, 1) + " ms";

        return juce::String ((juce::int64) std::llround (v)) + " ms";
    }

    /** The dyn_threshold offset between the raw value and the Auto-relative
        reading: raw -60 ... 0 reads -30 ... +30 dB rel (raw -30 = the average). */
    constexpr float kDynThresholdRelOffset = 30.0f;

    /** Off: "-30.0 dB"; On: "0.0 dB rel" (value + 30). */
    inline juce::String dynThresholdToText (float value, bool autoOn)
    {
        return autoOn ? dbToText (value + kDynThresholdRelOffset) + " rel" : dbToText (value);
    }

    /** The leading number of `text` and what follows it. False when there is
        no digit before the unit. */
    inline bool splitNumber (const juce::String& text, double& number, juce::String& unit)
    {
        const auto s = text.trim().replace (juce::String::charToString ((juce::juce_wchar) 0x2212), "-");
        int i = 0;
        const int n = s.length();
        juce::String digits;

        if (i < n && (s[i] == '+' || s[i] == '-'))
        {
            if (s[i] == '-')
                digits << "-";
            ++i;
        }

        while (i < n && s[i] == ' ')
            ++i;

        bool anyDigit = false, seenPoint = false;

        for (; i < n; ++i)
        {
            const auto c = s[i];

            if (c >= '0' && c <= '9')
            {
                digits << juce::String::charToString (c);
                anyDigit = true;
            }
            else if ((c == '.' || c == ',') && ! seenPoint)
            {
                digits << ".";
                seenPoint = true;
            }
            else
            {
                break;
            }
        }

        if (! anyDigit)
            return false;

        number = digits.getDoubleValue();
        unit = s.substring (i).trim().toLowerCase();
        return true;
    }

    /** "440", "440 Hz", "1k", "1.2 kHz", "2.5K". */
    inline float textToFreq (const juce::String& text, float defaultValue)
    {
        double v = 0.0;
        juce::String unit;

        if (! splitNumber (text, v, unit))
            return defaultValue;

        if (unit.startsWith ("k"))
            v *= 1000.0;

        return (float) v;
    }

    /** "-3", "-3 dB", "+3", "+3dB". */
    inline float textToDb (const juce::String& text, float defaultValue)
    {
        double v = 0.0;
        juce::String unit;
        return splitNumber (text, v, unit) ? (float) v : defaultValue;
    }

    /** "0.7", "12". */
    inline float textToQ (const juce::String& text, float defaultValue)
    {
        double v = 0.0;
        juce::String unit;
        return splitNumber (text, v, unit) ? (float) v : defaultValue;
    }

    /** "150", "150%", "150 %". */
    inline float textToPercent (const juce::String& text, float defaultValue)
    {
        double v = 0.0;
        juce::String unit;
        return splitNumber (text, v, unit) ? (float) v : defaultValue;
    }

    /** "10", "10 ms", "0,5ms". */
    inline float textToMs (const juce::String& text, float defaultValue)
    {
        double v = 0.0;
        juce::String unit;
        return splitNumber (text, v, unit) ? (float) v : defaultValue;
    }

    /** "-24", "-24 dB" (current mode), "+6 dB rel" (always relative). */
    inline float textToDynThreshold (const juce::String& text, float defaultValue, bool autoOn)
    {
        double v = 0.0;
        juce::String unit;

        if (! splitNumber (text, v, unit))
            return defaultValue;

        const bool relative = unit.contains ("rel") || autoOn;
        return relative ? (float) v - kDynThresholdRelOffset : (float) v;
    }

    /** Which text a float parameter uses, by its ID suffix. */
    enum class Kind { freq, db, q, percent, ms, dynThreshold };

    inline Kind kindForId (const juce::String& idOrSuffix)
    {
        if (idOrSuffix.endsWith ("freq"))       return Kind::freq;
        if (idOrSuffix.endsWith ("_q") || idOrSuffix == "q") return Kind::q;
        if (idOrSuffix.endsWith ("gain_scale")) return Kind::percent;
        if (idOrSuffix.endsWith ("dyn_attack") || idOrSuffix.endsWith ("dyn_release")) return Kind::ms;
        if (idOrSuffix.endsWith ("dyn_threshold")) return Kind::dynThreshold;
        return Kind::db;   // gain, output_gain, dyn_range
    }

    /** dynThreshold falls back to its Off form here: the Auto-aware text is
        attributesForDynThreshold's. */
    inline juce::String toText (Kind kind, float value)
    {
        switch (kind)
        {
            case Kind::freq:    return freqToText (value);
            case Kind::q:       return qToText (value);
            case Kind::percent: return percentToText (value);
            case Kind::ms:      return msToText (value);
            case Kind::dynThreshold:
            case Kind::db:      break;
        }

        return dbToText (value);
    }

    inline float fromText (Kind kind, const juce::String& text, float defaultValue)
    {
        switch (kind)
        {
            case Kind::freq:    return textToFreq (text, defaultValue);
            case Kind::q:       return textToQ (text, defaultValue);
            case Kind::percent: return textToPercent (text, defaultValue);
            case Kind::ms:      return textToMs (text, defaultValue);
            case Kind::dynThreshold: return textToDynThreshold (text, defaultValue, false);
            case Kind::db:      break;
        }

        return textToDb (text, defaultValue);
    }

    /** The attributes a float parameter is built with: text both ways, no label. */
    inline juce::AudioParameterFloatAttributes attributesFor (Kind kind, float defaultValue)
    {
        return juce::AudioParameterFloatAttributes()
                   .withStringFromValueFunction ([kind] (float v, int) { return toText (kind, v); })
                   .withValueFromStringFunction ([kind, defaultValue] (const juce::String& t)
                                                 { return fromText (kind, t, defaultValue); });
    }

    /** bNN_dyn_threshold: text both ways in the band's current Auto mode.
        `autoSlot` points at the processor-owned slot that holds the band's
        bNN_dyn_auto raw value (filled once after the APVTS is built; null
        reads as Off). Both lambdas only LOAD it. */
    inline juce::AudioParameterFloatAttributes attributesForDynThreshold (const std::atomic<float>* const* autoSlot,
                                                                         float defaultValue)
    {
        const auto autoOn = [autoSlot]
        {
            const std::atomic<float>* a = autoSlot != nullptr ? *autoSlot : nullptr;
            return a != nullptr && a->load (std::memory_order_relaxed) >= 0.5f;
        };

        return juce::AudioParameterFloatAttributes()
                   .withStringFromValueFunction ([autoOn] (float v, int) { return dynThresholdToText (v, autoOn()); })
                   .withValueFromStringFunction ([autoOn, defaultValue] (const juce::String& t)
                                                 { return textToDynThreshold (t, defaultValue, autoOn()); });
    }
} // namespace opeq::paramtext
