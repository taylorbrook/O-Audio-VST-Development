// Research prototype: O-AnalogSaturation circuit-level-models (v2.0.0 research).
// Standalone (no JUCE). Emulates the plugin's wet chain at the oversampled rate:
//   x*g -> model -> (tone filters) -> 5 Hz DC blocker -> mix with dry at INTENSITY
// and prints the harness metrics (AC RMS dB, peak, DC, THD 2..10) for the mix.
// The oversampler's FIRs are not emulated (a sine is its own ideal upsample).
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <sstream>
#include <string>
#include <vector>

static const double kPi = 3.14159265358979323846;
static std::map<std::string, std::string> gArgs;
static double arg(const char* k, double def) { auto it = gArgs.find(k); return it == gArgs.end() ? def : atof(it->second.c_str()); }
static std::string sarg(const char* k, const char* def) { auto it = gArgs.find(k); return it == gArgs.end() ? def : it->second; }
static std::vector<double> larg(const char* k, const char* def)
{
    std::vector<double> v; std::stringstream ss(sarg(k, def)); std::string t;
    while (std::getline(ss, t, ',')) v.push_back(atof(t.c_str()));
    return v;
}
static double driveCurve(double w) { double o = std::max(0.0, w - 0.5); return w + 4.0 * o * o; }

struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, s1 = 0, s2 = 0;
    void set(double B0, double B1, double B2, double A0, double A1, double A2) { b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0; }
    void peak(double sr, double f, double Q, double gain)
    {
        double A = std::sqrt(gain), om = 2 * kPi * f / sr, al = std::sin(om) / (2 * Q), c2 = -2 * std::cos(om);
        set(1 + al * A, c2, 1 - al * A, 1 + al / A, c2, 1 - al / A);
    }
    void highShelf(double sr, double f, double Q, double gain)
    {
        double A = std::sqrt(gain), am = A - 1, ap = A + 1, om = 2 * kPi * f / sr, co = std::cos(om), be = std::sin(om) * std::sqrt(A) / Q, amc = am * co;
        set(A * (ap + amc + be), A * -2.0 * (am + ap * co), A * (ap + amc - be), ap - amc + be, 2.0 * (am - ap * co), ap - amc - be);
    }
    void lowPass(double sr, double f, double Q)
    {
        double n = 1.0 / std::tan(kPi * f / sr), n2 = n * n, c1 = 1.0 / (1.0 + n / Q + n2);
        set(c1, 2 * c1, c1, 1, c1 * 2.0 * (1.0 - n2), c1 * (1.0 - n / Q + n2));
    }
    double tick(double x) { double y = b0 * x + s1; s1 = b1 * x - a1 * y + s2; s2 = b2 * x - a2 * y; return y; }
};

struct Model
{
    long iters = 0, maxIter = 0, solves = 0, nonconv = 0;
    void count(int it, bool conv) { iters += it; solves++; if (it > maxIter) maxIter = it; if (! conv) nonconv++; }
    virtual ~Model() {}
    virtual void prepare(double fs) = 0;
    virtual double tick(double x) = 0;   // x = driven input (input * g)
    virtual double range() const = 0;    // <MODEL>_DRIVE_RANGE
    virtual long fb() const { return 0; }
};

