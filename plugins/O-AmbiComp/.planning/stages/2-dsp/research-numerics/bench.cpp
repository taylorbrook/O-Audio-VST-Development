// O-AmbiComp Stage 2 research prototype: cost of the hot loops at Q = 64, 48 kHz, 64-sample blocks.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>
#include <pthread.h>
#include <pthread/qos.h>
constexpr int Q = 64, N = 7, B = 64, D = 12, TAPS = 2 * D, LMAX = 240;
constexpr double FS = 48000.0;
static int firstOf (int n) { return n * n; }
struct Svf { float g, R2, h; };
static Svf mk (double fc) { Svf s; s.g = (float) std::tan (M_PI * fc / FS); s.R2 = (float) std::sqrt (2.0); s.h = (float) (1.0 / (1.0 + s.R2 * s.g + s.g * s.g)); return s; }
// (a) out-of-line per-sample call, the shape of juce::dsp::StateVariableTPTFilter::processSample without LTO
struct JuceLike { Svf c; std::vector<float> s1, s2; bool hp;
  __attribute__((noinline)) float processSample (int ch, float x) {
    auto& a = s1[(size_t) ch]; auto& b = s2[(size_t) ch];
    auto yHP = c.h * (x - a * (c.g + c.R2) - b); auto yBP = yHP * c.g + a; a = yHP * c.g + yBP; auto yLP = yBP * c.g + b; b = yBP * c.g + yLP;
    return hp ? yHP : yLP; } };
template <typename F> static double timeIt (F&& f, int blocks) {
  double best = 1e30;
  for (int rep = 0; rep < 7; ++rep) { auto t0 = std::chrono::steady_clock::now(); for (int k = 0; k < blocks; ++k) f (k);
    best = std::min (best, std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count()); }
  return 100.0 * best / (blocks * B / FS); }   // % of one core
