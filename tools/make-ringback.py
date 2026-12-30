#!/usr/bin/env python3
# Copyright (c) 2026 Frank Paul Silye
# SPDX-License-Identifier: Apache-2.0
"""Makes sounds/ringback.wav, the tone a caller hears while a direct message
call rings (0.50): the European ring-back tone, 425 Hz for 1 s and then 4 s
of silence, as one 5-second loop. Made here, so it is FjordTalk's own.

    python3 tools/make-ringback.py
"""
import math
import os
import struct
import wave

RATE = 16000
TONE_S = 1.0
SILENCE_S = 4.0
FREQUENCY = 425.0
VOLUME = 0.35
FADE_S = 0.01

def main():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    path = os.path.join(root, "sounds", "ringback.wav")
    frames = bytearray()
    tone = int(RATE * TONE_S)
    fade = int(RATE * FADE_S)
    for i in range(tone):
        gain = min(1.0, i / fade, (tone - 1 - i) / fade)
        value = VOLUME * gain * math.sin(2 * math.pi * FREQUENCY * i / RATE)
        frames += struct.pack("<h", int(value * 32767))
    frames += b"\x00\x00" * int(RATE * SILENCE_S)
    with wave.open(path, "wb") as out:
        out.setnchannels(1)
        out.setsampwidth(2)
        out.setframerate(RATE)
        out.writeframes(bytes(frames))
    print(path)

if __name__ == "__main__":
    main()
