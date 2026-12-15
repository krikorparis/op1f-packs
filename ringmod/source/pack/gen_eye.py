# gen_eye.py: the page's centre picture, an eye alone on black that blinks and breathes, and the lightning that grows
# out of it. v0.8 (Krikor, 2026-12-14): the pupil a cat's: a dark lens with pointed ends and a violet rim, a thin slit
# at the LFO's bottom, wide and round-bellied at its top. v0.7 (Krikor, 2026-12-14): the lids blink at the carrier's rate, the slit breathes with the LFO, the red
# centre disc's size is AMOUNT, the eye a little bigger. v0.6 (Krikor's mock-ups ui_refs/v06_eye_ref.jpg and v06_lightning_ref.jpg; their idea and colours, not their
# defects): red, purple and dark blue only. Vector art (cairo) at the screen's own resolution with soft (anti-aliased)
# edges: one thick smooth red lid line, a flat dark blue-grey inside, an iris of a thin violet ring, a plum band, a red
# centre disc and a thin violet slit. No rays, crease, curled tails or embers any more (Krikor, 2026-12-14): the
# lightning (gen_bolt.py) does their work.
#
# What it makes, for gen_page.py to write into ringmod_page.h:
#   shapes   cover masks (0..255), cropped and stored as runs a row: the lids (6 stages). The frame function lays each
#            over the screen with op1f_paint_mask, in the colour it picks.
#   spans    for each stage and row, where the eye's inside is: painted flat with op1f_paint_box, and the iris is cut
#            to it.
#   iris     one picture in RGB565 (the ring and the band), already mixed over the inside's colour, so that its soft
#            edge stays soft when painted with op1f_paint_block. v0.7: the disc and the slit are masks over it (shapes
#            DISC and SLIT), cut to the inside like the iris.
# `python3 gen_eye.py` writes eye_preview.png (moments composed as the frame function composes them).
import math
import cairocffi as cairo

W, H = 206, 80                   # the eye's box on the screen (screen pixels), its top-left at RME_X, RME_Y
BOX_X, BOX_Y = 240 - W // 2, 71  # where the box sits on the 480 x 224 screen: the eye's middle at (240, 111)

# The palette: v0.6's colours, sampled from v06_eye_ref.jpg (JPEG noise ignored), and the few the page needs besides.
PAL = [None,
       (0xd4, 0x00, 0x0c),       # 1 lid red: the lid line
       (0x17, 0x14, 0x1b),       # 2 dark blue-grey: the eye's inside
       (0xcb, 0x45, 0xff),       # 3 bright violet: the iris's outer ring (and AMOUNT)
       (0x65, 0x00, 0x4e),       # 4 plum: the iris's band
       (0xff, 0x13, 0x13),       # 5 red: the centre disc (and RATE, and the lightning's core, and DRIVE)
       (0xad, 0x28, 0xdb),       # 6 violet: the slit (and FREQ, and the input icon)
       (0xf2, 0xe6, 0xff),       # 7 near white, violet tint: AMOUNT at its brightest swing
       (0xc0, 0x14, 0x18),       # 8 dim red: RATE with the pupil at the left (still readable)
       (0xff, 0xff, 0xff),       # 9 white: the lightning's halo
       (0x4a, 0x00, 0x05),       # 10 dark red: the MIX bar, eye shut
       (0x8a, 0x00, 0x08),       # 11 middle red: the MIX bar, eye half open
       (0x07, 0x04, 0x0c),       # 12 near black: the cat's pupil (v0.8), inside its violet rim (SLIT)
       (0x7a, 0x00, 0x0e)]       # 13 blood: the inside at the top of FREQ (v0.9)
LID, INSIDE, RING, BAND, DISC, SLIT, PUPIL, BLOOD = 1, 2, 3, 4, 5, 6, 12, 13

