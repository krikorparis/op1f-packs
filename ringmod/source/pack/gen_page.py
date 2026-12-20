# Generates ringmod_page.h: the T3 page's pictures as cover masks (8 bits, 0 none .. 255 all) that the frame function
# lays over the canvas with op1f_paint_mask, in the colour it chooses. Nothing of the unit's own artwork is used: the
# numerals and labels are Roboto (SIL Open Font License); the centre picture, the eye, is drawn by gen_eye.py and
# the lightning by gen_bolt.py (v0.6).
#   python3 gen_page.py            -> ringmod_page.h
import math, io
import cairosvg
from PIL import Image, ImageFont, ImageDraw

W, H = 480, 224
ROBOTO = '/usr/share/fonts/truetype/google-fonts/ofl/roboto/Roboto[wdth,wght].ttf'

# ---------------------------------------------------------------- layout (exported to the header)
L = dict(
    LEFT_X=24, RIGHT_X=456,            # left column's left edge, right column's right edge
    TOP_LABEL_Y=22, TOP_VALUE_Y=44,    # top row: label, numerals' top
    LOW_LABEL_Y=140, LOW_VALUE_Y=162,  # bottom row; v0.15 (Krikor, as the Gristleizer v0.1.7): the top row's place mirrored (were 122 / 144)
    BAR_LINES=12, BAR_PITCH=5, BAR_W=2, NUM_DY=10, NUM_H=28,   # v0.15: MIX's bar horizontal, 12 upright lines in the value's rows (the numerals' top and height: '0')
    ICON_Y=177,                        # the SOURCE line under the eye (v0.15b: pictures, 20 % smaller), the input's icon's top (middle y 190)
    PHASE_X=96, PHASE_VALUE_Y=56,      # v0.11: PHASE RST beside the wave on the shift page (label, then its word)
)

import gen_eye as E

# ---------------------------------------------------------------- text
def font(size, weight, width=75):
    f = ImageFont.truetype(ROBOTO, size)
    f.set_variation_by_axes([weight, width])
    return f

BIG = font(40, 150)                    # the numerals: thin and condensed, as the unit's pages (v0.4: 54 -> 40 px)
SMALL = font(17, 420)                  # the labels: small capitals
DIGITS = '0123456789.k-%LOHIz/TdBFRENSYC+ADGx# '  # v0.9: LO / HI in the numerals' size (Krikor); v0.11: Hz, kHz, 1/16T, dB;
                                           # v0.13: FREE, NOTE (PHASE RST), +LO, SYNC (RANGE)
WORDS = ['FREQ', 'MIX', 'LFO RATE', 'AMOUNT', 'RANGE', 'DRIVE', 'WAVE', 'OFFSET', 'LO', 'HI', 'SINE', 'SQR',
         'OFF', 'HZ', 'KHZ', 'SHIFT', 'PHASE', 'FREE', 'NOTES',   # v0.11: PHASE RST's
         # v0.13 (Krikor 2026-12-20): PHASE RST on shift + blue, the grid's bars, the carrier's sync, the five sources
         'PHASE RST', 'MIDI', 'BAR', 'BARS',
         # v0.15b (Krikor 2026-12-20): the five sources' words are gone; the SOURCE line under the eye is drawn as
         # pictures (the input's icon, keys, the carrier's small wave, an arrow, a plus): see "the SOURCE line" below
         '+LO',   # v0.14: the range written small beside the carrier's wave
         'NOTE',  # v0.15: RANGE NOTE, written small beside the carrier's wave
         'LFO']   # v0.14c (Krikor): the blue knob's label, "RATE" left out

def glyph(ch, f):
    im = Image.new('L', (120, 120)); d = ImageDraw.Draw(im)
    d.text((20, 10), ch, font=f, fill=255)
    asc, _ = f.getmetrics()
    adv = round(f.getlength(ch))
    b = im.getbbox()
    if not b:
        return dict(dx=0, dy=0, w=0, h=0, adv=adv, data=b'')
    c = im.crop(b)
    return dict(dx=b[0] - 20, dy=b[1] - 10, w=c.width, h=c.height, adv=adv, data=c.tobytes())

