# gen_logo.py: the logo as the page draws it at its lowest values (v0.1.4: DEPTH 0, BIAS 0): the red band reduced to
# its outline, the bolt to its edge, everything black on the screen left transparent; from Krikor's graphic
# (flag_source.png, 2000 x 2000) at full size, with the page's proportions (outline 2 px of 184, edge as gen_page.py).
#   python3 gen_logo.py  ->  logo_low.png (white edge, as on the unit), logo_low_black.png (black edge: for light
#   backgrounds), picture.png (open-field's catalog picture: 5:4, 300 x 240, the black edge: the install page inverts
#   lightness in dark mode, so the edge shows white there, as on the unit)
import numpy as np
from PIL import Image, ImageFilter
RED = (255, 14, 14)                                        # FLAG_RED, gristle.cpp
src = np.asarray(Image.open('flag_source.png').convert('RGB')).astype(np.float32)
N = src.shape[0]
r, g, b = src[..., 0], src[..., 1], src[..., 2]
sat = np.max(src, axis=2) - np.min(src, axis=2)
bolt = np.clip((np.minimum(np.minimum(r, g), b) - 90) / 60, 0, 1) * (sat < 40)
red = (r > 200) & (g < 80) & (b < 80)
ys, xs = np.nonzero(red)
y0, y1, x0, x1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1
edge_out = np.asarray(Image.fromarray((bolt * 255).astype(np.uint8), 'L').filter(ImageFilter.MaxFilter(41))).astype(np.float32) / 255
edge = np.clip(edge_out - bolt, 0, 1)                      # the bolt's edge, about 20 px of 2000 (2 px of 184 on the page)
line = int(round(2 * N / 184))                             # the band's outline, 2 px of 184 on the page
band = np.zeros((N, N), np.float32)
band[y0:y1, x0:x1] = 1
band[y0 + line:y1 - line, x0 + line:x1 - line] = 0
band *= 1 - edge_out                                       # the bolt (black inside on the page) covers the band's outline

def compose(edge_rgb):
    out = np.zeros((N, N, 4), np.float32)
    for c in range(3): out[..., c] = band * RED[c] + edge * edge_rgb[c]
    a = np.clip(band + edge, 0, 1)
    out[..., 3] = a * 255
    nz = a > 1e-6
    for c in range(3): out[..., c][nz] /= a[nz]            # straight (not premultiplied) colour
    return Image.fromarray(np.clip(out, 0, 255).astype(np.uint8), 'RGBA')

def trimmed(im, pad):
    x0_, y0_, x1_, y1_ = im.getbbox()
    w, h = x1_ - x0_ + 2 * pad, y1_ - y0_ + 2 * pad
    s = max(w, h)
    canvas = Image.new('RGBA', (s, s), (0, 0, 0, 0))
    canvas.paste(im.crop((x0_, y0_, x1_, y1_)), ((s - (x1_ - x0_)) // 2, (s - (y1_ - y0_)) // 2))
    return canvas

white = trimmed(compose((255, 255, 255)), 40)
black = trimmed(compose((0, 0, 0)), 40)
white.resize((1024, 1024), Image.LANCZOS).save('logo_low.png')
black.resize((1024, 1024), Image.LANCZOS).save('logo_low_black.png')
# the catalog picture: 5:4, 300 x 240, the logo 220 px high, centred
pic = Image.new('RGBA', (300, 240), (0, 0, 0, 0))
pic.paste(black.resize((220, 220), Image.LANCZOS), (40, 10))
pic.save('picture.png')
print('band %d..%d x %d..%d of %d, outline %d px, logo %s' % (y0, y1, x0, x1, N, line, white.size))
