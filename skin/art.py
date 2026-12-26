#!/usr/bin/env python3
"""art.py - draws Chord Stage's screen artwork into assets/ (needs Pillow; the PNGs are committed).

    python3 skin/art.py          (from the project folder; uses the SDK's tools/skin_art.py)

Look: a violet stage, the same as the Sounds tile. Spotlight glows, panels under the Q-Link groups, violet
line art that glows.
  page_play.png, page_song.png, page_free.png, page_chords.png, page_feel.png, page_sound.png   1280 x 628 page backgrounds
  sound_strip.png   9 frames, one per Sound: a drawing of the instrument with its name (SOUND page)
  arp_strip.png     5 frames, one per Arp setting: the notes it plays, as dots on a grid (FEEL page)
  form_strip.png    7 frames, one per Song Form: its parts in order (SONG page)
  free_keys.png     an octave of keys (FREE page)
  free_strip.png    13 frames: the lower part of those keys, none or one lit
  free_next.png     13 frames, see-through: none or a green bar on the next chord's key
  zones.png         the keyboard map: bass zone, chord zone, upper zone (CHORDS page)
"""

import math
import os
import random
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
PROJECT = os.path.dirname(HERE)
SDK = os.environ.get("MPC_SDK") or os.path.join(os.path.dirname(PROJECT), "mpc-plugin-builder-sdk")
sys.path.insert(0, os.path.join(SDK, "tools"))
import skin_art as A  # noqa: E402

OUT = os.path.join(PROJECT, "assets")
VIOLET = "ff9b63ff"        # the UI kit's violet accent
VIOLET_DIM = "809b63ff"
VIOLET_FAINT = "339b63ff"
PINK = "ffd77cff"
INK = "ffece6ff"
MUTED = "ffaaa2c4"
BG_TOP, BG_BOT = "ff2e1a5e", "ff140b2a"
PANEL = "b81a1038"

# Where the pictures go on their pages (free rows 3 and 4 of the 4 x 4 grid)
ROWS34_Y, ROWS34_H = 346, 258
STRIP_X, STRIP_W = 183, 918          # SOUND and FEEL pictures, centred
ZONES_X, ZONES_W = 23, 1238          # CHORDS keyboard map, full width


# ---- page backgrounds -----------------------------------------------------------------------------------------
def page_base():
    c = A.Canvas(A.PAGE_W, A.PAGE_H)
    c.gradient(BG_TOP, BG_BOT)
    c.glow(260, -40, 620, "ff7444d8", 1.4)      # two spotlights from above
    c.glow(1020, -40, 620, "ff9a44c8", 1.2)
    c.glow(640, 700, 700, "ff4a2690", 0.9)      # stage floor
    c.vignette(0.25)
    return c


def group_panels(c, rows, cols=range(4)):
    """A panel under each Q-Link group (columns), covering the given rows."""
    r0, r1 = rows
    for col in cols:
        c.panel(A.column_rect(col, r0, r1), radius=14, fill=PANEL, outline="3a9b63ff", top_light="18ffffff", shadow=8)


def display_frame(c, rect, title=None):
    x, y, w, h = rect
    c.panel((x, y, w, h), radius=18, fill="ff160e30", outline="999b63ff", width=1.5, shadow=10)
    c.panel((x + 6, y + 6, w - 12, h - 12), radius=13, fill="00000000", outline="229b63ff")
    if title:
        c.heading(title, x + 16, y - 26, VIOLET, 19)