def word(text, f):
    tw = round(f.getlength(text)) + 8
    im = Image.new('L', (tw + 10, 40)); d = ImageDraw.Draw(im)
    d.text((2, 4), text, font=f, fill=255)
    b = im.getbbox(); c = im.crop(b)
    return dict(dy=b[1] - 4, w=c.width, h=c.height, data=c.tobytes())


# ---------------------------------------------------------------- the live input's icons (v0.4)
# Drawn here in flat lines of one weight, as the stock pages draw: nothing is copied from the unit's own icons. Kinds
# follow OS 1.7.3's input word 0x11902e48 as the pack mictrig reads it: 0 mic (headset mic when byte 0x8490cc92 is not
# 0), 1 line in, 2 radio, 3 USB, 4 resampling; then one for a value not known, and one crossed for EXT while the input
# is not open.
ICON = 26                                      # v0.15b (Krikor): 20 % smaller (was 32), drawn on the same 32 grid
ICON_GRID = 32
ICONS = ['MIC', 'HEADSET', 'LINE', 'RADIO', 'USB', 'RESAMPLE', 'INPUT', 'CLOSED']

def icon(kind):
    S = 8                                      # drawn 8x larger, then reduced: smooth one-weight lines
    im = Image.new('L', (ICON_GRID * S, ICON_GRID * S)); d = ImageDraw.Draw(im)
    w = int(2.2 * S)                           # the line's weight, about two screen pixels
    def P(*pts): return [(x * S, y * S) for x, y in pts]
    def rect(x0, y0, x1, y1, r=0): d.rounded_rectangle(P((x0, y0), (x1, y1))[0] + P((x1, y1))[0], radius=r * S, outline=255, width=w)
    def ln(*pts): d.line(P(*pts), fill=255, width=w, joint='curve')
    def arc(x0, y0, x1, y1, a0, a1): d.arc(P((x0, y0))[0] + P((x1, y1))[0], a0, a1, fill=255, width=w)
    def dot(x, y, r): d.ellipse(P((x - r, y - r))[0] + P((x + r, y + r))[0], fill=255)
    if kind == 'MIC':
        rect(11, 2, 21, 19, 5)
        arc(7, 8, 25, 24, 0, 180)
        ln((16, 24), (16, 29)); ln((11, 29.5), (21, 29.5))
    elif kind == 'HEADSET':
        arc(4, 3, 28, 27, 180, 360)
        rect(3, 15, 9, 25, 2); rect(23, 15, 29, 25, 2)
        arc(6, 14, 22, 29, 30, 120)
        dot(9.5, 28, 1.6)
    elif kind == 'LINE':                       # a jack plug, standing: tip, rings, shaft, body, cable
        dot(16, 3.2, 2.2)
        ln((16, 3), (16, 13))
        ln((12.5, 7.5), (19.5, 7.5)); ln((12.5, 11.5), (19.5, 11.5))
        rect(11, 13, 21, 25, 2)
        ln((16, 25), (16, 30.5))
    elif kind == 'RADIO':
        rect(3, 12, 29, 28, 2)
        ln((8, 12), (22, 3)); dot(22, 3, 1.4)
        arc(17, 16, 26, 25, 0, 360)
        ln((7, 17), (13, 17)); ln((7, 21), (13, 21)); ln((7, 25), (13, 25))
    elif kind == 'USB':                        # a plug, standing: shell, contacts, cable
        rect(9, 3, 23, 14, 1)
        d.rectangle(P((12, 6))[0] + P((14.5, 8.5))[0], fill=255); d.rectangle(P((17.5, 6))[0] + P((20, 8.5))[0], fill=255)
        rect(7, 14, 25, 23, 2)
        ln((16, 23), (16, 30))
    elif kind == 'RESAMPLE':                   # a loop with an arrowhead: the output taken back in
        arc(4, 5, 28, 27, 210, 500)
        ln((5.2, 9.5), (6.3, 16.6)); ln((6.3, 16.6), (12.6, 13.3))
        dot(16, 16, 2.4)
    elif kind in ('INPUT', 'CLOSED'):          # a socket: a ring and its hole
        arc(5, 5, 27, 27, 0, 360)
        dot(16, 16, 4.2)
        if kind == 'CLOSED': ln((4, 28), (28, 4))
    im = im.resize((ICON, ICON), Image.LANCZOS)
    return im.tobytes()

