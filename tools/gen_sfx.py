#!/usr/bin/env python3
"""Generate src/sfx_data.c: small ADPCM (SPU) samples for THE ASHEN KNIGHT.

Encoding: 4-bit PSX SPU ADPCM, filter 0 (no prediction), per-frame shift.
Each sample gets a 16-byte audsrv header (little-endian) followed by frames.
"""
import math, struct, os

RATE = 22050
OUT = os.path.join(os.path.dirname(__file__), "..", "src", "sfx_data.c")

def tone(freqs, dur, amp=0.55, decay=0.0):
    n = int(RATE * dur)
    out = []
    for i in range(n):
        t = i / RATE
        v = 0.0
        for f, a in freqs:
            v += a * math.sin(2.0 * math.pi * f * t)
        env = 1.0
        if decay > 0.0:
            env = math.exp(-decay * t)
        # simple attack
        if t < 0.005:
            env *= t / 0.005
        out.append(v * amp * env)
    return out

def sweep(f0, f1, dur, amp=0.5, decay=2.0):
    n = int(RATE * dur)
    out = []
    for i in range(n):
        t = i / RATE
        f = f0 + (f1 - f0) * (t / dur)
        ph = 2.0 * math.pi * (f0 * t + (f1 - f0) * t * t / (2.0 * dur))
        env = math.exp(-decay * t)
        if t < 0.004:
            env *= t / 0.004
        out.append(math.sin(ph) * amp * env)
    return out

def arpeggio(notes, dur_each, amp=0.5):
    out = []
    for f in notes:
        out += tone([(f, 1.0)], dur_each, amp=amp, decay=3.0)
    return out

def encode_adpcm(samples):
    s = list(samples)
    while len(s) % 28 != 0:
        s.append(0.0)
    frames = []
    # lead-in zero frame to initialise the SPU
    frames.append(bytearray(16))
    for i in range(0, len(s), 28):
        chunk = s[i:i + 28]
        mx = max(max(abs(x) for x in chunk), 1e-9)
        shift = 0
        while mx / (1 << shift) > 7.0 and shift < 12:
            shift += 1
        nibbles = []
        for x in chunk:
            q = int(round(x / (1 << shift)))
            q = max(-8, min(7, q))
            nibbles.append(q & 0x0F)
        fr = bytearray(16)
        fr[0] = (0 << 4) | shift   # filter 0
        fr[1] = 0x00
        for j in range(14):
            fr[2 + j] = nibbles[2 * j] | (nibbles[2 * j + 1] << 4)
        frames.append(fr)
    # flags
    if len(frames) > 1:
        frames[1][1] = 0x00
    frames[-1][1] = 0x01   # end
    # marker
    mk = bytearray(16)
    mk[1] = 0x07
    frames.append(mk)
    data = bytearray()
    for fr in frames:
        data += fr
    return bytes(data)

def normalize(samples, peak=0.95):
    m = max((abs(x) for x in samples), default=0.0)
    if m < 1e-9:
        return list(samples)
    s = peak / m
    return [x * s for x in samples]

def make_sample(samples, rate=RATE):
    samples = normalize(samples)
    pitch = int(rate * 4096 / 44100)
    header = struct.pack("<IIII", 0, (0 << 16) | (1 << 8), pitch, 0)
    return header + encode_adpcm(samples)

# Define sounds
sounds = {
    "sword":       sweep(1400, 420, 0.16, amp=0.6, decay=4.0),
    "hit":         tone([(880, 1.0), (1760, 0.6)], 0.12, amp=0.7, decay=8.0),
    "enemy_hurt":  tone([(260, 1.0), (180, 0.5)], 0.16, amp=0.6, decay=5.0),
    "enemy_death": sweep(420, 90, 0.34, amp=0.6, decay=2.5),
    "roll":        sweep(700, 220, 0.18, amp=0.5, decay=3.5),
    "potion":      arpeggio([523, 659, 784], 0.09, amp=0.55),
    "start":       arpeggio([392, 523, 659, 784], 0.11, amp=0.6),
    "pause":       tone([(1000, 1.0)], 0.07, amp=0.4, decay=10.0),
    "pain":        tone([(180, 1.0)], 0.22, amp=0.6, decay=4.0),
    "player_death": sweep(320, 60, 0.5, amp=0.65, decay=1.8),
}

order = ["sword", "hit", "enemy_hurt", "enemy_death", "roll",
         "potion", "start", "pause", "pain", "player_death"]

names = {
    "sword": "sfx_sword",
    "hit": "sfx_hit",
    "enemy_hurt": "sfx_enemy_hurt",
    "enemy_death": "sfx_enemy_death",
    "roll": "sfx_roll",
    "potion": "sfx_potion",
    "start": "sfx_start",
    "pause": "sfx_pause",
    "pain": "sfx_pain",
    "player_death": "sfx_player_death",
}

# Map to SFX enum order
enum_order = ["SFX_SWORD","SFX_HIT","SFX_ENEMY_HURT","SFX_ENEMY_DEATH","SFX_ROLL",
              "SFX_POTION","SFX_START","SFX_PAUSE","SFX_PAIN","SFX_PLAYER_DEATH"]
# sound key per enum
enum_to_key = {
    "SFX_SWORD": "sword",
    "SFX_HIT": "hit",
    "SFX_ENEMY_HURT": "enemy_hurt",
    "SFX_ENEMY_DEATH": "enemy_death",
    "SFX_ROLL": "roll",
    "SFX_POTION": "potion",
    "SFX_START": "start",
    "SFX_PAUSE": "pause",
    "SFX_PAIN": "pain",
    "SFX_PLAYER_DEATH": "player_death",
}

lines = []
lines.append("/* THE ASHEN KNIGHT - embedded ADPCM samples (generated). */")
lines.append('#include "sfx_data.h"')
lines.append("")
for key in order:
    nm = names[key]
    data = make_sample(sounds[key])
    lines.append("static const unsigned char %s[] = {" % nm)
    # bytes per line 12
    for i in range(0, len(data), 12):
        chunk = data[i:i+12]
        lines.append("  " + ", ".join("0x%02x" % b for b in chunk) + ",")
    lines.append("};")
    lines.append("")

lines.append("const unsigned char *sfx_data[SFX_COUNT] = {")
for e in enum_order:
    key = enum_to_key[e]
    lines.append("  %s," % names[key])
lines.append("};")
lines.append("")
lines.append("const int sfx_size[SFX_COUNT] = {")
for e in enum_order:
    key = enum_to_key[e]
    # need size; recompute
    data = make_sample(sounds[key])
    lines.append("  %d," % len(data))
lines.append("};")
lines.append("")

with open(OUT, "w") as f:
    f.write("\n".join(lines))
print("wrote", OUT)
for e in enum_order:
    key = enum_to_key[e]
    data = make_sample(sounds[key])
    print(e, len(data))