def pages():
    # PLAY: the NOW / STEP / NEXT display across rows 1-2 (the labels themselves come from skin/make_skin.py)
    c = page_base()
    c.panel((20, 24, 412, 286), radius=18, fill="cc160e30", outline="889b63ff", width=1.5, shadow=10)
    c.panel((446, 24, 815, 286), radius=18, fill="40160e30", outline="dd9b63ff", width=2.0, shadow=12)
    c.glow(855, 175, 360, "ff9a5af0", 2.6)      # spotlight on NEXT
    c.panel((452, 30, 803, 274), radius=14, fill="00000000", outline="2a9b63ff")
    group_panels(c, (2, 3))
    c.save(os.path.join(OUT, "page_play.png"))

    # SONG: two controls in column 1, the PART / NEXT display beside them, the form's picture below
    c = page_base()
    group_panels(c, (0, 1), cols=(0,))
    c.panel((342, 35, 919, 278), radius=18, fill="cc160e30", outline="889b63ff", width=1.5, shadow=10)
    display_frame(c, (ZONES_X - 6, ROWS34_Y - 10, ZONES_W + 12, ROWS34_H + 20))
    c.save(os.path.join(OUT, "page_song.png"))

    # FREE: four controls in columns 1-2, the NOW / BPM display beside them, the keyboard below
    c = page_base()
    group_panels(c, (0, 1), cols=(0, 1))
    c.panel((662, 35, 599, 278), radius=18, fill="cc160e30", outline="889b63ff", width=1.5, shadow=10)
    display_frame(c, (ZONES_X - 6, ROWS34_Y - 10, ZONES_W + 12, ROWS34_H + 20))
    c.save(os.path.join(OUT, "page_free.png"))

    for name in ("chords", "feel", "sound"):
        c = page_base()
        group_panels(c, (0, 1))
        rect = (ZONES_X - 6, ROWS34_Y - 10, ZONES_W + 12, ROWS34_H + 20) if name == "chords" else \
               (STRIP_X - 6, ROWS34_Y - 10, STRIP_W + 12, ROWS34_H + 20)
        display_frame(c, rect)
        c.save(os.path.join(OUT, "page_%s.png" % name))



# ---- the Restart button on PLAY (off = waiting, on = the instant it's tapped) -----------------------------------
RESTART_W, RESTART_H = 168, 56


def restart_button(pressed):
    c = A.Canvas(RESTART_W, RESTART_H)
    fill, outline, ink = ("ff9b63ff", "ffd7c2ff", "ffffffff") if pressed else ("ff2a1a52", "cc9b63ff", INK)
    c.panel((2, 2, RESTART_W - 4, RESTART_H - 4), radius=12, fill=fill, outline=outline, width=1.5)
    # a circular arrow
    cx, cy, r = 32, RESTART_H / 2, 11
    pts = [(cx + r * math.cos(math.radians(a)), cy + r * math.sin(math.radians(a))) for a in range(-60, 241, 10)]
    c.line(pts, ink, 2.6)
    ex, ey = pts[0]
    c.polygon([(ex + 6, ey - 1), (ex - 5, ey - 5), (ex - 1, ey + 6)], fill=ink)
    c.text("RESTART", 54, RESTART_H / 2, size=21, colour=ink, weight="SemiBold", anchor="lm", spacing=1.0)
    c.save(os.path.join(OUT, "restart_%s.png" % ("on" if pressed else "off")))


# ---- drawing helpers ------------------------------------------------------------------------------------------
LW, GL = 2.4, 6.0


def frame_canvas(w=STRIP_W, h=ROWS34_H):
    c = A.Canvas(w, h)
    c.gradient("ff1c1240", "ff100a24")
    c.glow(w * 0.28, h * 0.5, 300, "ff5a34b0", 0.9)
    return c


def keys(c, x, y, w, h, n_white, lit=(), lit_colour=VIOLET, colour=VIOLET):
    kw = w / n_white
    for i in range(n_white):
        fill = "ff3b2470" if i in lit else "ff120c24"
        c.panel((x + i * kw + 2, y, kw - 4, h), radius=5, fill=fill, outline=lit_colour if i in lit else VIOLET_DIM, width=1.4)
    for i in range(n_white - 1):
        if i % 7 in (0, 1, 3, 4, 5):
            bx = x + (i + 1) * kw - kw * 0.3
            c.panel((bx, y, kw * 0.6, h * 0.6), radius=4, fill="ff050310", outline=VIOLET_DIM, width=1.2)


def sine(c, x0, x1, y, amp, cycles, colour=VIOLET, width=LW, glow=GL, phase=0.0):
    pts = [(x0 + (x1 - x0) * i / 160, y + amp * math.sin(2 * math.pi * cycles * i / 160 + phase)) for i in range(161)]
    c.line(pts, colour, width, glow=glow)


def saw(c, x0, x1, y, amp, cycles, colour=VIOLET, width=LW, glow=GL):
    pts = []
    step = (x1 - x0) / cycles
    for k in range(cycles):
        a = x0 + k * step
        pts += [(a, y + amp), (a + step, y - amp)]
        if k < cycles - 1:
            pts.append((a + step, y + amp))
    c.line(pts, colour, width, glow=glow)


def label(c, name, desc, x=430):
    c.text(name, x, 70, size=56, colour=INK, weight="SemiBold", glow=6)
    c.text(desc, x, 150, size=26, colour=MUTED)


