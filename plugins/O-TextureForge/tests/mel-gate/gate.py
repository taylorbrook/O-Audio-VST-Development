# O-TextureForge corpus analysis gate: the mel bands sit at the same frequencies at every
# session rate, a load does not depend on the loads before it, and saved sessions keep
# the analysis they were made with. Drives the
# binaries of ../interp-gate and ../scheduler-harness/reaper. usage (R = repo root):
#   OUT=<dir> ../interp-gate/build.sh <R>/plugins/O-TextureForge/Source/dsp new -DNEW_LOADER
#   OUT=<dir> ../interp-gate/build.sh <R>/backups/O-TextureForge/v1.10.0/Source/dsp v110 -DNEW_LOADER
#   OUT=<dir> TARGETS=state_gate ../scheduler-harness/reaper/build.sh
#   ... and again with SRC=<R>/backups/O-TextureForge/v1.10.0/Source SUFFIX=_v110
#   ... and again with SRC=<R>/backups/O-TextureForge/v1.9.1/Source  SUFFIX=_191
#   OUT=<dir> python3 gate.py [new|v110]
# `new` must pass. `v110` is the control: M1, M2, S4, S5, F1 and F2 must fail.
# Any other name runs tfi_<name> and state_gate_<name>.
import os, re, subprocess, sys, wave
import numpy as np

O = os.environ["OUT"]; E = sys.argv[1] if len(sys.argv) > 1 else "new"
SG = "state_gate" if E == "new" else f"state_gate_{E}"
W = os.path.join(O, "mel"); os.makedirs(W, exist_ok=True)
P = lambda n: os.path.join(W, n)
RATES = (44100, 48000, 96000); fails = []
def check(name, ok, detail=""):
    print(("PASS " if ok else "FAIL ") + name + "  " + detail); ok or fails.append(name)
def run(b, *a, analysis=None, first=None):
    env = dict(os.environ); analysis and env.update(TFI_ANALYSIS=str(analysis)); first and env.update(TFI_FIRST=first)
    return subprocess.run([os.path.join(O, b), *map(str, a)], check=True, capture_output=True, text=True, env=env).stdout
f32 = lambda p: np.fromfile(p, np.float32)
same = lambda a, b: open(a, "rb").read() == open(b, "rb").read()

