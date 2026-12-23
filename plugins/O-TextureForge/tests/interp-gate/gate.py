# O-TextureForge interpolation gate: the load-time corpus resampler and the read of
# grains pitched below C4. usage:
#   OUT=<dir> ./build.sh
#   OUT=<dir> TARGETS=state_gate ../scheduler-harness/reaper/build.sh
#   OUT=<dir> TARGETS=state_gate SRC=<backups/O-TextureForge/v1.9.1/Source> SUFFIX=_191 ../scheduler-harness/reaper/build.sh
#   OUT=<dir> python3 gate.py [new|old]
# `new` must pass. `old` (the v1.9.1 backup) is the control: rows R1-R3 and P1-P2 must fail.
# S is skipped, with a message, when the two state_gate binaries are missing.
import os, re, subprocess, sys, wave
import numpy as np

O = os.environ.get("OUT", os.path.join(os.environ.get("TMPDIR", "/tmp"), "tfi"))
E = sys.argv[1] if len(sys.argv) > 1 else "new"
W = os.path.join(O, "gate"); os.makedirs(W, exist_ok=True)
P = lambda n: os.path.join(W, n)
fails = []
def check(name, ok, detail):
    print(("PASS " if ok else "FAIL ") + name + "  " + detail); ok or fails.append(name)
def run(eng, *a): return subprocess.run([os.path.join(O, f"tfi_{eng}"), *map(str, a)], check=True, capture_output=True, text=True).stdout
db = lambda x: 20 * np.log10(max(float(x), 1e-15))

def rs(eng, x, a, b):
    np.asarray(x, np.float32).tofile(P("in.f32")); run(eng, "rs", P("in.f32"), a, b, P("out.f32"))
    return np.fromfile(P("out.f32"), np.float32).astype(np.float64)
def fit(y, f, fs):          # complex amplitude at f, and the rest
    t = np.arange(len(y)) / fs; M = np.stack([np.sin(2*np.pi*f*t), np.cos(2*np.pi*f*t)], 1)
    c, *_ = np.linalg.lstsq(M, y, rcond=None); return complex(c[0], c[1]), y - M @ c

