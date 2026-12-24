#!/usr/bin/env python3
"""make_test_presets.py: three test presets for the preset mechanism, made in the form the unit saves (a sound file with
op1f_more, and its layers as <id>.ilm), so gen_presets.py takes them the way it will take Krikor's six.
  python3 make_test_presets.py presets/test pack/illusions/recipe.json pack/illusions/init.json
Sounds: "saw loop" (one looped saw layer, RESO 20), "ring pan" (two layers, ring 60, AUTO PAN 100), "fade pad"
(a looped layer with a 40 % crossfade, layer 2 = layer 1 at +7 semitones fwdbwd, VOLUME 1 +6 dB, OUTPUT +6 dB).
v0.25: "sine" (Krikor: no "t "; the three others renamed too: fade pad, ring pan, saw loop), a looped sine as t saw loop's saw, filter open, RESO 0. "fade pad" unchanged: its layer
plays fwdbwd with fade 1 at 40 %, which v0.25's turn crossfade now uses (before v0.25 the fade did nothing in fwdbwd).
v0.34 (Krikor, 2026-12-23): the four test sounds back in the pack (made against v0.33's recipe: the same values by name), and four
wavetable examples, one a modulation type: each layer a single cycle of 112 frames (C4 at 34 us) looped alone (cycle 2 of 3),
oscillator 2 on layer 2 modulating oscillator 1, LAYER MIX 0 (oscillator 1 heard):
v0.36 (Krikor): the four renamed without "wt " (their codes 32708-32711 kept: the same presets):
  "ring bell"   layer 1 an organ cycle, layer 2 a sine +350 cents (an inharmonic ratio), RING 100, decaying, no sustain
  "fm keys"     sine and sine +1200 cents (2:1), FM 30, decaying to a low sustain
  "am hollow"   saw and sine -1200 cents, AM 100 (oscillator 2 silent), OUTPUT +6 dB (AM halves the level), slow attack, sustained
  "sync lead"   saw (slave) and sine (master, its one-cycle loop restarts oscillator 1 each cycle), SYNC 55 (oscillator 1
                   about +13 semitones), RESO 20"""
import json, math, os, random, struct, sys
from layerfile import write_wav

out, recipe_path, init_path = sys.argv[1:4]
eng = json.load(open(recipe_path))["card"]["asks"][0]
P = {p["name"]: p for p in eng["params"]}
more = eng["more"]; names = [m["name"] for m in more]


def ratio(to, frm):
    q = to // frm; rest = to - q * frm
    return q, ((rest << 16) + frm - 1) // frm


def word(pname, v):                      # the base's word_of (module/build_r6d_engines.cpp), dsynth's row 0..32767
    p = P[pname]; q, f = ratio(32767, p["high"] - p["low"]); d = v - p["low"]
    return min(32767, d * q + ((d * f) >> 16))


def ilm(path, st, codes):                # v0.40: written as a layer WAV (layerfile.py): <id>.wav
    codes = bytes(max(1, min(255, int(c))) for c in codes)
    write_wav(path[:-4] + ".wav" if path.endswith(".ilm") else path, st, codes)


def values(**kw):
    v = [m["start"] for m in more]
    for k, x in kw.items():
        v[names.index(k.replace("_", " "))] = x
    return v


def pos(prefix, layer, frame):
    return {"%s %d" % (prefix, layer): frame >> 8, "%s fine %d" % (prefix, layer): frame & 255}


os.makedirs(os.path.join(out, "sounds"), exist_ok=True); os.makedirs(os.path.join(out, "layers"), exist_ok=True)
init = json.load(open(init_path))
rnd = random.Random(7)
SR = 1e6 / 34                            # 34 us
# layer files (ids as a drop would give them)
saw = [128 + 100 * (2 * ((i % 112) / 112.0) - 1) for i in range(112 * 40)]          # C4 at 34 us
ilm(os.path.join(out, "layers", "1a2b.ilm"), 34, saw)
sine = [128 + 110 * math.sin(2 * math.pi * 262 * i / SR) * math.exp(-i / 6000.0) for i in range(9000)]
ilm(os.path.join(out, "layers", "3c4d.ilm"), 34, sine)
noise = [128 + 90 * rnd.uniform(-1, 1) * math.exp(-i / 900.0) for i in range(3000)]
ilm(os.path.join(out, "layers", "5e6f.ilm"), 50, noise)
# v0.25 (Krikor): "sine", a sine in the same form as t saw loop's saw: 40 cycles of 112 frames (C4 at 34 us), +-100 codes
sine_l = [128 + 100 * math.sin(2 * math.pi * i / 112.0) for i in range(112 * 40)]
pad = [128 + 60 * math.sin(2 * math.pi * 262 * i / SR) + 25 * math.sin(2 * math.pi * 524.7 * i / SR) + 12 * math.sin(2 * math.pi * 789 * i / SR) for i in range(12000)]
ilm(os.path.join(out, "layers", "7a8b.ilm"), 34, pad)
ilm(os.path.join(out, "layers", "9c0d.ilm"), 34, [round(x) for x in sine_l])   # v0.25