# ---------------------------------------------------------------- the header
def carray(name, data):
    rows = [','.join(str(v) for v in data[i:i + 32]) for i in range(0, len(data), 32)]
    return 'static const unsigned char %s[%d] = {\n%s};' % (name, max(len(data), 1), ',\n'.join(rows) or '0')

out = ['// Generated by gen_page.py. Do not edit by hand. Cover masks for op1f_paint_mask (0 none .. 255 all).',
       '#ifndef RINGMOD_PAGE_H', '#define RINGMOD_PAGE_H', '',
       'struct RmGlyph { signed char dx, dy; unsigned char w, h, adv; const unsigned char* cover; };',
       'struct RmWord { signed char dy; unsigned char w, h; const unsigned char* cover; };',
       'struct RmPic { short x, y, w, h; const unsigned char* cover; };', '']
out.append('enum { ' + ', '.join('RMP_%s = %d' % (k, v) for k, v in L.items()) + ' };')
out.append('enum { RMP_BIG_HEIGHT = %d, RMP_SMALL_HEIGHT = %d };' % (BIG.getmetrics()[0], SMALL.getmetrics()[0]))

glyphs = []
for i, ch in enumerate(DIGITS):
    g = glyph(ch, BIG); glyphs.append((ch, g))
    out.append(carray('RMP_G%d' % i, g['data']))
out.append('static const char RMP_GLYPH_CHARS[] = "%s";' % DIGITS)
out.append('static const RmGlyph RMP_GLYPH[%d] = {' % len(DIGITS) + ', '.join(
    '{%d,%d,%d,%d,%d,RMP_G%d}' % (g['dx'], g['dy'], g['w'], g['h'], g['adv'], i) for i, (_, g) in enumerate(glyphs)) + '};')

words = []
for i, t in enumerate(WORDS):
    wd = word(t, SMALL); words.append((t, wd))
    out.append(carray('RMP_W%d' % i, wd['data']))
out.append('enum { ' + ', '.join('RMW_%s = %d' % (t.replace(' + ', ' plus ').replace('+', 'PLUS_').replace(' ', '_'), i) for i, t in enumerate(WORDS)) + ', RMW_COUNT = %d };' % len(WORDS))
out.append('static const RmWord RMP_WORD[%d] = {' % len(WORDS) + ', '.join(
    '{%d,%d,%d,RMP_W%d}' % (wd['dy'], wd['w'], wd['h'], i) for i, (_, wd) in enumerate(words)) + '};')

icon_bytes = 0
for i, k in enumerate(ICONS):
    data = icon(k); icon_bytes += len(data)
    out.append(carray('RMP_I%d' % i, data))
out.append('enum { ' + ', '.join('RMI_%s = %d' % (k, i) for i, k in enumerate(ICONS)) + ', RMI_COUNT = %d, RMP_ICON_SIZE = %d };' % (len(ICONS), ICON))
out.append('static const unsigned char* const RMP_ICON[%d] = {%s};' % (len(ICONS), ', '.join('RMP_I%d' % i for i in range(len(ICONS)))))

# ---------------------------------------------------------------- v0.9: the LFO's wave as a picture (Krikor), sine and
# square, drawn in one thin line like the numerals and as tall as them (the digits' top and height)
import cairocffi as cairo
WAVE_W, WAVE_LINE = 58, 2.2
G0 = glyph('0', BIG)
WAVE_H, WAVE_DY = G0['h'], G0['dy']
assert (L['NUM_DY'], L['NUM_H']) == (G0['dy'], G0['h']), 'v0.15: NUM_DY / NUM_H must be the numerals\' rows'
def wave_pic(kind):
    s_ = cairo.ImageSurface(cairo.FORMAT_A8, WAVE_W, WAVE_H); c = cairo.Context(s_)
    c.set_line_width(WAVE_LINE); c.set_line_cap(cairo.LINE_CAP_ROUND); c.set_line_join(cairo.LINE_JOIN_MITER)
    m = WAVE_LINE / 2 + 0.5; top, bot = m, WAVE_H - m; mid = WAVE_H / 2; x0, x1 = m, WAVE_W - m
    if kind == 'SINE':
        n = 80
        for i in range(n + 1):
            x = x0 + (x1 - x0) * i / n
            y = mid - (mid - m) * math.sin(2 * math.pi * i / n)
            (c.move_to if i == 0 else c.line_to)(x, y)
    else:
        q = (x1 - x0) / 4
        c.move_to(x0, mid); c.line_to(x0, top); c.line_to(x0 + 2 * q, top); c.line_to(x0 + 2 * q, bot)
        c.line_to(x1, bot); c.line_to(x1, mid)
    c.stroke(); s_.flush()
    st = s_.get_stride(); d = bytes(s_.get_data())
    return bytes(d[y * st + x] for y in range(WAVE_H) for x in range(WAVE_W))