# ---------------------------------------------------------------- geometry (screen pixels in the box)
ECX, ECY = W / 2.0, 40.0         # the eye's middle
EA = 93.0                        # half its width, corner to corner (the line's middle)
EUP, ELOW = 32.5, 32.5           # how far the lids part, wide open (the line's middle): as tall above as below
STAGES = 8                       # 0 shut (a line) .. 7 wide open (v0.7: 8, for smoother blinks)
LINE = 4.6                       # the lid's line: thick, one width all round

def bez(p0, p1, p2, p3, t):
    u = 1 - t
    return (u ** 3 * p0[0] + 3 * u * u * t * p1[0] + 3 * u * t * t * p2[0] + t ** 3 * p3[0],
            u ** 3 * p0[1] + 3 * u * u * t * p1[1] + 3 * u * t * t * p2[1] + t ** 3 * p3[1])

def lid_curve(stage, upper):
    o = stage / (STAGES - 1)
    h = (EUP if upper else ELOW) * o * (-1 if upper else 1)
    return ((ECX - EA, ECY), (ECX - EA * 0.45, ECY + h * 1.3), (ECX + EA * 0.45, ECY + h * 1.3), (ECX + EA, ECY))

def surface():
    s = cairo.ImageSurface(cairo.FORMAT_A8, W, H)
    c = cairo.Context(s)
    c.set_line_cap(cairo.LINE_CAP_ROUND); c.set_line_join(cairo.LINE_JOIN_MITER); c.set_miter_limit(6.0)
    return s, c

def cover(s, w=W, h=H):
    s.flush()
    stride = s.get_stride(); data = bytes(s.get_data())
    return [[data[y * stride + x] for x in range(w)] for y in range(h)]

def eye_path(c, stage):
    up = lid_curve(stage, True); low = lid_curve(stage, False)
    c.move_to(*up[0]); c.curve_to(*up[1], *up[2], *up[3])
    c.curve_to(*low[2], *low[1], *low[0]); c.close_path()

def lid(stage):
    s, c = surface()
    c.set_line_width(LINE)
    if stage == 0:
        c.move_to(ECX - EA, ECY); c.line_to(ECX + EA, ECY); c.stroke()
    else:
        eye_path(c, stage); c.stroke()
    return cover(s)

def inside_spans(stage):
    # where the inside is, row by row: pixels whose middles lie inside the lids' path (no soft edge: the lid's line
    # lies over the boundary)
    spans = [(0, 0)] * H
    if stage == 0: return spans
    s = cairo.ImageSurface(cairo.FORMAT_A8, W, H); c = cairo.Context(s)
    c.set_antialias(cairo.ANTIALIAS_NONE)
    eye_path(c, stage); c.fill()
    g = cover(s)
    for y in range(H):
        xs = [x for x in range(W) if g[y][x]]
        if xs: spans[y] = (min(xs), max(xs) + 1)
    return spans

# ---------------------------------------------------------------- the iris: ring and band (a picture), disc and slit (masks)
IRX, IRY = 29.0, 28.0            # the outer ring's radii (the lids cut it a little when wide open, as in the mock-up)
IW, IH = 62, 60                  # its picture
DISCS = 9                        # the red centre disc's sizes: AMOUNT 0 (a dot) .. 100 (fills the ring)
# v0.8: the pupil, a cat's. Its half widths at the middle, the LFO at its bottom .. its top: a thin slit to a wide lens.
SLITW = (0.7, 1.2, 1.9, 2.8, 3.9, 5.2, 6.7, 8.4)
SLIT_H = IRY - 3.5               # its half height: pointed ends just inside the ring
RIM = 1.3                        # the violet rim round the dark pupil, in pixels
LOOK = 0                         # v0.7: the iris stays in the middle

def rgb565(c): return ((c[0] >> 3) << 11) | ((c[1] >> 2) << 5) | (c[2] >> 3)