int main() {
  pthread_set_qos_class_self_np (QOS_CLASS_USER_INTERACTIVE, 0);
  const int blocks = 3000;
  std::vector<std::vector<float>> in (Q, std::vector<float> ((size_t) B * 16)), sc (Q, std::vector<float> (B)), out (Q, std::vector<float> (B));
  unsigned s = 1; for (auto& c : in) for (auto& v : c) { s = s * 1664525u + 1013904223u; v = ((int) (s >> 8) / 8388608.0f - 1.0f) * 0.2f; }
  auto src = [&] (int q, int k) { return in[(size_t) q].data() + (size_t) (k % 15) * B; };
  volatile float sink = 0;
  // ---------------- SC filters (HPF + LPF)
  JuceLike jh { mk (200.0), std::vector<float> (Q), std::vector<float> (Q), true }, jl { mk (8000.0), std::vector<float> (Q), std::vector<float> (Q), false };
  double a = timeIt ([&] (int k) { for (int q = 0; q < Q; ++q) { const float* x = src (q, k); float* y = sc[(size_t) q].data();
      for (int i = 0; i < B; ++i) y[i] = jl.processSample (q, jh.processSample (q, x[i])); } sink = sc[5][7]; }, blocks);
  Svf ch = mk (200.0), cl = mk (8000.0); std::vector<float> h1 (Q), h2 (Q), l1 (Q), l2 (Q);
  double b = timeIt ([&] (int k) { for (int q = 0; q < Q; ++q) { const float* x = src (q, k); float* y = sc[(size_t) q].data();
      float a1 = h1[q], a2 = h2[q], b1 = l1[q], b2 = l2[q];
      for (int i = 0; i < B; ++i) { float yHP = ch.h * (x[i] - a1 * (ch.g + ch.R2) - a2); float yBP = yHP * ch.g + a1; a1 = yHP * ch.g + yBP; float yLP = yBP * ch.g + a2; a2 = yBP * ch.g + yLP;
        float zHP = cl.h * (yHP - b1 * (cl.g + cl.R2) - b2); float zBP = zHP * cl.g + b1; b1 = zHP * cl.g + zBP; float zLP = zBP * cl.g + b2; b2 = zBP * cl.g + zLP; y[i] = zLP; }
      h1[q] = a1; h2[q] = a2; l1[q] = b1; l2[q] = b2; } sink = sc[5][7]; }, blocks);
  // (c) sample-major scratch [i*Q + q], inner loop over channels (vectorises: no dependency between channels)
  std::vector<float> il ((size_t) B * Q);
  double c = timeIt ([&] (int k) {
      for (int q = 0; q < Q; ++q) { const float* x = src (q, k); for (int i = 0; i < B; ++i) il[(size_t) i * Q + q] = x[i]; }
      float* a1 = h1.data(); float* a2 = h2.data(); float* b1 = l1.data(); float* b2 = l2.data();
      for (int i = 0; i < B; ++i) { float* x = il.data() + (size_t) i * Q;
        for (int q = 0; q < Q; ++q) { float yHP = ch.h * (x[q] - a1[q] * (ch.g + ch.R2) - a2[q]); float yBP = yHP * ch.g + a1[q]; a1[q] = yHP * ch.g + yBP; float yLP = yBP * ch.g + a2[q]; a2[q] = yBP * ch.g + yLP;
          float zHP = cl.h * (yHP - b1[q] * (cl.g + cl.R2) - b2[q]); float zBP = zHP * cl.g + b1[q]; b1[q] = zHP * cl.g + zBP; float zLP = zBP * cl.g + b2[q]; b2[q] = zBP * cl.g + zLP; x[q] = zLP; } }
      for (int q = 0; q < Q; ++q) { float* y = sc[(size_t) q].data(); for (int i = 0; i < B; ++i) y[i] = il[(size_t) i * Q + q]; }
      sink = sc[5][7]; }, blocks);
  std::printf ("SC HPF+LPF, 64 ch:  (a) out-of-line processSample %.3f %%   (b) inline, channel-major %.3f %%   (c) sample-major, vectorised across channels %.3f %% (incl. transpose in and out)\n", a, b, c);
  // ---------------- per-order powers + e (channel-major)
  std::vector<std::vector<float>> Pn (N + 1, std::vector<float> (B)); std::vector<float> e (B), g (B), gm (B);
  double p = timeIt ([&] (int k) { for (int n = 0; n <= N; ++n) { float* P = Pn[(size_t) n].data(); std::fill (P, P + B, 0.0f);
        for (int q = firstOf (n); q < firstOf (n + 1); ++q) { const float* x = src (q, k); for (int i = 0; i < B; ++i) P[i] += x[i] * x[i]; } }
      for (int i = 0; i < B; ++i) { float num = 0; for (int n = 0; n <= N; ++n) num += (2 * n + 1) * Pn[(size_t) n][i]; e[i] = num / 64.0f; } sink = e[3]; }, blocks);
  // ---------------- gain computer (per sample: sqrt, log10, branch, pow)
  float env = -60.0f, ebar = 0;
  double gc = timeIt ([&] (int) { for (int i = 0; i < B; ++i) { ebar += (e[i] - ebar) * 0.002f; float L = std::max (20.0f * std::log10 (std::max (std::sqrt (ebar), 1e-12f)), -60.0f);
        env += (L - env) * (L > env ? 0.002f : 0.0002f); float x = env + 30.0f; float gr = x < -3 ? 0 : (x > 3 ? x * 0.6667f : 0.6667f * (x + 3) * (x + 3) / 12.0f);
        g[i] = std::pow (10.0f, -gr * 0.05f); gm[i] = g[i]; } sink = g[1]; }, blocks);
  // ---------------- limiter detector: x_m = x * G_m with 2D history, 3 phases x 24 taps, 4-phase per-order powers
  std::vector<float> tab (3 * TAPS); for (int r = 0; r < 3; ++r) for (int k = 0; k < TAPS; ++k) { double t = (4 * k + r + 1 - 4 * D) / 4.0; tab[(size_t) (r * TAPS + k)] = (float) (t == 0 ? 1 : std::sin (M_PI * t) / (M_PI * t) * 0.9); }
  std::vector<std::vector<float>> xm (Q, std::vector<float> (TAPS + B)); std::vector<std::vector<float>> Pa ((N + 1) * 4, std::vector<float> (B)); std::vector<float> ph (B), pk (B);
  auto fir = [&] (int k, bool axpy) {
      for (auto& P : Pa) std::fill (P.begin(), P.end(), 0.0f);
      for (int q = 0; q < Q; ++q) { const float* x = src (q, k); float* m = xm[(size_t) q].data();
        std::memmove (m, m + B, TAPS * sizeof (float)); for (int i = 0; i < B; ++i) m[TAPS + i] = x[i] * gm[i];
        int n = (int) std::sqrt ((double) q); const float* cur = m + TAPS;     // cur[i - k]
        { float* P = Pa[(size_t) (n * 4)].data(); for (int i = 0; i < B; ++i) { float v = cur[i - D]; P[i] += v * v; } }
        for (int r = 0; r < 3; ++r) { const float* h = tab.data() + r * TAPS;
          if (axpy) { for (int i = 0; i < B; i += 8) { float acc[8] = {}; for (int t = 0; t < TAPS; ++t) { const float c0 = h[t]; const float* xs = cur + i - t; for (int j = 0; j < 8; ++j) acc[j] += c0 * xs[j]; } for (int j = 0; j < 8; ++j) ph[(size_t) (i + j)] = acc[j]; } }
          else { for (int i = 0; i < B; ++i) { float acc = 0; for (int t = 0; t < TAPS; ++t) acc += h[t] * cur[i - t]; ph[(size_t) i] = acc; } }
          float* P = Pa[(size_t) (n * 4 + r + 1)].data(); for (int i = 0; i < B; ++i) P[i] += ph[(size_t) i] * ph[(size_t) i]; } }
      for (int i = 0; i < B; ++i) { float mx = 0; for (auto& P : Pa) mx = std::max (mx, P[(size_t) i]); pk[(size_t) i] = std::sqrt (mx); } sink = pk[9]; };
  { fir (3, false); auto ref = pk; fir (3, true); fir(3,true); std::vector<float> a2 = pk; fir (3, false); fir(3,false); int diff = 0; for (int i = 0; i < B; ++i) diff += std::memcmp (&a2[(size_t) i], &pk[(size_t) i], 4) != 0; std::printf ("blocked-8 vs scalar dot form: %d differing pk samples of %d\n", diff, B); }
  double f1 = timeIt ([&] (int k) { fir (k, false); }, blocks), f2 = timeIt ([&] (int k) { fir (k, true); }, blocks);
  // ---------------- delay ring + gain
  std::vector<float> ring ((size_t) Q * LMAX); int w = 0;
  double dg = timeIt ([&] (int k) { for (int q = 0; q < Q; ++q) { float* r = ring.data() + (size_t) q * LMAX; const float* x = src (q, k); float* y = out[(size_t) q].data(); int ww = w;
        for (int i = 0; i < B; ++i) { float d = r[ww]; r[ww] = x[i]; y[i] = d; if (++ww == LMAX) ww = 0; } for (int i = 0; i < B; ++i) y[i] *= g[(size_t) i]; } w = (w + B) % LMAX; sink = out[3][3]; }, blocks);
  std::printf ("per-order powers + e %.3f %%   gain computer (sqrt, log10, pow per sample) %.3f %%\n", p, gc);
  std::printf ("limiter detector (pre-scale, 72 MAC/ch, 4-phase powers, max): dot-product form %.3f %%   blocked-8 form %.3f %%\n", f1, f2);
  std::printf ("delay ring + scalar gain %.3f %%\n", dg);
  std::printf ("TOTAL everything on: worst forms %.2f %%, best forms %.2f %%  (budget 5 %% = 20x real time)\n", a + p + gc + f1 + dg, std::min (b, c) + p + gc + std::min (f1, f2) + dg);
  return 0; }
