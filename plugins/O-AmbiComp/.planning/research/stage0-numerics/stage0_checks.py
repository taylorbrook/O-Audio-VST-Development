"""O-AmbiComp Stage 0 numerical checks (research prototype; not plugin code).

Run:  python3 -I stage0_checks.py <repo>/research/ambisonics-processing-numerics
  A  Ivanic-Ruedenberg recursion generalised to order 7 (double), vs re-encoding,
     orthogonality, composition and a t-design projection oracle.
  B  Limiter detector bounds: sqrt(e) vs per-order norm max_n sqrt(P_n) against
     W, SH channel peaks and unit-gain beams (basic, max-rE, in-phase, cardioid, omni).
  C  4x polyphase true-peak interpolator: integer delay, under-read vs 32x reference.
  D  Lookahead gain law (sliding min + boxcar): ceiling holds on the 4x detector.
"""
import sys, numpy as np
sys.path.insert(0, sys.argv[1])
from sh import sh_n3d, n3d_to_sn3d, tdesign240
from scipy.special import eval_legendre
from scipy.signal import resample_poly, firwin

rng = np.random.default_rng(20261208)

# ---------------------------------------------------------------- A: rotation
def boff(l): return l * (4 * l * l - 1) // 3 - 1          # blockOffset(l), closed form
def ridx(l, m, n): return boff(l) + (m + l) * (2 * l + 1) + (n + l)
assert boff(1) == 0 and boff(2) == 9 and boff(3) == 34 and boff(8) == 679

def ir_build(R3, N):
    R = np.zeros(boff(N + 1))
    p = (1, 2, 0)
    for m in (-1, 0, 1):
        for n in (-1, 0, 1):
            R[ridx(1, m, n)] = R3[p[m + 1]][p[n + 1]]
    def P(i, a, b, l):
        lp = l - 1
        if -l < b < l: return R[ridx(1, i, 0)] * R[ridx(lp, a, b)]
        if b == l:     return R[ridx(1, i, 1)] * R[ridx(lp, a, l - 1)] - R[ridx(1, i, -1)] * R[ridx(lp, a, -l + 1)]
        return R[ridx(1, i, 1)] * R[ridx(lp, a, -l + 1)] + R[ridx(1, i, -1)] * R[ridx(lp, a, l - 1)]
    s2 = np.sqrt(2.0)
    for l in range(2, N + 1):
        for m in range(-l, l + 1):
            for n in range(-l, l + 1):
                am = abs(m); d = 1 if m == 0 else 0
                den = (2 * l) * (2 * l - 1) if abs(n) == l else (l + n) * (l - n)
                u = np.sqrt((l + m) * (l - m) / den)
                v = 0.5 * np.sqrt((1 + d) * (l + am - 1) * (l + am) / den) * (1 - 2 * d)
                wn = (l - am - 1) * (l - am)
                w = 0.0 if wn <= 0 else -0.5 * np.sqrt(wn / den) * (1 - d)
                acc = 0.0
                if u != 0.0: acc += u * P(0, m, n, l)
                if m == 0:  V = P(1, 1, n, l) + P(-1, -1, n, l)
                elif m > 0: V = P(1, m - 1, n, l) * (s2 if m == 1 else 1.0) - P(-1, -m + 1, n, l) * (0.0 if m == 1 else 1.0)
                else:       V = P(1, m + 1, n, l) * (0.0 if m == -1 else 1.0) + P(-1, -m - 1, n, l) * (s2 if m == -1 else 1.0)
                acc += v * V
                if w != 0.0:
                    W = (P(1, m + 1, n, l) + P(-1, -m - 1, n, l)) if m > 0 else (P(1, m - 1, n, l) - P(-1, -m + 1, n, l))
                    acc += w * W
                R[ridx(l, m, n)] = acc
    return R

