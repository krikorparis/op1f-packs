#!/usr/bin/env python3
# gen_font.py: writes korggu_font.h, Korggu's vector letters (the arcade vector games' blocky strokes, as a Vectrex
# draws them): each glyph a list of strokes on a grid 4 wide and 6 tall (y down), in half units in the table.
# 'e' stands for the accented E of RE (Re). Run from this folder: python3 gen_font.py
GLYPHS = {
    " ": "",
    "A": "0,6 0,2 2,0 4,2 4,6 ; 0,4 4,4",
    "B": "0,6 0,0 3,0 4,1 4,2 3,3 0,3 ; 3,3 4,4 4,5 3,6 0,6",
    "C": "4,0 0,0 0,6 4,6",
    "D": "0,0 0,6 2,6 4,4 4,2 2,0 0,0",
    "E": "4,0 0,0 0,6 4,6 ; 0,3 3,3",
    "e": "4,0 0,0 0,6 4,6 ; 0,3 3,3 ; 1.5,-1 3,-2",
    "F": "4,0 0,0 0,6 ; 0,3 3,3",
    "G": "4,1 4,0 0,0 0,6 4,6 4,3 2,3",
    "H": "0,0 0,6 ; 4,0 4,6 ; 0,3 4,3",
    "I": "0,0 4,0 ; 2,0 2,6 ; 0,6 4,6",
    "J": "4,0 4,6 2,6 0,4",
    "K": "0,0 0,6 ; 4,0 0,3 4,6",
    "L": "0,0 0,6 4,6",
    "M": "0,6 0,0 2,2 4,0 4,6",
    "N": "0,6 0,0 4,6 4,0",
    "O": "0,0 4,0 4,6 0,6 0,0",
    "P": "0,6 0,0 4,0 4,3 0,3",
    "Q": "0,0 4,0 4,4 2,6 0,6 0,0 ; 2,4 4,6",
    "R": "0,6 0,0 4,0 4,3 0,3 ; 1,3 4,6",
    "S": "4,0 0,0 0,3 4,3 4,6 0,6",
    "T": "0,0 4,0 ; 2,0 2,6",
    "U": "0,0 0,6 4,6 4,0",
    "V": "0,0 2,6 4,0",
    "W": "0,0 0,6 2,4 4,6 4,0",
    "X": "0,0 4,6 ; 4,0 0,6",
    "Y": "0,0 2,2 4,0 ; 2,2 2,6",
    "Z": "0,0 4,0 0,6 4,6",
    "0": "0,0 4,0 4,6 0,6 0,0",
    "1": "1,1 2,0 2,6",
    "2": "0,0 4,0 4,3 0,3 0,6 4,6",
    "3": "0,0 4,0 4,6 0,6 ; 0,3 4,3",
    "4": "0,0 0,3 4,3 ; 4,0 4,6",
    "5": "4,0 0,0 0,3 4,3 4,6 0,6",
    "6": "0,0 0,6 4,6 4,3 0,3",
    "7": "0,0 4,0 4,6",
    "8": "0,0 4,0 4,6 0,6 0,0 ; 0,3 4,3",
    "9": "4,3 0,3 0,0 4,0 4,6",
    "#": "1.5,0 1,6 ; 3.5,0 3,6 ; 0,2 4,2 ; 0,4 4,4",
    "+": "0,3 4,3 ; 2,1 2,5",
    "-": "0,3 4,3",
    ".": "2,5.5 2,6",
    "=": "0,2 4,2 ; 0,4 4,4",
    "/": "0,6 4,0",
    ":": "2,1.5 2,2 ; 2,4.5 2,5",
}

def strokes(text):
    segs = []
    for line in text.split(";"):
        pts = [tuple(float(v) for v in p.split(",")) for p in line.split()]
        for a, b in zip(pts, pts[1:]):
            segs.append((round(a[0] * 2), round(a[1] * 2), round(b[0] * 2), round(b[1] * 2)))
    return segs

order = sorted(GLYPHS)
table, at = [], {}
for ch in order:
    at[ch] = (len(table), len(strokes(GLYPHS[ch])))
    table.extend(strokes(GLYPHS[ch]))

out = ["// korggu_font.h: written by gen_font.py, do not edit by hand. Vector letters: strokes in half units of a",
       "// grid 4 wide and 6 tall (y down; the accent of 'e', RE's E, above it). KG_GLYPH[c - 32] = first stroke, count.",
       "#pragma once", "struct KgStroke { signed char x0, y0, x1, y1; };",
       "static const KgStroke KG_STROKES[%d] = {" % len(table)]
for i in range(0, len(table), 8):
    out.append("    " + ", ".join("{%d,%d,%d,%d}" % s for s in table[i:i + 8]) + ",")
out.append("};")
out.append("static const unsigned short KG_GLYPH[96][2] = {")
row = []
for c in range(32, 128):
    ch = chr(c)
    row.append("{%d,%d}" % at.get(ch, (0, 0)))
for i in range(0, 96, 12):
    out.append("    " + ", ".join(row[i:i + 12]) + ",")
out.append("};\n")
open("korggu_font.h", "w").write("\n".join(out))
print("korggu_font.h: %d glyphs, %d strokes" % (len(order), len(table)))
