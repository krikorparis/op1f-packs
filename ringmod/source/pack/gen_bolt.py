# gen_bolt.py: the lightning that grows out of the eye (v0.6, after Krikor's ui_refs/v06_lightning_ref.jpg: the idea
# only, the mock-up's bolts were drawn roughly on purpose). Thin branching bolts that start at the lid line and spread
# to the rest of the screen, edges included, behind the values. Colour (Krikor, 2026-12-14): a red core (#ff1313, the
# centre disc's red) with a white halo.
#
# Each bolt is a trunk (a jagged random walk from a point of the lid line to a point past the screen's edge) and a few
# branches forking off it. The whole bolt is drawn at once with cairo (anti-aliased), as two cover masks: the halo (a
# soft white band) and the core (a thin red line). Then its pixels are shared out into chunks by how far along the
# bolt they lie (the nearest point of the path), so that the frame function can make a bolt grow by painting its
# chunks one more at a time; the chunks of a layer never overlap, so no pixel is painted twice.
#
# Under the value areas the covers are dimmed (DIM), so that the numerals stay easy to read; the values are painted
# after the bolts in any case. Nothing may come near the live input's icon (under the eye), so it stays readable.
#
# Fixed seeds: the same bolts every time the header is generated.
import math, random
import cairocffi as cairo
import numpy as np

SW, SH = 480, 224
EYE_CX, EYE_CY = 240.0, 111.0    # gen_eye.py's eye on the screen (its middle)
CHUNK = 12.0                     # screen pixels of path a chunk: a bolt grows by one chunk every few frames
CORE, HALO = 1.5, (6.4, 3.8)     # line widths: the red core; the white halo's two strokes (outer, inner)
HALO_ALPHA = (0.30, 0.38)        # their strengths: together about half cover next to the core, fading outwards
DIM = 0.5                        # cover kept under the value areas
# the value areas (labels, numerals, the bar), x0, y0, x1, y1, and the icon's (kept clear by KEEP_OFF px)
VALUES = [(18, 16, 136, 90), (18, 116, 136, 190), (344, 16, 462, 90), (344, 116, 462, 212)]   # v0.11: wider, for "25.0Hz"
ICON = (240 - 16, 174, 240 + 16, 206)
KEEP_OFF = 7

def eye_point(t, upper):
    """A point of the wide-open lid line, t 0 (left corner) .. 1 (right corner), on the screen."""
    import gen_eye as E
    p = E.lid_curve(E.STAGES - 1, upper)
    x, y = E.bez(*p, t)
    return (x + E.BOX_X, y + E.BOX_Y)

# The bolts: where each leaves the eye (lid, t) and roughly where it heads (a point past the edge). Spread all round,
# as in the mock-up; the order is the order in which a strike takes them (a strike with fewer bolts takes a spread).
PLAN = [
    ('up', 0.35, (170, -12)),    # up and to the left
    ('low', 0.75, (340, 236)),   # down and to the right, right of the icon
    ('right', 1.0, (492, 118)),  # out of the right corner
    ('up', 0.62, (300, -12)),    # up
    ('low', 0.20, (64, 236)),    # bottom left, over AMOUNT
    ('up', 0.86, (446, -12)),    # top right, over RATE
    ('left', 0.0, (-12, 112)),   # out of the left corner
    ('low', 0.42, (206, 236)),   # down, left of the icon
    ('up', 0.12, (-12, 18)),     # to the top-left corner, over FREQ
    ('low', 0.93, (492, 210)),   # to the bottom-right corner, behind the MIX bar
]

def walk(rng, x, y, aim, steps_max, jitter=0.42):
    """A jagged path from (x, y) heading for `aim` (a point) or along `aim` (an angle, for a branch)."""
    pts = [(x, y)]
    for _ in range(steps_max):
        if isinstance(aim, tuple): head = math.atan2(aim[1] - y, aim[0] - x)
        else: head = aim
        a = head + rng.gauss(0, jitter)
        step = rng.uniform(7.0, 14.0)
        x += step * math.cos(a); y += step * math.sin(a)
        pts.append((x, y))
        if x < -8 or x > SW + 8 or y < -8 or y > SH + 8: break
        if isinstance(aim, tuple) and math.hypot(aim[0] - x, aim[1] - y) < 6: break
    return pts

def near_icon(pts):
    x0, y0, x1, y1 = ICON
    for (x, y) in pts:
        if x0 - KEEP_OFF - 3 < x < x1 + KEEP_OFF + 3 and y0 - KEEP_OFF - 3 < y < y1 + KEEP_OFF + 3: return True
    return False

