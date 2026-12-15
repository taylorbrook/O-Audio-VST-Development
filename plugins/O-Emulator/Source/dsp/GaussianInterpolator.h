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

    O-Emulator — GaussianInterpolator (Stage 2, Task 3; ROM tables v1.7.0)

    The 4-tap Gaussian upsampler of the SNES S-DSP and the PS1 SPU — the
    source of the famous dark rolloff. Kernel (identical index layout on both
    chips, i = top 8 bits of the fractional phase):

        out = g[255-i]·s[n-3] + g[511-i]·s[n-2] + g[256+i]·s[n-1] + g[i]·s[n]

    The interpolation point sits between s[n-2] and s[n-1], so the kernel's
    effective delay is ~2 console samples (budgeted in ConsoleEngine's latency
    alignment). Both tables are symmetric bells, so that holds for both.

    ── Table provenance (v1.7.0) ─────────────────────────────────────────────
    Both 512-entry tables are HARDWARE CONSTANT data, transcribed verbatim by
    mechanical extraction from the published documentation:

      SNES S-DSP  — Martin Korth, "fullsnes", section "SNES APU DSP BRR
                    Pitch" › "4-Point Gaussian Interpolation".
                    https://problemkaputt.de/fullsnes.htm
                    (the same ROM as anomie's S-DSP doc). Scale: the chip
                    sums (g·s) SAR 10 then SAR 1, i.e. g / 2048.
      PS1 SPU     — Martin Korth, "psx-spx" (Nocash PSX Specifications),
                    section "SPU ADPCM Pitch" › "4-Point Gaussian
                    Interpolation". https://problemkaputt.de/psx-spx.htm
                    Scale: (g·s) SAR 15, i.e. g / 32768.

    Verification (sources fetched 2026-12-14; the render harness re-checks
    all of it against the compiled tables, gate GT1):
      SNES  g[0]=0, g[255]=0x172, g[256]=0x176, g[511]=0x519;
            every 4-tap sum g[i]+g[255-i]+g[256+i]+g[511-i] in 0x7FF..0x801
            (fullsnes: "sum up to 7FFh..801h"); FNV-1a-64 of the int16 LE
            values = 0xb1216dfae1423abe.
      PS1   g[0]=-1, g[255]=0x12C7, g[256]=0x1307, g[511]=0x59B3;
            every 4-tap sum in 0x7F7F..0x7F81 (psx-spx: "sum up to
            7F7Fh..7F81h"); FNV-1a-64 = 0x229d8f8355032a87.

    GPL hygiene: factual constant data only. NOTHING is ported from blargg's
    snes_spc, Mednafen, DuckStation or any other GPL implementation; the
    kernel is written from the spec equations above. Integer-path quirks
    (SNES 15-bit clamp, the 0x801-sum overflow glitch) are not modelled —
    the float path applies the tables' exact gains only.

    Until v1.6.2 both consoles shared a closed-form fit
    (g[k] = round(1305·exp(−1.268·(2 − k/256)²)) / 2048).

  ==============================================================================
*/

#pragma once

#include <juce_core/juce_core.h>

#include <array>
#include <cmath>
#include <cstdint>

namespace oemu
{

class GaussianInterpolator
{
public:
    /** Which chip's ROM table the kernel reads. */
    enum class Rom { snes, ps1 };

    /** S-DSP Gaussian ROM, verbatim (fullsnes), entries 000h..1FFh. */
    static constexpr std::array<int16_t, 512> kSnesRom {{
           0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,
           1,    1,    1,    1,    1,    1,    1,    1,    1,    1,    1,    2,    2,    2,    2,    2,
           2,    2,    3,    3,    3,    3,    3,    4,    4,    4,    4,    4,    5,    5,    5,    5,
           6,    6,    6,    6,    7,    7,    7,    8,    8,    8,    9,    9,    9,   10,   10,   10,
          11,   11,   11,   12,   12,   13,   13,   14,   14,   15,   15,   15,   16,   16,   17,   17,
          18,   19,   19,   20,   20,   21,   21,   22,   23,   23,   24,   24,   25,   26,   27,   27,
          28,   29,   29,   30,   31,   32,   32,   33,   34,   35,   36,   36,   37,   38,   39,   40,
          41,   42,   43,   44,   45,   46,   47,   48,   49,   50,   51,   52,   53,   54,   55,   56,
          58,   59,   60,   61,   62,   64,   65,   66,   67,   69,   70,   71,   73,   74,   76,   77,
          78,   80,   81,   83,   84,   86,   87,   89,   90,   92,   94,   95,   97,   99,  100,  102,
         104,  106,  107,  109,  111,  113,  115,  117,  118,  120,  122,  124,  126,  128,  130,  132,
         134,  137,  139,  141,  143,  145,  147,  150,  152,  154,  156,  159,  161,  163,  166,  168,
         171,  173,  175,  178,  180,  183,  186,  188,  191,  193,  196,  199,  201,  204,  207,  210,
         212,  215,  218,  221,  224,  227,  230,  233,  236,  239,  242,  245,  248,  251,  254,  257,
         260,  263,  267,  270,  273,  276,  280,  283,  286,  290,  293,  297,  300,  304,  307,  311,
         314,  318,  321,  325,  328,  332,  336,  339,  343,  347,  351,  354,  358,  362,  366,  370,
         374,  378,  381,  385,  389,  393,  397,  401,  405,  410,  414,  418,  422,  426,  430,  434,
         439,  443,  447,  451,  456,  460,  464,  469,  473,  477,  482,  486,  491,  495,  499,  504,
         508,  513,  517,  522,  527,  531,  536,  540,  545,  550,  554,  559,  563,  568,  573,  577,
         582,  587,  592,  596,  601,  606,  611,  615,  620,  625,  630,  635,  640,  644,  649,  654,
         659,  664,  669,  674,  678,  683,  688,  693,  698,  703,  708,  713,  718,  723,  728,  732,
         737,  742,  747,  752,  757,  762,  767,  772,  777,  782,  787,  792,  797,  802,  806,  811,
         816,  821,  826,  831,  836,  841,  846,  851,  855,  860,  865,  870,  875,  880,  884,  889,
         894,  899,  904,  908,  913,  918,  923,  927,  932,  937,  941,  946,  951,  955,  960,  965,
         969,  974,  978,  983,  988,  992,  997, 1001, 1005, 1010, 1014, 1019, 1023, 1027, 1032, 1036,
        1040, 1045, 1049, 1053, 1057, 1061, 1066, 1070, 1074, 1078, 1082, 1086, 1090, 1094, 1098, 1102,
        1106, 1109, 1113, 1117, 1121, 1125, 1128, 1132, 1136, 1139, 1143, 1146, 1150, 1153, 1157, 1160,
        1164, 1167, 1170, 1174, 1177, 1180, 1183, 1186, 1190, 1193, 1196, 1199, 1202, 1205, 1207, 1210,
        1213, 1216, 1219, 1221, 1224, 1227, 1229, 1232, 1234, 1237, 1239, 1241, 1244, 1246, 1248, 1251,
        1253, 1255, 1257, 1259, 1261, 1263, 1265, 1267, 1269, 1270, 1272, 1274, 1275, 1277, 1279, 1280,
        1282, 1283, 1284, 1286, 1287, 1288, 1290, 1291, 1292, 1293, 1294, 1295, 1296, 1297, 1297, 1298,
        1299, 1300, 1300, 1301, 1302, 1302, 1303, 1303, 1303, 1304, 1304, 1304, 1304, 1304, 1305, 1305,
    }};

    /** PS1 SPU Gaussian ROM, verbatim (psx-spx), entries 000h..1FFh. */
    static constexpr std::array<int16_t, 512> kPs1Rom {{
           -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
            0,     0,     0,     0,     0,     0,     0,     1,     1,     1,     1,     2,     2,     2,     3,     3,
            3,     4,     4,     5,     5,     6,     7,     7,     8,     9,     9,    10,    11,    12,    13,    14,
           15,    16,    17,    18,    19,    21,    22,    24,    25,    27,    28,    30,    32,    33,    35,    37,
           39,    41,    44,    46,    48,    51,    53,    56,    58,    61,    64,    67,    70,    73,    77,    80,
           84,    87,    91,    95,    99,   103,   107,   111,   116,   120,   125,   130,   135,   140,   145,   150,
          156,   161,   167,   173,   179,   186,   192,   199,   205,   212,   219,   227,   234,   242,   250,   257,
          266,   274,   283,   291,   300,   309,   319,   328,   338,   348,   358,   369,   379,   390,   401,   412,
          424,   436,   448,   460,   473,   485,   498,   512,   525,   539,   553,   567,   582,   597,   612,   627,
          643,   659,   675,   692,   708,   726,   743,   761,   779,   797,   816,   835,   854,   874,   894,   914,
          935,   956,   977,   999,  1020,  1043,  1066,  1089,  1112,  1136,  1160,  1184,  1209,  1234,  1260,  1286,
         1312,  1339,  1366,  1394,  1422,  1450,  1479,  1508,  1537,  1567,  1598,  1628,  1660,  1691,  1723,  1756,
         1789,  1822,  1856,  1890,  1924,  1959,  1995,  2031,  2067,  2104,  2141,  2179,  2217,  2256,  2295,  2334,
         2374,  2415,  2456,  2497,  2539,  2582,  2624,  2668,  2712,  2756,  2801,  2846,  2892,  2938,  2985,  3032,
         3079,  3128,  3176,  3225,  3275,  3325,  3376,  3427,  3479,  3531,  3584,  3637,  3691,  3745,  3799,  3855,
         3910,  3967,  4023,  4081,  4138,  4197,  4255,  4315,  4374,  4435,  4495,  4557,  4619,  4681,  4744,  4807,
         4871,  4935,  5000,  5065,  5131,  5197,  5264,  5332,  5399,  5468,  5536,  5606,  5676,  5746,  5817,  5888,
         5959,  6032,  6104,  6177,  6251,  6325,  6400,  6475,  6550,  6626,  6702,  6779,  6856,  6934,  7012,  7091,
         7170,  7249,  7329,  7409,  7490,  7571,  7653,  7735,  7817,  7900,  7983,  8066,  8150,  8234,  8319,  8404,
         8489,  8575,  8661,  8748,  8834,  8922,  9009,  9097,  9185,  9273,  9362,  9451,  9541,  9630,  9720,  9811,
         9901,  9992, 10083, 10174, 10266, 10358, 10450, 10542, 10635, 10727, 10820, 10913, 11007, 11100, 11194, 11288,
        11382, 11476, 11571, 11665, 11760, 11855, 11950, 12045, 12140, 12236, 12331, 12427, 12522, 12618, 12714, 12809,
        12905, 13001, 13097, 13193, 13289, 13385, 13481, 13577, 13673, 13769, 13865, 13961, 14056, 14152, 14248, 14343,
        14439, 14534, 14630, 14725, 14820, 14915, 15010, 15104, 15199, 15293, 15387, 15481, 15575, 15669, 15762, 15855,
        15948, 16041, 16133, 16226, 16317, 16409, 16500, 16592, 16682, 16773, 16863, 16953, 17042, 17131, 17220, 17308,
        17396, 17484, 17571, 17658, 17744, 17830, 17916, 18001, 18086, 18170, 18254, 18337, 18420, 18502, 18584, 18665,
        18746, 18826, 18905, 18985, 19063, 19141, 19219, 19295, 19372, 19447, 19522, 19597, 19671, 19744, 19816, 19888,
        19959, 20030, 20100, 20169, 20238, 20306, 20373, 20439, 20505, 20570, 20634, 20698, 20760, 20822, 20884, 20944,
        21004, 21063, 21121, 21178, 21235, 21290, 21345, 21399, 21452, 21505, 21556, 21607, 21657, 21706, 21754, 21801,
        21848, 21893, 21938, 21982, 22025, 22066, 22107, 22148, 22187, 22225, 22262, 22299, 22334, 22369, 22402, 22435,
        22467, 22498, 22527, 22556, 22584, 22611, 22637, 22662, 22686, 22709, 22731, 22752, 22772, 22791, 22809, 22826,
        22842, 22857, 22872, 22885, 22897, 22908, 22918, 22927, 22935, 22942, 22948, 22953, 22957, 22960, 22962, 22963,
    }};

    /** Divisor that turns a ROM entry into a unity-referenced gain. */
    static constexpr double romScale (Rom r) noexcept
    {
        return r == Rom::ps1 ? 32768.0 : 2048.0;
    }

    /** Select the ROM. Pointer swap only (tables are prebuilt by
        warmTable()), but call it from prepare, not mid-stream. */
    void setRom (Rom r) noexcept { rom = r; g = &table (r); }

    Rom getRom() const noexcept { return rom; }

    void reset() noexcept { h0 = h1 = h2 = h3 = 0.0f; }

    /** Advance the console-domain history by one sample (newest last). */
    void push (float s) noexcept
    {
        h3 = h2;
        h2 = h1;
        h1 = h0;
        h0 = s;
    }

    /** Interpolate at fractional position `frac` in [0, 1) between s[n-2] and
        s[n-1]. Table entries are pre-scaled, so this is 4 MACs. */
    float interpolate (double frac) const noexcept
    {
#if OUARICON_RENDER_HARNESS
        const auto& t = legacyFitForTest ? legacyFitTable() : *g;
#else
        const auto& t = *g;
#endif
        const int i = juce::jlimit (0, 255, (int) (frac * 256.0));

        return t[(size_t) (255 - i)] * h3
             + t[(size_t) (511 - i)] * h2
             + t[(size_t) (256 + i)] * h1
             + t[(size_t) i]         * h0;
    }

    /** Touch the shared tables OFF the audio thread (magic-static init).
        Called from ConsoleResampler::prepare(). */
    static void warmTable() { (void) table (Rom::snes); (void) table (Rom::ps1); }

    /** The scaled float table actually used by interpolate(). */
    static const std::array<float, 512>& table (Rom r)
    {
        static const std::array<float, 512> snes = buildTable (kSnesRom, romScale (Rom::snes));
        static const std::array<float, 512> ps1  = buildTable (kPs1Rom,  romScale (Rom::ps1));
        return r == Rom::ps1 ? ps1 : snes;
    }

#if OUARICON_RENDER_HARNESS
    /** NEGATIVE CONTROL ONLY: the pre-1.7.0 closed-form fit, for BOTH
        consoles. Process-wide; the harness sets it around a render. */
    static inline bool legacyFitForTest = false;

    static const std::array<float, 512>& legacyFitTable()
    {
        static const std::array<float, 512> t = []
        {
            std::array<float, 512> f {};
            for (int k = 0; k < 512; ++k)
            {
                const double d = 2.0 - (double) k / 256.0;
                f[(size_t) k] = (float) (std::round (1305.0 * std::exp (-1.268 * d * d)) / 2048.0);
            }
            return f;
        }();
        return t;
    }
#endif

private:
    static std::array<float, 512> buildTable (const std::array<int16_t, 512>& rom, double scale)
    {
        std::array<float, 512> t {};

        for (size_t k = 0; k < 512; ++k)
            t[k] = (float) ((double) rom[k] / scale);

        return t;
    }

    Rom rom = Rom::snes;
    const std::array<float, 512>* g = &table (Rom::snes);

    // 4-tap console-domain history, h0 newest (= s[n]).
    float h0 = 0.0f, h1 = 0.0f, h2 = 0.0f, h3 = 0.0f;
};

} // namespace oemu
