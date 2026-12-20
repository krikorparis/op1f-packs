# Generates gristle_page.h: the T3 page's pictures as cover masks (8 bits, 0 none .. 255 all) that the frame function
# lays over the canvas with op1f_paint_mask in the colour it chooses. The numerals and labels are Roboto (SIL Open Font
# License), as The Ring's. The middle picture is Krikor's own graphic (flag_source.png: a light bolt across a red band
# on black, after Throbbing Gristle's flash): its bolt and the bolt's black edge are cut from it as two masks, the band
# is a box. v0.1.4: '/', 'T', '+' for the locked divisions; a medium size for DRIVE's dB and the phase modes, with a
# metronome ('@') drawn for START; the words SYNC and PHASE RST. v0.1.4 beta: 'Hz' after SPEED; HEADROOM for DRIVE.
# v0.1.6: DRIVE again (in HEADROOM's place); small white tags beside a label (WIDE, INPUT, IN+SIG) and the live input's
# icons in the tags' size (drawn as The Ring's: mic, headset's mic, line in, a crossed socket while no input is open).
# v0.1.7 (Krikor 2026-12-20): SPEED -> RATE; WIDE as big as the labels (white); the shift page shows the rate with the
# LFO's wave as a small logo beside its label (as The Ring's), the big wave pictures gone; the bottom row lowered so that
# it sits as far from the screen's bottom as the top row from its top; MIX a horizontal bar in the value's place.
#   python3 gen_page.py            -> gristle_page.h, page_flag_preview.png
import math
import numpy as np
from PIL import Image, ImageFont, ImageDraw, ImageFilter
import cairocffi as cairo

W, H = 480, 224
ROBOTO = '/usr/share/fonts/truetype/google-fonts/ofl/roboto/Roboto[wdth,wght].ttf'

# ---------------------------------------------------------------- layout (exported to the header)
FLAG = 184                              # the flag's square, in the middle, under the base's name strip (rows 0..35)
L = dict(
    LEFT_X=24, RIGHT_X=456,
    TOP_LABEL_Y=22, TOP_VALUE_Y=44,
    LOW_LABEL_Y=140, LOW_VALUE_Y=162,   # v0.1.7: the top row's place mirrored (were 122 / 144)
    BAR_LINES=12, BAR_PITCH=5, BAR_W=2,     # v0.1.7: MIX's bar, horizontal: 12 upright lines in the value's place
    FLAG_X=(W - FLAG) // 2, FLAG_Y=37, FLAG_S=FLAG,
)

# ---------------------------------------------------------------- text
def font(size, weight, width=75):
    f = ImageFont.truetype(ROBOTO, size)
    f.set_variation_by_axes([weight, width])
    return f

BIG = font(40, 150)
SMALL = font(17, 420)
MEDIUM = font(26, 150)
DIGITS = '0123456789.-%VCAF/THzdB'      # numerals, and VCA / VCF in their size; v0.1.4: / T (1/16T), Hz, dB
MCHARS = 'FRENOTS'                      # v0.1.4, the medium size: the phase modes (v0.1.7: FREE, NOTES; START's metronome and BARS gone)
WORDS = ['RATE', 'DEPTH', 'BIAS', 'MIX', 'MODE', 'DRIVE', 'SYNC', 'PHASE RST']   # v0.1.6: DRIVE; v0.1.7: RATE (was SPEED), no WAVE
TAG = font(13, 420)                     # v0.1.6: the tags beside a label
TAGS = ['WIDE', 'INPUT', 'IN+SIG']
TAG_FONT = {'WIDE': SMALL}              # v0.1.7: WIDE as big as the labels (Krikor); INPUT, IN+SIG stay small
TAG_DY = SMALL.getmetrics()[0] - TAG.getmetrics()[0]   # the tags' baseline on the labels'
ICON = 18
ICONS = ['MIC', 'HEADSET', 'LINE', 'CLOSED']

def glyph(ch, f):
    im = Image.new('L', (120, 120)); d = ImageDraw.Draw(im)
    d.text((20, 10), ch, font=f, fill=255)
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