// ---------------------------------------------------------------- v1.9.0 ----
struct V19Diode : Model
{
    void prepare(double) override {}
    double range() const override { return 6.0; }
    double tick(double x) override
    {
        float xf = (float) x;
        float w = xf / std::pow(1.0f + std::abs(xf), 0.7f);
        w = w * 0.9f + w * w * w * 0.1f;
        float mag = std::abs(w);
        if (mag > 1.0f) w = std::copysign(1.0f + 0.5f * std::tanh((mag - 1.0f) / 0.5f), w);
        return w;
    }
};
struct V19Transformer : Model
{
    Biquad lf, hf;
    void prepare(double fs) override { lf.peak(fs, 60, 0.7, std::pow(10, 2.0 / 20)); hf.highShelf(fs, 8000, 0.7, std::pow(10, 1.0 / 20)); }
    double range() const override { return 7.5; }
    double tick(double x) override { return hf.tick(lf.tick(0.8f * std::tanh((float) x / 0.8f))); }
};
struct V19Tube : Model
{
    Biquad pr;
    void prepare(double fs) override { pr.peak(fs, 3000, 0.7, std::pow(10, 1.5 / 20)); }
    double range() const override { return 4.5; }
    double tick(double xd) override
    {
        float x = (float) xd, w = x >= 0 ? x / (1.0f + std::abs(x)) : std::tanh(x * 1.5f) / 1.5f;
        w = w + 0.1f * w * w * (w > 0 ? 1.0f : -1.0f);
        return pr.tick(w * 1.2f);
    }
};
struct V19Magnetic : Model
{
    Biquad bump, lp; float M = 0, Hp = 0, clamp = 0.3f; double os = 1;
    void prepare(double fs) override { bump.peak(fs, 80, 0.7, std::pow(10, 2.5 / 20)); lp.lowPass(fs, 12000, 0.707); clamp = 0.3f / (float) arg("os", 2); }
    double range() const override { return 3.0; }
    static float lang(float x) { if (std::abs(x) < 1e-4f) return x / 3 - x * x * x / 45; float e = std::exp(std::min(30.0f, std::max(-30.0f, 2 * x))); return (e + 1) / (e - 1) - 1 / x; }
    double tick(double xd) override
    {
        const float Ms = 1, a = 0.4f, al = 0.01f, k = 0.2f, c = 0.8f;
        float H = (float) xd, dH = std::min(clamp, std::max(-clamp, H - Hp)), d = dH >= 0 ? 1.0f : -1.0f;
        float He = H + al * M, q = He / a, Man = Ms * lang(q), dL;
        if (std::abs(q) < 1e-4f) dL = 1.0f / 3; else { float qc = std::min(15.0f, std::max(-15.0f, q)), e = std::exp(2 * qc), co = (e + 1) / (e - 1); dL = 1 - co * co + 1 / (qc * qc); }
        float dMan = Ms / a * dL, den = k * d - al * (Man - M);
        float dM = std::abs(den) > 0.01f ? (Man - M) / den + c * dMan : c * dMan;
        dM = std::min(5.0f, std::max(-5.0f, dM));
        M += dM * dH; M = std::min(Ms, std::max(-Ms, M)); if (! std::isfinite(M)) M = 0; Hp = H;
        return lp.tick(bump.tick(M));
    }
};

// ------------------------------------------------------------------ new -----
// DIODE: series R, shunt C, antiparallel Shockley pair. Trapezoidal + Newton,
// started from an outer bound so the iteration converges monotonically.
struct NewDiode : Model
{
    double R, C, Is, nVt, Vs, G, T = 0, g = 0, v1 = 0, u1 = 0, i1 = 0; int cap; bool warm;
    void prepare(double fs) override
    {
        R = arg("R", 2200); C = arg("C", 4.7e-9); Is = arg("Is", 2.4e-6); nVt = arg("nVt", 0.0453);
        Vs = arg("Vs", 0.207); G = arg("G", 1.0); cap = (int) arg("cap", 8); warm = arg("warm", 0) > 0;
        T = 1.0 / fs; g = 2 * C / T + 1 / R; v1 = u1 = i1 = 0;
    }
    double range() const override { return 6.0; }
    double tick(double x) override
    {
        const double u = x * Vs;
        const double b = v1 * (2 * C / T - 1 / R) + (u + u1) / R - i1;   // g*v + 2Is sinh(v/nVt) = b
        double v;
        if (warm) v = v1;
        else
        {
            const double lin = b / g, sat = nVt * std::asinh(b / (2 * Is));
            v = std::abs(lin) < std::abs(sat) ? lin : sat;
        }
        int it = 0; bool conv = false; double id = 0;
        for (; it < cap;)
        {
            const double e = std::exp(v / nVt), s = Is * (e - 1 / e), c = Is * (e + 1 / e);
            const double F = g * v + s - b, dF = g + c / nVt;
            double dv = F / dF;
            if (warm) dv = std::max(-0.1, std::min(0.1, dv));
            v -= dv; ++it;
            if (std::abs(dv) < 1e-7) { conv = true; break; }
        }
        { const double e = std::exp(v / nVt); id = Is * (e - 1 / e); }
        count(it, conv);
        v1 = v; u1 = u; i1 = id;
        return v / Vs * G;
    }
};