# v0.13: the small waves beside the labels (LFO RATE, FREQ, PHASE RST): sine, triangle, square, one thin line
SW_W, SW_H, SW_LINE = 30, 13, 1.6
def small_wave(kind):
    s_ = cairo.ImageSurface(cairo.FORMAT_A8, SW_W, SW_H); c = cairo.Context(s_)
    c.set_line_width(SW_LINE); c.set_line_cap(cairo.LINE_CAP_ROUND); c.set_line_join(cairo.LINE_JOIN_MITER)
    m = SW_LINE / 2 + 0.5; top, bot = m, SW_H - m; mid = SW_H / 2; x0, x1 = m, SW_W - m
    if kind == 'SINE':
        for i in range(61):
            x = x0 + (x1 - x0) * i / 60; y = mid - (mid - m) * math.sin(2 * math.pi * i / 60)
            (c.move_to if i == 0 else c.line_to)(x, y)
    elif kind == 'TRI':
        q = (x1 - x0) / 4
        c.move_to(x0, mid); c.line_to(x0 + q, top); c.line_to(x0 + 3 * q, bot); c.line_to(x1, mid)
    else:
        q = (x1 - x0) / 4
        c.move_to(x0, mid); c.line_to(x0, top); c.line_to(x0 + 2 * q, top); c.line_to(x0 + 2 * q, bot)
        c.line_to(x1, bot); c.line_to(x1, mid)
    c.stroke(); s_.flush()
    st = s_.get_stride(); d = bytes(s_.get_data())
    return bytes(d[y * st + x] for y in range(SW_H) for x in range(SW_W))
for k in ('SINE', 'TRI', 'SQR'):
    out.append(carray('RMP_SW_' + k, small_wave(k)))
out.append('enum { RMP_SW_W = %d, RMP_SW_H = %d };' % (SW_W, SW_H))
icon_bytes += 3 * SW_W * SW_H
# v0.13: v0.9's big wave pictures (the shift page's WAVE) are gone: the small waves beside the labels show it
# v0.14c (Krikor 2026-12-20): beside the LFO's label, a quaver (croche: MIDI note) and a phase sign (phi), lit while
# PHASE RST is MIDI NOTE (shift + blue click), dim while FREE. One thin line like the small waves; drawn here.
SYM_H = 16
def sym(kind):
    w = 10 if kind == 'NOTE' else 13
    s_ = cairo.ImageSurface(cairo.FORMAT_A8, w, SYM_H); c = cairo.Context(s_)
    c.set_line_width(1.6); c.set_line_cap(cairo.LINE_CAP_ROUND)
    if kind == 'NOTE':                     # a filled head leaning, its stem up on the right, one flag
        c.save(); c.translate(3.6, 12.6); c.rotate(-0.45); c.scale(3.3, 2.4); c.arc(0, 0, 1, 0, 2 * math.pi); c.restore(); c.fill()
        c.move_to(6.4, 11.6); c.line_to(6.4, 1.2); c.stroke()
        c.move_to(6.4, 1.2); c.curve_to(7.2, 4.2, 9.6, 4.6, 8.8, 8.6); c.stroke()
    else:                                  # phi: a ring crossed by a stroke taller than it
        c.arc(6.5, 8.0, 4.6, 0, 2 * math.pi); c.stroke()
        c.move_to(6.5, 0.9); c.line_to(6.5, 15.1); c.stroke()
    s_.flush(); st = s_.get_stride(); d = bytes(s_.get_data())
    return w, bytes(d[y * st + x] for y in range(SYM_H) for x in range(w))