# ---------------------------------------------------------------- the flag, from Krikor's graphic
src = np.asarray(Image.open('flag_source.png').convert('RGB')).astype(np.float32)
r, g, b = src[..., 0], src[..., 1], src[..., 2]
sat = np.max(src, axis=2) - np.min(src, axis=2)
bolt_full = np.clip((np.minimum(np.minimum(r, g), b) - 90) / 60, 0, 1) * (sat < 40)        # the light grey bolt
red_full = (r > 200) & (g < 80) & (b < 80)
rows = np.nonzero(red_full.any(axis=1))[0]
band_y0 = int(round(rows.min() * FLAG / src.shape[0])); band_y1 = int(round((rows.max() + 1) * FLAG / src.shape[0]))
def small(a):
    im = Image.fromarray((a * 255).astype(np.uint8), 'L').resize((FLAG, FLAG), Image.BOX)
    return np.asarray(im).astype(np.float32) / 255
bolt = small(bolt_full)
# the bolt's black edge, as in the graphic (about 14 px of 2000 there: 1.3 px here), drawn 2 px wide so that it
# still reads on the screen
edge_big = Image.fromarray((bolt_full * 255).astype(np.uint8), 'L').filter(ImageFilter.MaxFilter(41))
edge = np.clip(small(np.asarray(edge_big).astype(np.float32) / 255) - bolt, 0, 1)
def crop(a):
    ys, xs = np.nonzero(a > 1 / 255)
    x0, x1, y0, y1 = int(xs.min()), int(xs.max()) + 1, int(ys.min()), int(ys.max()) + 1
    return x0, y0, x1 - x0, y1 - y0, bytes(np.round(a[y0:y1, x0:x1] * 255).astype(np.uint8).flatten())
BOLT = crop(bolt); EDGE = crop(edge)

# ---------------------------------------------------------------- the waves: v0.1.7 a small logo beside the rate's label,
# one thin line (The Ring's size: 30 x 13, 1.6 px); the big pictures of v0.1.6's shift page are gone
WAVE_W, WAVE_H, WAVE_LINE = 30, 13, 1.6
G0 = glyph('0', BIG)
def wave_pic(kind):
    s_ = cairo.ImageSurface(cairo.FORMAT_A8, WAVE_W, WAVE_H); c = cairo.Context(s_)
    c.set_line_width(WAVE_LINE); c.set_line_cap(cairo.LINE_CAP_ROUND); c.set_line_join(cairo.LINE_JOIN_MITER)
    m = WAVE_LINE / 2 + 0.5; top, bot = m, WAVE_H - m; mid = WAVE_H / 2; x0, x1 = m, WAVE_W - m
    q = (x1 - x0) / 4
    if kind == 'RISE':                                  # two rising ramps, each reset straight down
        c.move_to(x0, bot); c.line_to(x0 + 2 * q, top); c.line_to(x0 + 2 * q, bot); c.line_to(x1, top)
    elif kind == 'FALL':
        c.move_to(x0, top); c.line_to(x0 + 2 * q, bot); c.line_to(x0 + 2 * q, top); c.line_to(x1, bot)
    elif kind == 'TRI':
        c.move_to(x0, bot); c.line_to(x0 + q, top); c.line_to(x0 + 2 * q, bot); c.line_to(x0 + 3 * q, top); c.line_to(x1, bot)
    else:                                               # SQUARE
        c.move_to(x0, mid); c.line_to(x0, top); c.line_to(x0 + q, top); c.line_to(x0 + q, bot); c.line_to(x0 + 2 * q, bot)
        c.line_to(x0 + 2 * q, top); c.line_to(x0 + 3 * q, top); c.line_to(x0 + 3 * q, bot); c.line_to(x1, bot); c.line_to(x1, mid)
    c.stroke(); s_.flush()
    st = s_.get_stride(); d = bytes(s_.get_data())
    return bytes(d[y * st + x] for y in range(WAVE_H) for x in range(WAVE_W))
WAVES = ['RISE', 'FALL', 'TRI', 'SQUARE']

