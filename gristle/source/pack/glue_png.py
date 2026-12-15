# glue_png.py: turns glue_test's raw frames (RGB565, 480 x 224) into PNG previews, 2x, and a sheet of them.
import sys, numpy as np
from PIL import Image
names = sys.argv[1:] or ['page_main', 'page_clip', 'page_shift', 'page_shift_vcf', 'page_off', 'page_low', 'page_bias_0', 'page_bias_100', 'page_sync', 'page_shift_sync']   # v0.1.4: outlines at low DEPTH / BIAS; the clock lock
ims = []
for n in names:
    a = np.fromfile(n + '.raw', np.uint16).reshape(224, 480).astype(np.uint32)
    rgb = np.stack([((a >> 11) & 31) * 255 // 31, ((a >> 5) & 63) * 255 // 63, (a & 31) * 255 // 31], -1).astype(np.uint8)
    im = Image.fromarray(rgb).resize((960, 448), Image.NEAREST); im.save('preview_' + n + '.png'); ims.append(im)
sheet = Image.new('RGB', (960, 448 * len(ims) + 8 * (len(ims) - 1)), (40, 40, 40))
for i, im in enumerate(ims): sheet.paste(im, (0, i * 456))
sheet.save('preview_sheet.png')
