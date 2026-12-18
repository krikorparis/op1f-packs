# Mock pages for the Illusions engine's new layout (Krikor, 2026-12-18), drawn with the base's own 5x7 font
# (base_font_5x7.json, taken from open-field's build_r6b_paint.cpp), at the unit's size 480 x 224, 1 px = 1 px.
# Layout from Krikor's three examples, then: the two waveforms closer together; "1 drop here" / "2 drop here" upright
# (rotated) in the left margin beside each waveform; with only waveform 1, "1 drop here" upright and "2 drop here" flat
# under it. Values at twice the font size, names under them, the help line at the bottom.
# The waveforms imitate the pack's plugin-style drawing (white pane, hatched envelope, ochre hatch in the loop, dotted
# loop arrows); they are mockups, not the pack's code.
import json, math
import numpy as np
from PIL import Image

W, H = 480, 224
FONT = json.load(open('base_font_5x7.json'))
KNOB = [(0x3c, 0x60, 0x87), (0x8a, 0x65, 0x3c), (0xa2, 0xa4, 0xa6), (0xe5, 0x28, 0x17)]
GREY, WHITE, PANE, INK, EDGE = (0xa2, 0xa4, 0xa6), (255, 255, 255), (246, 248, 246), (20, 20, 20), (0x37, 0x3d, 0x42)
OCHRE_HATCH = (225, 160, 60)

def text(img, x, y, s, col, scale=1):
    for i, ch in enumerate(s):
        g = FONT[(ord(ch) - 32) if 32 <= ord(ch) <= 126 else 31]
        for r in range(7):
            for b in range(5):
                if g[r] & (0x10 >> b):
                    X, Y = x + (i * 6 + b) * scale, y + r * scale
                    img[Y:Y + scale, X:X + scale] = col
def text_w(s, scale=1): return (len(s) * 6 - 1) * scale
def centred(img, mx, y, s, col, scale=1): text(img, mx - text_w(s, scale) // 2, y, s, col, scale)
def text_up(img, x, ybot, s, col):                       # rotated 90 degrees: reads bottom to top
    t = np.zeros((7, text_w(s), 3), np.uint8); m = np.zeros((7, text_w(s)), bool)
    tmp = np.zeros((7, text_w(s), 3), np.int32) - 1
    text(tmp, 0, 0, s, col)
    tmp = np.rot90(tmp, 1)                                # now text_w tall, 7 wide
    mask = tmp[..., 0] >= 0
    h_ = tmp.shape[0]
    region = img[ybot - h_:ybot, x:x + 7]
    region[mask] = tmp[mask]

def wave(n, kind):
    t = np.arange(n) / n
    if kind == 0: return np.exp(-t * 2.6) * (.85 + .15 * np.sin(t * 90))
    return np.clip(t * 4, 0, 1) * (.55 + .35 * np.sin(t * 13) * np.sin(t * 3.3)) * (1 - t * .3)

def pane(img, x, y, w, h, kind, loop=None):
    img[y - 1:y + h + 1, x - 1:x + w + 1] = EDGE
    img[y:y + h, x:x + w] = PANE
    env = wave(w, kind); mid = y + h // 2
    for xx in range(w):
        a = int(env[xx] * (h / 2 - 3))
        inloop = loop and loop[0] <= xx < loop[1]
        for yy in range(mid - a, mid + a + 1):
            if (xx + yy) % 3 == 0: img[yy, x + xx] = OCHRE_HATCH if inloop else INK
        img[mid - a, x + xx] = INK; img[mid + a, x + xx] = INK
    img[mid, x:x + w] = INK
    if loop:
        for X in (x + loop[0], x + loop[1]):
            for yy in range(y, y + h, 2): img[yy, X] = INK
        lx, ly = x + (loop[0] + loop[1]) // 2, y + h - 9
        img[ly + 3, x + loop[0] + 2:x + loop[1] - 2:2] = INK
        img[ly - 1:ly + 8, lx - 13:lx + 13] = PANE
        centred(img, lx, ly, 'loop', INK)
    img[y:y + h, x + w - 1] = KNOB[3]

def page(layout='two', cols=(60, 180, 300, 420), info_inside=False, info_top=False, value_y=166, name_y=184, help_text='grey click: drop layer  red click: edit, loop, main  shift + blue: drive'):
    img = np.zeros((H, W, 3), np.uint8)
    X0, PW = 16, 448
    def corner(pane_y, pane_h, s):                          # info inside the pane, bottom right, on its own backing
        w = text_w(s); x = X0 + PW - 3 - w; y = (pane_y + 3) if info_top else (pane_y + pane_h - 10)
        img[y - 1:y + 8, x - 2:x + w + 2] = (226, 228, 226)
        text(img, x, y, s, (60, 64, 68))
    if layout == 'two' and info_inside:
        P1, P2 = (3, 76), (82, 76)
        pane(img, X0, P1[0], PW, P1[1], 0, loop=(70, 130))
        pane(img, X0, P2[0], PW, P2[1], 1, loop=(110, 150))
        text_up(img, 4, P1[0] + P1[1] - 2, '1 drop here', WHITE)
        text_up(img, 4, P2[0] + P2[1] - 2, '2 drop here', WHITE)
        corner(*P1, '29.4k'); corner(*P2, '+3db +2st 25.0k')
    elif layout == 'two':
        P1, P2 = (3, 70), (83, 70)
        pane(img, X0, P1[0], PW, P1[1], 0, loop=(70, 130))
        pane(img, X0, P2[0], PW, P2[1], 1, loop=(110, 150))
        text_up(img, 4, P1[0] + P1[1] - 2, '1 drop here', WHITE)
        text_up(img, 4, P2[0] + P2[1] - 2, '2 drop here', WHITE)
        s = '29.4k 1.2s m'; text(img, X0 + PW - text_w(s), P1[0] + P1[1] + 2, s, GREY)
        s = '+3db +2st 25.0k 2.0s m'; text(img, X0 + PW - text_w(s), P2[0] + P2[1] + 2, s, GREY)
    else:
        P1 = (3, 150)
        pane(img, X0, P1[0], PW, P1[1], 0, loop=(70, 130))
        text_up(img, 4, P1[0] + P1[1] - 2, '1 drop here', WHITE)
        text(img, X0, P1[0] + P1[1] + 2, '2 drop here', WHITE)
        s = '29.4k 1.2s m'; text(img, X0 + PW - text_w(s), P1[0] + P1[1] + 2, s, GREY)
    VALUE_Y, NAME_Y, HELP_Y = value_y, name_y, 215
    for k, (v, n) in enumerate(zip(['64', '20', '7', '50'], ['freq', 'reso', 'osc2 detune', 'layer mix'])):
        centred(img, cols[k], VALUE_Y, v, KNOB[k], 2)
        centred(img, cols[k], NAME_Y, n, GREY)
    img[HELP_Y - 2:HELP_Y + 9] = (12, 12, 14)
    centred(img, 240, HELP_Y, help_text, GREY)
    return img

if __name__ == '__main__':
    for lay in ('two', 'one'):
        Image.fromarray(page(lay)).resize((960, 448), Image.NEAREST).save(f'mock_layout_{lay}.png')
