#!/usr/bin/env python3
"""packs/PCSE00277/touch.png: the on-screen controls' drawings (the ones of the owner's Rayman Origins port, in this
directory) as one sheet of 4 x 2 cells, in touch_controls.h's OSB_ART_* order. The badges with Xbox names (A, X, B, RT)
are repainted with the Vita's own symbols: there X is the attack, here Cross is the jump.
usage: python3 make.py"""
import os
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
CELL, S = 192, 4
ART = ["btn_jump", "btn_attack", "btn_back", "btn_run", "btn_pause", "stick_base", "stick_knob", "btn_settings"]
BADGE = {"btn_jump": (403.5, 388.5, 64, "cross"), "btn_attack": (412, 390, 63, "square"),   # centre, inner radius (of 512)
         "btn_back": (407.5, 382.5, 66, "circle"), "btn_run": (402.5, 392.5, 74, "R")}


def badge(im, cx, cy, r, sym):
    b = Image.new("RGBA", (512 * S, 512 * S)); d = ImageDraw.Draw(b)
    x, y, r = cx * S, cy * S, r * S
    for i in range(24):   # a navy disc, lighter to the bottom right
        k = i / 23; q = r * (1 - k * 0.55); o = r * 0.2 * k
        d.ellipse((x + o - q, y + o - q, x + o + q, y + o + q), fill=(int(12 + 14 * k), int(24 + 26 * k), int(52 + 48 * k), 255))
    d.ellipse((x - r * .62, y - r * .72, x - r * .32, y - r * .48), fill=(255, 255, 255, 170))
    for grow, black in ((0.09, True), (0, False)):   # the symbol, on its dark outline
        w = r * (0.24 + 2 * grow); s = r * 0.43
        col = {"cross": (150, 205, 255), "square": (255, 165, 215), "circle": (255, 120, 110), "R": (240, 240, 245)}[sym]
        f = (6, 10, 24, 255) if black else col + (255,)
        if sym == "cross":
            for a, c in ((-1, 1), (1, -1)):
                p0, p1 = (x - s, y + a * -s * -1), (x + s, y + c * -s * -1)
                d.line((p0, p1), fill=f, width=int(w))
                for p in (p0, p1): d.ellipse((p[0] - w / 2, p[1] - w / 2, p[0] + w / 2, p[1] + w / 2), fill=f)
        elif sym == "square":
            e = s + w / 2; d.rounded_rectangle((x - e, y - e, x + e, y + e), radius=w * .35, outline=f, width=int(w))
        elif sym == "circle":
            e = s * 1.12 + w / 2; d.ellipse((x - e, y - e, x + e, y + e), outline=f, width=int(w))
        else:
            font = ImageFont.truetype("/usr/share/fonts/noto/NotoSans-Black.ttf", int(r * 1.35))
            d.text((x, y), "R", font=font, fill=f, anchor="mm", stroke_width=int(r * .1) if black else 0, stroke_fill=f)
    return Image.alpha_composite(im, b.resize((512, 512), Image.LANCZOS))


sheet = Image.new("RGBA", (4 * CELL, 2 * CELL))
for i, n in enumerate(ART):
    im = Image.open(os.path.join(HERE, n + ".png")).convert("RGBA")
    if n in BADGE: im = badge(im, *BADGE[n])
    sheet.paste(im.resize((CELL, CELL), Image.LANCZOS), (i % 4 * CELL, i // 4 * CELL))
sheet.save(os.path.join(HERE, "..", "touch.png"), optimize=True)
