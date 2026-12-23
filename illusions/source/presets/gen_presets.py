#!/usr/bin/env python3
"""gen_presets.py: illusions' factory presets (option A, 2026-12-18), made from sounds saved on the unit.

A set folder (presets/factory/ for Krikor's, presets/test/ for the test presets) holds:
  sounds/*.json   sounds saved on the unit with illusions (user/audio/preset_synth/..., disk mode): one file a preset;
                  the preset's name is the file's "name" member (or the file name), 1-23 of a-z 0-9 ' ' '-' '_'
  layers/*.ilm    the layer files those sounds name (user/pf/illusions/<id>.ilm, the id in hex = the sound's file value)
  registry.json   written by this script: each preset's code and each layer file's id, kept from build to build
                  (a factory sound the unit holds is never written again, so a code or an id must never change meaning)
                  and "code_base" / "id_base" (factory 32000 / 0xffc0, test 32700 / 0xfff0)

It writes into the pack folder (pack/illusions/):
  illusions_presets.h   the presets' more values and their layers' codes (header + codes as .ilm), for illusions.cpp
  <sound>.json          one bundled sound a preset: the saved sound's standard members, its op1f_more left out, knob 6
                        (value 6, "preset") set to the preset's code; name = the preset's name
  empty.json            the recipe's first sound ("init" renamed, OSC2 DETUNE 0), "preset" 0
and puts the sounds into recipe.json ("sounds": empty, then the presets in the registry's order).

  python3 gen_presets.py --set presets/test --pack pack/illusions [--keep-tails]

2026-12-19 (Krikor): the layers are trimmed before they go into the pack (they stay in RAM while the pack is loaded):
  1. exact: each layer is cut after the last frame its sounds can read: END (+1), a BWD loop's crossfade past the loop
     end (with the length it has in the whole layer), and the layer's peak (oscillator 2's modulation gain is taken from
     it). A voice never reads past that (checked: opt/asm/trim_check.cpp, 8,000 random cases, the same output to the
     sample with the frames past it changed), so the sound is the same to the sample.
  2. the silent tail (unless --keep-tails): when END is left at the layer's end and the layer plays FWD (with or without
     a loop), or fwdbwd with its loop on (v0.39: it turns at the loop end; the loop and its turn crossfade kept), the frames after the last one more than 1 code from 128 (the 8-bit silence) are cut, 64 frames kept after
     it. Only the end of the note comes earlier (in silence). Not done for BWD / fwdbwd (they start or turn at the end).
  A layer used by several presets keeps what the most demanding one needs. The registry's key stays the whole file's,
  so a layer keeps its id when the trim changes.
"""
import argparse, json, os, re, struct, sys

SOUND_MEMBERS = ["adsr", "fx_active", "fx_params", "fx_type", "knobs", "lfo_active", "lfo_params", "lfo_type", "mtime",
                 "name", "octave", "original_folder", "synth_version", "type", "op1f_engine"]
NAME_FORM = re.compile(r"[a-z0-9 _-]{1,23}")
HEAD, CODES_MOST, P_PRESET = 16, 400128, 5
SILENT_CODES, TAIL_KEPT = 1, 64            # the silent tail: |code - 128| <= 1; frames kept after the last louder one
IL_BWD = 1


