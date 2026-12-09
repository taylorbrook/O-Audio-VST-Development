# Stage 2 research numerics

Research prototypes behind `../RESEARCH.md`. Not plugin code. numpy + scipy; the C++ files build with `clang++ -std=c++20 -O3`.

| File | RESEARCH.md section |
|------|---------------------|
| `floor.py` | 1 (detector floor, onset from silence) |
| `lim.py` | 6, 7 (interpolator table, release recursion, boxcar exactness, lookahead change) |
| `rot.py` | 4 (G-ROT float floor) |
| `click.py`, `click_variants.py` | 8 (local kappa per parameter) |
| `bench.cpp` | 5, 9 (hot-loop cost at 64 channels) |
| `fz.cpp` | 3 (denormal x 1.0f under flush-to-zero) |
