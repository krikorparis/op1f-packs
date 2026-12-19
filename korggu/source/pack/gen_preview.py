#!/usr/bin/env python3
# gen_preview.py: render_preview's PPM frames into a sheet (preview_sheet.png, the six states at 2x) and a film
# (preview_tuning.gif: a low E tuned up to pitch). python3 gen_preview.py frames_dir out_dir
import sys, os, glob
from PIL import Image, ImageDraw
src, out = sys.argv[1], sys.argv[2]
names = [("1_idle", "idle: no note (attract mode)"), ("2_e2_flat", "E2, 18.4 cents flat"), ("3_a4_tuned", "A4 in tune: lock + burst"),
         ("4_solfege", "DO RE MI, A4=442, TRSP +2, MUTE"), ("5_off", "switched off"), ("6_no_input", "INPUT: no mic / line")]
W, H, S = 480, 224, 2
sheet = Image.new("RGB", (2 * W * S + 30, 3 * (H * S + 34) + 10), (28, 28, 28))
d = ImageDraw.Draw(sheet)
for i, (n, label) in enumerate(names):
    im = Image.open(os.path.join(src, n + ".ppm")).resize((W * S, H * S), Image.NEAREST)
    x, y = 10 + (i % 2) * (W * S + 10), 10 + (i // 2) * (H * S + 34)
    sheet.paste(im, (x, y + 22))
    d.text((x, y + 4), label, fill=(220, 220, 220))
sheet.save(os.path.join(out, "preview_sheet.png"))
frames = [Image.open(f).convert("P", palette=Image.ADAPTIVE, colors=64) for f in sorted(glob.glob(os.path.join(src, "film_*.ppm")))]
frames[0].save(os.path.join(out, "preview_tuning.gif"), save_all=True, append_images=frames[1:], duration=33, loop=0)
print("preview_sheet.png, preview_tuning.gif")