// TUBE: Koren 12AX7 common-cathode stage. Grid stopper + Miller C + grid
// conduction; plate load; cathode R with large bypass C plus a small partly
// bypassed section (presence shelf); output coupling C. 2x2 Newton on (Vgk, Vpk).
struct NewTube : Model
{
    double mu = 100, Ex = 1.4, Kg1 = 1060, Kp = 600, Kvb = 300;
    double Vb, Rp, Rg, Cm, Rk1, Ck1, Rk2, Ck2, Rgi, Vgam, wg, fco, Vs, Go;
    double T = 0, Gg = 0, Gk1 = 0, Gk2 = 0, rk = 0;
    double Vg = 0, Vk1 = 0, Vk2 = 0, Ig1 = 0, Ik1 = 0, u1 = 0, Vgk = 0, Vpk = 0, Vp0 = 0, hpX = 0, hpY = 0, hpR = 0; int cap;
    double range() const override { return 4.5; }
    long fb() const override { return fallbacks; }
    void koren(double vgk, double vpk, double& ip, double& dg, double& dp) const
    {
        const double s = std::sqrt(Kvb + vpk * vpk), z = Kp * (1 / mu + vgk / s);
        const double L = z > 30 ? z : std::log1p(std::exp(z)), sig = z > 30 ? 1.0 : 1.0 / (1.0 + std::exp(-z));
        const double E1 = vpk / Kp * L;
        if (E1 <= 0) { ip = dg = dp = 0; return; }
        const double p = std::pow(E1, Ex - 1) * 2 / Kg1;
        ip = p * E1;
        const double dIdE = Ex * p;
        dg = dIdE * vpk * sig / s;
        dp = dIdE * (L / Kp - vpk * vpk * sig * vgk / (s * s * s));
    }
    void grid(double vgk, double& ig, double& d) const
    {
        const double z = (vgk - Vgam) / wg;
        if (z > 30) { ig = (vgk - Vgam) / Rgi; d = 1 / Rgi; return; }
        const double e = std::exp(z);
        ig = wg * std::log1p(e) / Rgi; d = e / (1 + e) / Rgi;
    }
    // Solves the stage for companion values: Vg = (cg - Ig)/gg, Vk = rkk*(Ip+Ig) + bk.
    bool solve(double cg, double gg, double rkk, double bk, int maxIt, int& itOut)
    {
        int it = 0; bool conv = false;
        for (; it < maxIt;)
        {
            double ip, dg, dp, ig, di;
            koren(Vgk, Vpk, ip, dg, dp); grid(Vgk, ig, di);
            const double r1 = Vgk - ((cg - ig) / gg - rkk * (ip + ig) - bk);
            const double r2 = Vpk - (Vb - Rp * ip - rkk * (ip + ig) - bk);
            const double j11 = 1 + di / gg + rkk * (dg + di), j12 = rkk * dp;
            const double j21 = (Rp + rkk) * dg + rkk * di, j22 = 1 + (Rp + rkk) * dp;
            const double det = j11 * j22 - j12 * j21;
            double d1 = (r1 * j22 - r2 * j12) / det, d2 = (j11 * r2 - j21 * r1) / det;
            const double lim = std::max(std::abs(d1) / arg_lim, std::abs(d2) / 60.0);   // step limit: grid volts, 60 V plate
            if (lim > 1) { d1 /= lim; d2 /= lim; }
            Vgk -= d1; Vpk -= d2; ++it;
            if (std::abs(d1) < 1e-7 && std::abs(d2) < 1e-5) { conv = true; break; }
        }
        itOut = it; return conv;
    }
    double arg_lim = 1.0; long fallbacks = 0; double vg0Prev = 0; bool pred = true;
    // Plate voltage for a given Vgk: residual is monotone in Vpk on [0, Vb]. Bracketed Newton.
    double plate(double vgk, double ig, double rkk, double bk, double& ip, double& dTot, double di, int& n) const
    {
        double lo = -50, hi = Vb + 50, v = std::min(hi, std::max(lo, Vpk)), dg = 0, dp = 0;
        for (int i = 0; i < 40; ++i)
        {
            koren(vgk, v, ip, dg, dp); ++n;
            const double r = v - (Vb - (Rp + rkk) * ip - rkk * ig - bk);
            if (r > 0) hi = v; else lo = v;
            double vn = v - r / (1 + (Rp + rkk) * dp);
            if (! (vn > lo && vn < hi)) vn = 0.5 * (lo + hi);
            if (std::abs(vn - v) < 1e-6) { v = vn; break; }
            v = vn;
        }
        koren(vgk, v, ip, dg, dp);
        const double dv = -((Rp + rkk) * dg + rkk * di) / (1 + (Rp + rkk) * dp);
        dTot = dg + dp * dv;
        return v;
    }
    int nested(double cg, double gg, double rkk, double bk)
    {
        int n = 0;
        double hi = cg / gg - bk, lo = hi - 1.0, ig, di, ip, dT, vp = Vpk;
        auto res = [&](double v, double& dr) { grid(v, ig, di); vp = plate(v, ig, rkk, bk, ip, dT, di, n); dr = 1 + di / gg + rkk * (dT + di); return v - ((cg - ig) / gg - rkk * (ip + ig) - bk); };
        double dr, step = 1.0;
        for (int i = 0; i < 60 && res(lo, dr) > 0; ++i) { step *= 2; lo = hi - step; }
        double v = std::min(hi, std::max(lo, Vgk));
        for (int i = 0; i < 60; ++i)
        {
            const double r = res(v, dr);
            if (r > 0) hi = v; else lo = v;
            double vn = v - r / dr;
            if (! (vn > lo && vn < hi)) vn = 0.5 * (lo + hi);
            if (std::abs(vn - v) < 1e-7) { v = vn; break; }
            v = vn;
        }
        res(v, dr); Vgk = v; Vpk = vp;
        return n;
    }
    void prepare(double fs) override
    {
        Vb = arg("Vb", 300); Rp = arg("Rp", 100e3); Rg = arg("Rg", 6800); Cm = arg("Cm", 680e-12);
        Rk1 = arg("Rk1", 1200); Ck1 = arg("Ck1", 22e-6); Rk2 = arg("Rk2", 330); Ck2 = arg("Ck2", 220e-9);
        Rgi = arg("Rgi", 2000); Vgam = arg("Vgam", 0.0); wg = arg("wg", 0.15); fco = arg("fco", 8.0);
        Vs = arg("Vs", 3.55); Go = arg("Go", 0.023); cap = (int) arg("cap", 8); pred = arg("pred", 1) > 0; arg_lim = arg("lim", 1.0);
        T = 1.0 / fs; Gg = 2 * Cm / T + 1 / Rg; Gk1 = 2 * Ck1 / T + 1 / Rk1; Gk2 = 2 * Ck2 / T + 1 / Rk2; rk = 1 / Gk1 + 1 / Gk2;
        // DC operating point (caps open, input 0).
        Vgk = -1.5; Vpk = 200; int it; solve(0.0, 1 / Rg, Rk1 + Rk2, 0.0, 200, it);
        double ip, dg, dp, ig, di; koren(Vgk, Vpk, ip, dg, dp); grid(Vgk, ig, di);
        Vk1 = Rk1 * (ip + ig); Vk2 = Rk2 * (ip + ig); Vg = -Rg * ig; Ig1 = ig; Ik1 = ip + ig; u1 = 0;
        Vp0 = Vb - Rp * ip; hpX = hpY = 0; hpR = 1 - 2 * kPi * fco / fs;
        if (arg("op", 0) > 0) std::printf("# tube op: Vgk %.3f Vpk %.2f Vp %.2f Ip %.4f mA Ig %.3e gain %.2f\n", Vgk, Vpk, Vp0, ip * 1e3, ig, -Rp * dg / (1 + Rp * dp));
    }
    double tick(double x) override
    {
        const double u = x * Vs;
        const double hg = Vg * (2 * Cm / T - 1 / Rg) + (u + u1) / Rg - Ig1;
        const double bk = (Vk1 * (2 * Ck1 / T - 1 / Rk1) + Ik1) / Gk1 + (Vk2 * (2 * Ck2 / T - 1 / Rk2) + Ik1) / Gk2;
        // Starting point. The no-current ("cutoff") grid voltage is an upper bound on Vgk; when it
        // has moved far since the last sample, compare three candidates and start from the best.
        const double vg0 = hg / Gg - bk;
        if (pred && std::abs(vg0 - vg0Prev) > 0.5)
        {
            const double ips = (Vb - bk) / (Rp + rk), q = (1 / Gg + rk) / Rgi;
            const double cg_[3] = { Vgk, vg0, (vg0 - rk * ips + Vgam * q) / (1 + q) }, cp_[3] = { Vpk, Vb - bk, 2.0 };
            double best = 1e300; int bi = 0;
            for (int i = 0; i < 3; ++i)
            {
                double ip, dg, dp, ig, di; koren(cg_[i], cp_[i], ip, dg, dp); grid(cg_[i], ig, di);
                const double r1 = cg_[i] - ((hg - ig) / Gg - rk * (ip + ig) - bk), r2 = cp_[i] - (Vb - Rp * ip - rk * (ip + ig) - bk);
                const double r = std::abs(r1) + std::abs(r2) / 60.0;
                if (r < best) { best = r; bi = i; }
            }
            Vgk = cg_[bi]; Vpk = cp_[bi];
        }
        vg0Prev = vg0;
        int it; const double sg = Vgk, sp = Vpk; bool conv = solve(hg, Gg, rk, bk, cap, it);
        if (! conv) { Vgk = sg; Vpk = sp; it += nested(hg, Gg, rk, bk); conv = true; fallbacks++; }
        count(it, conv);
        double ip, dg, dp, ig, di; koren(Vgk, Vpk, ip, dg, dp); grid(Vgk, ig, di);
        const double ik = ip + ig;
        Vk1 = (Vk1 * (2 * Ck1 / T - 1 / Rk1) + Ik1 + ik) / Gk1;
        Vk2 = (Vk2 * (2 * Ck2 / T - 1 / Rk2) + Ik1 + ik) / Gk2;
        Vg = (hg - ig) / Gg; Ig1 = ig; Ik1 = ik; u1 = u;
        const double vp = Vb - Rp * ip - Vp0;
        hpY = vp - hpX + hpR * hpY; hpX = vp;
        return -hpY * Go / Vs;
    }
};