# R. the corpus resampler ------------------------------------------------------
PAIRS = ((44100, 48000), (48000, 44100), (44100, 96000), (48000, 96000), (96000, 48000), (96000, 44100), (192000, 48000))
worst_img, worst_lvl, worst_delay = -999.0, 0.0, 0.0
for a, b in PAIRS:
    for f in (1000.0, 5000.0, 12000.0, 15000.0, 18000.0):
        y = rs(E, 0.5 * np.sin(2*np.pi*f*np.arange(a) / a), a, b)
        mid = slice(b // 4, 3 * b // 4); t0 = b // 4
        c, r = fit(y[mid], f, b)
        c *= np.exp(-2j*np.pi*f*t0/b)      # phase at output sample 0
        worst_img = max(worst_img, db(np.sqrt(2*np.mean(r**2)) / 0.5)); worst_lvl = max(worst_lvl, abs(db(abs(c) / 0.5)))
        if f == 1000.0: worst_delay = max(worst_delay, abs(np.angle(c)) / (2*np.pi*f) * a)
check("R1 images, 1-18 kHz tones, 7 rate pairs", worst_img <= -80, f"worst residual {worst_img:.1f} dB (limit -80)")
check("R2 level flat to 18 kHz", worst_lvl <= 0.1, f"worst {worst_lvl:.2f} dB (limit 0.1)")
fold = -999.0
for a, b, f in ((96000, 48000, 30000.0), (96000, 44100, 25000.0), (192000, 48000, 60000.0), (192000, 44100, 26000.0)):
    y = rs(E, 0.5 * np.sin(2*np.pi*f*np.arange(a) / a), a, b); m = y[b//4:3*b//4]
    fold = max(fold, db(np.sqrt(2*np.mean(m**2)) / 0.5))
check("R3 content above the session's Nyquist is removed", fold <= -80, f"worst fold {fold:.1f} dB (limit -80)")
check("R4 alignment", worst_delay <= (0.01 if E == "new" else 3.0), f"{worst_delay:.3f} source samples")
if E == "new":
    same = True
    for a, b in PAIRS:
        for n in (1, 2, 999, 44100, 100003, 131072, 262147):
            x = np.random.default_rng(n).uniform(-.5, .5, n); same &= len(rs("new", x, a, b)) == len(rs("old", x, a, b))
    check("R5 length equal to v1.9.1 (49 cases)", same, "")
    y = rs("new", np.full(20000, 0.7), 44100, 48000); check("R6 DC gain 1", np.abs(y[300:-300] - 0.7).max() < 1e-6, "")
    x = np.random.default_rng(1).uniform(-.5, .5, 5000); check("R7 equal rates untouched", np.array_equal(rs("new", x, 48000, 48000), x.astype(np.float32)), "")
    for a, b in ((44100, 48000), (384000, 44100)):
        ms, fin, kept = run("new", "cancel", a, b, 60).split()
        check(f"R8 cancel {a}->{b}", fin == "0" and kept == "1" and float(ms) < 1000, f"returned after {ms} ms CPU")

# P. grains below C4 -----------------------------------------------------------
FS = 48000
def wav(name, x, fs):
    w = wave.open(P(name), "wb"); w.setnchannels(1); w.setsampwidth(3); w.setframerate(fs)
    i = np.round(np.asarray(x) * 8388607).astype(np.int32); w.writeframes(np.stack([i & 255, (i >> 8) & 255, (i >> 16) & 255], 1).astype(np.uint8).tobytes()); w.close()
def play(eng, w, fs, mode, note, secs=2, umap=0, block=64):
    o = P(f"play_{eng}.f32"); run(eng, "play", P(w), fs, mode, note, secs, umap, block, o)
    return np.fromfile(o, np.float32).astype(np.float64), np.loadtxt(o + ".picks", ndmin=2)
def envelope(L):            # Crossfade 50 %, the default
    p = np.arange(L) / L; h = .5 * (1 - np.cos(2*np.pi*p)); q = np.minimum(p, 1 - p)
    return .5 * h + .5 * np.where(q < .25, .5 * (1 - np.cos(np.pi * q / .25)), 1.0)
img, droop = -999.0, 0.0
for f in (4000.0, 8000.0, 12000.0):
    wav("tone.wav", 0.5 * np.sin(2*np.pi*f*np.arange(4*FS) / FS), FS)
    for note in (36, 41, 48, 53, 57, 59):
        y, k = play(E, "tone.wav", FS, 0, note)
        for on, _, rate, gain, L in k[1:6]:
            on, L = int(on), int(L); e = envelope(L) * gain * 10**(-6/20); t = np.arange(L) / FS
            M = np.stack([e * np.sin(2*np.pi*f*rate*t), e * np.cos(2*np.pi*f*rate*t)], 1)
            c, *_ = np.linalg.lstsq(M, y[on:on+L], rcond=None); r = y[on:on+L] - M @ c
            img = max(img, db(np.sqrt(np.mean(r**2)) / np.sqrt(np.mean((M @ c)**2)))); droop = min(droop, db(np.hypot(*c) / 0.5))
check("P1 images, 4-12 kHz partials, C2..B3", img <= -55, f"worst {img:.1f} dB (limit -55)")
check("P2 treble kept to 12 kHz", droop >= -0.3, f"worst {droop:.2f} dB (limit -0.3)")
r = np.random.default_rng(3); wav("noise.wav", np.r_[np.full(500, .4), r.uniform(-.5, .5, 4*FS), np.full(500, .4)], FS)
if E == "new":
    ok = True; os.environ["TFI_ANALYSIS"] = "1"     # v1.9.1's analysis: this row is about the grain read
    for mode, note in ((0, 60), (0, 61), (0, 72), (1, 48), (2, 0)):
        ok &= np.array_equal(play("new", "noise.wav", FS, mode, note)[0], play("old", "noise.wav", FS, mode, note)[0])
    del os.environ["TFI_ANALYSIS"]
    check("P3 rate 1 (C4, Trigger, Drone) and above bit-identical to v1.9.1", ok, "")
    ok = all(np.array_equal(play("new", "noise.wav", FS, 0, 48, block=64)[0][:80000], play("new", "noise.wav", FS, 0, 48, block=b)[0][:80000]) for b in (32, 480))
    check("P4 block size 32 / 64 / 480 identical below C4", ok, "")
    short = r.uniform(-.5, .5, int(.05*FS) + 1); wav("short.wav", short, FS)   # one grain: starts at 0, ends at the end
    y, k = play("new", "short.wav", FS, 0, 48); y2, _ = play("new", "short.wav", FS, 0, 59)
    check("P5 one-grain corpus: finite, bounded, silent at both grain ends", np.isfinite(y).all() and np.isfinite(y2).all() and max(abs(y).max(), abs(y2).max()) < .6 and abs(y[0]) < 1e-4 and abs(y2[2399]) < 1e-4, f"{len(k)} grains, peak {abs(y).max():.2f}")

# S. sessions saved by v1.9.1 --------------------------------------------------
sg = lambda n, *a: subprocess.run([os.path.join(O, n), *map(str, a)], check=True, capture_output=True, text=True)
if E == "new" and os.path.exists(os.path.join(O, "state_gate_191")):
    wav("sess.wav", .3*np.sin(np.cumsum(np.linspace(.01, 1.2, 6*44100))) * (1 + np.sin(np.arange(6*44100) / 9000)) / 2 + .1 * r.uniform(-1, 1, 6*44100) * np.linspace(0, 1, 6*44100), 44100)
    attr = lambda p: re.search(rb'analysis="(\d)"', open(p, "rb").read())
    gr = lambda p: np.fromfile(P(p) + ".grains", np.float32).reshape(-1, 22)
    for fs in (44100, 48000, 96000):
        sg("state_gate_191", "save", P("sess.wav"), P("old.state"), fs)
        sg("state_gate_191", "render", P("old.state"), P("s_old"), fs); sg("state_gate", "render", P("old.state"), P("s_new"), fs)
        a, b = np.fromfile(P("s_old"), np.float32), np.fromfile(P("s_new"), np.float32)
        ok = np.array_equal(gr("s_old"), gr("s_new")) and np.abs(a).max() > 1e-3
        d = db(np.sqrt(np.mean(b**2)) / np.sqrt(np.mean(a**2)))
        check(f"S1 v1.9.1 session at {fs}: every descriptor, grain start and map point identical", ok, f"{len(gr('s_old'))} grains; level {d:+.2f} dB, audio {'identical' if np.array_equal(a, b) else 'refiltered'}")
    sg("state_gate", "save", P("sess.wav"), P("new.state"), 48000); sg("state_gate", "render", P("new.state"), P("s_n2"), 48000)
    sg("state_gate_191", "render", P("new.state"), P("s_o2"), 48000)
    m = attr(P("new.state")); check("S2 new session saves the current analysis (3), reopens on the new analysis, and still opens in v1.9.1", m is not None and m[1] == b"3" and not np.array_equal(gr("s_n2"), gr("s_o2")), "")
    sg("state_gate", "resave", P("old.state"), P("re.state")); m = attr(P("re.state"))
    check("S3 a v1.9.1 session re-saved keeps analysis=1", m is not None and m[1] == b"1", "")
elif E == "new":
    print("SKIP S: state_gate / state_gate_191 not built")

print(f"{E}: {len(fails)} failure(s)" + (": " + ", ".join(fails) if fails else ""))
sys.exit(1 if fails else 0)
