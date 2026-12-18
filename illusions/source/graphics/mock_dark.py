# Two directions for the free space, on the new layout (mock_layout.py), 96-frame loops, notes at frames 8 and 52:
#   A "dark magic": a hooded magician with a crystal ball in the middle gap (the ball glows and flares on notes, smoke
#     curls up), candles in the left gap, a tarot card turning in the right gap, a low fog drifting along the bottom.
#   B "metabolist Escher": controls spread to the sides; in the middle a pixel-art building after the Kyoto
#     International Conference Center (slanted trapezoid frames) and the Nakagin Capsule Tower (a core with capsules,
#     round windows), with Escher twists: a stair under a slab walked upside down, a capsule plugged in sideways, an
#     endless stair a figure climbs. Windows flicker; notes light the capsules.
# Both: 1 px art, no anti-aliasing, flat colours; overlap with the page's own pixels checked (must be 0).
import math, sys
import numpy as np
import cairocffi as cairo
from PIL import Image
import mock_layout as ML

W, H, LOOP = 480, 224, 96
NOTES = (8, 52); SOUND = [(8, 40), (52, 86)]
def note_level(f): return max([math.exp(-(f - n) / 6.0) for n in NOTES if f >= n] or [0.0])
def sounding(f): return any(a <= f < b for a, b in SOUND)

