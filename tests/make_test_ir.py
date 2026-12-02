#!/usr/bin/env python3
"""Writes a synthetic stereo impulse response for the tests: 2 s of decaying noise (T60 1.5 s), 44.1 kHz,
16-bit, so that loading it also exercises the resampling to 48 kHz.  usage: make_test_ir.py out.wav"""
import math, random, struct, sys

fs, seconds, t60 = 44100, 2.0, 1.5
n = int(fs * seconds)
rng = random.Random(17)
frames = bytearray()
for i in range(n):
    g = 10 ** (-3 * (i / fs) / t60)
    for _ in range(2):
        v = max(-1.0, min(1.0, 0.5 * g * rng.gauss(0, 1)))
        frames += struct.pack("<h", int(v * 32767))
data = struct.pack("<4sI4s4sIHHIIHH4sI", b"RIFF", 36 + len(frames), b"WAVE", b"fmt ", 16, 1, 2, fs, fs * 4, 4, 16,
                   b"data", len(frames)) + bytes(frames)
open(sys.argv[1], "wb").write(data)