def dense(R, N):
    Q = (N + 1) ** 2; M = np.zeros((Q, Q)); M[0, 0] = 1.0
    for l in range(1, N + 1):
        b = l * l + l
        for m in range(-l, l + 1):
            for n in range(-l, l + 1):
                M[b + m, b + n] = R[ridx(l, m, n)]
    return M

def haar():
    q = rng.standard_normal(4); q /= np.linalg.norm(q); w, x, y, z = q
    return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                     [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                     [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])

def azel(d): return np.arctan2(d[..., 1], d[..., 0]), np.arcsin(np.clip(d[..., 2], -1, 1))
def unit(az, el): return np.stack([np.cos(el) * np.cos(az), np.cos(el) * np.sin(az), np.sin(el)], -1)

print("== A. Ivanic-Ruedenberg to order 7 (double)")
N = 7; tdaz, tdel = tdesign240(); Yt = sh_n3d(N, tdaz, tdel); dt = unit(tdaz, tdel)
worst = dict(reenc=0, orth=0, proj=0, comp=0)
perorder = np.zeros(N + 1)
for _ in range(200):
    R3 = haar(); M = dense(ir_build(R3, N), N)
    az = rng.uniform(-np.pi, np.pi, 8); el = np.arcsin(rng.uniform(-1, 1, 8))
    y = sh_n3d(N, az, el); a2, e2 = azel(unit(az, el) @ R3.T); y2 = sh_n3d(N, a2, e2)
    err = np.abs(y @ M.T - y2)
    worst['reenc'] = max(worst['reenc'], err.max())
    for l in range(N + 1): perorder[l] = max(perorder[l], err[:, l * l:(l + 1) ** 2].max())
    worst['orth'] = max(worst['orth'], np.abs(M @ M.T - np.eye(64)).max())
    a3, e3 = azel(dt @ R3.T)                               # projection oracle (degree-21 design, exact to 2N = 14)
    Mp = sh_n3d(N, a3, e3).T @ Yt / 240.0
    worst['proj'] = max(worst['proj'], np.abs(M - Mp).max())
    R3b = haar(); Mb = dense(ir_build(R3b, N), N)
    worst['comp'] = max(worst['comp'], np.abs(dense(ir_build(R3 @ R3b, N), N) - M @ Mb).max())
print("  max |R y(d) - y(R3 d)|   :", f"{worst['reenc']:.2e}", " per order:", " ".join(f"{v:.1e}" for v in perorder))
print("  max |R R^T - I|          :", f"{worst['orth']:.2e}")
print("  max |R - projection|     :", f"{worst['proj']:.2e}", "(limited by the float32 t-design table)")
print("  max |R(ab) - R(a)R(b)|   :", f"{worst['comp']:.2e}")
Mf = dense(ir_build(haar().astype(np.float32).astype(float), N), N)
print("  identity exact           :", bool(np.array_equal(dense(ir_build(np.eye(3), N), N), np.eye(64))))
# transposed (wrong) convention must miss the oracle: negative control
R3 = haar(); M = dense(ir_build(R3, N), N); az, el = 0.5236, 0.3491
a2, e2 = azel(unit(np.array([az]), np.array([el])) @ R3.T)
print("  negative control (R^T)   :", f"{np.abs(sh_n3d(N, az, el) @ M - sh_n3d(N, a2, e2)).max():.2f}", "(must be O(1))")

# ---------------------------------------------------------------- B: bounds
print("== B. Limiter detector bounds, dB relative to max sqrt(e); G = max_n sqrt(P_n^SN3D)")
def beam_weights(N):
    Q = (N + 1) ** 2; n = np.arange(N + 1)
    basic = np.full(N + 1, 1.0 / Q)
    mre = eval_legendre(n, np.cos(np.radians(137.9 / (N + 1.51)))); mre = mre / np.sum(mre * (2 * n + 1))
    from math import factorial as f
    inph = np.array([f(N) * f(N + 1) / (f(N + k + 1) * f(N - k)) for k in n]); inph = inph / np.sum(inph * (2 * n + 1))
    card = np.zeros(N + 1); card[0] = 0.5; card[1] = 0.5 / 3
    omni = np.zeros(N + 1); omni[0] = 1.0
    return dict(basic=basic, maxrE=mre, inphase=inph, cardioid=card, omni=omni)
