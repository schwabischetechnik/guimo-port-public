#!/usr/bin/env python3
"""Draw the LiveArea images from scratch (no game artwork; needs Pillow)."""
import os
from PIL import Image, ImageDraw, ImageFont
D = os.path.join(os.path.dirname(os.path.abspath(__file__)), "sce_sys")
F = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
def art(w, h, size, y, out):
    im = Image.new("RGB", (w, h)); d = ImageDraw.Draw(im)
    for r in range(h):
        d.line((0, r, w, r), fill=(10, 60 - 45 * r // h, 30 - 20 * r // h))
    f = ImageFont.truetype(F, size)
    d.text((w // 2 + size // 14, y + size // 14), "Guimo", (0, 0, 0), f, anchor="mm")
    d.text((w // 2, y), "Guimo", (120, 220, 90), f, anchor="mm")
    d.text((w // 2, y + size), "PS Vita port", (200, 210, 200), ImageFont.truetype(F, max(12, size // 3)), anchor="mm")
    im.quantize(256, dither=0).save(os.path.join(D, out))
art(128, 128, 36, 52, "icon0.png")
art(280, 158, 64, 64, "livearea/contents/startup.png")
art(840, 500, 120, 110, "livearea/contents/bg.png")
