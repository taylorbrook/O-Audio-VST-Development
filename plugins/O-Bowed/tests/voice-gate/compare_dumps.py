#!/usr/bin/env python3
# Compare two O-Bowed-voice-gate --dump folders (all factory presets, 7 notes,
# 2.5 s held + 3.5 s release, 48 kHz).
#
#   python3 compare_dumps.py <old dir> <new dir>
#
# Prints per preset the largest difference while the note is held and in the
# release, in dBFS, and the largest change in held level. Needs numpy.

import collections, os, sys
import numpy as np

SR, OFF = 48000, int(2.5 * 48000)
db = lambda v: 20 * np.log10(max(float(v), 1e-10))
rows = collections.OrderedDict()
for f in sorted(os.listdir(sys.argv[1])):
    a = np.fromfile(os.path.join(sys.argv[1], f), dtype='<f4')
    b = np.fromfile(os.path.join(sys.argv[2], f), dtype='<f4')
    d = np.abs(a.astype(np.float64) - b)
    rms = lambda x: np.sqrt(np.mean(x[SR:OFF].astype(np.float64) ** 2))
    rows.setdefault(f.rsplit('_', 1)[0], []).append(
        (np.array_equal(a[:OFF], b[:OFF]), d[:OFF].max(), d[OFF:].max(), db(rms(b)) - db(rms(a))))
print(f'{"preset":22}{"held identical":>16}{"held diff":>12}{"release diff":>14}{"level change":>14}')
for name, r in rows.items():
    lv = max((x[3] for x in r), key=abs)
    print(f'{name:22}{sum(x[0] for x in r):>11} / {len(r)}{db(max(x[1] for x in r)):>12.1f}'
          f'{db(max(x[2] for x in r)):>14.1f}{lv:>+13.2f}')