// MAGNETIC: complete Jiles-Atherton in its algebraic-state form.
//   M = (1-c)*Mirr + c*Man(H + alpha*M),  dMirr/dH = gate * D / (delta*k - alpha*D),  D = Man - Mirr
// (differentiating M gives the full J-A dM/dH including the 1/(1 - alpha*c*dMan/dH) factor).
// Integrated along H (the model is rate-independent) in adaptive sub-steps with a
// theta-method: theta = 1/2 while a step is short against k, rising toward 1 for
// longer steps so the amplification factor never goes negative. Only Mirr is a state,
// and it stays inside the hull of its old value and Man, so no clamp is needed.
struct NewMagnetic : Model
{
    Biquad bump, lp;
    double Ms, a, al, k, c, hmax, Hs, G, Mirr = 0, M = 0, Hp = 0; int ncap, cap, passes = 3; double mtol = 1e-10;
    double range() const override { return 3.0; }
    void prepare(double fs) override
    {
        Ms = arg("Ms", 1.0); a = arg("a", 0.319); al = arg("alpha", 0.01); k = arg("k", 0.230); c = arg("c", 0.60); passes = (int) arg("passes", 3); mtol = arg("mtol", 1e-10);
        hmax = arg("hmax", 0.5) * k; ncap = (int) arg("ncap", 8); cap = (int) arg("cap", 4); Hs = arg("Hs", 1.0); G = arg("G", 1.0);
        bump.peak(fs, 80, 0.7, std::pow(10, 2.5 / 20)); lp.lowPass(fs, 12000, 0.707); Mirr = M = Hp = 0;
    }
    static double lang(double q)
    {
        if (std::abs(q) < 1e-3) return q / 3 - q * q * q / 45;
        return 1.0 / std::tanh(q) - 1 / q;
    }
    // M and Man for a given Mirr and H: two fixed-point passes on the alpha*M term.
    void resolve(double mirr, double H, double& man, double& m) const
    {
        m = M;
        for (int i = 0; i < passes; ++i) { man = Ms * lang((H + al * m) / a); m = (1 - c) * mirr + c * man; }
    }
    double rate(double D, double d) const { return (d * D > 0) ? D / (d * k - al * D) : 0.0; }
    double tick(double x) override
    {
        const double H = x * Hs, dH = H - Hp;
        if (dH != 0)
        {
            const double d = dH > 0 ? 1.0 : -1.0;
            const int N = std::max(1, std::min(ncap, (int) std::ceil(std::abs(dH) / hmax)));
            const double h = dH / N, th = std::max(0.5, 1.0 - k / std::abs(h));
            double H0 = Hp;
            for (int s = 0; s < N; ++s)
            {
                const double H1 = H0 + h;
                double man, m; resolve(Mirr, H0, man, m);
                const double f0 = rate(man - Mirr, d), expl = Mirr + h * (1 - th) * f0;
                // gate-on candidate: Newton on F(x) = x - expl - h*th*rate(Man(x) - x)
                double xg = (expl + (h * th / (d * k)) * man) / (1 + h * th / (d * k));
                int it = 0; bool conv = false;
                for (; it < cap;)
                {
                    double mn, mm; resolve(xg, H1, mn, mm);
                    const double D = mn - xg, den = d * k - al * D;
                    const double F = xg - expl - h * th * D / den;
                    const double dF = 1 + h * th * (d * k) / (den * den);     // dD/dx ~ -1 (alpha*c*Man' neglected)
                    const double dx = F / dF; xg -= dx; ++it;
                    if (std::abs(dx) < mtol) { conv = true; break; }
                }
                count(it, conv);
                double mn, mm; resolve(xg, H1, mn, mm);
                if (d * (mn - xg) > 0) Mirr = xg;                           // still chasing Man: accept
                else
                {
                    resolve(expl, H1, mn, mm);
                    if (d * (mn - expl) <= 0) Mirr = expl;                   // gate closed over the whole step
                    else
                    {   // crossed inside the step: land on the anhysteretic curve (Mirr = Man)
                        double xa = expl; for (int i = 0; i < 4; ++i) { resolve(xa, H1, mn, mm); xa = mn; }
                        Mirr = xa;
                    }
                }
                H0 = H1;
            }
            double man; resolve(Mirr, H, man, M);
        }
        Hp = H;
        return lp.tick(bump.tick(M * G));
    }
};

