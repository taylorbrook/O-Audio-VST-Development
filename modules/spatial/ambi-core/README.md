# ambi-core

Header-only ambisonic building blocks, namespace `ouaricon::ambi`. AmbiX throughout: ACN channel order, SN3D normalisation, orders 1–7 (4…64 channels).

| Header | JUCE | What |
|---|---|---|
| `AmbiOrder.h` | no | `kMaxOrder`, `kMaxChannels`, `channelsForOrder`, `orderForChannelCount` (1…7 or −1), `orderOfChannel`, `acnIndex`, `firstChannelOfOrder` |
| `AmbiWeights.h` | no | Per-order and per-channel tables: `sn3dEnergyWeight` (2n+1), `sn3dToN3d`, `n3dToSn3d` |
| `FieldEnergy.h` | no | Per-order powers `P_n`, weighted field energy `e`, per-order norm `max_n P_n`; float block forms, double single-sample forms |
| `ShRotation.h` | no | SH rotation blocks for orders 1–7 (Ivanic–Ruedenberg, double), 679 elements in `rotIndex` layout; `build`, `fromQuaternion`, `fromYawPitchRoll`, `apply`, `toDense` |
| `AmbiBusLayout.h` | `juce_audio_processors_headless` | `isSupportedLayout`, `orderForLayout`, `defaultBuses (order)` |
| `testkit/AmbiTestKit.h` | no | Tests only. Double SH evaluator, splitmix64, Haar rotations, scene generators, beam families, metrics |

## Add to a plugin

```cmake
ouaricon_add_module(<Target> ambi-core)
```

Only `cpp/` reaches the plugin. A test harness that wants the kit adds `modules/spatial/ambi-core/testkit` to its own include directories.

## Bus layout

```cpp
#include "AmbiBusLayout.h"

MyProcessor() : AudioProcessor (ouaricon::ambi::defaultBuses (3)) {}

bool isBusesLayoutSupported (const BusesLayout& l) const override
{
    return ouaricon::ambi::isSupportedLayout (l);
}
```

The predicate is size-only: main input and output enabled, equal channel counts, and the count is 4, 9, 16, 25, 36, 49 or 64. It accepts `ambisonic (n)`, `discreteChannels (q)` and named sets of the right size (`quadraphonic()` is how Logic reaches a first-order instance). It never looks at `getAmbisonicOrder()`, the wrapper type or any state — hosts probe it for every pair of 1…16-channel sets at instantiation.

`juce::AudioProcessor::BusesProperties` is a protected type; the header re-exports it as `ouaricon::ambi::BusesProperties`.

## Field energy

For an SN3D signal, `P_n` is the sum of squares of the channels of order n and

```
e = Σ d_n (2n+1) P_n / Σ d_n (2n+1)        n = 0 … N_det
```

A plane wave of amplitude s reads `e = s²` at every order and every `N_det ≤ N`, and `e` and each `P_n` are unchanged by any rotation of the scene. `maxOrderPower` returns `max_n P_n`; its square root bounds every SH channel, `√e`, and every beam of the basic / max-rE / in-phase / cardioid / omni families.

## Rotation

```cpp
double R3[3][3], R[ouaricon::ambi::kNumRotElems];
ouaricon::ambi::ShRotation::fromYawPitchRoll (yawDeg, pitchDeg, rollDeg, R3);
ouaricon::ambi::ShRotation::build (R3, order, R);
ouaricon::ambi::ShRotation::apply (R, order, in, out);   // in != out
```

- Active convention: `R · y(d) = y(R3 · d)`. The same blocks serve SN3D and N3D.
- Storage: blocks l = 1…N contiguous, order 0 implicit. `rotIndex (l, m, n) = blockOffset (l) + (m + l)(2l + 1) + (n + l)`, row m = output ACN `l² + l + m`, column n = input ACN `l² + l + n`; `blockOffset (l) = l(4l² − 1)/3 − 1`.
- `fromYawPitchRoll` follows O-simpleAmbisonics' `ShRotator` (`Rz · Ry′ · Rx`, degrees).
- v1 is for design-time and test use: `build` computes its u / v / w coefficients on the fly and carries no audio-thread contract.

## Tests

Standalone console app, not part of the root build:

```
cmake -S modules/spatial/ambi-core/tests -B build/ambi-core-tests -G Ninja -DCMAKE_BUILD_TYPE=Release
ninja -C build/ambi-core-tests && build/ambi-core-tests/ambi-core-tests_artefacts/Release/ambi-core-tests
```

AC-1…AC-8. Each check is followed by a negative control — a deliberately wrong variant in the same binary — that must fail. Exit 0 only if all eight checks pass and all eight controls fail.

`tests/RotationGoldens.h` is generated:

```
python3 modules/spatial/ambi-core/tests/tools/gen_rotation_goldens.py > modules/spatial/ambi-core/tests/RotationGoldens.h
```

The generator needs numpy and scipy only. It projects rotated harmonics on a 128-point Gauss–Legendre × azimuth quadrature (exact for products of two order-7 harmonics) and aborts if its own Gram, leakage or re-encoding checks leave their bounds. It shares no code with `ShRotation.h` or the test kit.

## Not in v1

t-design tables and projector builders, a lock-free matrix publisher, a covariance analyser, and real-time (float, audio-thread) rotation with precomputed coefficient tables.