def bolt(k, where, t, aim):
    """The bolt's polylines, each a list of (x, y, along): the trunk first, then its branches."""
    for seed in range(1000):
        rng = random.Random(1000 * k + seed + 17)
        if where == 'up': x, y = eye_point(t, True)
        elif where == 'low': x, y = eye_point(t, False)
        elif where == 'right': x, y = eye_point(1.0, True)
        else: x, y = eye_point(0.0, True)
        trunk = walk(rng, x, y, aim, 60)
        if near_icon(trunk): continue
        lines = [trunk]
        # branches: 1 to 3 forks along the trunk, off to one side, shorter; one may fork again
        forks = sorted(rng.sample(range(3, max(4, len(trunk) - 3)), min(rng.randint(1, 3), max(1, len(trunk) - 6))))
        ok = True
        for f in forks:
            fx, fy = trunk[f]
            hx, hy = trunk[f + 1][0] - trunk[f - 1][0], trunk[f + 1][1] - trunk[f - 1][1]
            head = math.atan2(hy, hx) + rng.choice((-1, 1)) * rng.uniform(0.5, 0.95)
            br = walk(rng, fx, fy, head, rng.randint(3, 6), 0.4)
            if near_icon(br): ok = False; break
            lines.append((f, br))
            if rng.random() < 0.35 and len(br) > 4:
                g = rng.randint(2, len(br) - 2)
                h2 = math.atan2(br[g][1] - br[g - 1][1], br[g][0] - br[g - 1][0]) + rng.choice((-1, 1)) * rng.uniform(0.5, 0.9)
                br2 = walk(rng, br[g][0], br[g][1], h2, rng.randint(2, 4), 0.4)
                if near_icon(br2): ok = False; break
                lines.append(((f, g), br2))
        if ok: break
    else:
        raise SystemExit('gen_bolt: no path for bolt %d keeps off the icon' % k)
    # how far along the bolt each point lies, from where it leaves the eye (a branch: from its fork)
    def along(pts, start):
        out, d = [], start
        for i, p in enumerate(pts):
            if i: d += math.hypot(p[0] - pts[i - 1][0], p[1] - pts[i - 1][1])
            out.append((p[0], p[1], d))
        return out
    t_ = along(trunk, 0.0)
    res = [t_]
    branch_of = {}
    for (f, pts) in lines[1:]:
        if isinstance(f, tuple):
            parent = branch_of[f[0]]; start = parent[f[1]][2]
        else:
            start = t_[f][2]
        b = along(pts, start)
        if not isinstance(f, tuple): branch_of[f] = b
        res.append(b)
    return res

def render(polys, width, alpha):
    s = cairo.ImageSurface(cairo.FORMAT_A8, SW, SH); c = cairo.Context(s)
    c.set_line_cap(cairo.LINE_CAP_ROUND); c.set_line_join(cairo.LINE_JOIN_ROUND)
    c.set_line_width(width)
    for pl in polys:
        c.move_to(pl[0][0], pl[0][1])
        for p in pl[1:]: c.line_to(p[0], p[1])
    c.set_source_rgba(0, 0, 0, alpha); c.stroke()
    s.flush()
    a = np.frombuffer(bytes(s.get_data()), np.uint8).reshape(SH, s.get_stride())[:, :SW]
    return a.astype(np.float32) / 255.0

def dim_map():
    m = np.ones((SH, SW), np.float32)
    yy, xx = np.mgrid[0:SH, 0:SW]
    for (x0, y0, x1, y1) in VALUES:
        # 1 outside, DIM inside, a 6-pixel ramp between
        dx = np.maximum(np.maximum(x0 - xx, xx - x1), 0); dy = np.maximum(np.maximum(y0 - yy, yy - y1), 0)
        d = np.maximum(dx, dy).astype(np.float32)
        m = np.minimum(m, DIM + (1 - DIM) * np.clip(d / 6.0, 0, 1))
    return m

def make():
    """[(halo chunks, core chunks, orders)] a bolt; each chunk a full-screen cover mask (lists of rows)."""
    dm = dim_map()
    bolts = []
    for k, (where, t, aim) in enumerate(PLAN):
        polys = bolt(k, where, t, aim)
        core = render(polys, CORE, 1.0)
        halo = 1 - (1 - render(polys, HALO[0], HALO_ALPHA[0])) * (1 - render(polys, HALO[1], HALO_ALPHA[1]))
        core = np.clip(core * dm * 255 + 0.5, 0, 255).astype(np.uint8)
        halo = np.clip(halo * dm * 255 + 0.5, 0, 255).astype(np.uint8)
        # share the pixels out: each to the chunk of the nearest point of the path (sampled every half pixel)
        samp = []
        for pl in polys:
            for i in range(1, len(pl)):
                (x0, y0, d0), (x1, y1, d1) = pl[i - 1], pl[i]
                n = max(1, int(math.hypot(x1 - x0, y1 - y0) * 2))
                for j in range(n + 1):
                    u = j / n
                    samp.append((x0 + (x1 - x0) * u, y0 + (y1 - y0) * u, d0 + (d1 - d0) * u))
        samp = np.array(samp, np.float32)
        ys, xs = np.nonzero(halo | core)
        order = np.zeros(len(ys), np.int32)
        for i0 in range(0, len(ys), 2048):
            px = xs[i0:i0 + 2048, None] + 0.5; py = ys[i0:i0 + 2048, None] + 0.5
            d2 = (px - samp[None, :, 0]) ** 2 + (py - samp[None, :, 1]) ** 2
            order[i0:i0 + 2048] = (samp[np.argmin(d2, axis=1), 2] // CHUNK).astype(np.int32)
        n = int(order.max()) + 1 if len(order) else 0
        hs, cs, ords = [], [], []
        for c in range(n):
            sel = order == c
            if not sel.any(): continue
            hm = np.zeros((SH, SW), np.uint8); cm = np.zeros((SH, SW), np.uint8)
            hm[ys[sel], xs[sel]] = halo[ys[sel], xs[sel]]
            cm[ys[sel], xs[sel]] = core[ys[sel], xs[sel]]
            hs.append(hm); cs.append(cm); ords.append(c)
        bolts.append((hs, cs, ords))
    return bolts

if __name__ == '__main__':
    from PIL import Image
    bolts = make()
    im = np.zeros((SH, SW, 3), np.float32)
    for (hs, cs, ords) in bolts:
        for hm, cm in zip(hs, cs):
            a = hm[..., None] / 255.0; im = im + (255 - im) * a
            a = cm[..., None] / 255.0; im = im + (np.array([255, 19, 19]) - im) * a
    Image.fromarray(im.clip(0, 255).astype(np.uint8)).save('bolt_preview.png')
    print('bolts', len(bolts), 'chunks', [len(b[2]) for b in bolts])
