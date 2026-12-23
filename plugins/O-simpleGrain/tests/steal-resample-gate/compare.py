# O-simpleGrain steal-resample-gate: compare two --dump files (2.1.1 vs new).
#
#   44.1 kHz (the built-ins' own rate): sources and presets bit-identical.
#   Steal renders (source at the session rate): identical except from each steal to
#     5 ms after it, and identical grain counts, so the new note is untouched.
#   48 / 96 kHz: level per band, for the sources and every preset. INFO, except that
#     the total and every band the source has (up to 8 kHz) must stay within 0.5 dB.
#
# usage: uv run --python 3.12 --with numpy python -I compare.py old.bin new.bin
import sys
import numpy as np

FADE = 240            # 5 ms at 48 kHz
BANDS = [(20, 250), (250, 1000), (1000, 4000), (4000, 8000), (8000, 12000), (12000, 16000), (16000, 20000), (20000, 24000), (24000, 48000)]
fails = 0


def check(ok, msg):
    global fails
    print(("PASS  " if ok else "FAIL  ") + msg)
    fails += 0 if ok else 1


def load(path):
    out = {}
    with open(path, "rb") as f:
        while line := f.readline():
            name, fs, n, c = line.decode().rstrip("\n").split("\t")
            n, c = int(n), int(c)
            l = np.frombuffer(f.read(4 * n), "<f4")
            r = np.frombuffer(f.read(4 * n), "<f4")
            k = np.frombuffer(f.read(4 * c), "<i4")
            out[(name, int(fs))] = (l, r, k)
    return out


def bands(x, fs):
    p = np.abs(np.fft.rfft(x * np.hanning(len(x)))) ** 2
    f = np.fft.rfftfreq(len(x), 1 / fs)
    return np.array([p[(f >= a) & (f < b)].sum() + 1e-30 for a, b in BANDS]), p.sum() + 1e-30


a, b = load(sys.argv[1]), load(sys.argv[2])
assert a.keys() == b.keys()

same = [k for k in a if k[1] == 44100]
diff = [k for k in same if not all(np.array_equal(p, q) for p, q in zip(a[k], b[k]))]
check(not diff, f"44.1 kHz: {len(same) - len(diff)} of {len(same)} sources and preset renders bit-identical {diff or ''}")

STEALS = {"released": [0, 700, 1400], "same voice every 2 ms": [96 * i for i in range(6)]}
for k in [k for k in a if k[0].startswith("steal|")]:
    at = [38517 + d for d in STEALS.get(k[0][6:], [0])]
    d = (a[k][0] != b[k][0]) | (a[k][1] != b[k][1])
    inside = np.zeros(len(d), bool)
    for s in at:
        inside[s:s + FADE] = True
    stray = int((d & ~inside).sum())
    check(stray == 0 and np.array_equal(a[k][2], b[k][2]),
          f"{k[0]}: {int((d & inside).sum())} samples differ in the fades, {stray} outside; grain counts {'equal' if np.array_equal(a[k][2], b[k][2]) else 'DIFFER'}")

print("\nnew minus old, dB per band (n/a: band under -90 dB of the total in both)")
print(" " * 52 + "total " + " ".join(f"{lo/1000:g}-{hi/1000:g}k".rjust(8) for lo, hi in BANDS))
bad = []
for k in [k for k in a if k[1] != 44100 and not k[0].startswith("steal|")]:
    xo = a[k][0].astype(float)
    xn = b[k][0].astype(float)
    if np.array_equal(xo, xn) and np.array_equal(a[k][1], b[k][1]):
        print(f"{k[0]:44s} {k[1]:6d}  bit-identical")
        continue
    (po, to), (pn, tn) = bands(xo, k[1]), bands(xn, k[1])
    row = []
    for i, (lo, hi) in enumerate(BANDS):
        if lo >= k[1] / 2 or max(po[i] / to, pn[i] / tn) < 1e-9:
            row.append("     n/a")
            continue
        v = 10 * np.log10(pn[i] / po[i])
        row.append(f"{v:+8.2f}")
        if hi <= 8000 and abs(v) > 0.5:
            bad.append((k, BANDS[i], round(v, 2), round(10 * np.log10(pn[i] / tn), 1)))
    t = 10 * np.log10(tn / to)
    if abs(t) > 0.5:
        bad.append((k, "total", round(t, 2)))
    print(f"{k[0]:44s} {k[1]:6d} {t:+6.2f} " + " ".join(row))
check(not bad, f"48 / 96 kHz: total and every band below 8 kHz within 0.5 dB {bad or ''}")
print(f"\n{fails} failure(s)")
sys.exit(fails)