// TRANSFORMER: bounded line driver -> series coupling C -> source R -> saturating core.
//   d(lam)/dt = u - vC - r(lam),  d(vC)/dt = wC * r(lam),  r(lam) = wL*lam*(1 + |lam/lams|^(n-1))  (= Rs*i)
// Output = winding voltage d(lam)/dt. Small signal: 2nd-order high-pass, w0^2 = wC*wL, Q = sqrt(wC/wL).
// vC is linear in r, so it is eliminated and the solve stays a scalar Newton on lam.
struct NewTransformer : Model
{
    Biquad hf; double wL, wC, lams, n, T = 0, lam = 0, vC = 0, r1 = 0, f1 = 0, ceil_; bool drv; int cap; double G;
    double range() const override { return 7.5; }
    void prepare(double fs) override
    {
        const double f0 = arg("f0", 0.0), Q = arg("Q", 1.0);
        if (f0 > 0) { wL = 2 * kPi * f0 / Q; wC = 2 * kPi * f0 * Q; } else { wL = 2 * kPi * arg("fL", 10.0); wC = 0; }
        lams = 1.0 / (2 * kPi * arg("fsat", 120.0)); n = arg("n", 5);
        drv = arg("drv", 1) > 0; ceil_ = arg("ceil", 0.8); cap = (int) arg("cap", 8); G = arg("G", 1.0);
        hf.highShelf(fs, 8000, 0.7, std::pow(10, 1.0 / 20)); T = 1.0 / fs; lam = vC = r1 = f1 = 0;
    }
    double tick(double x) override
    {
        const double u = drv ? ceil_ * std::tanh(x / ceil_) : x;
        const double h = 0.5 * T, vCh = vC + h * wC * r1;           // vC_n = vCh + h*wC*r_n
        const double b = lam + h * (u - vCh + f1), kk = h * (1 + h * wC);   // l + kk*r(l) = b
        double l = b / (1 + kk * wL);
        const double sat = lams * std::pow(std::abs(b) / (kk * wL * lams), 1.0 / n);
        if (sat < std::abs(l)) l = std::copysign(sat, b);
        int it = 0; bool conv = false;
        for (; it < cap;)
        {
            const double p = std::pow(std::abs(l / lams), n - 1);
            const double F = l + kk * wL * l * (1 + p) - b, dF = 1 + kk * wL * (1 + n * p), dl = F / dF;
            l -= dl; ++it;
            if (std::abs(dl) < 1e-12) { conv = true; break; }
        }
        count(it, conv);
        const double r = wL * l * (1 + std::pow(std::abs(l / lams), n - 1));
        vC = vCh + h * wC * r; lam = l; r1 = r; f1 = u - vC - r;
        return hf.tick(f1 * G);
    }
};