def keep_of(vals, idx, li, frames, codes, tails):
    """Frames of a layer that its sound can read (see the docstring), as illusions.cpp's spans_of / il_xf_len."""
    def pos(field):
        return min(max(vals[idx[field][li]], 0), 4095) * 256 + min(max(vals[idx[field + " fine"][li]], 0), 255)
    e = min(pos("end") + 1, frames)
    s = pos("start")
    if s >= e:
        s = e - 1
    mode = vals[idx["mode"][li]]
    mode = {3: 2, 4: 0}.get(mode, mode)
    loop = vals[idx["loop"][li]] != 0
    ls = le = 0
    if loop:
        ls, le = pos("lstart"), min(pos("lend") + 1, e)
        ls = max(ls, s)
        if ls >= le:
            loop, ls, le = False, 0, 0
    keep = e
    lkeep = le                                                 # v0.39: what the loop itself reads (for the fwdbwd tail)
    fade = min(max(vals[idx["fade"][li]], 0), 100)
    if loop and mode == IL_BWD and fade:                       # il_xf_len: BWD's crossfade reads past the loop end
        span = le - ls
        n = (span * fade * 42949673) >> 32                     # il_mulhi(span x fade, 2^32 / 100)
        n = min(n, frames - le if frames > le else 0, span)
        keep = max(keep, le + n)
    if loop and mode == 2 and fade:                            # v0.25 il_pp_len: fwdbwd's turn crossfade reads past the loop end
        span = le - ls
        n = (span * fade * 21474837) >> 32                     # il_mulhi(span x fade, 2^32 / 200)
        n = min(n, frames - le if frames > le else 0)
        keep = max(keep, le + n)
        lkeep = le + n
    peak = max(abs(c - 128) for c in codes) if codes else 0
    pk = next((i for i, c in enumerate(codes) if abs(c - 128) == peak), 0)
    keep = max(keep, pk + 1)                                   # layer_on: the modulator's gain from the peak
    if tails and e == frames and (mode == 0 or (mode == 2 and loop)):   # v0.39 (Krikor): fwdbwd too when looped (it turns at the loop end)
        last = max((i for i, c in enumerate(codes) if abs(c - 128) > SILENT_CODES), default=0)
        cut = max(last + 1 + TAIL_KEPT, le, lkeep, s + 1, pk + 1)
        return min(cut, frames)
    return keep


def fail(text):
    sys.exit("gen_presets: " + text)


def read_ilm(path):
    b = open(path, "rb").read()
    if len(b) < HEAD or b[:4] != b"ILM1":
        fail("%s is not an illusions layer file (ILM1)" % path)
    frames, stereo, st = struct.unpack_from("<I", b, 4)[0], b[8], b[9]
    if not 30 <= st <= 99:
        fail("%s: sample time %d us outside 30..99" % (path, st))
    n = frames * (2 if stereo else 1)
    if HEAD + n > len(b):
        fail("%s: %d frames but only %d bytes of codes" % (path, frames, len(b) - HEAD))
    codes = bytearray(b[HEAD:HEAD + n])
    if stereo:                                   # as illusions.cpp loads an old stereo file: (L + R + 1) / 2
        codes = bytearray((codes[2 * i] + codes[2 * i + 1] + 1) >> 1 for i in range(frames))
    if frames > CODES_MOST:
        fail("%s: %d frames, more than a layer holds (%d)" % (path, frames, CODES_MOST))
    codes = bytearray(c if c else 1 for c in codes)   # 0 is stored as 1 (the Mirage's)
    return frames, st, bytes(codes)