print("  N  M | W     chMax | basic maxrE inph  card  omni | G     | all beams <= G ?")
T = 48000
for N in (1, 3, 5, 7):
    Q = (N + 1) ** 2; sn = n3d_to_sn3d(N); Yg = sh_n3d(N, tdaz, tdel)
    order = np.array([n for n in range(N + 1) for _ in range(2 * n + 1)])
    for M in (1, 2, 8, 64, 'anti', 'diffuse'):
        if M == 'anti':
            s = rng.standard_normal(T); x = np.outer(sh_n3d(N, 0.3, 0.2)[0] - sh_n3d(N, 0.3 + np.pi, -0.2)[0], s)
        elif M == 'diffuse':
            x = rng.standard_normal((Q, T))
        else:
            az = rng.uniform(-np.pi, np.pi, M); el = np.arcsin(rng.uniform(-1, 1, M))
            x = sh_n3d(N, az, el).T @ rng.standard_normal((M, T))
        xs = x * sn[:, None]
        r = np.sqrt(np.sum(x ** 2, 0) / Q)
        Pn = np.stack([np.sum(xs[order == n] ** 2, 0) for n in range(N + 1)])
        G = np.sqrt(Pn.max(0))
        db = lambda v: 20 * np.log10(np.max(np.abs(v)) / r.max() + 1e-30)
        res = {}; ok = True
        for k, a in beam_weights(N).items():
            p = (Yg * a[order][None, :]) @ x
            res[k] = db(p); ok &= bool(np.all(np.abs(p).max(0) <= G * (1 + 1e-9)))
        ok &= bool(np.all(np.abs(xs).max(0) <= G * (1 + 1e-12))) and bool(np.all(r <= G * (1 + 1e-12)))
        print(f"  {N} {str(M):>7} | {db(x[0]):5.1f} {db(np.abs(xs).max(0)):5.1f} | " +
              " ".join(f"{res[k]:5.1f}" for k in ('basic', 'maxrE', 'inphase', 'cardioid', 'omni')) + f" | {db(G):5.1f} | {ok}")

# ---------------------------------------------------------------- C: interpolator
print("== C. 4x polyphase true-peak interpolator (Kaiser windowed sinc, length 8D+1, phase 0 = pure delay D)")
def design(D, beta):
    L = 8 * D + 1; k = np.arange(L) - 4 * D
    h = np.sinc(k / 4.0) * np.kaiser(L, beta)
    return h                                                # h[4D] = 1, h[4D + 4j] = 0: 4th-band (Nyquist) filter
def up4(x, h):
    u = np.zeros(4 * len(x)); u[::4] = x
    return np.convolve(u, h)
fs = 48000
for D, beta in ((6, 8.0), (8, 9.0), (12, 10.0)):
    h = design(D, beta)
    assert abs(h[4 * D] - 1) < 1e-15 and np.max(np.abs(h[4 * D % 4::4][np.arange(len(h[4 * D % 4::4])) != D])) < 1e-15
    H = np.abs(np.fft.rfft(h, 1 << 16)) / 4; f = np.fft.rfftfreq(1 << 16, 1 / (4 * fs))
    pb = lambda fc: 20 * np.log10(H[f <= fc].min())
    worst_noise = 0.0
    for trial in range(20):
        x = rng.standard_normal(8192); x = resample_poly(resample_poly(x, 1, 2), 2, 1)[:8192] if trial % 2 else x
        ref = np.abs(resample_poly(x, 32, 1, window=('kaiser', 14.0)))[32 * 200:-32 * 200].max()
        got = np.abs(up4(x, h)).max()
        worst_noise = min(worst_noise, 20 * np.log10(got / ref))
    worst_sine = 0.0
    for fr in (0.25, 0.375, 0.42, 0.45):
        for ph in np.linspace(0, np.pi, 9):
            n = np.arange(4096); x = np.sin(2 * np.pi * fr * n + ph)
            worst_sine = min(worst_sine, 20 * np.log10(np.abs(up4(x, h))[800:-800].max()))
    print(f"  D={D:2} taps/phase={2 * D:2} beta={beta}: passband min 15k {pb(15000):6.3f} dB, 20k {pb(20000):6.3f} dB, 22k {pb(22000):6.3f} dB; "
          f"under-read white noise {worst_noise:6.3f} dB, sines<=0.45fs {worst_sine:6.3f} dB; MAC/ch/sample {3 * 2 * D}")