# ---------------------------------------------------------------- v0.1.6: the live input's icons (The Ring's drawing, 32 units)
def icon(kind):
    S = 16
    im = Image.new('L', (32 * S, 32 * S)); d = ImageDraw.Draw(im)
    w = int(2.2 * 32 / ICON * S * 0.62)        # about 1.4 screen pixels at 18 px
    def P(*pts): return [(x * S, y * S) for x, y in pts]
    def rect(x0, y0, x1, y1, r=0): d.rounded_rectangle(P((x0, y0), (x1, y1))[0] + P((x1, y1))[0], radius=r * S, outline=255, width=w)
    def ln(*pts): d.line(P(*pts), fill=255, width=w, joint='curve')
    def arc(x0, y0, x1, y1, a0, a1): d.arc(P((x0, y0))[0] + P((x1, y1))[0], a0, a1, fill=255, width=w)
    def dot(x, y, r): d.ellipse(P((x - r, y - r))[0] + P((x + r, y + r))[0], fill=255)
    if kind == 'MIC':
        rect(11, 2, 21, 19, 5); arc(7, 8, 25, 24, 0, 180); ln((16, 24), (16, 29)); ln((11, 29.5), (21, 29.5))
    elif kind == 'HEADSET':
        arc(4, 3, 28, 27, 180, 360); rect(3, 15, 9, 25, 2); rect(23, 15, 29, 25, 2); arc(6, 14, 22, 29, 30, 120); dot(9.5, 28, 1.6)
    elif kind == 'LINE':
        dot(16, 3.2, 2.2); ln((16, 3), (16, 13)); ln((12.5, 7.5), (19.5, 7.5)); ln((12.5, 11.5), (19.5, 11.5))
        rect(11, 13, 21, 25, 2); ln((16, 25), (16, 30.5))
    else:                                      # CLOSED: a socket, crossed
        arc(5, 5, 27, 27, 0, 360); dot(16, 16, 4.2); ln((4, 28), (28, 4))
    return im.resize((ICON, ICON), Image.LANCZOS).tobytes()

# ---------------------------------------------------------------- the header
def carray(name, data):
    rows_ = [','.join(str(v) for v in data[i:i + 32]) for i in range(0, len(data), 32)]
    return 'static const unsigned char %s[%d] = {\n%s};' % (name, max(len(data), 1), ',\n'.join(rows_) or '0')

out = ['// Generated by gen_page.py. Do not edit by hand. Cover masks for op1f_paint_mask (0 none .. 255 all).',
       '#ifndef GRISTLE_PAGE_H', '#define GRISTLE_PAGE_H', '',
       'struct GpGlyph { signed char dx, dy; unsigned char w, h, adv; const unsigned char* cover; };',
       'struct GpWord { signed char dy; unsigned char w, h; const unsigned char* cover; };', '']
out.append('enum { ' + ', '.join('GPP_%s = %d' % (k, v) for k, v in L.items()) + ' };')
glyphs = []
for i, ch in enumerate(DIGITS):
    gg = glyph(ch, BIG); glyphs.append(gg)
    out.append(carray('GPP_G%d' % i, gg['data']))
out.append('static const char GPP_GLYPH_CHARS[] = "%s";' % DIGITS)
out.append('static const GpGlyph GPP_GLYPH[%d] = {' % len(DIGITS) + ', '.join(
    '{%d,%d,%d,%d,%d,GPP_G%d}' % (gg['dx'], gg['dy'], gg['w'], gg['h'], gg['adv'], i) for i, gg in enumerate(glyphs)) + '};')
mglyphs = []
for i, ch in enumerate(MCHARS):
    gg = glyph(ch, MEDIUM); mglyphs.append(gg)
    out.append(carray('GPP_M%d' % i, gg['data']))
out.append('static const char GPP_MGLYPH_CHARS[] = "%s";   // v0.1.4: the medium size' % MCHARS)
out.append('static const GpGlyph GPP_MGLYPH[%d] = {' % len(MCHARS) + ', '.join(
    '{%d,%d,%d,%d,%d,GPP_M%d}' % (gg['dx'], gg['dy'], gg['w'], gg['h'], gg['adv'], i) for i, gg in enumerate(mglyphs)) + '};')
words = []
for i, t in enumerate(WORDS):
    wd = word(t, SMALL); words.append(wd)
    out.append(carray('GPP_W%d' % i, wd['data']))
out.append('enum { ' + ', '.join('GPW_%s = %d' % (t.replace(' ', '_'), i) for i, t in enumerate(WORDS)) + ', GPW_COUNT = %d };' % len(WORDS))
out.append('static const GpWord GPP_WORD[%d] = {' % len(WORDS) + ', '.join(
    '{%d,%d,%d,GPP_W%d}' % (wd['dy'], wd['w'], wd['h'], i) for i, wd in enumerate(words)) + '};')
tags = []
for i, t in enumerate(TAGS):
    if t in TAG_FONT: wd = word(t, TAG_FONT[t])
    else: wd = word(t, TAG); wd['dy'] += TAG_DY
    tags.append(wd)
    out.append(carray('GPP_T%d' % i, wd['data']))