static Model* make(const std::string& m)
{
    if (m == "v19diode") return new V19Diode();   if (m == "v19transformer") return new V19Transformer();
    if (m == "v19tube") return new V19Tube();     if (m == "v19magnetic") return new V19Magnetic();
    if (m == "diode") return new NewDiode();      if (m == "tube") return new NewTube();
    if (m == "magnetic") return new NewMagnetic(); if (m == "transformer") return new NewTransformer();
    std::fprintf(stderr, "unknown model\n"); std::exit(2);
}

int main(int argc, char** argv)
{
    for (int i = 1; i < argc; ++i) { std::string s = argv[i]; auto p = s.find('='); if (p != std::string::npos) gArgs[s.substr(0, p)] = s.substr(p + 1); }
    const std::string name = sarg("model", "diode");
    const double fsBase = arg("fs", 48000), os = arg("os", 2), fs = fsBase * os, secs = arg("secs", 1.0);
    const bool pad = arg("pad", 0) > 0;   // divide the wet by the drive gain (transformer study)
    const std::string wav = sarg("wave", "");
    for (double freq : larg("freq", "1000")) for (double inten : larg("intens", "50")) for (double drv : larg("drive", "0")) for (double lev : larg("levels", "-24,-12,0"))
    {
        Model* m = make(name); m->prepare(fs);
        const double w = inten / 100.0, g = (1 + driveCurve(w) * m->range()) * std::pow(10, drv / 20), amp = std::pow(10, lev / 20);
        const int n = (int) (secs * fs), win = (int) (arg("win", 0.25) * fs);
        std::vector<double> mix((size_t) n), wetv((size_t) n);
        const double R = 1 - 2 * kPi * 5.0 / fsBase; double x1 = 0, y1 = 0, wetDcSum = 0; bool finite = true;
        // DC blocker runs at base rate in the plugin; here every os-th sample updates it (same corner).
        const auto t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < n; ++i) wetv[(size_t) i] = m->tick(amp * std::sin(2 * kPi * freq * i / fs) * g) * (pad ? 1.0 / g : 1.0);
        const double ns = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count() / n;
        const double Ros = 1 - 2 * kPi * 5.0 / fs; (void) R;
        for (int i = 0; i < n; ++i)
        {
            const double dry = amp * std::sin(2 * kPi * freq * i / fs), wet = wetv[(size_t) i];
            if (! std::isfinite(wet)) finite = false;
            if (i >= n - win) wetDcSum += wet;
            y1 = wet - x1 + Ros * y1; x1 = wet;
            mix[(size_t) i] = (1 - w) * dry + w * y1;
        }
        const double* d = mix.data() + (n - win);
        double sum = 0, peak = 0; for (int i = 0; i < win; ++i) { sum += d[i]; peak = std::max(peak, std::abs(d[i])); }
        const double dc = sum / win; double ac = 0; for (int i = 0; i < win; ++i) ac += (d[i] - dc) * (d[i] - dc);
        double hk[11];
        for (int k = 1; k <= 10; ++k) { double re = 0, im = 0; for (int i = 0; i < win; ++i) { const double ph = 2 * kPi * freq * k * i / fs; re += d[i] * std::cos(ph); im += d[i] * std::sin(ph); } hk[k] = re * re + im * im; }
        double h = 0; for (int k = 2; k <= 10; ++k) h += hk[k];
        std::printf("%s/os%g/f%g/L%g/I%g/D%g\trms %.4f\tpeak %.5f\tdc %.5f\twetdc %.5f\tthd %.3f\th2 %.3f\th3 %.3f\tit %.2f\tmaxit %ld\tnonconv %ld\tns %.1f\t%s\n",
                    name.c_str(), os, freq, lev, inten, drv, 10 * std::log10(std::max(1e-20, ac / win)), peak, dc, wetDcSum / win,
                    100 * std::sqrt(h / std::max(1e-30, hk[1])), 100 * std::sqrt(hk[2] / hk[1]), 100 * std::sqrt(hk[3] / hk[1]),
                    m->solves ? (double) m->iters / n : 0.0, m->maxIter, m->nonconv + m->fb(), ns, finite ? "finite" : "NONFINITE");
        if (! wav.empty()) { FILE* f = std::fopen(wav.c_str(), "w"); for (int i = n - (int) (4 * fs / freq); i < n; ++i) std::fprintf(f, "%.6f\t%.6f\n", wetv[(size_t) i], mix[(size_t) i]); std::fclose(f); }
        delete m;
    }
    return 0;
}
