# mock_b5_line.py (2026-12-19): the centre animation in the thumbnail's line style (flat 1-px outlines over the page's
# black, no shading, no AA), today's colours (mock_dark.MB, mock_b4.BODY / SKIN). Reworked (Krikor): the centre closer to
# the Tokyo building it is based on (Nakagin Capsule Tower: two concrete cores of different heights, each with a
# machine room on top, capsules stacked on them with one big round porthole each, the capsules filling the gap between
# the cores), the left part closer to the Kyoto International Conference Center (long low mass of stacked trapezoids:
# walls leaning out below, leaning in above, strong horizontal ribs). Right: a low block with the endless roof stair
# and the A-frame, as before.
# Motions as today (96 steps of 60 ms, moving only while the sound plays): capsules beside the lower core rise forever,
# those beside the taller core sink forever (Escher waterfall); the endless stair under the bridge slab; the Kyoto
# trapezoids flip (leaning out <-> leaning in, one at a time); the turning capsule on the lower core's roof; the beacon;
# six people (upside down under the slab's stair, roof-stair climber, walker up the taller core, A-frame walker, stroller
# hopping on each flip, someone hanging from a Kyoto cornice). Notes: portholes lit row by row from the ground (0..6).
# Drawn directly in the box's own pixels (176 x 67, the box at x 152, y 146 on the page, as today).
import math
import numpy as np
import cairocffi as cairo

LOOP, W, H = 96, 176, 67
MB = dict(bg=(0, 0, 0), c1=(200, 196, 214), c2=(150, 146, 172), c3=(104, 100, 130), cap=(232, 232, 238),
          cap2=(190, 190, 204), lit=(255, 214, 130), red=(200, 70, 70))
BODY = [(96, 154, 216), (221, 162, 96), (200, 70, 70), (162, 164, 166), (150, 90, 220), (96, 154, 216)]
SKIN = (236, 230, 222)
FLIP_ORDER = (0, 1, 2, 1)
GROUND = 58                                                    # the podium's top row

