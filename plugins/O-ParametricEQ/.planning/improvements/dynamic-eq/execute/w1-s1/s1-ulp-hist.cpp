#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <random>
struct R { float s, e, k; float from(float p) const { p = std::fmin(1.f, std::fmax(0.f, p)); if (p > 0) p = std::exp(std::log(p) / k); return s + (e - s) * p; }
  float to(float v) const { float p = (v - s) / (e - s); p = std::fmin(1.f, std::fmax(0.f, p)); return std::pow(p, k); } };
static float skewFor(float s, float e, float c) { return (float)(std::log(0.5) / std::log((c - s) / (e - s))); }
static long ulp(float a, float b){ int32_t x,y; std::memcpy(&x,&a,4); std::memcpy(&y,&b,4); return labs((long)x-(long)y); }
int main() {
  struct N { const char* n; float s, e, c; } ns[] = { {"freq",10,30000,1000},{"q",0.025f,40,1},{"attack",0.1f,500,7.0711f},{"release",5,5000,158.11f} };
  std::mt19937 g(1); std::uniform_real_distribution<float> u(0,1);
  for (auto& n : ns) { R r{n.s,n.e,skewFor(n.s,n.e,n.c)}; long h[6]={0}; int N=1000000; long mx=0;
    for (int i=0;i<N;++i){ float x=u(g); float v=r.from(x); float gA=r.to(v); float gB=r.to(r.from(gA)); long d=ulp(gA,gB); if(d>mx)mx=d; h[d>5?5:d]++; }
    std::printf("%-8s miss %.3f %%  1 ULP %.3f %%  2 ULP %.3f %%  3 ULP %.3f %%  >=4 %.4f %%  max %ld\n", n.n, 100.0*(N-h[0])/N, 100.0*h[1]/N, 100.0*h[2]/N, 100.0*h[3]/N, 100.0*(h[4]+h[5])/N, mx); }
}