def iris():
    s = cairo.ImageSurface(cairo.FORMAT_RGB24, IW, IH); c = cairo.Context(s)
    def col(k): c.set_source_rgb(*(v / 255 for v in PAL[k]))
    col(INSIDE); c.paint()
    c.save(); c.translate(IW / 2, IH / 2); c.scale(IRX - 0.9, IRY - 0.9); c.arc(0, 0, 1, 0, 2 * math.pi); c.restore()
    col(BAND); c.fill_preserve(); col(RING); c.set_line_width(1.8); c.stroke()
    s.flush()
    stride = s.get_stride(); d = bytes(s.get_data())
    px = []
    for y in range(IH):
        for x in range(IW):
            b, g, r = d[y * stride + 4 * x], d[y * stride + 4 * x + 1], d[y * stride + 4 * x + 2]
            px.append(rgb565((r, g, b)))
    return px

def iris_mask(rx, ry):
    """An ellipse centred in the iris picture, as a cover mask the size of the eye's box (iris at its top-left)."""
    s = cairo.ImageSurface(cairo.FORMAT_A8, W, H); c = cairo.Context(s)
    c.save(); c.translate(IW / 2, IH / 2); c.scale(rx, ry); c.arc(0, 0, 1, 0, 2 * math.pi); c.restore(); c.fill()
    return cover(s)

def disc(i):
    a = i / (DISCS - 1)
    return iris_mask(2.0 + (IRX - 3.4 - 2.0) * a, 3.0 + (IRY - 3.4 - 3.0) * a)

def lens_mask(hw, hh):
    """A cat's pupil: two arcs meeting in points at the top and the bottom (a vesica), centred in the iris picture,
    `hw` half wide at its middle and `hh` half tall, as a cover mask the size of the eye's box."""
    s = cairo.ImageSurface(cairo.FORMAT_A8, W, H); c = cairo.Context(s)
    r = (hh * hh + hw * hw) / (2 * hw)
    t = math.asin(min(1.0, hh / r))
    c.translate(IW / 2, IH / 2)
    c.arc(hw - r, 0, r, -t, t)                   # the right side, from the top point down to the bottom one
    c.arc(r - hw, 0, r, math.pi - t, math.pi + t)   # the left side, back up
    c.close_path(); c.fill()
    return cover(s)

def slit(i):                                     # the dark pupil
    return lens_mask(SLITW[i], SLIT_H)

def rim(i):                                      # the violet under it, a little larger all round
    return lens_mask(SLITW[i] + RIM, SLIT_H + RIM * 1.4)

# ---------------------------------------------------------------- everything, in order
LIDS = [lid(s) for s in range(STAGES)]
SPANS = [inside_spans(s) for s in range(STAGES)]
IRIS = iris()
DISC_MASKS = [disc(i) for i in range(DISCS)]
SLIT_MASKS = [slit(i) for i in range(len(SLITW))]
RIM_MASKS = [rim(i) for i in range(len(SLITW))]
def ring_masks():
    # v0.9: the iris as two masks, for the dimmed page while switched off (the picture is pre-mixed and cannot be dimmed)
    sb = cairo.ImageSurface(cairo.FORMAT_A8, W, H); c = cairo.Context(sb)
    c.save(); c.translate(IW / 2, IH / 2); c.scale(IRX - 0.9, IRY - 0.9); c.arc(0, 0, 1, 0, 2 * math.pi); c.restore(); c.fill()
    sr = cairo.ImageSurface(cairo.FORMAT_A8, W, H); c = cairo.Context(sr)
    c.save(); c.translate(IW / 2, IH / 2); c.scale(IRX - 0.9, IRY - 0.9); c.arc(0, 0, 1, 0, 2 * math.pi); c.restore()
    c.set_line_width(1.8); c.stroke()
    return [cover(sb), cover(sr)]
SHAPES = LIDS + DISC_MASKS + SLIT_MASKS + RIM_MASKS + ring_masks()
SHAPE_NAMES = dict(LID=0, DISC=STAGES, SLIT=STAGES + DISCS, RIM=STAGES + DISCS + len(SLITW),
                   BAND=STAGES + DISCS + 2 * len(SLITW), RING=STAGES + DISCS + 2 * len(SLITW) + 1,
                   COUNT=STAGES + DISCS + 2 * len(SLITW) + 2)

