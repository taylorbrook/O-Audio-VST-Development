#!/usr/bin/env python3
# Compare two O-Bowed-voice-gate --dump folders (default + all factory presets,
# 7 notes, 2.5 s held + 3.5 s release, 48 kHz, interleaved stereo float).
#
#   python3 compare_dumps.py <old dir> <new dir>
#
# Per preset, over the notes: the largest mono-sum difference while held
# (dBFS), the change of held level (L and R power), side re mid in the new
# render, the level 0.5 s and 1.5 s after release re the held note (median),
# and f0/2 re f0 in the new render. Needs numpy.

import collections, os, sys
import numpy as np

SR, OFF = 48000, int(2.5 * 48000)
db = lambda v: 20 * np.log10(max(float(v), 1e-10))
rms = lambda x: np.sqrt(np.mean(x ** 2))
held, half, one5 = slice(SR, OFF), slice(OFF + 21600, OFF + 26400), slice(OFF + 69600, OFF + 74400)
load = lambda d, f: np.fromfile(os.path.join(d, f), '<f4').astype(np.float64).reshape(-1, 2)


def tone(x, f):
    s = x[held].mean(1)
    n = 1 << 18
    X, fr = np.abs(np.fft.rfft(s * np.hanning(len(s)), n)), np.fft.rfftfreq(n, 1 / SR)
    return X[np.abs(fr - f) < 0.025 * f].max()


rows = collections.OrderedDict()
for name in sorted(os.listdir(sys.argv[1])):
    a, b = load(sys.argv[1], name), load(sys.argv[2], name)
    preset, note = name[:-4].rsplit('_', 1)
    f0 = 440 * 2 ** ((int(note) - 69) / 12)
    side, mid = (b[:, 0] - b[:, 1]) / 2, b.mean(1)
    rows.setdefault(preset, []).append((
        db(np.abs(a.mean(1) - b.mean(1))[:OFF].max()), db(rms(b[held])) - db(rms(a[held])),
        db(rms(side[held]) / rms(mid[held])),
        db(rms(a[half]) / rms(a[held])), db(rms(b[half]) / rms(b[held])),
        db(rms(a[one5]) / rms(a[held])), db(rms(b[one5]) / rms(b[held])), db(tone(b, f0 / 2) / tone(b, f0))))
print(f'{"preset":20}{"mono diff":>10}{"level change":>15}{"side/mid":>16}{"+0.5 s old>new":>17}{"+1.5 s old>new":>17}{"f0/2 re f0":>16}')
for name, r in rows.items():
    r = np.array(r)
    span = lambda i: f'{r[:, i].min():+.1f}..{r[:, i].max():+.1f}'
    m = np.median(r, 0)
    print(f'{name:20}{r[:, 0].max():>10.1f}{span(1):>15}{span(2):>16}{m[3]:>9.0f} >{m[4]:>5.0f}{m[5]:>10.0f} >{m[6]:>5.0f}{span(7):>16}')