for k in ('NOTE', 'PHI'):
    w_, data = sym(k)
    out.append(carray('RMP_SYM_' + k, data))
    out.append('enum { RMP_SYM_%s_W = %d };' % (k, w_))
    icon_bytes += len(data)
out.append('enum { RMP_SYM_H = %d };' % SYM_H)

# v0.15b (Krikor 2026-12-20): the SOURCE line under the eye as pictures, the carrier first, joined by an arrow:
# INPUT AS CARRIER mic -> keys; INPUT x WAVE wave -> mic; INPUT + SIGNAL x WAVE wave -> mic + keys; SIGNAL AS CARRIER
# keys -> mic; NORMAL nothing. Mic = the input's icon above; wave = the small waves above (RMP_SW_*). Drawn here: keys
# (a small keyboard, white keys filled, the black keys left empty so the page shows through), the arrow and the plus,
# in one line of the small waves' weight.
def pic(w, h, draw):
    s_ = cairo.ImageSurface(cairo.FORMAT_A8, w, h); c = cairo.Context(s_)
    draw(c); s_.flush(); st = s_.get_stride(); d = bytes(s_.get_data())
    return bytes(d[y * st + x] for y in range(h) for x in range(w))
KEYS_W, KEYS_H = 22, 16                        # v0.15b (Krikor): 20 % smaller than the first preview's 27 x 20
def keys(c):
    whites, gap = 4, 1.2                       # four white keys with a gap between them
    kw = (KEYS_W - gap * (whites - 1)) / whites
    for i in range(whites):
        x = i * (kw + gap)
        c.rectangle(x, 0, kw, KEYS_H)
    c.fill()
    c.set_operator(cairo.OPERATOR_CLEAR)       # three black keys, cut out over the gaps, 3/5 down
    bw = kw * 0.56
    for i in range(1, whites):
        x = i * (kw + gap) - gap / 2
        c.rectangle(x - bw / 2, 0, bw, KEYS_H * 0.6)
    c.fill()
ARROW_W, ARROW_H, SRC_LINE = 16, 10, 1.7      # 20 % smaller (were 20 x 12, 2.0)
def arrow(c):
    c.set_line_width(SRC_LINE); c.set_line_cap(cairo.LINE_CAP_ROUND); c.set_line_join(cairo.LINE_JOIN_ROUND)
    m = SRC_LINE / 2 + 0.5; mid = ARROW_H / 2
    c.move_to(m, mid); c.line_to(ARROW_W - m, mid); c.stroke()
    c.move_to(ARROW_W - m - 4.4, m); c.line_to(ARROW_W - m, mid); c.line_to(ARROW_W - m - 4.4, ARROW_H - m); c.stroke()
PLUS_W = 9                                      # 20 % smaller (was 11)
def plus(c):
    c.set_line_width(SRC_LINE); c.set_line_cap(cairo.LINE_CAP_BUTT)
    h = PLUS_W / 2
    c.move_to(0, h); c.line_to(PLUS_W, h); c.move_to(h, 0); c.line_to(h, PLUS_W); c.stroke()
# the carrier's wave in the line: the small wave 20 % smaller (24 x 10), its own picture (the labels keep 30 x 13)
SRCW_W, SRCW_H = 24, 10
def src_wave(kind):
    def draw(c):
        c.set_line_width(SRC_LINE); c.set_line_cap(cairo.LINE_CAP_ROUND); c.set_line_join(cairo.LINE_JOIN_MITER)
        m = SRC_LINE / 2 + 0.5; top, bot = m, SRCW_H - m; mid = SRCW_H / 2; x0, x1 = m, SRCW_W - m
        if kind == 'SINE':
            for i in range(61):
                x = x0 + (x1 - x0) * i / 60; y = mid - (mid - m) * math.sin(2 * math.pi * i / 60)
                (c.move_to if i == 0 else c.line_to)(x, y)
        else:
            q = (x1 - x0) / 4
            c.move_to(x0, mid); c.line_to(x0 + q, top); c.line_to(x0 + 3 * q, bot); c.line_to(x1, mid)
        c.stroke()
    return draw
