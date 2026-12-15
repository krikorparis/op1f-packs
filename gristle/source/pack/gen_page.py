# Generates gristle_page.h: the T3 page's pictures as cover masks (8 bits, 0 none .. 255 all) that the frame function
# lays over the canvas with op1f_paint_mask in the colour it chooses. The numerals and labels are Roboto (SIL Open Font
# License), as The Ring's. The middle picture is Krikor's own graphic (flag_source.png: a light bolt across a red band
# on black, after Throbbing Gristle's flash): its bolt and the bolt's black edge are cut from it as two masks, the band
# is a box. v0.1.4: '/', 'T', '+' for the locked divisions; a medium size for DRIVE's dB and the phase modes, with a
# metronome ('@') drawn for START; the words SYNC and PHASE RST. v0.1.4 beta: 'Hz' after SPEED; HEADROOM for DRIVE.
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
    LOW_LABEL_Y=122, LOW_VALUE_Y=144,
    BAR_X=436, BAR_TOP=148, BAR_LINES=12, BAR_PITCH=5, BAR_W=20,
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
MCHARS = 'FRESTABNO@'                   # v0.1.4, the medium size: the phase modes; @ the metronome
WORDS = ['SPEED', 'DEPTH', 'BIAS', 'MIX', 'WAVE', 'MODE', 'HEADROOM', 'SYNC', 'PHASE RST']   # v0.1.4 beta: HEADROOM (was DRIVE)

def glyph(ch, f):
    im = Image.new('L', (120, 120)); d = ImageDraw.Draw(im)
    d.text((20, 10), ch, font=f, fill=255)
    adv = round(f.getlength(ch))
    b = im.getbbox()
    if not b:
        return dict(dx=0, dy=0, w=0, h=0, adv=adv, data=b'')
    c = im.crop(b)
    return dict(dx=b[0] - 20, dy=b[1] - 10, w=c.width, h=c.height, adv=adv, data=c.tobytes())

def metronome(f):
    # a metronome as tall as the medium capitals: the case (a trapezoid, outlined), its pendulum leaning right
    cap = glyph('E', f); h = cap['h']; w = round(h * 0.78)
    s_ = cairo.ImageSurface(cairo.FORMAT_A8, w, h); c = cairo.Context(s_)
    c.set_line_width(2.0); c.set_line_join(cairo.LINE_JOIN_MITER)
    m = 1.0
    c.move_to(w * 0.30, m); c.line_to(w * 0.70, m); c.line_to(w - m, h - m); c.line_to(m, h - m); c.close_path(); c.stroke()
    c.move_to(w * 0.50, h - m - 3); c.line_to(w * 0.84, h * 0.12); c.stroke()
    c.rectangle(w * 0.60, h * 0.36, w * 0.18, h * 0.13); c.fill()
    s_.flush(); st = s_.get_stride(); d = bytes(s_.get_data())
    data = bytes(d[y * st + x] for y in range(h) for x in range(w))
    return dict(dx=0, dy=cap['dy'], w=w, h=h, adv=w + 4, data=data)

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

# ---------------------------------------------------------------- the waves, one thin line as tall as the numerals
WAVE_W, WAVE_LINE = 58, 2.2
G0 = glyph('0', BIG)
WAVE_H, WAVE_DY = G0['h'], G0['dy']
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
    gg = metronome(MEDIUM) if ch == '@' else glyph(ch, MEDIUM); mglyphs.append(gg)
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
for i, k in enumerate(WAVES):
    out.append(carray('GPP_WAVE_%s' % k, wave_pic(k)))
out.append('static const unsigned char* const GPP_WAVE[4] = {%s};' % ', '.join('GPP_WAVE_%s' % k for k in WAVES))
out.append('enum { GPP_WAVE_W = %d, GPP_WAVE_H = %d, GPP_WAVE_DY = %d };' % (WAVE_W, WAVE_H, WAVE_DY))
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
for t in ['-8.30V', '-2.68V', '1/64T', '1/16.', '1/32T', '39.3Hz', '12.4Hz', '0.01Hz', '24.0dB', '-24.0dB', '-11.5dB']: print('  big %-7s %3d px' % (t, sum(adv[c] for c in t)))
for t in ['FREE', '@START', 'BARS', 'NOTES']: print('  medium %-8s %3d px' % (t, sum(madv[c] for c in t)))
