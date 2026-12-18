# Direction B, v0.16 rebalanced (Krikor, 2026-12-18, his Photoshop example "test.png"): the building narrower (the left
# A-frame and the rightmost trapezoid out, the pieces closer, the roof stair on the trapezoid by the core, the A-frame
# walker on the remaining A-frame) and drawn larger (x 1.25 about its middle, still 1-px art, no anti-aliasing), the
# waves shorter. Same motions as mock_b2 / mock_b3: endless capsules, endless stair, flipping trapezoids (three, the
# fourth quarter flips the middle one again), turning capsule, beacon; six people; notes light ports, window, halo.
import math
import numpy as np
from mock_dark import Pix, MB, LOOP
import mock_dark

S, TX, TY = 1.25, -51, -52                                    # screen = model x 1.25 + (TX, TY): model x 233 -> 240
BODY = [(96, 154, 216), (221, 162, 96), (200, 70, 70), (162, 164, 166), (150, 90, 220), (96, 154, 216)]
SKIN = (236, 230, 222)
FLIP_ORDER = (0, 1, 2, 1)
INVS = ((172, 24), (196, 26), (252, 26))                       # the trapezoids: x, width (model px)
AFRAME = (278, 16)
PLAT = (168, 298)

def note_level(f): return mock_dark.note_level(f)

def model(p):
    p.c.translate(TX, TY); p.c.scale(S, S)

