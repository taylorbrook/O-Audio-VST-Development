#!/usr/bin/env python3
"""Compare two --dump folders: python3 compare.py <old> <new>

Per render: level of the difference against the old render (dB), and the change
in level per band. "same" means bit-identical.
"""
import sys
from pathlib import Path
import numpy as np

BANDS = [(0, 300), (300, 1000), (1000, 3000), (3000, 8000), (8000, 16000), (16000, 24000)]
old, new = Path(sys.argv[1]), Path(sys.argv[2])
db = lambda r: 10 * np.log10(max(r, 1e-20))

for f in sorted(old.glob("*.f32")):
    a, b = (np.fromfile(d / f.name, "<f4").astype(float) for d in (old, new))
    if np.array_equal(a, b):
        print(f"{f.stem:44s} same")
        continue
    fs = float(f.stem.split("-")[-2])
    n = min(len(a), len(b))
    e, h = np.sum(a ** 2), np.arange(n // 2 + 1) * fs / n
    A, B = np.abs(np.fft.rfft(a[:n])) ** 2, np.abs(np.fft.rfft(b[:n])) ** 2
    cells = []
    for lo, hi in BANDS:
        m = (h >= lo) & (h < hi)
        # Bands more than 80 dB under the whole signal say nothing audible.
        cells.append(f"{db(B[m].sum() / A[m].sum()):+6.2f}" if A[m].sum() > 1e-8 * A.sum() else "     .")
    print(f"{f.stem:44s} diff {db(np.sum((a[:n] - b[:n]) ** 2) / e):7.1f} dB   bands {' '.join(cells)}")