for name, w_, h_, fn in (('KEYS', KEYS_W, KEYS_H, keys), ('ARROW', ARROW_W, ARROW_H, arrow), ('PLUS', PLUS_W, PLUS_W, plus),
                         ('WAVE_SINE', SRCW_W, SRCW_H, src_wave('SINE')), ('WAVE_TRI', SRCW_W, SRCW_H, src_wave('TRI'))):
    data = pic(w_, h_, fn)
    out.append(carray('RMP_SRC_' + name, data))
    icon_bytes += len(data)
out.append('enum { RMP_SRC_KEYS_W = %d, RMP_SRC_KEYS_H = %d, RMP_SRC_ARROW_W = %d, RMP_SRC_ARROW_H = %d, RMP_SRC_PLUS_W = %d, '
           'RMP_SRC_WAVE_W = %d, RMP_SRC_WAVE_H = %d, RMP_SRC_GAP = 6 };' % (KEYS_W, KEYS_H, ARROW_W, ARROW_H, PLUS_W, SRCW_W, SRCW_H))

# ---------------------------------------------------------------- the eye (gen_eye.py, v0.6: red, purple, dark blue)
out.append('static const unsigned short RME_PAL[%d] = {%s};' % (len(E.PAL), ','.join(str(E.rgb565(c)) if c else '0' for c in E.PAL)))
out.append('struct RmShape { short x, y, h; unsigned int at; };')
rle, table = [], []
for g in E.SHAPES:
    x, y, h, data = E.shape(g)
    table.append('{%d,%d,%d,%d}' % (x, y, h, len(rle)))
    rle += data
out.append(carray('RME_RUNS', rle))
out.append('static const RmShape RME_SHAPE[%d] = {%s};' % (len(table), ','.join(table)))
out.append('enum { ' + ', '.join('RMS_%s = %d' % (k, v) for k, v in E.SHAPE_NAMES.items()) + ' };')
spans = [v for st in E.SPANS for (a_, b_) in st for v in (a_, b_)]
out.append(carray('RME_SPAN', spans))
# v0.9: each row of the iris picture, where the ring and band are (left, right): only that is painted, so that the
# inside's colour (dark, or bloody at high FREQ) shows round the ring
irs = []
for y in range(E.IH):
    xs = [x for x in range(E.IW) if E.IRIS[y * E.IW + x] != E.rgb565(E.PAL[E.INSIDE])]
    irs += [min(xs), max(xs) + 1] if xs else [0, 0]
out.append(carray('RME_IRIS_SPAN', irs))
# v0.13: the inside's colour now changes with the carrier's frequency, so the picture's pixels that are the inside's
# colour (its corners round the ring) are the key RME_IRIS_KEY, left out when painted (op1f_paint_block's key)
IRIS_KEY = 1
assert IRIS_KEY not in E.IRIS
iris_keyed = [IRIS_KEY if v == E.rgb565(E.PAL[E.INSIDE]) else v for v in E.IRIS]
out.append('enum { RME_IRIS_KEY = %d };' % IRIS_KEY)
out.append('static const unsigned short RME_IRIS[%d] = {\n%s};' % (E.IW * E.IH,
           ',\n'.join(','.join(str(v) for v in iris_keyed[i:i + E.IW]) for i in range(0, len(iris_keyed), E.IW))))
out.append('enum { RME_W = %d, RME_H = %d, RME_X = %d, RME_Y = %d, RME_STAGES = %d,'
           % (E.W, E.H, E.BOX_X, E.BOX_Y, E.STAGES))
