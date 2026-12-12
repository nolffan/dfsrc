#!/usr/bin/env python3
"""Compare sound captures of build/run.sh (RUN_AUDIO=1: audio.raw, 16-bit
little-endian stereo at 44100 Hz).

    audio.py [--from S] [--to S] a.raw [b.raw ...]
    audio.py --seg <mark a> <mark b> a.raw [b.raw ...]

--seg takes the part between two marks of the steps.log next to each file
(the step `mark` of build/run.sh).

For each file: the length, the peak, the RMS level, the time of the first
sound, the RMS of each second (left + right) and the energy in 8 octave
bands (the mean spectrum of windows of 4096 samples, each 0.25 s). The
capture of the ALSA "null" device has no clock: compare the levels and
the spectra, not the samples.
"""
import cmath
import math
import struct
import sys

RATE = 44100
BANDS = [(0, 125), (125, 250), (250, 500), (500, 1000), (1000, 2000),
         (2000, 4000), (4000, 8000), (8000, 22050)]


def fft(x):
    n = len(x)
    if n == 1:
        return x
    even, odd = fft(x[0::2]), fft(x[1::2])
    t = [cmath.exp(-2j * math.pi * k / n) * odd[k] for k in range(n // 2)]
    return [even[k] + t[k] for k in range(n // 2)] + [even[k] - t[k] for k in range(n // 2)]


def main():
    args = sys.argv[1:]
    t0, t1 = 0.0, None
    seg = None
    while args and args[0].startswith('--'):
        if args[0] == '--from':
            t0 = float(args[1])
        elif args[0] == '--to':
            t1 = float(args[1])
        elif args[0] == '--seg':
            seg = args[1:3]
            args = args[1:]
        args = args[2:]
    for path in args:
        if seg:
            marks = {}
            for line in open(path.rsplit('/', 1)[0] + '/steps.log'):
                f = line.split()
                if f and f[0] == 'mark':
                    marks[f[1]] = int(f[2]) / 4 / RATE
            t0, t1 = marks[seg[0]], marks[seg[1]]
        d = open(path, 'rb').read()
        n = len(d) // 4
        s = struct.unpack('<%dh' % (2 * n), d[:4 * n])
        mono = [(s[2 * i] + s[2 * i + 1]) / 2 for i in range(n)]
        first = next((i for i, v in enumerate(mono) if abs(v) > 64), n)
        lo = int(t0 * RATE)
        hi = n if t1 is None else min(n, int(t1 * RATE))
        m = mono[lo:hi]
        peak = max((abs(v) for v in m), default=0)
        rms = math.sqrt(sum(v * v for v in m) / max(1, len(m)))
        print('%s: %.1f s, first sound at %.2f s; from %.1f to %.1f s: peak %d, RMS %.0f'
              % (path, n / RATE, first / RATE, lo / RATE, hi / RATE, peak, rms))
        sec = [math.sqrt(sum(v * v for v in m[i:i + RATE]) / RATE) for i in range(0, len(m) - RATE + 1, RATE)]
        print('  RMS each second:', ' '.join('%.0f' % v for v in sec))
        acc = [0.0] * len(BANDS)
        cnt = 0
        win = [0.5 - 0.5 * math.cos(2 * math.pi * k / 4096) for k in range(4096)]
        for i in range(0, len(m) - 4096, RATE // 4):
            sp = fft([m[i + k] * win[k] for k in range(4096)])
            for b, (f0, f1) in enumerate(BANDS):
                k0, k1 = int(f0 * 4096 / RATE), int(f1 * 4096 / RATE)
                acc[b] += sum(abs(sp[k]) ** 2 for k in range(max(1, k0), k1))
            cnt += 1
        tot = sum(acc) or 1
        print('  bands (Hz: % of energy):', ' '.join('%d-%d:%.1f' % (f0, f1, 100 * a / tot)
                                                  for (f0, f1), a in zip(BANDS, acc)))


main()
