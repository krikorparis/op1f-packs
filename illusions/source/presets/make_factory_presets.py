#!/usr/bin/env python3
"""make_factory_presets.py (v0.39, Krikor 2026-12-23): fills a factory set (presets/factory/) for gen_presets.py.
  python3 make_factory_presets.py <set> <krikor's folder> <test set> <recipe.json> <init.json>
- Krikor's sounds: each .aif in <krikor's folder> (saved on the unit with illusions): the sound's JSON is taken out of the
  APPL "op-1" chunk as it is (no value changed) into <set>/sounds/<name>.json; the layer files it names (file 1 / file 2,
  <id>.ilm) copied from the same folder into <set>/layers/.
- Kept from the test set, renamed (the same values and layers): fm keys -> fmizer, ring bell -> ringo, sine -> siner.
- New (Claude's, Krikor's brief):
  subzero  sub bass (sine, TUNE 1 -1200) with a sine four octaves above on oscillator 2 ringing it (RING 35, osc 1 kept),
           OSC2 DETUNE 12 (a fixed Hz offset: an inharmonic shimmer), legato
  sparks   fire and thunder by FM: a low sine (TUNE 1 -1200) whose pitch a crackle on layer 2 throws (FM 80), the crackle
           heard a little (LAYER MIX 25), WIDTH 60, percussive (sustain 0, decay ~3.7 s)
  xcross   two wavetables of 32 cycles (layer 1 sine -> bright saw, layer 2 sine -> hollow odd harmonics), each cycle 256
           frames at 30 us (130.2 Hz, C3 -8 cents, TUNE +8 on both): one coarse step of LOOP END = one whole cycle, so
           moving LOOP END (the knob, or the OP-1 LFO the user points at "lend 1") changes the timbre, never the pitch.
           Loop start on cycle 1, loop end after cycle 8; oscillator 2 rings oscillator 1 (RING 50), LAYER MIX 0.
           Option A (Krikor): no LFO in the sound (a factory sound cannot carry an LFO on a more value)."""
import json, math, os, random, shutil, struct, sys
from layerfile import read_layer, write_wav

out, kdir, tdir, recipe_path, init_path = sys.argv[1:6]
eng = json.load(open(recipe_path))["card"]["asks"][0]
P = {p["name"]: p for p in eng["params"]}
more = eng["more"]; names = [m["name"] for m in more]
SD, LD = os.path.join(out, "sounds"), os.path.join(out, "layers")
os.makedirs(SD, exist_ok=True); os.makedirs(LD, exist_ok=True)


def ratio(to, frm):
    q = to // frm; rest = to - q * frm
    return q, ((rest << 16) + frm - 1) // frm


def word(pname, v):                      # the base's word_of (module/build_r6d_engines.cpp), dsynth's row 0..32767
    p = P[pname]; q, f = ratio(32767, p["high"] - p["low"]); d = v - p["low"]
    return min(32767, d * q + ((d * f) >> 16))


def ilm(fid, st, codes):                 # v0.40: written as a layer WAV (layerfile.py), <fid>.wav
    codes = bytes(max(1, min(255, int(round(c)))) for c in codes)
    write_wav(os.path.join(LD, "%04x.wav" % fid), st, codes)


def copy_layer(src_dir, fid):            # v0.40: a layer from the unit (old <fid>.ilm or <fid>.wav) into the set as <fid>.wav
    for ext in (".wav", ".ilm"):
        path = os.path.join(src_dir, "%04x%s" % (fid, ext))
        if os.path.exists(path):
            frames, st, codes = read_layer(path)
            write_wav(os.path.join(LD, "%04x.wav" % fid), st, codes)
            return
    sys.exit("make_factory_presets: layer %04x not in %s" % (fid, src_dir))
    return len(codes)


def values(**kw):
    v = [m["start"] for m in more]
    for k, x in kw.items():
        v[names.index(k.replace("_", " "))] = x
    return v


def pos(prefix, layer, frame):
    return {"%s %d" % (prefix, layer): frame >> 8, "%s fine %d" % (prefix, layer): frame & 255}


def aif_json(path):
    b = open(path, "rb").read(); i = 12
    while i < len(b) - 8:
        cid = b[i:i + 4]; n = struct.unpack(">I", b[i + 4:i + 8])[0]
        if cid == b"APPL" and b[i + 8:i + 12] == b"op-1":
            return json.loads(b[i + 12:i + 8 + n].split(b"\0")[0])
        i += 8 + n + (n & 1)
    sys.exit("make_factory_presets: no op-1 sound in %s" % path)


# 1. Krikor's sounds
for fn in sorted(os.listdir(kdir)):
    if not fn.lower().endswith(".aif"):
        continue
    s = aif_json(os.path.join(kdir, fn))
    v = s["op1f_more"]["engine"]["values"]
    for k in ("file 1", "file 2"):
        fid = v[names.index(k)]
        if fid:
            copy_layer(kdir, fid)
    json.dump(s, open(os.path.join(SD, s["name"].lower() + ".json"), "w"))
    print("krikor: %s (%s)" % (s["name"], fn))

