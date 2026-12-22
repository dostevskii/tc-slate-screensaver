#!/usr/bin/env python3
"""원본 clapSound.ts의 Web Audio 합성을 그대로 계산해 clap.wav를 만든다."""
import math
import random
import struct
import sys
import wave

RATE = 48000
random.seed(1)


def ramp(start, end, t, dur):
    """exponentialRampToValueAtTime"""
    return start * (end / start) ** min(t / dur, 1)


# 밴드패스 2200Hz, Q 0.7 (Web Audio BiquadFilter 규격)
w = 2 * math.pi * 2200 / RATE
alpha = math.sin(w) / (2 * 0.7)
b0, a0, a1, a2 = alpha, 1 + alpha, -2 * math.cos(w), 1 - alpha

frames, phase = [], 0.0
x1 = x2 = y1 = y2 = 0.0
noise_len = int(RATE * 0.09)
for i in range(noise_len):
    t = i / RATE
    x = (random.random() * 2 - 1) * (1 - i / noise_len) ** 2.5
    y = (b0 * x - b0 * x2 - a1 * y1 - a2 * y2) / a0
    x1, x2, y1, y2 = x, x1, y, y1
    sample = y * ramp(0.9, 0.001, t, 0.09)
    if t < 0.08:
        triangle = 2 / math.pi * math.asin(math.sin(2 * math.pi * phase))
        sample += triangle * ramp(0.6, 0.001, t, 0.07)
        phase += ramp(220, 90, t, 0.06) / RATE
    frames.append(struct.pack('<h', round(max(-1, min(1, sample)) * 32767)))

with wave.open(sys.argv[1], 'wb') as f:
    f.setnchannels(1)
    f.setsampwidth(2)
    f.setframerate(RATE)
    f.writeframes(b''.join(frames))