class B:
    def __init__(s):
        s.s = cairo.ImageSurface(cairo.FORMAT_RGB24, W, H); s.c = cairo.Context(s.s)
        s.c.set_antialias(cairo.ANTIALIAS_NONE); s.c.set_line_width(1); s.set('bg'); s.c.paint(); s.stamps = []
    def set(s, k): r, g, b = k if isinstance(k, tuple) else MB[k]; s.c.set_source_rgb(r / 255, g / 255, b / 255)
    def poly(s, pts, k):                                       # pixel-centre points, outline over solid ground
        s.c.move_to(pts[0][0] + .5, pts[0][1] + .5)
        for x, y in pts[1:]: s.c.line_to(x + .5, y + .5)
        s.c.close_path(); s.set('bg'); s.c.fill_preserve(); s.set(k); s.c.stroke()
    def rect(s, x, y, w, h, k): s.poly([(x, y), (x + w - 1, y), (x + w - 1, y + h - 1), (x, y + h - 1)], k)
    def hl(s, x0, x1, y, k):
        x0, x1 = int(round(x0)), int(round(x1))
        if x1 >= x0: s.set(k); s.c.rectangle(x0, y, x1 - x0 + 1, 1); s.c.fill()
    def seg(s, a, b, k): s.c.move_to(a[0] + .5, a[1] + .5); s.c.line_to(b[0] + .5, b[1] + .5); s.set(k); s.c.stroke()
    def clip(s, x0, y0, x1, y1): s.c.save(); s.c.rectangle(x0, y0, x1 - x0, y1 - y0); s.c.clip(); return (x0, y0, x1, y1)
    def unclip(s): s.c.restore()
    def capsule(s, x, y, w, h, lit, clip=None):
        # rounded box, one big round porthole (5x5 when it fits, else 4x4), stamped after the cairo pass
        a, b, c, d = x, y, x + w - 1, y + h - 1
        pts = [(a + 1, b), (c - 1, b), (c, b + 1), (c, d - 1), (c - 1, d), (a + 1, d), (a, d - 1), (a, b + 1)]
        s.c.move_to(pts[0][0] + .5, pts[0][1] + .5)
        for px, py in pts[1:]: s.c.line_to(px + .5, py + .5)
        s.c.close_path(); s.set('bg'); s.c.fill_preserve(); s.set('cap'); s.c.stroke()
        n = 5 if min(w, h) >= 8 else 4
        s.stamps.append((x + (w - n) // 2, y + (h - n) // 2, n, lit, clip))
    def pixels(s):
        s.s.flush()
        a = np.frombuffer(bytes(s.s.get_data()), np.uint8).reshape(H, s.s.get_stride() // 4, 4)[:, :W, [2, 1, 0]].copy()
        R5 = (".###.", "#...#", "#...#", "#...#", ".###."); R4 = (".##.", "#..#", "#..#", ".##.")
        for x, y, n, lit, clip in s.stamps:
            for j, row in enumerate(R5 if n == 5 else R4):
                for i, ch in enumerate(row):
                    X, Y = x + i, y + j
                    if not (0 <= X < W and 0 <= Y < H): continue
                    if clip and not (clip[0] <= X < clip[2] and clip[1] <= Y < clip[3]): continue
                    if ch == '#': a[Y, X] = MB['cap2']
                    elif lit: a[Y, X] = MB['lit']
        return a

def trap(p, x0, x1, top, bot, k, ribs=True):
    # k > 0: walls lean out going up (narrow at the bottom by k a side); k < 0: lean in (narrow at the top)
    tl, tr = x0 + max(0, -k), x1 - max(0, -k); bl, br = x0 + max(0, k), x1 - max(0, k)
    p.poly([(tl, top), (tr, top), (br, bot), (bl, bot)], 'c2')
    if ribs:
        for y in range(top + 3, bot - 1, 3):
            t = (y - top) / float(bot - top); xl = tl + (bl - tl) * t; xr = tr + (br - tr) * t
            p.hl(xl + 2, xr - 2, y, 'c3')

def person(p, x, y, ang, step, body):                          # feet at (x, y), 7 px tall, turned by ang
    def r(u, v): return (int(round(x + u * math.cos(ang) - v * math.sin(ang))), int(round(y + u * math.sin(ang) + v * math.cos(ang))))
    leg = 1 if step % 2 else -1
    p.seg(r(0, -2), r(leg, 0), SKIN); p.seg(r(0, -2), r(-leg, 0), SKIN); p.seg(r(0, -2), r(0, -4), body)
    p.seg(r(-1, -3), r(1, -3), body)
    hx, hy = r(0, -6); p.set(SKIN); p.c.rectangle(hx, hy, 1, 2) if abs(math.cos(ang)) > .5 else p.c.rectangle(hx, hy, 2, 1); p.c.fill()

def frame(variant, f, level):
    p = B(); e = level / 6.0; step = f // 4
    p.rect(4, GROUND + 1, 168, 7, 'c2'); p.hl(5, 170, GROUND + 3, 'c3')            # the podium

    # ---- Kyoto International Conference Center (left): two stacked-trapezoid halls, ribbed
    flip_who = FLIP_ORDER[(f // 24) % 4]; q = (f % 24) / 24.0
    parts = [(8, 46, 44, GROUND, 6), (44, 92, 42, GROUND, 8), (46, 90, 24, 42, -10)]   # A low, B low, B high
    def kk(i, k0): return k0 * math.cos(2 * math.pi * q) if i == flip_who else k0
    trap(p, 8, 46, 32, 44, -8)                                 # hall A, upper part leaning in
    p.rect(15, 30, 24, 2, 'c1')                                # its cornice
    for i, (x0, x1, top, bot, k0) in enumerate(parts):
        trap(p, x0, x1, top, bot, kk(i, k0))
    p.rect(54, 22, 28, 2, 'c1')                                # hall B's cornice

    # ---- the bridge slab from hall B to the lower core, its endless stair, the one hanging under it
    p.rect(40, 13, 64, 4, 'c1')
    cl = p.clip(44, 17, 92, 22)
    sh = (f * 42) // LOOP
    for k in range(-9, 9):
        x = 44 + k * 6 + sh; depth = 1 + ((k + 2) % 7) * 4 // 6
        p.rect(x, 16, 7, depth + 1, 'c2')
    p.unclip()
    k = math.floor((49 - 44 - sh) / 6); depth = 1 + ((k + 2) % 7) * 4 // 6
    person(p, 49, 17 + depth, math.pi, step, BODY[0])

    # ---- Nakagin Capsule Tower (centre): lower core x 104-111, taller core x 122-129, capsules between and beside
    lit_row = lambda y: (GROUND - 1 - y) // 9 < level
    flick = lambda y, side: (((f // 6) + (y // 9) * 3 + side) % 8) == 0
    sh9 = (f * 18) // LOOP                                     # two slots of 9 a loop
    cl = p.clip(92, 17, 104, GROUND + 1)                       # beside the lower core: rising forever
    for r in range(8):
        y = 17 + ((r * 9 - sh9) % 72) - 4
        p.capsule(94 - (r % 2), y, 10, 8, lit_row(y) or flick(y, 0), cl)
    p.unclip()
    cl = p.clip(130, 7, 142, GROUND + 1)                       # beside the taller core: sinking forever
    for r in range(8):
        y = 7 + ((r * 9 + sh9) % 72) - 5
        p.capsule(130 + (r % 2), y, 10, 8, lit_row(y) or flick(y, 1), cl)
    p.unclip()
    p.rect(104, 12, 8, GROUND - 11, 'c3'); p.rect(102, 8, 12, 4, 'c1')               # lower core + machine room
    p.rect(122, 6, 8, GROUND - 5, 'c3'); p.rect(120, 2, 12, 4, 'c1')                 # taller core + machine room
    for i, y in enumerate((13, 22, 31, 40, 49)):               # the gap between the cores, capsules both ways
        if i % 2: p.capsule(113, y, 8, 9, lit_row(y) or flick(y, 2))
        else: p.capsule(112, y, 10, 8, lit_row(y) or flick(y, 2))
    for y in (16, 34, 52): p.hl(105, 110, y, 'c2'); p.hl(123, 128, y + 4, 'c2')    # floor marks on the cores
    turn = (f // 24) % 4                                       # the turning capsule on the lower core's roof
    if turn % 2 == 0: p.capsule(104, 0, 6, 8, e > .25)
    else: p.capsule(102, 2, 8, 6, e > .25)
    p.seg((125, 0), (125, 1), 'c3')                            # the beacon on the taller core
    if (f // 8) % 2 == 0: p.set('red'); p.c.rectangle(125, 0, 1, 1); p.c.fill()
    p.clip(122, 6, 130, GROUND + 1)                            # someone walking up the taller core forever
    ty = GROUND - ((f * 52) // LOOP)
    for o in (-52, 0, 52): person(p, 125, ty + o, 0, step, BODY[2])
    p.unclip()

    # ---- right: a low ribbed block with the endless roof stair, the A-frame
    trap(p, 142, 156, 48, GROUND, 2)
    p.clip(143, 37, 156, 48)
    s = f // 4
    for j in range(-4, 14):
        p.rect(143 + j * 4 - s, 46 - j * 2 + s // 2, 5, 3, 'c1')
    p.unclip()
    jj = (6 + s) // 4
    person(p, 149, 46 - jj * 2 + s // 2, 0, step, BODY[1])
    p.poly([(161, 26), (170, GROUND), (152, GROUND)], 'c2')    # the A-frame
    for y in (42, 50):
        t = (y - 26) / 32.0; p.hl(161 - 9 * t + 2, 161 + 9 * t - 2, y, 'c3')
    t = .45 + .35 * math.sin(2 * math.pi * f / LOOP)          # its walker, square to the left slope
    ax, ay = 152 + 9 * t, GROUND - 32 * t
    person(p, ax - 1, ay, math.atan2(-32, 9) + math.pi / 2, step, BODY[3])

    # ---- people on the ground and on the Kyoto cornice
    qq = f % 24
    hop = int(round(3 * math.sin(math.pi * (qq - 9) / 6))) if 9 <= qq < 15 else 0
    person(p, 12 + 74 * (.5 - .5 * math.cos(2 * math.pi * f / LOOP)), GROUND - hop, 0, step, BODY[4])
    sw = .35 * math.sin(2 * math.pi * 2 * f / LOOP)
    person(p, 37, 32, math.pi + sw, step, BODY[5])            # hanging from hall A's cornice
    return p.pixels()