# 2. kept, renamed
for src, name in (("wt_fm.json", "fmizer"), ("wt_ring.json", "ringo"), ("sine.json", "siner")):
    s = json.load(open(os.path.join(tdir, "sounds", src)))
    v = s["op1f_more"]["engine"]["values"]
    for k in ("file 1", "file 2"):
        fid = v[names.index(k)]
        if fid:
            copy_layer(os.path.join(tdir, "layers"), fid)
    print("kept: %s -> %s" % (s["name"], name))
    s["name"] = name
    json.dump(s, open(os.path.join(SD, name + ".json"), "w"))

# 3. new
init = json.load(open(init_path))


def sound(name, params, vals, adsr):
    s = dict(init); s["name"] = name
    s["knobs"] = [word("freq", params[0]), word("reso", params[1]), word("osc2 detune", params[2]), word("layer mix", params[3]),
                  word("sample rate", params[4]), 0, 0, 0]
    s["adsr"] = adsr
    s["op1f_more"] = {"engine": {"name": "illusions", "values": vals}}
    s["mtime"] = 1798070000
    json.dump(s, open(os.path.join(SD, name + ".json"), "w"))
    print("new: %s" % name)


def cycles(f, n, k=3):                   # k cycles of n frames, peak +-100 codes
    one = [f(i / n) for i in range(n)]
    pk = max(abs(x) for x in one)
    return [128 + 100 * x / pk for x in one] * k


# subzero: layer 1 = a101 (the sine cycle, 112 frames, C4 at 34 us, copied above with fmizer); layer 2 a sine of 28 frames
b = ilm(0xf201, 34, cycles(lambda t: math.sin(2 * math.pi * t), 28))
sound("subzero", [75, 0, 12, 0, 95],
      values(file_1=0xa101, file_2=0xf201, tune_1=-1200, tune_2=1200, mod=35, mod_type=0, loop_1=1, loop_2=1,
             **pos("lstart", 1, 112), **pos("lend", 1, 223), **pos("lstart", 2, 28), **pos("lend", 2, 55)),
      [64, 9600, 32767, 12288, 10240, 4800, 18432, 23909])          # play mode 10240 / 4096 = 2: legato

# sparks: the crackle, 0.75 s at 34 us
rnd = random.Random(1985)
N = int(0.75e6 / 34)
cr = [rnd.uniform(-3, 3) for _ in range(N)]                         # the fire's hiss
t = 0
while True:
    t += int(rnd.expovariate(45.0) * 1e6 / 34) + 20                 # ~45 pops a second
    if t >= N:
        break
    amp = rnd.uniform(25, 115) * rnd.choice((-1, 1)); dur = rnd.randint(30, 180)
    for i in range(dur):
        if t + i >= N:
            break
        cr[t + i] += amp * math.exp(-i / (dur / 4.0)) * (1 if i < 3 else rnd.uniform(-1, 1))
pk = max(abs(x) for x in cr)
cr = [128 + 115 * x / pk for x in cr]
b = ilm(0xf202, 34, cr)
sound("sparks", [70, 15, 0, 25, 95],
      values(file_1=0xa101, file_2=0xf202, tune_1=-1200, mod=80, mod_type=1, auto_pan=60, loop_1=1, loop_2=1, mode_2=2,
             **pos("lstart", 1, 112), **pos("lend", 1, 223), **pos("lstart", 2, 0), **pos("lend", 2, N - 1)),
      [64, 12288, 0, 8192, 4000, 4800, 18432, 23909])

# xcross: 32 cycles of 256 frames at 30 us
CY, NC, HMAX = 256, 32, 40


def table(odd):
    data = []
    for k in range(NC):
        top = 1 + (HMAX - 1) * k / (NC - 1.0)                        # harmonics opening up cycle by cycle
        def f(x):
            s = 0.0
            for h in range(1, HMAX + 1):
                if odd and h % 2 == 0:
                    continue
                w = min(1.0, max(0.0, top - h + 1))
                if w:
                    s += w * math.sin(2 * math.pi * h * x) / h
            return s
        data += cycles(f, CY, 1)
    return data


ilm(0xf203, 30, table(False)); ilm(0xf204, 30, table(True))
sound("xcross", [80, 10, 0, 0, 99],
      values(file_1=0xf203, file_2=0xf204, tune_1=8, tune_2=8, mod=50, mod_type=0, loop_1=1, loop_2=1,
             **pos("lstart", 1, CY), **pos("lend", 1, 9 * CY - 1), **pos("lstart", 2, CY), **pos("lend", 2, 9 * CY - 1)),
      [3000, 9600, 26000, 9000, 4000, 4800, 18432, 23909])
reg = os.path.join(out, "registry.json")
if not os.path.exists(reg):
    json.dump({"code_base": 32000, "id_base": 0xffc0, "presets": [], "files": []}, open(reg, "w"), indent=2)
print("factory set written to", out)
