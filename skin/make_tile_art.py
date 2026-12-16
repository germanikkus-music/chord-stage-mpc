"""Draws skin/tile_art.png: the background for Chord Stage's Sounds mode tile and Track Edit icon.

A violet stage with two spotlight beams falling on a piano keyboard, one chord (C E G) lit on the
keys. The SDK's tools/make_tile.py then adds the name, rounded corners and the round icon:

    python3 skin/make_tile_art.py
    python3 ../mpc-plugin-builder-sdk/tools/make_tile.py . --background skin/tile_art.png

Needs Pillow (pip install pillow), like make_tile.py. Drawn at 4x (1080 x 440) for clean edges.
"""
import os
from PIL import Image, ImageDraw, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
W, H = 1080, 440


def lerp(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(len(a)))


def main():
    img = Image.new("RGBA", (W, H))
    px = img.load()
    top, mid, bot = (38, 14, 92), (110, 52, 210), (196, 60, 170)   # indigo -> violet -> magenta
    for y in range(H):
        for x in range(W):
            t = y / H
            c = lerp(top, mid, t / 0.6) if t < 0.6 else lerp(mid, bot, (t - 0.6) / 0.4)
            # a little darker at the sides, like stage wings
            side = abs(x / W - 0.5) * 2
            k = 1.0 - 0.35 * side ** 2
            px[x, y] = (int(c[0] * k), int(c[1] * k), int(c[2] * k), 255)

    # Two spotlight beams from the top, crossing on the keyboard
    beams = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(beams)
    for x0, x1 in ((180, 560), (900, 520)):
        d.polygon([(x0 - 30, -10), (x0 + 30, -10), (x1 + 210, H), (x1 - 210, H)], fill=(255, 230, 255, 70))
    beams = beams.filter(ImageFilter.GaussianBlur(28))
    img = Image.alpha_composite(img, beams)

    # Keyboard along the bottom: 18 white keys, black keys, C E G lit
    kb_top, kb_h = 300, 140
    n_white = 18
    kw = W / n_white
    keys = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    kd = ImageDraw.Draw(keys)
    lit_white = {7, 9, 11}          # C E G (the 8th, 10th and 12th white keys from the left: C4 E4 G4)
    glow = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow)
    for i in range(n_white):
        x = i * kw
        lit = i in lit_white
        fill = (176, 128, 255, 255) if lit else (245, 242, 250, 235)
        kd.rounded_rectangle([x + 3, kb_top, x + kw - 3, kb_top + kb_h], radius=10, fill=fill)
        if lit:
            gd.rounded_rectangle([x - 6, kb_top - 18, x + kw + 6, kb_top + kb_h], radius=16, fill=(170, 110, 255, 255))
    glow = glow.filter(ImageFilter.GaussianBlur(18))
    for i in range(n_white - 1):
        if i % 7 in (0, 1, 3, 4, 5):   # black keys after C D F G A
            x = (i + 1) * kw
            kd.rounded_rectangle([x - kw * 0.3, kb_top, x + kw * 0.3, kb_top + kb_h * 0.6], radius=7, fill=(28, 16, 48, 255))
    img = Image.alpha_composite(img, glow)
    img = Image.alpha_composite(img, keys)

    # Soften the keyboard's top edge into the stage
    fade = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    fd = ImageDraw.Draw(fade)
    for y in range(kb_top - 40, kb_top + 30):
        a = int(110 * (1 - abs(y - kb_top) / 40)) if abs(y - kb_top) < 40 else 0
        fd.line([(0, y), (W, y)], fill=(40, 10, 80, max(0, a)))
    img = Image.alpha_composite(img, fade)

    out = os.path.join(HERE, "tile_art.png")
    img.convert("RGB").save(out)
    print("wrote", out)


if __name__ == "__main__":
    main()