# ---- the nine sounds --------------------------------------------------------------------------------------------
def draw_epiano(c):
    keys(c, 60, 140, 300, 90, 8, lit=(2, 4))
    for i, L in enumerate((240, 200, 165, 135, 110)):       # tines
        y = 40 + i * 19
        c.line([(80, y), (80 + L, y)], VIOLET, 3.0, glow=GL)
        c.dot(80 + L, y, 4, PINK, glow=6)


def draw_pad(c):
    for k, (amp, ph, col) in enumerate(((46, 0.0, VIOLET), (36, 1.2, PINK), (26, 2.4, VIOLET_DIM))):
        sine(c, 50, 370, 130, amp, 1.5, col, 3.0 - k * 0.5, 10.0, ph)


def draw_strings(c):
    for i in range(4):                                       # strings, slightly fanned
        c.line([(150 + i * 22, 30), (130 + i * 30, 230)], VIOLET, 2.0, glow=4)
    c.line([(50, 150), (370, 95)], PINK, 4.0, glow=8)        # bow
    c.line([(54, 162), (374, 107)], VIOLET_DIM, 1.6)
    sine(c, 230, 380, 190, 10, 5, VIOLET_DIM, 1.6, 3.0)


def draw_organ(c):
    heights = (120, 150, 90, 170, 60, 130, 40, 100, 75)
    for i, h in enumerate(heights):                          # drawbars
        x = 70 + i * 34
        c.panel((x, 40, 16, h), radius=4, fill="ff1d1238", outline=VIOLET_DIM, width=1.2)
        c.panel((x - 6, 40 + h, 28, 26), radius=6, fill="ff3b2470", outline=VIOLET, width=1.8)


def draw_piano(c):
    pts = [(60, 220), (60, 60)]                             # grand piano lid seen from above
    pts += [(60 + 300 * t, 60 - 0 * t) for t in (0.0, 0.4)]
    pts += [(180 + 130 * math.sin(math.pi * t / 2), 60 + 160 * (1 - math.cos(math.pi * t / 2))) for t in [i / 20 for i in range(21)]]
    pts += [(310, 220)]
    c.polygon(pts, fill="ff120c24", outline=VIOLET, width=LW, glow=GL)
    keys(c, 60, 196, 250, 40, 10)
    for i in range(6):
        c.line([(90 + i * 30, 80), (90 + i * 34, 185)], VIOLET_FAINT, 1.2)


def draw_synkeys(c):
    saw(c, 50, 380, 95, 45, 5)
    pts = [(50, 225)] + [(50 + 330 * i / 60, 225 - 85 * math.exp(-i / 12)) for i in range(61)]
    c.line(pts, PINK, 3.0, glow=8)                           # the filter snapping shut
    c.text("cutoff", 60, 236, size=20, colour=MUTED)


def draw_wurli(c):
    keys(c, 60, 160, 300, 70, 8, lit=(3,))
    pts = [(50 + 330 * i / 200, 90 + max(-38, min(38, 60 * math.sin(2 * math.pi * 3 * i / 200)))) for i in range(201)]
    c.line(pts, VIOLET, 3.0, glow=GL)                        # a softly clipped, reedy wave


def draw_bell(c):
    cx = 200
    pts = [(cx - 30, 40), (cx + 30, 40)]
    pts += [(cx + 30 + 70 * (t ** 1.6), 40 + 150 * t) for t in [i / 20 for i in range(1, 21)]]
    pts += [(cx - 100, 190)] + [(cx - 30 - 70 * (t ** 1.6), 40 + 150 * t) for t in [1 - i / 20 for i in range(1, 20)]]
    c.polygon(pts, fill="ff160e2c", outline=VIOLET, width=LW, glow=GL)
    c.dot(cx, 205, 10, PINK, glow=10)
    for a, r in ((-0.6, 150), (-0.3, 175), (0.3, 175), (0.6, 150)):   # rings
        c.line([(cx + r * math.sin(a), 120 - r * math.cos(a) * 0.6), (cx + (r + 22) * math.sin(a), 120 - (r + 22) * math.cos(a) * 0.6)], VIOLET_DIM, 2.0, glow=4)


def draw_synpad(c):
    for k in range(3):
        saw(c, 50, 380, 80 + k * 50, 22, 4 + k, (VIOLET, PINK, VIOLET_DIM)[k], 2.4 - k * 0.4, 6.0)
    c.line([(50, 235), (380, 205)], VIOLET_DIM, 1.6)          # the filter opening up


