// VERIFY repro (issue 1): DynDetector keeps a stale right-lane follower (pR) across a
// placement round trip Stereo -> Left -> Stereo. Mirrors the processor's step 4:
// a placement change calls reset (DynReset::filter) only, then configure.
#include "Designer.h"
#include "Dynamics.h"
#include <cmath>
#include <cstdio>
#include <vector>
int main()
{
    const double fs = 48000.0; const int K = 32;
    eq::Designer designer; designer.prepare (fs);
    eq::DynDetector det; det.prepare (fs, true);
    eq::BandInput in {}; in.settings = { eq::Type::bell, 1000.0, 0.0, 1.0, 0 }; in.active = true; in.dynArmed = true;
    std::vector<double> loud (K), quiet (K, 0.0);
    auto runFor = [&] (double seconds, bool rightLoud, double& phase)
    {
        const int ticks = (int) (seconds * fs / K);
        double level = 0.0;
        for (int t = 0; t < ticks; ++t)
        {
            for (int i = 0; i < K; ++i) { loud[i] = 0.5 * std::sin (phase); phase += 2.0 * M_PI * 1000.0 / fs; }
            det.run (quiet.data(), rightLoud ? loud.data() : quiet.data(), K);
            level = det.tick();
        }
        return level;
    };
    double ph = 0.0;
    in.placement = eq::Placement::stereo; det.configure (in, 10.0, 150.0, designer);
    std::printf ("A  Stereo, right lane 1 kHz at -6 dBFS for 1 s:      level %8.2f dB\n", runFor (1.0, true, ph));
    in.placement = eq::Placement::left; det.reset (eq::DynReset::filter); det.configure (in, 10.0, 150.0, designer);
    std::printf ("B  Left, both lanes silent for 30 s (release 150 ms): level %8.2f dB\n", runFor (30.0, false, ph));
    in.placement = eq::Placement::stereo; det.reset (eq::DynReset::filter); det.configure (in, 10.0, 150.0, designer);
    det.run (quiet.data(), quiet.data(), K);
    const double first = det.tick();
    std::printf ("C  back to Stereo, still silent, FIRST tick:          level %8.2f dB  (expected about -300)\n", first);
    std::printf ("   offset at thr -30, range -12: %+.2f dB (expected +0.00)\n", eq::gainComputer (first, -30.0, -12.0));
    std::printf ("D  100 ms later (silent):                             level %8.2f dB\n", runFor (0.1, false, ph));
    return 0;
}