def sound(fname, name, params, vals, adsr=None):
    s = dict(init); s["name"] = name
    k = [word("freq", params[0]), word("reso", params[1]), word("osc2 detune", params[2]), word("layer mix", params[3]), word("sample rate", params[4]), 4711, 0, 0]
    s["knobs"] = k                                     # knob 6 a leftover of another sound: gen_presets.py sets it
    if adsr: s["adsr"] = adsr
    s["op1f_more"] = {"engine": {"name": "illusions", "values": vals}}
    s["mtime"] = 1797500000
    json.dump(s, open(os.path.join(out, "sounds", fname), "w"))


# v0.34: the wavetable cycles, 3 cycles of 112 frames each (the loop on the second)
CYC = 112
def cycles(f):
    one = [f(i / CYC) for i in range(CYC)]
    pk = max(abs(x) for x in one)
    return [round(128 + 100 * x / pk) for x in one] * 3
ilm(os.path.join(out, "layers", "a101.ilm"), 34, cycles(lambda t: math.sin(2 * math.pi * t)))                      # sine
ilm(os.path.join(out, "layers", "a102.ilm"), 34, cycles(lambda t: 2 * t - 1))                                      # saw
ilm(os.path.join(out, "layers", "a103.ilm"), 34, cycles(lambda t: sum(a * math.sin(2 * math.pi * h * t) for h, a in
                                                       ((1, 1.0), (2, 0.5), (3, 0.35), (4, 0.25), (6, 0.15), (8, 0.1)))))   # organ
WT_LOOP = dict(loop_1=1, loop_2=1, **pos("lstart", 1, CYC), **pos("lend", 1, 2 * CYC - 1), **pos("lstart", 2, CYC), **pos("lend", 2, 2 * CYC - 1))

L = len(saw)
sound("saw.json", "saw loop", [60, 20, 0, 0, 95],
      values(file_1=0x1a2b, loop_1=1, **pos("lstart", 1, 112 * 8), **pos("lend", 1, 112 * 30 - 1)))
sound("ring.json", "ring pan", [75, 10, 3, 50, 95],
      values(file_1=0x3c4d, file_2=0x5e6f, mod=60, mod_type=0, auto_pan=100, **pos("end", 1, 8999), **pos("end", 2, 2999)),
      adsr=[64, 9600, 20000, 12288, 4000, 4800, 18432, 23909])
sound("pad.json", "fade pad", [55, 5, 20, 50, 95],
      values(file_1=0x7a8b, loop_1=1, fade_1=40, volume_1=55, tune_2=700, mode_1=2, output=6, **pos("lstart", 1, 2001), **pos("lend", 1, 11009)),   # v0.25 (Krikor): snapped (were 2000 / 11000)
      adsr=[6000, 9600, 32767, 9000, 4000, 4800, 18432, 23909])
sound("sine.json", "sine", [99, 0, 0, 0, 95],                       # v0.25: filter open, no resonance, oscillator 1 alone
      values(file_1=0x9c0d, loop_1=1, **pos("lstart", 1, 112 * 8), **pos("lend", 1, 112 * 30 - 1)))
sound("wt_ring.json", "ring bell", [92, 0, 0, 0, 95],
      values(file_1=0xa103, file_2=0xa101, tune_2=350, mod=100, mod_type=0, **WT_LOOP),
      adsr=[64, 12288, 0, 8192, 4000, 4800, 18432, 23909])
sound("wt_fm.json", "fm keys", [80, 0, 2, 0, 95],
      values(file_1=0xa101, file_2=0xa101, tune_2=1200, mod=30, mod_type=1, **WT_LOOP),
      adsr=[64, 8192, 9000, 9000, 4000, 4800, 18432, 23909])
sound("wt_am.json", "am hollow", [70, 10, 3, 0, 95],
      values(file_1=0xa102, file_2=0xa101, tune_2=-1200, mod=100, mod_type=2, output=6, **WT_LOOP),
      adsr=[3000, 9600, 26000, 9000, 4000, 4800, 18432, 23909])
sound("wt_sync.json", "sync lead", [75, 20, 0, 0, 95],
      values(file_1=0xa102, file_2=0xa101, mod=55, mod_type=3, **WT_LOOP),
      adsr=[64, 9600, 28000, 11000, 4000, 4800, 18432, 23909])
reg = os.path.join(out, "registry.json")
if not os.path.exists(reg):
    json.dump({"code_base": 32700, "id_base": 0xfff0, "presets": [], "files": []}, open(reg, "w"), indent=2)
print("test presets written to", out)