class Pix:                                                    # a transparent 1-px drawing layer with cairo, no AA
    def __init__(self):
        self.s = cairo.ImageSurface(cairo.FORMAT_ARGB32, W, H); self.c = cairo.Context(self.s); self.c.set_antialias(cairo.ANTIALIAS_NONE)
    def col(self, rgb, a=1.0): self.c.set_source_rgba(rgb[0] / 255, rgb[1] / 255, rgb[2] / 255, a)
    def rect(self, x, y, w, h, rgb): self.col(rgb); self.c.rectangle(int(round(x)), int(round(y)), int(round(w)), int(round(h))); self.c.fill()
    def px(self, x, y, rgb): self.rect(x, y, 1, 1, rgb)
    def poly(self, pts, rgb):
        self.col(rgb); self.c.move_to(*pts[0])
        for p in pts[1:]: self.c.line_to(*p)
        self.c.close_path(); self.c.fill()
    def line(self, p, q, rgb, w=1): self.col(rgb); self.c.set_line_width(w); self.c.move_to(*p); self.c.line_to(*q); self.c.stroke()
    def disc(self, x, y, r, rgb): self.col(rgb); self.c.arc(x, y, r, 0, 2 * math.pi); self.c.fill()
    def rgba(self):
        self.s.flush()
        a = np.frombuffer(bytes(self.s.get_data()), np.uint8).reshape(H, self.s.get_stride() // 4, 4)[:, :W]
        out = np.zeros((H, W, 4), np.uint8); out[..., :3] = a[..., [2, 1, 0]]; out[..., 3] = a[..., 3]
        return out

# ---------------------------------------------------------------- A: dark magic
DM = dict(void=(18, 10, 28), cloak=(48, 26, 70), cloak2=(72, 40, 104), cloak3=(104, 60, 140), skin=(120, 100, 110),
          ball=(80, 140, 200), ball2=(150, 210, 245), glow=(200, 120, 255), glow2=(250, 220, 255), wood=(70, 44, 30),
          wax=(225, 215, 190), flame=(255, 200, 80), flame2=(255, 120, 40), fog=(70, 60, 90), fog2=(100, 90, 120),
          card=(220, 210, 180), card2=(120, 40, 60), gold=(220, 180, 80), eye=(255, 80, 80))

def dark_magic(f):
    p = Pix(); e = note_level(f); ph = (f % LOOP) / LOOP
    # magician, middle gap (x ~198-262, y ~156-210)
    mx, my = 230, 210                                          # foot of the robe
    sway = round(math.sin(2 * math.pi * ph) * 1)
    robe = [(mx - 4, my - 46), (mx + 4, my - 46), (mx + 8, my - 40), (mx + 10, my - 30), (mx + 14, my - 16), (mx + 17 + sway, my),
            (mx - 17 + sway, my), (mx - 14, my - 16), (mx - 10, my - 30), (mx - 8, my - 40)]
    p.poly(robe, DM['cloak'])
    p.poly([(mx + 4, my - 46), (mx + 8, my - 40), (mx + 10, my - 30), (mx + 14, my - 16), (mx + 17 + sway, my), (mx + 8, my), (mx + 6, my - 30)], DM['cloak2'])
    p.poly([(mx - 1, my - 52), (mx + 6, my - 47), (mx + 7, my - 40), (mx - 7, my - 40), (mx - 6, my - 47)], DM['cloak'])   # hood
    p.poly([(mx - 1, my - 52), (mx + 3, my - 56), (mx + 2, my - 50)], DM['cloak'])                                        # its tip
    p.poly([(mx - 4, my - 46), (mx + 4, my - 46), (mx + 4, my - 40), (mx - 4, my - 40)], DM['void'])                       # face: void
    blink = (f % 48) in (20, 21)
    if not blink:
        eye = DM['eye'] if e < .3 else DM['glow2']
        p.px(mx - 2, my - 43, eye); p.px(mx + 1, my - 43, eye)
    p.line((mx - 9, my - 30), (mx - 5, my - 24), DM['cloak3'], 2); p.line((mx + 9, my - 30), (mx + 5, my - 24), DM['cloak3'], 2)   # sleeves to the ball
    # the crystal ball on its stand, glowing; flares on notes
    bx, by, br = mx, my - 19, 5
    glow_r = br + 3 + 4 * e
    p.col(DM['glow'], .25 + .35 * e); p.c.arc(bx, by, glow_r, 0, 2 * math.pi); p.c.fill()
    p.disc(bx, by, br, DM['ball'])
    swirl = f * .25
    for k in range(3):
        a = swirl + k * 2.1; p.px(bx + math.cos(a) * 2.5, by + math.sin(a) * 2, DM['ball2'] if e < .3 else DM['glow2'])
    p.px(bx - 2, by - 3, (255, 255, 255))
    p.rect(bx - 3, by + br, 7, 2, DM['gold']); p.rect(bx - 5, by + br + 2, 11, 2, DM['wood'])
    p.px(mx - 5, my - 24, DM['skin']); p.px(mx + 5, my - 24, DM['skin'])                                                  # hands
    # smoke curling up from the ball after a note
    last = max([n for n in NOTES if n <= f] or [-999]); t = f - last
    if 0 <= t < 30:
        for k in range(5):
            yy = by - 6 - t * .8 - k * 2
            xx = bx + math.sin(t * .3 + k) * (2 + k * .6)
            if yy > 154: p.px(xx, yy, DM['fog2'] if k % 2 else DM['glow'])
    # candles, left gap (x ~92-150)
    for (cx, h) in [(104, 14), (116, 20), (128, 10)]:
        top = 208 - h
        p.rect(cx - 2, top, 5, h, DM['wax']); p.rect(cx - 2, top, 1, h, (190, 180, 160)); p.px(cx, top - 1, (40, 30, 30))
        fl = (f // 3 + cx) % 3
        p.rect(cx, top - 4 - (1 if fl == 1 else 0), 1, 3, DM['flame']); p.px(cx, top - 2, DM['flame2'])
        if fl == 2: p.px(cx + 1, top - 3, DM['flame'])
    p.rect(98, 208, 36, 2, DM['wood'])
    # a tarot card turning, right gap (x ~340-388)
    tx, ty, tw, th = 364, 186, 14, 22
    cs = math.cos(2 * math.pi * ph * 2)
    w_ = max(1, int(abs(cs) * tw))
    if cs > 0:
        p.rect(tx - w_ // 2, ty - th // 2, w_, th, DM['card']); p.rect(tx - w_ // 2, ty - th // 2, w_, 1, DM['gold'])
        if w_ > 6: p.disc(tx, ty - 2, 3, DM['card2']); p.rect(tx - 1, ty + 4, 3, 4, DM['card2'])                       # an eye-and-key sign
    else:
        p.rect(tx - w_ // 2, ty - th // 2, w_, th, DM['card2'])
        if w_ > 6:
            for k in range(-2, 3): p.px(tx + k * 2, ty, DM['gold']); p.px(tx, ty + k * 2, DM['gold'])
    p.rect(tx - 10, ty + th // 2 + 4, 21, 1, DM['cloak2'])                                                               # its shadow
    # low fog drifting along the bottom (between the names and the help band)
    for k in range(9):                                          # wisps: ragged runs of pixels drifting right
        fx = ((k * 61 + f * 1.5) % 520) - 20; fy = 199 + (k % 3) * 4
        L = 22 + (k % 4) * 6
        for i in range(L):
            if (i * 7 + k * 3) % 5 == 0: continue
            dy = int(1.5 * math.sin((fx + i) * .25 + k))
            p.px(fx + i, fy + dy, DM['fog'] if (i + k) % 3 else DM['fog2'])
    return p.rgba()

# ---------------------------------------------------------------- B: metabolist Escher building
MB = dict(c1=(200, 196, 214), c2=(150, 146, 172), c3=(104, 100, 130), c4=(64, 60, 88), line=(30, 28, 44),
          cap=(232, 232, 238), cap2=(190, 190, 204), win=(40, 50, 80), lit=(255, 214, 130), lit2=(150, 220, 255),
          red=(200, 70, 70), fig=(230, 230, 240), sky=(40, 40, 70))

def metabolist(f):
    p = Pix(); e = note_level(f); ph = (f % LOOP) / LOOP
    GY = 210                                                     # ground
    # base platform
    p.rect(138, 202, 186, 8, MB['c3']); p.rect(138, 202, 186, 1, MB['c1']); p.rect(138, 209, 186, 1, MB['line'])
    # KICC-like tier: inverted trapezoids (wide on top) and A-frames along the base
    x = 144
    shapes = [('inv', 30), ('a', 18), ('inv', 30), ('gap', 34), ('inv', 30), ('a', 18), ('inv', 22)]
    for kind, w in shapes:
        if kind == 'inv':
            top, bot = 182, 202
            p.poly([(x, top), (x + w, top), (x + w - 6, bot), (x + 6, bot)], MB['c2'])
            p.poly([(x + w, top), (x + w - 6, bot), (x + w - 9, bot), (x + w - 3, top)], MB['c1'])              # lit slant
            for yy in range(top + 4, bot - 2, 4): p.rect(x + 6 + (yy - top) * .3, yy, w - 12 - (yy - top) * .6 + 6, 1, MB['c4'])   # window bands
            p.rect(x - 1, top - 2, w + 2, 2, MB['c1'])                                                           # the cornice
        elif kind == 'a':
            p.poly([(x + w / 2, 170), (x + w, 202), (x, 202)], MB['c3'])
            p.poly([(x + w / 2, 170), (x + w, 202), (x + w - 4, 202)], MB['c2'])
            for yy in (186, 194): p.rect(x + 6, yy, w - 12, 1, MB['line'])
        x += w
    # Nakagin-like tower in the gap: a core with capsules plugged on both sides
    cx = 252
    p.rect(cx - 4, 161, 9, 41, MB['c4']); p.rect(cx - 4, 161, 2, 41, MB['c3'])
    lit_rows = int(e * 6 + .5)
    rnd = np.random.RandomState(3)
    for r in range(6):
        y = 162 + r * 7 - (1 if r > 2 else 0)
        for side in (-1, 1):
            if r == 2 and side == 1: continue                                                                    # the sideways capsule goes here
            x0 = cx + (5 if side > 0 else -14) + (1 if (r + (side > 0)) % 2 else 0)
            p.rect(x0, y, 9, 6, MB['cap']); p.rect(x0, y + 5, 9, 1, MB['cap2']); p.rect(x0 + (8 if side > 0 else 0), y, 1, 6, MB['cap2'])
            on = (r >= 6 - lit_rows) or ((f // 6 + r * 3 + (side > 0)) % 11 == 0)
            p.disc(x0 + 4.5, y + 3, 2, MB['lit'] if on else MB['win'])
    # Escher twist 1: a capsule plugged in sideways (its round window facing up)
    p.rect(cx + 5, 174, 6, 9, MB['cap']); p.disc(cx + 8, 176, 1.6, MB['lit2'] if e > .2 else MB['win'])
    # Escher twist 2: a slab out from the tower over the left tier, a stair under it walked upside down
    p.rect(176, 166, 72, 4, MB['c1']); p.rect(176, 169, 72, 1, MB['line'])
    for k in range(6):                                                                                            # steps hanging under the slab
        p.rect(186 + k * 6, 170, 6, 2 + k, MB['c2']); p.rect(186 + k * 6, 171 + k, 6, 1, MB['c3'])
    wx = 186 + ((f * .5) % 34)                                                                                     # the walker, upside down
    wy = 171 + int((wx - 186) / 6) + 1
    p.rect(wx, wy + 1, 2, 4, MB['red']); p.rect(wx, wy + 5, 2, 2, MB['fig'])
    if (f // 4) % 2: p.px(wx - 1, wy, MB['fig'])
    else: p.px(wx + 2, wy, MB['fig'])
    # Escher twist 3: an endless stair on the right tier's roof (it slides down as the figure climbs)
    sx0, sy0 = 292, 180
    sh = (f % 10) / 10
    for k in range(-1, 5):
        X = sx0 + k * 5 - sh * 5; Y = sy0 - k * 2 + sh * 2
        if sx0 - 2 <= X <= sx0 + 22: p.rect(X, Y, 5, 2, MB['c1']); p.rect(X, Y + 2, 5, 1, MB['c3'])
    fy = sy0 - 2 * 2 - 6; p.rect(sx0 + 10, fy, 2, 4, MB['red']); p.rect(sx0 + 10, fy - 2, 2, 2, MB['fig'])
    # a beacon on the tower's top, blinking
    p.rect(cx, 158, 1, 3, MB['c3'])
    if (f // 8) % 2 == 0: p.px(cx, 157, MB['red'])
    return p.rgba()

def compose(page, lay):
    out = page.copy(); m = lay[..., 3] > 0
    a = lay[..., 3:4].astype(np.float32) / 255
    out[m] = (lay[..., :3] * a + out * (1 - a))[m].astype(np.uint8)
    return out

if __name__ == '__main__':
    pageA = ML.page('two')
    pageB = ML.page('two', cols=(36, 110, 370, 444))
    for name, page, fn in (('A_dark_magic', pageA, dark_magic), ('B_metabolist', pageB, metabolist)):
        used = page.max(-1) > 0
        frames, overlap = [], 0
        for f in range(LOOP):
            im = compose(page, fn(f))
            overlap += int(((im != page).any(-1) & used).sum())
            frames.append(Image.fromarray(im).resize((960, 448), Image.NEAREST))
        print(name, 'pixels drawn over the page:', overlap)
        frames[0].save(f'mock_{name}.png'); frames[12].save(f'mock_{name}_note.png')
        pf = [fr.convert('P', palette=Image.ADAPTIVE, colors=96) for fr in frames]
        pf[0].save(f'anim_{name}.gif', save_all=True, append_images=pf[1:], duration=60, loop=0)