# The same sound at three file rates: one spectrum to 20 kHz, 6 s.
SECS = 6; n = 96000 * SECS; t = np.arange(n) / 96000; r = np.random.default_rng(5)
f0 = 110 * 2 ** (1.5 * np.sin(2*np.pi*.13*t)); ph = 2*np.pi*np.cumsum(f0) / 96000; cut = 2000 * 2 ** (3 * np.sin(2*np.pi*.21*t))
x = sum(np.where(k*f0 < 20000, np.sin(k*ph) / k / np.sqrt(1 + (k*f0/cut)**2), 0) for k in range(1, 200)) * .25
x = (x + .1 * r.standard_normal(n) * (np.sin(2*np.pi*.37*t) > .3) * np.exp(-((t*1.7) % 1) * 4)) * (.5 + .4*np.sin(2*np.pi*.4*t))
X = np.fft.rfft(x); X[int(20000*SECS):] = 0
for fs in RATES:
    y = np.fft.irfft(X[:fs*SECS//2 + 1], fs*SECS) * fs / 96000; i = np.round(np.clip(y * .5, -1, 1) * 8388607).astype(np.int32)
    w = wave.open(P(f"c{fs}.wav"), "wb"); w.setnchannels(1); w.setsampwidth(3); w.setframerate(fs)
    w.writeframes(np.stack([i & 255, (i >> 8) & 255, (i >> 16) & 255], 1).astype(np.uint8).tobytes()); w.close()

# M. the bands and the MFCCs ---------------------------------------------------
mel = {fs: np.array([[float(v) for v in l.split()] for l in run(f"tfi_{E}", "mel", 3, fs).split("\n") if l]) for fs in RATES}
worst = max(np.abs(np.log2(mel[fs][:, 0] / mel[44100][:, 0])).max() * 1200 for fs in RATES)
check("M1 band centres at 48 and 96 kHz as at 44.1 kHz", worst <= 60, f"worst {worst:.0f} cents (limit 60)")
raw = {}
for fs in RATES:
    run(f"tfi_{E}", "corpus", P("c96000.wav"), fs, P(f"m{fs}"), 1); raw[fs] = f32(P(f"m{fs}.raw")).reshape(-1, 19)[:, 1:13]
for fs, lim in ((48000, 1.0), (96000, 5.0)):
    m = min(len(raw[fs]), len(raw[44100])); d = np.abs(raw[fs][:m] - raw[44100][:m]).mean()
    check(f"M2 MFCC 1-12 of one sound, {fs} against 44100", d <= lim, f"mean |d| {d:.2f} (limit {lim})")
low = np.array([[float(v) for v in l.split()] for l in run(f"tfi_{E}", "mel", 3, 22050).split("\n") if l])
check("M3 22.05 kHz session: no empty band", (low[:, 1] > 0).all())

# U. analysis 1 and 2 (UMAP included) and any 44.1 kHz session, against v1.10.0 ----
if E == "new":
    ok = {1: True, 2: True, 3: True}; grains = 0
    for ff in RATES:
        for fs in RATES:
            for a in (1, 2, 3):
                if a == 3 and fs != 44100: continue
                A, B = P("u_new"), P("u_110")
                run("tfi_new", "corpus", P(f"c{ff}.wav"), fs, A, 1, analysis=a); run("tfi_v110", "corpus", P(f"c{ff}.wav"), fs, B, 1, analysis=min(a, 2))
                ok[a] &= all(same(A + s, B + s) for s in (".audio", ".raw", ".z", ".start", ".pca", ".umap")) and os.path.getsize(A + ".umap") > 1000
                for mode, note in ((0, 50), (1, 60), (2, 0)):
                    run("tfi_new", "play", P(f"c{ff}.wav"), fs, mode, note, 2, 1, 512, A, analysis=a); run("tfi_v110", "play", P(f"c{ff}.wav"), fs, mode, note, 2, 1, 512, B, analysis=min(a, 2))
                    ok[a] &= same(A, B) and same(A + ".picks", B + ".picks"); grains += open(A + ".picks").read().count("\n")
    check("U1 analysis 1: features, PCA + UMAP map, picks and audio identical to v1.10.0", ok[1], "files x sessions at 44.1 / 48 / 96, 3 modes")
    check("U2 analysis 2: the same", ok[2]); check("U3 new corpus in a 44.1 kHz session: the same", ok[3], f"{grains} grains compared in U1-U3")

# S. saved sessions through the processor ----------------------------------------
attr = lambda p: (re.search(rb'analysis="(\d)"', open(p, "rb").read()) or [0, b"-"])[1].decode()
def render(b, st, tag, fs): run(b, "render", P(st), P(tag), fs); return P(tag)
g = lambda p: f32(p + ".grains")
def eq(a, b, audio=True): return np.array_equal(g(a), g(b)) and same(a + ".picks", b + ".picks") and (not audio or same(a, b)) and os.path.getsize(a + ".picks") >= 4 * 40 and np.abs(f32(a)).max() > 1e-3
s1 = s2 = s3 = True; s4, s5 = {}, {}; tot = 0
for ff in RATES:
    for fs in RATES:
        wavf = P(f"c{ff}.wav")
        for ver, want in (("191", "1"), ("v110", "2")):
            run(f"state_gate_{ver}", "save", wavf, P("o.state"), fs)
            a = render(f"state_gate_{ver}", "o.state", "s_was", fs); b = render(SG, "o.state", "s_now", fs)
            tot += len(f32(b + ".picks"))
            k = eq(a, b, audio=ver == "v110" or ff == fs)
            if ver == "191": s1 &= k
            else: s2 &= k
            run(SG, "resave", P("o.state"), P("r.state"), fs); s3 &= attr(P("r.state")) == want and eq(b, render(SG, "r.state", "s_re", fs))
            # the same file loaded again by the user, and through Locate
            run(SG, "locate", P("o.state"), wavf, P("l.state"), fs); s3 &= attr(P("l.state")) == want and eq(b, render(SG, "l.state", "s_loc", fs))
            run(SG, "reimport", P("o.state"), wavf, P("i.state"), fs); run(SG, "save", wavf, P("n.state"), fs)
            i, nw = render(SG, "i.state", "s_imp", fs), render(SG, "n.state", "s_new", fs)
            s5[(ver, ff, fs)] = attr(P("i.state")) == "3" and np.array_equal(g(i), g(nw))
            if ver == "v110": s4[(ff, fs)] = (attr(P("n.state")) == "3", np.array_equal(g(nw), g(a)))
check("S1 v1.9.1 sessions: descriptors, map, grain picks as in v1.9.1", s1, "9 file x session rates; audio too where the rates are equal")
check("S2 v1.10.0 sessions: descriptors, map, grain picks, audio as in v1.10.0", s2, f"9 file x session rates; {tot} picks in S1+S2")
check("S3 re-saved, or the same file through Locate: analysis kept, reopens identical", s3, "36 cases")
check("S4 a new corpus saves analysis 3; differs from v1.10.0 only away from 44.1 kHz sessions", all(v[0] and v[1] == (k[1] == 44100) for k, v in s4.items()), "9 cases")
check("S5 the file loaded again into an old session takes the new analysis", all(s5.values()), "18 cases")

# F. nothing carries over from one load to the next -------------------------------
f1 = {}; f2 = {}
for ff in RATES:
    wavf = P(f"c{ff}.wav"); other = P(f"c{44100 if ff != 44100 else 96000}.wav")
    for fs in RATES:
        def seq(tag, *st): run(SG, "seq", P(tag), P(tag + ".state"), *st); return P(tag)
        fresh = seq("f_fresh", f"rate:{fs}", f"load:{wavf}")
        for how, st in (("same file twice", (f"rate:{fs}", f"load:{wavf}", f"load:{wavf}")), ("other file first", (f"rate:{fs}", f"load:{other}", f"load:{wavf}")),
                        ("rate change", (f"rate:{RATES[RATES.index(fs) - 1]}", f"load:{wavf}", f"rate:{fs}"))):
            live = seq("f_live", *st)
            f1[(ff, fs, how)] = eq(live, fresh) and eq(render(SG, "f_live.state", "f_re", fs), live)
        for mode, note in ((0, 50), (1, 60), (2, 0)):
            A, B = P("f_a"), P("f_b"); W2 = (wavf, fs)
            run(f"tfi_{E}", "corpus", *W2, A, 1); run(f"tfi_{E}", "corpus", *W2, B, 1, first=other)
            ok = all(same(A + s, B + s) for s in (".raw", ".z", ".start", ".pca", ".umap")) and os.path.getsize(A + ".umap") > 1000
            run(f"tfi_{E}", "play", *W2, mode, note, 2, 1, 512, A); run(f"tfi_{E}", "play", *W2, mode, note, 2, 1, 512, B, first=other)
            f2[(ff, fs, mode)] = ok and same(A, B) and same(A + ".picks", B + ".picks")
check("F1 a second load = a fresh instance = after save and reopen: descriptors, PCA map, picks, audio", all(f1.values()), f"{sum(f1.values())}/{len(f1)}: same file twice, other file first, rate change")
check("F2 the same with the UMAP map, 3 modes", all(f2.values()), f"{sum(f2.values())}/{len(f2)}")
if E == "new":      # hosts restore before or after they set the rate, once or twice
    f3 = True; cnt = 0
    for ff in RATES:
        for fs in RATES:
            for ver in ("191", "v110"):
                run(f"state_gate_{ver}", "save", P(f"c{ff}.wav"), P("h.state"), fs); st = "state:" + P("h.state"); oth = "load:" + P("c96000.wav" if ff != 96000 else "c44100.wav")
                for steps in ((f"rate:{fs}", st), (st, f"rate:{fs}"), (f"rate:{fs}", st, st), (f"rate:{fs}", oth, st)):
                    for b, tag in ((SG, "h_new"), ("state_gate_v110", "h_110")): run(b, "seq", P(tag), P(tag + ".state"), *steps)
                    f3 &= eq(P("h_new"), P("h_110")); cnt += 1
    check("F3 a saved session opens as in v1.10.0 on every host path", f3, f"{cnt} cases")

print(f"{E}: {len(fails)} failure(s)" + (": " + ", ".join(fails) if fails else "")); sys.exit(1 if fails else 0)