def building(f):
    p = Pix(); model(p); e = note_level(f % LOOP)
    for r_, a in ((70, .10 + .10 * e), (50, .10 + .12 * e)):  # the halo (cut to the box by the generator)
        p.col((90, 86, 130), a); p.c.save(); p.c.translate(233, 196); p.c.scale(1, .45); p.c.arc(0, 0, r_, 0, 2 * math.pi); p.c.restore(); p.c.fill()
    p.rect(PLAT[0], 202, PLAT[1] - PLAT[0], 8, MB['c3']); p.rect(PLAT[0], 202, PLAT[1] - PLAT[0], 1, MB['c1']); p.rect(PLAT[0], 209, PLAT[1] - PLAT[0], 1, MB['line'])
    flip_who = FLIP_ORDER[(f // 24) % 4]; q = (f % 24) / 24.0
    for i, (x, w) in enumerate(INVS):
        top, bot = 182, 202
        k = 6.0 * math.cos(2 * math.pi * q) if i == flip_who else 6.0
        tl, tr, bl, br = x + max(0, -k), x + w - max(0, -k), x + max(0, k), x + w - max(0, k)
        p.poly([(tl, top), (tr, top), (br, bot), (bl, bot)], MB['c2'])
        if k > 0: p.poly([(tr, top), (br, bot), (br - 3, bot), (tr - 3, top)], MB['c1'])
        else: p.poly([(tr, top), (br, bot), (br - 3, bot), (tr - 3, top)], MB['c3'])
        for yy in range(top + 4, bot - 2, 4):
            t = (yy - top) / (bot - top); xl = tl + (bl - tl) * t; xr = tr + (br - tr) * t
            p.rect(xl + 2, yy, xr - xl - 5, 1, MB['c4'])
        p.rect(min(tl, bl) - 1, top - 2, max(tr, br) - min(tl, bl) + 2, 2, MB['c1'])
    x, w = AFRAME
    p.poly([(x + w / 2, 170), (x + w, 202), (x, 202)], MB['c3'])
    p.poly([(x + w / 2, 170), (x + w, 202), (x + w - 4, 202)], MB['c2'])
    for yy in (186, 194): p.rect(x + 5, yy, w - 10, 1, MB['line'])
    cx = 252
    p.rect(cx - 4, 164, 9, 38, MB['c4']); p.rect(cx - 4, 164, 2, 38, MB['c3'])
    lit_rows = int(e * 6 + .5)
    p.c.save(); p.c.rectangle(cx - 16, 164, 32, 37); p.c.clip()
    for side in (-1, 1):
        shift = (f / LOOP) * 14 * (-1 if side < 0 else 1)
        for r in range(8):
            y = 157 + ((r * 7 + shift) % 56)
            x0 = cx + (5 if side > 0 else -14) + (1 if r % 2 else 0)
            p.rect(x0, y, 9, 6, MB['cap']); p.rect(x0, y + 5, 9, 1, MB['cap2']); p.rect(x0 + (8 if side > 0 else 0), y, 1, 6, MB['cap2'])
            row = int((y - 164) // 7)
            on = (row >= 5 - lit_rows) or (((f // 6) + row * 3 + (side > 0)) % 8 == 0)
            p.rect(x0 + 3, y + 2, 3, 2, MB['lit'] if on else MB['win'])
    p.c.restore()
    p.rect(cx - 16, 163, 32, 1, MB['c1'])
    p.rect(176, 168, 64, 4, MB['c1']); p.rect(176, 171, 64, 1, MB['line'])
    p.c.save(); p.c.rectangle(180, 172, 44, 10); p.c.clip()
    sh = (f / LOOP) * 42
    for k in range(-9, 9):
        sx = 180 + k * 6 + sh; depth = 2 + ((k + 2) % 7)
        p.rect(sx, 172, 6, depth, MB['c2']); p.rect(sx, 171 + depth, 6, 1, MB['c3'])
    p.c.restore()
    turn = (f // 24) % 4; bx, by = 228, 159
    if turn % 2 == 0:
        p.rect(bx, by, 6, 9, MB['cap']); p.rect(bx, by + 8, 6, 1, MB['cap2']); wy = by + (1 if turn == 0 else 6); p.rect(bx + 2, wy, 2, 2, MB['lit'] if e > .25 else MB['win'])
    else:
        p.rect(bx - 2, by + 3, 9, 6, MB['cap']); p.rect(bx - 2, by + 8, 9, 1, MB['cap2']); wx = bx + (4 if turn == 1 else -1); p.rect(wx, by + 5, 2, 2, MB['lit'] if e > .25 else MB['win'])
    p.rect(cx, 160, 1, 4, MB['c3'])
    if (f // 8) % 2 == 0: p.px(cx, 159, MB['red'])
    return p.rgba()

def person(p, x, y, ang, step, body):
    c = p.c; c.save(); c.translate(x, y); c.rotate(ang)
    leg = 1 if step % 2 else -1
    p.line((0, -3), (leg, 0), SKIN); p.line((0, -3), (-leg, 0), SKIN)
    p.rect(-1, -6, 2, 3, body); p.rect(-1, -8, 2, 2, SKIN)
    c.restore()

def people(f):
    p = Pix(); model(p); step = f // 4
    sh = (f / LOOP) * 42                                       # under the slab, upside down on the endless stair
    k = math.floor((201 - 180 - sh) / 6); depth = 2 + ((k + 2) % 7)
    person(p, 201, 172 + depth, math.pi, step, BODY[0])
    X0, W0 = 266, 16                                           # the roof stair, on the trapezoid by the core (right of its capsules)
    p.c.save(); p.c.rectangle(X0, 168, W0, 12); p.c.clip()
    s2 = (f / LOOP) * 24
    for j in range(-2, 8):
        X = X0 + j * 4 - (s2 % 24); Y = 178 - j * 2 + (s2 % 24) / 2
        p.rect(X, Y, 4, 1, MB['c1']); p.rect(X, Y + 1, 4, 2, MB['c3']); p.rect(X + 3, Y + 1, 1, 2, MB['c4'])
    p.c.restore()
    cxs = X0 + 9; jj = math.floor((cxs - X0 + (s2 % 24)) / 4)
    person(p, cxs, 178 - jj * 2 + (s2 % 24) / 2, 0, step, BODY[1])
    p.c.save(); p.c.rectangle(246, 164, 12, 38); p.c.clip()    # the tower walker
    ty = 201 - ((f / LOOP) * 56 % 56)
    person(p, 252, ty, 0, step, BODY[2]); person(p, 252, ty + 56, 0, step, BODY[2])
    p.c.restore()
    x, w = AFRAME                                              # the A-frame walker, on its left slope
    ax0, ay0, ax1, ay1 = x + .5, 201.5, x + w / 2 - .5, 170.5
    t = .45 + .35 * math.sin(2 * math.pi * f / LOOP)
    sx_, sy_ = ax0 + (ax1 - ax0) * t, ay0 + (ay1 - ay0) * t
    slope = math.atan2(ay1 - ay0, ax1 - ax0)
    person(p, sx_ - 1, sy_, slope + math.pi / 2 - math.pi, step, BODY[3])
    px_ = 176 + 34 * (.5 - .5 * math.cos(2 * math.pi * f / LOOP))   # the stroller, hopping on each flip
    q = f % 24
    hop = int(round(3 * math.sin(math.pi * (q - 9) / 6))) if 9 <= q < 15 else 0
    person(p, px_, 202 - hop, 0, step, BODY[4])
    sw = .35 * math.sin(2 * math.pi * 2 * f / LOOP)            # the cornice swinger, right end of the second trapezoid
    person(p, 221, 180, math.pi + sw, step, BODY[5])
    return p.rgba()