out.append('enum { ' + ', '.join('GPT_%s = %d' % (t.replace('+', '_'), i) for i, t in enumerate(TAGS)) + ', GPT_COUNT = %d };   // v0.1.6' % len(TAGS))
out.append('static const GpWord GPP_TAG[%d] = {' % len(TAGS) + ', '.join(
    '{%d,%d,%d,GPP_T%d}' % (wd['dy'], wd['w'], wd['h'], i) for i, wd in enumerate(tags)) + '};')
for i, k in enumerate(ICONS):
    out.append(carray('GPP_I%d' % i, icon(k)))
out.append('enum { ' + ', '.join('GPI_%s = %d' % (k, i) for i, k in enumerate(ICONS)) + ', GPI_COUNT = %d, GPP_ICON = %d, GPP_ICON_DY = %d };   // v0.1.6' % (len(ICONS), ICON, tags[1]['dy'] + tags[1]['h'] - ICON + 2))
out.append('static const unsigned char* const GPP_ICON_PIC[%d] = {%s};' % (len(ICONS), ', '.join('GPP_I%d' % i for i in range(len(ICONS)))))
for i, k in enumerate(WAVES):
    out.append(carray('GPP_WAVE_%s' % k, wave_pic(k)))
out.append('static const unsigned char* const GPP_WAVE[4] = {%s};' % ', '.join('GPP_WAVE_%s' % k for k in WAVES))
out.append('enum { GPP_WAVE_W = %d, GPP_WAVE_H = %d, GPP_NUM_DY = %d, GPP_NUM_H = %d };   // v0.1.7: the logo; the numerals\' rows' % (WAVE_W, WAVE_H, G0['dy'], G0['h']))
out.append(carray('GPP_BOLT', BOLT[4]))
out.append(carray('GPP_EDGE', EDGE[4]))
out.append('enum { GPP_BOLT_X = %d, GPP_BOLT_Y = %d, GPP_BOLT_W = %d, GPP_BOLT_H = %d,' % BOLT[:4])
out.append('       GPP_EDGE_X = %d, GPP_EDGE_Y = %d, GPP_EDGE_W = %d, GPP_EDGE_H = %d,' % EDGE[:4])
out.append('       GPP_BAND_Y0 = %d, GPP_BAND_Y1 = %d };   // in the flag\'s square' % (band_y0, band_y1))
out.append('\n#endif')
open('gristle_page.h', 'w').write('\n'.join(out) + '\n')

# a preview of the flag as the page paints it (lit band, bright bolt)
pv = np.zeros((FLAG, FLAG, 3), np.float32)
pv[band_y0:band_y1] = (255, 19, 19)
def lay(dst, m, x, y, w, h, col):
    a = np.frombuffer(m, np.uint8).reshape(h, w).astype(np.float32)[..., None] / 255
    dst[y:y + h, x:x + w] = dst[y:y + h, x:x + w] * (1 - a) + np.array(col, np.float32) * a
lay(pv, EDGE[4], *EDGE[:4], (0, 0, 0)); lay(pv, BOLT[4], *BOLT[:4], (219, 224, 226))
Image.fromarray(pv.astype(np.uint8)).resize((FLAG * 2, FLAG * 2), Image.NEAREST).save('page_flag_preview.png')
print('gristle_page.h: bolt %dx%d, edge %dx%d, band rows %d..%d of %d' % (BOLT[2], BOLT[3], EDGE[2], EDGE[3], band_y0, band_y1, FLAG))
adv = {c: g['adv'] for c, g in zip(DIGITS, glyphs)}; madv = {c: g['adv'] for c, g in zip(MCHARS, mglyphs)}
for t, wd in zip(WORDS, words): print('  label %-9s %3d px' % (t, wd['w']))
for t, wd in zip(TAGS, tags): print('  tag %-7s %3d px, dy %d, h %d' % (t, wd['w'], wd['dy'], wd['h']))
for t in ['-8.30V', '-2.68V', '1/64T', '1/16.', '1/32T', '39.3Hz', '99.0Hz', '0.03Hz', '12.0dB', '-12.0dB', '-11.5dB']: print('  big %-7s %3d px' % (t, sum(adv[c] for c in t)))
for t in ['FREE', 'NOTES']: print('  medium %-8s %3d px' % (t, sum(madv[c] for c in t)))