def shape(g):
    """A cover mask cropped and stored as runs: (x, y, h, bytes). Each row: the count of runs, then for each its x
    (from the crop's left), its length and its cover. Runs of zeros of 3 or more split a row."""
    hh, ww = len(g), len(g[0])
    rows = [y for y in range(hh) if any(g[y])]
    if not rows: return (0, 0, 0, [])
    y0, y1 = rows[0], rows[-1] + 1
    x0 = min(x for y in range(y0, y1) for x in range(ww) if g[y][x])
    out = []
    for y in range(y0, y1):
        row = g[y][x0:]
        runs, x = [], 0
        while x < len(row):
            if not row[x]: x += 1; continue
            start = x; end = x; zeros = 0
            while x < len(row):
                if row[x]: end = x + 1; zeros = 0
                else:
                    zeros += 1
                    if zeros >= 3: break
                x += 1
            runs.append((start, row[start:end]))
        out.append(len(runs))
        for (sx, data) in runs:
            assert sx < 256 and len(data) < 256
            out += [sx, len(data)] + list(data)
    return (x0, y0, y1 - y0, out)

# ---------------------------------------------------------------- composing, as the frame function does (the preview)
def lay(px, g, col, ox=0, oy=0, w=None, h=None):
    """Lays a cover mask in colour `col` as op1f_paint_mask does (the test's stand-in: cover + cover >> 7 of 256)."""
    for y in range(len(g)):
        for x in range(len(g[0])):
            cv = g[y][x]
            if not cv: continue
            X, Y = x + ox, y + oy
            if not (0 <= X < (w or W) and 0 <= Y < (h or H)): continue
            p = px[X, Y]; wgt = cv + (cv >> 7)
            px[X, Y] = tuple(p[j] + (((col[j] - p[j]) * wgt) >> 8) for j in range(3))

def compose(stage, disc_i, slit_i, im=None, ox=0, oy=0):
    """Paints into `im` (a new box-sized picture if None) at (ox, oy), as the frame function does."""
    from PIL import Image
    if im is None: im = Image.new('RGB', (W, H))
    px = im.load()
    q = lambda c: (((rgb565(c) >> 11) << 3), (((rgb565(c) >> 5) & 63) << 2), ((rgb565(c) & 31) << 3))
    ix = int(ECX - IW // 2); iy = int(ECY - IH // 2)
    def clip(g):   # the mask moved to the iris's place and cut to the inside
        out = [[0] * W for _ in range(H)]
        for y in range(H):
            Y = y + iy
            if not 0 <= Y < H: continue
            a, b = SPANS[stage][Y]
            for x in range(W):
                X = x + ix
                if a <= X < b and g[y][x]: out[Y][X] = g[y][x]
        return out
    for y in range(H):
        a, b = SPANS[stage][y]
        for x in range(a, b): px[x + ox, y + oy] = q(PAL[INSIDE])
        if a < b and iy <= y < iy + IH:
            for x in range(max(a, ix), min(b, ix + IW)):
                v = IRIS[(y - iy) * IW + (x - ix)]
                px[x + ox, y + oy] = ((v >> 11) << 3, ((v >> 5) & 63) << 2, (v & 31) << 3)
    lay(px, clip(DISC_MASKS[disc_i]), q(PAL[DISC]), ox, oy, im.size[0], im.size[1])
    lay(px, clip(RIM_MASKS[slit_i]), q(PAL[SLIT]), ox, oy, im.size[0], im.size[1])
    lay(px, clip(SLIT_MASKS[slit_i]), q(PAL[PUPIL]), ox, oy, im.size[0], im.size[1])
    lay(px, LIDS[stage], q(PAL[LID]), ox, oy, im.size[0], im.size[1])
    return im

if __name__ == '__main__':
    from PIL import Image
    moments = [compose(0, 4, 3), compose(3, 0, 0), compose(5, 4, 3), compose(7, 8, 7), compose(7, 2, 1)]
    sheet = Image.new('RGB', (W, H * len(moments)))
    for i, m in enumerate(moments): sheet.paste(m, (0, H * i))
    sheet.save('eye_preview.png')
    print('eye_preview.png')