def ilm_bytes(frames, st, codes):
    s = 0
    for c in codes:
        s = (s * 31 + c) & 0xffffffff
    return b"ILM1" + struct.pack("<I", frames) + bytes([0, st, 0, 0]) + struct.pack("<I", s) + codes, s


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--set", required=True)
    ap.add_argument("--pack", required=True)
    ap.add_argument("--keep-tails", action="store_true", help="cut only exactly (no silent tail cut)")
    a = ap.parse_args()
    recipe_path = os.path.join(a.pack, "recipe.json")
    recipe = json.load(open(recipe_path))
    engine = recipe["card"]["asks"][0]
    params, more = engine["params"], engine["more"]
    if len(params) < 6 or params[P_PRESET]["name"] != "preset" or (params[P_PRESET]["low"], params[P_PRESET]["high"]) != (0, 32767):
        fail("the recipe's value 6 is not 'preset' 0..32767")
    names = [m["name"] for m in more]
    file_at = [names.index("file 1"), names.index("file 2")]
    idx = {f: [names.index("%s %d" % (f, l)) for l in (1, 2)] for f in
           ("loop", "lstart", "lstart fine", "lend", "lend fine", "start", "start fine", "end", "end fine", "mode", "fade")}
    reg_path = os.path.join(a.set, "registry.json")
    reg = json.load(open(reg_path)) if os.path.exists(reg_path) else {}
    code_base, id_base = reg.get("code_base"), reg.get("id_base")
    if code_base is None or id_base is None:
        fail("%s needs code_base and id_base" % reg_path)
    reg.setdefault("presets", []); reg.setdefault("files", [])

    # the sounds
    sdir, ldir = os.path.join(a.set, "sounds"), os.path.join(a.set, "layers")
    sounds = {}
    for fn in sorted(os.listdir(sdir)) if os.path.isdir(sdir) else []:
        if not fn.endswith(".json"):
            continue
        s = json.load(open(os.path.join(sdir, fn)))
        name = str(s.get("name") or fn[:-5]).lower()
        if not NAME_FORM.fullmatch(name) or name == "empty":
            fail("%s: the name %r is not 1-23 of a-z 0-9 ' ' '-' '_' (or is 'empty')" % (fn, name))
        if name in sounds:
            fail("two sounds named %r" % name)
        if s.get("op1f_engine") != "illusions":
            fail("%s does not ride illusions" % fn)
        sounds[name] = (fn, s)
    for name in sounds:
        if name not in [p["name"] for p in reg["presets"]]:
            used = [p["code"] for p in reg["presets"]]
            reg["presets"].append({"name": name, "code": max(used + [code_base]) + 1})
    order = [p for p in reg["presets"] if p["name"] in sounds]
    gone = [p["name"] for p in reg["presets"] if p["name"] not in sounds]
    if gone:
        print("note: registered presets with no sound now (left out, their codes kept unused): %s" % ", ".join(gone))

    warnings, presets, files_used, layer_use = [], [], {}, {}
    for p in order:
        fn, s = sounds[p["name"]]
        part = (s.get("op1f_more") or {}).get("engine") or {}
        if part.get("name") != "illusions":
            fail("%s holds no illusions values (op1f_more)" % fn)
        vals = list(part.get("values", []))
        vals += [m["start"] for m in more[len(vals):]]           # a shorter list: the rest at their starts (the base's rule)
        vals = [max(m["low"], min(m["high"], int(v) if isinstance(v, (int, float)) else m["start"])) for v, m in zip(vals, more)]
        if "lfo" in part:
            warnings.append("%s: its LFO moves more value %r: the base takes no op1f_more in a bundled sound, so this is lost" % (p["name"], part["lfo"]))
        if "effect" in (s.get("op1f_more") or {}) or "op1f_effect" in s:
            warnings.append("%s: it uses a pack effect: a bundled sound cannot name one (left out)" % p["name"])
        for li in (0, 1):
            fid = vals[file_at[li]]
            if fid == 0:
                continue
            path = os.path.join(ldir, "%04x.ilm" % fid)
            if not os.path.exists(path):
                fail("%s: layer %d's file %04x.ilm is not in %s" % (fn, li + 1, fid, ldir))
            frames, st, codes = read_ilm(path)
            data, crc = ilm_bytes(frames, st, codes)             # the key: the whole file's (an id kept when the trim changes)
            key = "%08x-%d-%d" % (crc, frames, st)
            ent = next((f for f in reg["files"] if f["key"] == key), None)
            if ent is None:
                used = [f["id"] for f in reg["files"]]
                nid = max(used + [id_base]) + 1
                if nid > min(0xfffe, id_base + 63):
                    fail("no layer id left in the set's range")
                ent = {"id": nid, "key": key, "from": "%04x.ilm" % fid}
                reg["files"].append(ent)
            use = layer_use.setdefault(ent["id"], {"frames": frames, "st": st, "codes": codes, "keep": 0, "by": []})
            use["keep"] = max(use["keep"], keep_of(vals, idx, li, frames, codes, not a.keep_tails))
            use["by"].append("%s/%d" % (p["name"], li + 1))
            vals[file_at[li]] = ent["id"]
        presets.append((p, s, vals))

    # the layers, trimmed (2026-12-19)
    for fid, u in sorted(layer_use.items()):
        keep = max(1, min(u["keep"], u["frames"]))
        files_used[fid] = ilm_bytes(keep, u["st"], u["codes"][:keep])[0]
        print("layer %04x (%s): %d -> %d frames (%d bytes saved)" % (fid, ", ".join(u["by"]), u["frames"], keep, u["frames"] - keep))

    # illusions_presets.h
    starts = [m["start"] for m in more]
    out = ["// illusions_presets.h: written by presets/gen_presets.py from %s; do not edit by hand." % a.set.rstrip("/"),
           "// Factory presets (option A): a bundled sound carries its code in value 6 (\"preset\"); illusions.cpp gives the",
           "// sound these more values when it has none of its own. Layer ids here are read from this table, not from files.",
           "enum { IL_PRESET_MORES = %d, IL_PRESET_COUNT = %d, IL_PRESET_FILE_COUNT = %d, IL_PRESET_ID_LOW = 0x%04x };" % (len(more), len(presets), len(files_used), 0xffc0),
           "static const int IL_MORE_START[%d] = {%s};" % (len(more), ", ".join(map(str, starts)))]
    total = 0
    for fid in sorted(files_used):
        d = files_used[fid]; total += len(d)
        dp = d + bytes(-len(d) % 4)              # whole words: illusions.cpp copies words (il_copy)
        rows = [", ".join(str(x) for x in dp[i:i + 32]) for i in range(0, len(dp), 32)]
        out.append("static const unsigned char IL_PF_%04x[%d] __attribute__((aligned(4))) = {\n%s};" % (fid, len(dp), ",\n".join(rows)))
    out.append("struct IlPresetFile { unsigned id, bytes; const unsigned char* data; };")
    out.append("struct IlPreset { int code; const char* name; int more[%d]; };" % len(more))
    if files_used:
        out.append("static const IlPresetFile IL_PRESET_FILE[%d] = {%s};" % (len(files_used), ", ".join("{0x%04x, %d, IL_PF_%04x}" % (f, len(files_used[f]), f) for f in sorted(files_used))))
    else:
        out.append("static const IlPresetFile IL_PRESET_FILE[1] = {{0, 0, 0}};")
    if presets:
        out.append("static const IlPreset IL_PRESET[%d] = {\n%s};" % (len(presets), ",\n".join('    {%d, "%s", {%s}}' % (p["code"], p["name"], ", ".join(map(str, v))) for p, s, v in presets)))
    else:
        out.append('static const IlPreset IL_PRESET[1] = {{0, "", {0}}};')
    open(os.path.join(a.pack, "illusions_presets.h"), "w").write("\n".join(out) + "\n")

    # the bundled sounds
    def bundled(src, name, code):
        o = {"op1f_engine": "illusions"}
        for k in SOUND_MEMBERS:
            if k in src and k not in ("op1f_engine", "mtime", "original_folder"):
                o[k] = src[k]
        o["name"] = name; o["type"] = "dsynth"
        o["knobs"] = list(o["knobs"]); o["knobs"][P_PRESET] = code
        text = json.dumps(o, separators=(", ", ": "))
        if len(text) > 2048 or any(ord(c) > 0x7e for c in text):
            fail("sound %s: more than 2,048 bytes or not plain ASCII" % name)
        return text
    init = json.load(open(os.path.join(a.pack, "init.json")))
    init["knobs"][2] = 0                                          # OSC2 DETUNE 0 (Krikor)
    files = [("empty", "empty.json", bundled(init, "empty", 0))]
    for p, s, v in presets:
        files.append((p["name"], "preset_" + p["name"].replace(" ", "_") + ".json", bundled(s, p["name"], p["code"])))
    for name, fn, text in files:
        open(os.path.join(a.pack, fn), "w").write(text + "\n")
    engine["sounds"] = [{"name": n, "file": fn} for n, fn, t in files]
    json.dump(recipe, open(recipe_path, "w"), indent=2); open(recipe_path, "a").write("\n")
    json.dump(reg, open(reg_path, "w"), indent=2)
    print("presets: %d (%s); layer files: %d, %d bytes in the pack" % (len(presets), ", ".join(p["name"] for p, s, v in presets), len(files_used), total))
    for w in warnings:
        print("WARNING: " + w)


if __name__ == "__main__":
    main()