# ---------------------------------------------------------------- D: gain law
print("== D. Lookahead gain law: hold/release -> sliding min (L-D+1) -> boxcar (L-D); audio delay L; detector delay D = 12 absorbed")
def limiter(pk, c, Lmax, L, D, rel):
    # pk[n]: detector peak for input sample n, available at time n + D
    req = np.minimum(1.0, c / np.maximum(pk, 1e-9))
    held = np.empty_like(req); g = 1.0
    for n in range(len(req)):                               # instant attack, exponential release (gain domain)
        g = min(req[n], rel * g + (1 - rel)); held[n] = g
    Le = L - D
    mn = np.array([held[max(0, n - Le):n + 1].min() for n in range(len(held))])
    box = np.convolve(np.concatenate([np.ones(Le), mn]), np.ones(Le) / Le)[Le:Le + len(mn)]
    return box                                              # box[j]: detector timeline; output sample n uses box[n - D]
for N in (1, 7):
    Q = (N + 1) ** 2; sn = n3d_to_sn3d(N); T = 24000
    order = np.array([n for n in range(N + 1) for _ in range(2 * n + 1)])
    az = rng.uniform(-np.pi, np.pi, 8); el = np.arcsin(rng.uniform(-1, 1, 8))
    env = (rng.random((8, T)) < 0.001).astype(float) * 6 + 0.3
    xs = (sh_n3d(N, az, el).T @ (rng.standard_normal((8, T)) * env)) * sn[:, None]
    D = 12; h = design(D, 10.0)
    def det(sig):
        up = np.stack([up4(c, h)[:4 * T] for c in sig])     # delayed by 4D at 4x
        Pn = np.stack([np.sum(up[order == n] ** 2, 0) for n in range(N + 1)])
        return np.sqrt(Pn.max(0)).reshape(T, 4)
    d4 = det(xs)
    pk = np.concatenate([d4.max(1)[D:], np.zeros(D)])       # pk[n] covers input samples around n (window n .. n+1)
    pk = np.maximum(pk, np.concatenate([[0], pk[:-1]]))     # points between n-1 and n also constrain g[n] (causal)
    c = 10 ** (-1 / 20)
    for Lms in (1.5, 3.0, 5.0):
        L = int(round(Lms * 48)); Lmax = 240
        gdet = limiter(pk, c, Lmax, L, D, np.exp(-1 / (0.1 * 48000)))
        gain = np.concatenate([np.ones(D), gdet])[:T]       # causal: detector info arrives D late
        y = np.concatenate([np.zeros((Q, L)), xs], 1)[:, :T] * gain[None, :]
        out4 = det(y)
        ref = np.stack([resample_poly(ch, 16, 1, window=('kaiser', 14.0)) for ch in y])
        Pr = np.stack([np.sum(ref[order == n] ** 2, 0) for n in range(N + 1)])
        print(f"  N={N} L={Lms} ms: input peak {20 * np.log10(d4.max()):5.1f} dB, max GR {-20 * np.log10(gain.min()):4.1f} dB, "
              f"output 4x detector {20 * np.log10(out4.max()):6.3f} dB, 16x reference {20 * np.log10(np.sqrt(Pr.max(0)).max()):6.3f} dB (ceiling -1.000)")