out.append('       RME_IW = %d, RME_IH = %d, RME_ICX = %d, RME_ICY = %d, RME_DISCS = %d, RME_SLITS = %d,'
           % (E.IW, E.IH, int(E.ECX) - E.IW // 2, int(E.ECY) - E.IH // 2, E.DISCS, len(E.SLITW)))
out.append('       RME_LID = %d, RME_INSIDE = %d, RME_RING = %d, RME_BAND = %d, RME_DISC = %d, RME_SLIT = %d,'
           % (E.LID, E.INSIDE, E.RING, E.BAND, E.DISC, E.SLIT))
out.append('       RME_WHITE_VIOLET = 7, RME_DIM_RED = 8, RME_WHITE = 9, RME_DARK_RED = 10, RME_MID_RED = 11, RME_PUPIL = %d,' % E.PUPIL)
out.append('       RME_BLOOD = %d };' % E.BLOOD)
# The blink. Its rate in tenths of a blink a second: the carrier's own up to 4 Hz; above, v0.9 (Krikor: too much
# blinking is ugly; wide open at the top): slower again by quarter octaves, 4 a second at 4 Hz to none from 1 kHz.
blink = [round(40 * max(0.0, 1 - q / 32) ** 1.5) for q in range(41)]
# v0.13: no RME_BLINK10: the carrier's own blinks are gone (the hits blink)
# how open the eye is over one blink, 0..256, the blink's phase in 64 steps: open 40, shutting 12, opening 12
shape = [256] * 40 + [round(256 * (12 - i) / 12) for i in range(12)] + [round(256 * (i + 1) / 12) for i in range(12)]
assert len(shape) == 64
out.append('static const unsigned short RME_BLINK_SHAPE[64] = {%s};' % ','.join(map(str, shape)))

# ---------------------------------------------------------------- the lightning (gen_bolt.py, v0.6)
# Each bolt's chunks, in the order they grow. A chunk is two layers (the white halo, then the red core), each cut into
# bands of up to BAND rows; a band is a small cover mask (its box, zeros included), laid with one op1f_paint_mask.
# Bands of 8 rows: about 6 times fewer calls than one a run, for about 1.6 times the pixels (gen_bolt.py's figures).
import gen_bolt as B
import numpy as np
BAND = 8
bolts = B.make()
bmask, bands, chunk_at, chunk_core, border, bbolt = [], [], [], [], [], []
def cut(m):
    ys, xs = np.nonzero(m)
    if not len(ys): return
    for b0 in range(int(ys.min()), int(ys.max()) + 1, BAND):
        sel = (ys >= b0) & (ys < b0 + BAND)
        if not sel.any(): continue
        x0, x1 = int(xs[sel].min()), int(xs[sel].max()) + 1
        y0, y1 = int(ys[sel].min()), int(ys[sel].max()) + 1
        assert x1 - x0 < 256 and y1 - y0 <= BAND
        bands.append('{%d,%d,%d,%d,%d}' % (x0, y0, x1 - x0, y1 - y0, len(bmask)))
        bmask.extend(int(v) for v in m[y0:y1, x0:x1].flatten())
for (hs, cs, ords) in bolts:
    bbolt.append('{%d,%d}' % (len(border), len(ords)))
    for hm, cm, o in zip(hs, cs, ords):
        chunk_at.append(len(bands)); cut(hm)
        chunk_core.append(len(bands)); cut(cm)
        border.append(o)
chunk_at.append(len(bands))
assert len(bands) < 65536 and len(border) < 256
out.append(carray('RMB_MASK', bmask))
out.append('struct RmBand { short x, y; unsigned char w, h; unsigned int at; };')
out.append('static const RmBand RMB_BAND[%d] = {%s};' % (len(bands), ','.join(bands)))
out.append('static const unsigned short RMB_CHUNK_AT[%d] = {%s};' % (len(chunk_at), ','.join(map(str, chunk_at))))
out.append('static const unsigned short RMB_CHUNK_CORE[%d] = {%s};' % (len(chunk_core), ','.join(map(str, chunk_core))))
out.append(carray('RMB_ORDER', border))
out.append('struct RmBolt { unsigned char first, count; };')
out.append('static const RmBolt RMB_BOLT[%d] = {%s};' % (len(bbolt), ','.join(bbolt)))
out.append('enum { RMB_BOLTS = %d, RMB_CHUNKS = %d, RMB_BANDS = %d, RMB_LONGEST = %d };' % (len(bolts), len(border), len(bands), max(border) + 1))
bolt_bytes = len(bmask) + 12 * len(bands) + 4 * len(border) + 2 + len(border) + 2 * len(bbolt)
mask_bytes = len(rle) + len(spans) + 2 * E.IW * E.IH + bolt_bytes
out.append('\n#endif')
open('ringmod_page.h', 'w').write('\n'.join(out) + '\n')

total = sum(len(g['data']) for _, g in glyphs) + sum(len(w_['data']) for _, w_ in words) + mask_bytes + icon_bytes
print('ringmod_page.h: %d bytes of masks and pictures (lightning %d)' % (total, bolt_bytes))
