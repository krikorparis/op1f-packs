#!/usr/bin/env python3
# gen_tables.py: writes korggu_log2.h (the ear's log2) and korggu_tables.h (the page's tables). Run from this folder:
#   python3 gen_tables.py
import math

def write(path, text):
    with open(path, "w") as f:
        f.write(text)

# log2(1 + i / 256) in Q24, i = 0 .. 256
logs = [round(math.log2(1 + i / 256) * (1 << 24)) for i in range(257)]
out = ["// korggu_log2.h: written by gen_tables.py, do not edit by hand. log2(1 + i / 256) in Q24, i = 0 .. 256.",
       "#pragma once", "static const int KG_LOG2_Q24[257] = {"]
for i in range(0, 257, 8):
    out.append("    " + ", ".join(str(v) for v in logs[i:i + 8]) + ",")
out.append("};\n")
write("korggu_log2.h", "\n".join(out))

# GATE 0 .. 100 -> the snapshot's peak (of 32767) under which nothing is heard: -80 dBFS .. -20 dBFS, 0.6 dB a step
gate = [max(1, round(32767 * 10 ** ((-80 + 0.6 * g) / 20))) for g in range(101)]

# the needle: -50 .. +50 cents over -45 .. +45 degrees, sin and cos in Q14, a cent a step
needle = [(round(math.sin(math.radians(c * 0.9)) * 16384), round(math.cos(math.radians(c * 0.9)) * 16384)) for c in range(-50, 51)]

# the burst on lock: 16 directions, Q14
burst = [(round(math.cos(2 * math.pi * i / 16 + 0.2) * 16384), round(math.sin(2 * math.pi * i / 16 + 0.2) * 16384)) for i in range(16)]

# a turning wireframe (the Vectrex's 3D): 64 angles' sin and cos, Q14
turn = [(round(math.sin(2 * math.pi * i / 64) * 16384), round(math.cos(2 * math.pi * i / 64) * 16384)) for i in range(64)]

t = ["// korggu_tables.h: written by gen_tables.py, do not edit by hand.", "#pragma once", ""]
t.append("// GATE 0 .. 100: the peak (of 32767) under which nothing is heard, -80 dBFS .. -20 dBFS, 0.6 dB a step")
t.append("static const short KG_GATE_PEAK[101] = {")
for i in range(0, 101, 12):
    t.append("    " + ", ".join(str(v) for v in gate[i:i + 12]) + ",")
t.append("};")
t.append("// the needle: sin and cos (Q14) of -45 .. +45 degrees for -50 .. +50 cents, a cent a step")
t.append("static const short KG_NEEDLE[101][2] = {")
for i in range(0, 101, 6):
    t.append("    " + ", ".join("{%d, %d}" % p for p in needle[i:i + 6]) + ",")
t.append("};")
t.append("// the burst's 16 directions, cos and sin Q14")
t.append("static const short KG_BURST[16][2] = {")
t.append("    " + ", ".join("{%d, %d}" % p for p in burst) + ",")
t.append("};")
t.append("// 64 angles: sin and cos Q14")
t.append("static const short KG_TURN[64][2] = {")
for i in range(0, 64, 8):
    t.append("    " + ", ".join("{%d, %d}" % p for p in turn[i:i + 8]) + ",")
t.append("};\n")
write("korggu_tables.h", "\n".join(t))
print("korggu_log2.h, korggu_tables.h written")
