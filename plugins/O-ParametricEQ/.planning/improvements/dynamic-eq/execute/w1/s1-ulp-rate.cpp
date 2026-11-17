#include <cmath>
#include <cstdio>
#include <random>
struct R { float s, e, k; float from(float p) const { p = std::fmin(1.f, std::fmax(0.f, p)); if (p > 0) p = std::exp(std::log(p) / k); return s + (e - s) * p; }
  float to(float v) const { float p = (v - s) / (e - s); p = std::fmin(1.f, std::fmax(0.f, p)); return std::pow(p, k); } };
static float skewFor(float s, float e, float c) { return (float)(std::log(0.5) / std::log((c - s) / (e - s))); }
int main() {
  struct N { const char* n; float s, e, c; } ns[] = { {"freq",10,30000,1000},{"q",0.025f,40,1},{"attack",0.1f,500,7.0711f},{"release",5,5000,158.11f} };
  std::mt19937 g(1); std::uniform_real_distribution<float> u(0,1);
  for (auto& n : ns) { R r{n.s,n.e,skewFor(n.s,n.e,n.c)}; int bad=0, N=1000000;
    for (int i=0;i<N;++i){ float x=u(g); float v=r.from(x); float gA=r.to(v); float vB=r.from(gA); float gB=r.to(vB); if (gA!=gB) ++bad; }
    std::printf("%-8s skew %.6f  S1-type miss rate %.4f %%\n", n.n, r.k, 100.0*bad/N); }
}
