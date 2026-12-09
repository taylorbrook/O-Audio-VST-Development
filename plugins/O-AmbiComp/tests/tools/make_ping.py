#!/usr/bin/env python3
# This file is part of O-AmbiComp, an Ouaricon Audio plugin.
# Copyright (C) 2026  Ouaricon Audio
# SPDX-License-Identifier: AGPL-3.0-or-later
"""make_ping.py - multichannel ping file for the O-AmbiComp host checklist.

    python3 make_ping.py --channels 4 --rate 48000 --out ping-4.wav

Writes a 1 s, 24-bit WAV with q channels. Channel k (0-based) carries ONE
single-sample impulse at -6 dBFS, placed k ms after the start; everything else
is digital silence. Played through O-AmbiComp, the Stage 1 status line then
reads "ping arrival: 0 1 2 3 ..." when buffer channel k is file channel k.

The plugin latches a ping on |x| > 0.25 and the impulse is 0.50119, so the
capture tolerates up to 6 dB of host attenuation (pan law, a lowered fader).
Below that nothing is captured and the status line shows "-".

Used for q = 4 (Logic, check 3) and q = 4 ... 64 (Reaper, check 4).

Note: the header is plain PCM (format tag 1), not WAVE_FORMAT_EXTENSIBLE, which
is what the stdlib `wave` module writes. If a host refuses the file above 2
channels, import it as multichannel raw audio, or have the file regenerated
through the render harness.

Standard library only.
"""

import argparse
import struct
import sys
import wave

AMPLITUDE = 10.0 ** (-6.0 / 20.0)   # full scale minus 6 dB = 0.50119
SAMPLE_WIDTH = 3           # 24-bit
DURATION_S = 1.0


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--channels", type=int, required=True, help="channel count q (1..64)")
    ap.add_argument("--rate", type=int, default=48000, help="sample rate in Hz (default 48000)")
    ap.add_argument("--out", required=True, help="output .wav path")
    args = ap.parse_args()

    q, rate = args.channels, args.rate

    if not 1 <= q <= 64:
        print("--channels must be 1..64", file=sys.stderr)
        return 2

    if rate < 8000:
        print("--rate must be at least 8000", file=sys.stderr)
        return 2

    frames = int(round(DURATION_S * rate))
    frame_bytes = q * SAMPLE_WIDTH
    data = bytearray(frames * frame_bytes)

    peak = int(round(AMPLITUDE * (2 ** 23)))          # 4204265
    sample = struct.pack("<i", peak)[:SAMPLE_WIDTH]   # little-endian 24-bit

    for k in range(q):
        frame = (k * rate) // 1000                    # k ms, exact at 48 k
        offset = frame * frame_bytes + k * SAMPLE_WIDTH
        data[offset:offset + SAMPLE_WIDTH] = sample

    with wave.open(args.out, "wb") as w:
        w.setnchannels(q)
        w.setsampwidth(SAMPLE_WIDTH)
        w.setframerate(rate)
        w.writeframes(bytes(data))

    print(f"{args.out}: {q} ch, {rate} Hz, 24-bit, {frames} frames, "
          f"impulse on channel k at k ms, amplitude {AMPLITUDE:.5f}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