SOUNDS = [
    ("E.Piano", "Rhodes-style electric piano", draw_epiano),
    ("Pad", "soft, warm synth pad", draw_pad),
    ("Strings", "string ensemble, gentle vibrato", draw_strings),
    ("Organ", "drawbar organ", draw_organ),
    ("Piano", "soft acoustic-style piano", draw_piano),
    ("Syn Keys", "plucky synth keys", draw_synkeys),
    ("Wurli", "reedy, slightly driven e-piano", draw_wurli),
    ("Bell EP", "glassy 80s bell piano", draw_bell),
    ("Syn Pad", "wide saw pad that opens up", draw_synpad),
]


def sound_strip():
    frames = []
    for name, desc, draw in SOUNDS:
        c = frame_canvas()
        draw(c)
        label(c, name, desc)
        frames.append(c.image())
    A.film_strip(frames, os.path.join(OUT, "sound_strip.png"))


# ---- the arpeggiator -------------------------------------------------------------------------------------------
def arp_strip():
    names = ["Off", "Up", "Down", "UpDown", "Random"]
    chord = [0, 1, 2, 3]                  # 4 notes of a chord, low to high
    seqs = {
        "Up": [0, 1, 2, 3, 0, 1, 2, 3],
        "Down": [3, 2, 1, 0, 3, 2, 1, 0],
        "UpDown": [0, 1, 2, 3, 2, 1, 0, 1],
        "Random": [2, 0, 3, 1, 3, 0, 2, 1],
    }
    frames = []
    gx, gy, gw, gh = 60, 40, 520, 180      # the note grid
    for name in names:
        c = frame_canvas()
        for i in range(9):                  # beat lines
            x = gx + gw * i / 8
            c.line([(x, gy), (x, gy + gh)], "3a9b63ff" if i % 2 else "669b63ff", 1.2)
        for r in range(4):
            y = gy + gh - (r + 0.5) * gh / 4
            c.line([(gx, y), (gx + gw, y)], "1f9b63ff", 1.0)
        if name == "Off":                    # the chord played together (or strummed: a small roll)
            for k, n in enumerate(chord):
                y = gy + gh - (n + 0.5) * gh / 4
                c.panel((gx + 10 + k * 8, y - 12, 220, 24), radius=12, fill="ff3b2470", outline=VIOLET, width=1.8)
            c.text("plays the chord", 610, 70, size=44, colour=INK, weight="SemiBold", glow=6)
            c.text("Strum rolls it note by note", 610, 140, size=24, colour=MUTED)
        else:
            pts = []
            for i, n in enumerate(seqs[name]):
                x = gx + gw * (i + 0.5) / 8
                y = gy + gh - (n + 0.5) * gh / 4
                pts.append((x, y))
            c.line(pts, VIOLET_DIM, 1.6)
            for x, y in pts:
                c.panel((x - 24, y - 12, 48, 24), radius=12, fill="ff3b2470", outline=VIOLET, width=1.8)
                c.dot(x, y, 4, PINK, glow=8)
            c.text("Arp " + name, 610, 70, size=44, colour=INK, weight="SemiBold", glow=6)
            c.text("one note per Arp Rate step", 610, 140, size=24, colour=MUTED)
        frames.append(c.image())
    A.film_strip(frames, os.path.join(OUT, "arp_strip.png"))


# ---- the keyboard map ------------------------------------------------------------------------------------------
def zones():
    c = frame_canvas(ZONES_W, ROWS34_H)
    n = 29                                 # four octaves of white keys
    x0, y0, w, h = 40, 112, ZONES_W - 80, 118
    kw = w / n
    zone = [(0, 7, "BASS", "below Bass Split", "ff6a3aa0"), (7, 21, "CHORDS", "one key = one chord", VIOLET),
            (21, n, "UPPER", "Split and up: melody or chords", PINK)]
    for a, b, title, desc, col in zone:
        c.panel((x0 + a * kw - 2, y0 - 14, (b - a) * kw + 4, h + 28), radius=12, fill="00000000", outline=col, width=2.0)
        c.text(title, x0 + (a + b) / 2 * kw, 22, size=30, colour=INK, weight="SemiBold", anchor="ma", glow=5)
        c.text(desc, x0 + (a + b) / 2 * kw, 58, size=22, colour=MUTED, anchor="ma")
    keys(c, x0, y0, w, h, n, lit=(9, 11, 13), lit_colour=PINK)
    c.save(os.path.join(OUT, "zones.png"))


# ---- Song Form: the parts in order ----------------------------------------------------------------------------
def form_strip():
    main = ("MAIN", "x Repeats", "")
    forms = [                               # the order of kForms in src/theory.h
        ("Off", "the progression loops", [("MAIN", "loops", "")]),
        ("Step Down", "repeat, then once a whole step lower", [main, ("MAIN", "whole step down", "d")]),
        ("Step Up", "repeat, then once a whole step higher", [main, ("MAIN", "whole step up", "u")]),
        ("Lift Twice", "repeat, then up a half step, and again", [main, ("MAIN", "half step up", "u"), ("MAIN", "another half", "uu")]),
        ("Up a 4th", "repeat, then once in the key a 4th higher", [main, ("MAIN", "up a 4th", "uu")]),
        ("Bridge", "repeat, then a 4-chord bridge", [main, ("BRIDGE", "4 chords", "b")]),
        ("Full Song", "repeat, bridge, a step down, then home", [main, ("BRIDGE", "4 chords", "b"), ("MAIN", "whole step down", "d"), ("MAIN", "home", "")]),
    ]
    frames = []
    for name, desc, parts in forms:
        c = frame_canvas(ZONES_W, ROWS34_H)
        c.text(name, 40, 14, size=38, colour=INK, weight="SemiBold", glow=6)
        c.text(desc, 330, 28, size=24, colour=MUTED)
        w, gap = 262, 36
        for i, (title, sub, k) in enumerate(parts):
            x = 40 + i * (w + gap)
            y = 118 + {"d": 18, "u": -16, "uu": -34}.get(k, 0)
            c.panel((x, y, w, 92), radius=14, fill="ff3b2470" if k != "b" else "ff4a2350", outline=PINK if k == "b" else VIOLET, width=2.0)
            c.text(title, x + w / 2, y + 10, size=30, colour=INK, weight="SemiBold", anchor="ma")
            c.text(sub, x + w / 2, y + 52, size=22, colour=MUTED, anchor="ma")
            if i:                            # an arrow from the part before
                c.polygon([(x - gap + 10, 154), (x - gap + 10, 174), (x - gap + 25, 164)], fill=VIOLET)
        frames.append(c.image())
    A.film_strip(frames, os.path.join(OUT, "form_strip.png"))


# ---- Free Play: an octave of keys, the one just played lit, a green bar on the next one -------------------------
FREE_TOP, FREE_NEXT_TOP = 76, 136      # where the two strips start: a full-height strip is over 12 MB on the MPC
GREEN = "ff4ade80"


def free_rects():                      # key 0..11 = C..B: x, y, w, h, black?
    x0, y0, h, kw = 10, 12, ROWS34_H - 24, (ZONES_W - 20) / 7
    out = []
    for i, white in enumerate((0, None, 1, None, 2, 3, None, 4, None, 5, None, 6)):
        if white is not None:
            out.append((x0 + white * kw + 2, y0, kw - 4, h, False))
        else:
            out.append((out[-1][0] - 2 + kw * 0.7, y0, kw * 0.6, h * 0.6, True))
    return out


def free_strips():
    rects, lit_frames, next_frames = free_rects(), [], []
    for k in range(13):                # frame 0 = none, frame k = key k
        c = frame_canvas(ZONES_W, ROWS34_H)
        for black in (False, True):
            for i, (x, y, w, h, b) in enumerate(rects):
                if b == black:
                    on = i == k - 1
                    c.panel((x, y, w, h), radius=5, fill="ff5a35a8" if on else "ff050310" if b else "ff120c24", outline=PINK if on else VIOLET_DIM, width=2.0 if on else 1.4)
        img = c.image()
        if k == 0:
            img.save(os.path.join(OUT, "free_keys.png"))
        top = round(img.height * FREE_TOP / ROWS34_H)
        lit_frames.append(img.crop((0, top, img.width, img.height)))
        c = A.Canvas(ZONES_W, ROWS34_H)
        if k:
            x, y, w, h, b = rects[k - 1]
            c.panel((x + 8, y + h - 13, w - 16, 8), radius=4, fill=GREEN, outline=GREEN, width=1.0)
        img = c.image()
        top = round(img.height * FREE_NEXT_TOP / ROWS34_H)
        next_frames.append(img.crop((0, top, img.width, img.height)))
    A.film_strip(lit_frames, os.path.join(OUT, "free_strip.png"))
    A.film_strip(next_frames, os.path.join(OUT, "free_next.png"))


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    pages()
    sound_strip()
    arp_strip()
    zones()
    form_strip()
    free_strips()
    restart_button(False)
    restart_button(True)
    for f in sorted(os.listdir(OUT)):
        print("wrote", os.path.join("assets", f))
