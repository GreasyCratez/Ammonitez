"""Ammonitez's two pages as stomp3d scenes, in flat page positions: an upright, hand-painted sea-green pedal with its
Q-Link deck beside it, and MORE: the deck's other three columns beside a painted panel. make_skin.py --scene exports them,
tools/stomp3d/bake.py bakes tools/chassis*/. The control layout and the materials are fixed here; the
lettering, the shell, the border and the paint are our own drawings (inkart.py). MIT, (c) 2026 GreasyCratez.
"""
import os
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "stomp3d"))
import stomp3d  # noqa: E402
import gc_mark  # noqa: E402
import inkart   # noqa: E402
import skin     # noqa: E402

SEMI = os.path.join(HERE, "fonts", "BarlowSemiCondensed-SemiBold.ttf")
BOLD = os.path.join(HERE, "fonts", "TitilliumWeb-Bold.ttf")

INK = inkart.INK
MINT, PALE = (92, 224, 178), (206, 244, 228)
GLASS = (4, 12, 13)
SEA = dict(dark=(0, 128, 104), mid=(0, 190, 153), light=(34, 224, 188))
DEEP = dict(dark=(5, 22, 26), mid=(9, 40, 43), light=(18, 66, 66))
NAVY = (4, 26, 66)
ICE = (170, 238, 255)
CORAL = (255, 84, 96)

BLACK = (9, 9, 10)
KNOB_STYLES = {
    "inlay": dict(shape="ribbed", height=.80, skirt=(3, 3, 4), cap_color=(44, 194, 156), skirt_rough=.26, coat=0.0, spec=.02, cap_rough=.28, flutes=26, depth=.05),
    "inlaylow": dict(shape="ribbed", height=.30, skirt=(3, 3, 4), cap_color=(44, 194, 156), skirt_rough=.26, coat=0.0, spec=.02, cap_rough=.28, flutes=26, depth=.05),
    "peg": dict(shape="peg", height=.36, skirt=(20, 21, 23), rough=.42, coat=.15),
}
_WHITE = (244, 250, 248)
POINTERS = {"inlay": dict(color=(8, 10, 11), edge=(8, 60, 46, 90), width=5.2, r0=.04, wall=(_WHITE, 3.6)),
            "inlaylow": dict(color=(8, 10, 11), edge=(8, 60, 46, 90), width=4.4, r0=.04, wall=(_WHITE, 3.0)),
            "peg": dict(color=(226, 238, 234), edge=(0, 0, 0, 220), width=2.6, size=60)}

PEDAL = (34, 25, 456, 572)
DECK = (512, 25, 734, 572)
MORE = (34, 25, 600, 572)
PAINTING = (656, 25, 590, 572)


def fx(u):
    return PEDAL[0] + PEDAL[2] * u


def fy(v):
    return PEDAL[1] + PEDAL[3] * v


# the face: parameter -> (x, y, size, style), label below at y
BIG, TRIM = 68, 36
R1, R2, RT = fy(.128), fy(.352), fy(.842)
FACE = {"Window": (fx(.128), R1, BIG, "inlay"), "Glitch": (fx(.38), R1, BIG, "inlay"), "Bend": (fx(.63), R1, BIG, "inlay"), "Erode": (fx(.872), R1, BIG, "inlay"),
        "Seek": (fx(.128), R2, BIG, "inlay"), "Fade": (fx(.63), R2, BIG, "inlay"), "Threshold": (fx(.872), R2, BIG, "inlay"),
        "Input": (fx(.36), RT, TRIM, "peg"), "Blend": (fx(.515), RT, TRIM, "peg"), "Output": (fx(.67), RT, TRIM, "peg")}
MODE_AT = (fx(.345), fy(.338))
RATE_AT = (fx(.128), fy(.548))
FLIP_AT = (fx(.872), fy(.835))
LED_Y = fy(.522)
LED_X = [fx(.315 + .0565 * i) for i in range(8)]
EYE_AT = (fx(.872), LED_Y)
SHELL_AT, SHELL_R = (fx(.455), fy(.670)), 83
LEAF_AT = (fx(.868), fy(.690))

# decks: four rows (knob, name, value) under a column title
COL_X = (608, 789, 969, 1150)
MORE_X = (138, 334, 530)
TITLE_Y, FRAME_Y0, FRAME_Y1 = 103, 95, 590
ROW_KNOB = (162, 277, 392, 507)
ROW_NAME, ROW_VAL = tuple(y + 38 for y in ROW_KNOB), tuple(y + 67 for y in ROW_KNOB)
FRAME_W = 162
HEADS = {"deck": ("find", "break", "level", "hold"), "more": ("tape", "motion", "sound")}


def _paint(page, areas):
    """The enamel of every slab on one page-size picture."""
    im = Image.new("RGB", (stomp3d.W * 2, stomp3d.HT * 2), (8, 30, 34))
    for (x, y, w, h), pal, seed, kw in areas:
        im.paste(inkart.enamel(w + 8, h + 8, seed, pal["dark"], pal["mid"], pal["light"], **kw), (int((x - 4) * 2), int((y - 4) * 2)))
    page.paint = im


def _scene(slabs, streaks, sy=-.0136):
    return stomp3d.Scene(slabs=slabs, styles=KNOB_STYLES, camera=dict(zoom=1.012, sy=sy, tilt=16.0), streaks=streaks, lens_off=(196, 214, 210))


def _slab(id, rect, height, seed_wall=NAVY, **kw):
    return dict(id=id, rect=list(rect), height=height, radius=11, color=SEA["mid"], finish="gloss", bevel=.05, paint=True, wall=list(seed_wall),
                under_coat=True, pour=.0009, ink_glow=.06, finish_opts=dict(rough=.42, coat=.9, spec=.35, bump=.01), **kw)


def _shell(pr, at, R, fill, seed, slab=True, tilt=0.0):
    im, half = inkart.ammonite(R, seed, fill, tilt=tilt)
    pr.paste(im, at[0] - half, at[1] - half)


def pedal_print(sc):
    pr = sc.print
    w = inkart.write
    leaf = inkart.leaf(104, 92, seed=8)
    pr.paste(leaf, LEAF_AT[0] - 54, LEAF_AT[1] - 50)
    _shell(pr, SHELL_AT, SHELL_R, INK, 5)
    inkart.border(pr.d, PEDAL, INK, seed=3, width=2.1)
    for i, (p, t) in enumerate((("Window", "window"), ("Glitch", "glitch"), ("Bend", "bend"), ("Erode", "erode"), ("Seek", "seek"), ("Fade", "fade"), ("Threshold", "threshold"))):
        x, y, d, _ = FACE[p]
        w(pr, (x - (4 if t == "threshold" else 0), y + d / 2 + 16), t, 23, seed=20 + i, pen=2.3)
    for i, t in enumerate(("input", "blend", "output")):
        x, y, d, _ = FACE[t.capitalize()]
        w(pr, (x, y + d / 2 + 14), t, 21, seed=40 + i, pen=2.1)
    for i, t in enumerate(("fixed", "sweep", "random")):
        at = (MODE_AT[0], MODE_AT[1] + 31 + 16.5 * i)
        w(pr, at, t, 19, seed=50 + i, pen=1.95, check=False)
        pr.note(t, (at[0] - inkart.width_of(t, 19) / 2, at[1] - 7, at[0] + inkart.width_of(t, 19) / 2, at[1] + 7), 19, INK)
    w(pr, (RATE_AT[0], RATE_AT[1] + 38), "48*24*12", 20, seed=60, pen=2.0)
    w(pr, (FLIP_AT[0] - 7, fy(.935)), "bypass", 21, seed=70, pen=2.1)


def _frames(pr, xs, heads, seed):
    for i, (x, t) in enumerate(zip(xs, heads)):
        r = (x - FRAME_W / 2, FRAME_Y0, FRAME_W, FRAME_Y1 - FRAME_Y0)
        inkart.border(pr.d, r, MINT, seed=seed + i, inset=0, width=1.6, curls=False, gap_at=(x - inkart.width_of(t, 27) / 2 - 8, x + inkart.width_of(t, 27) / 2 + 8))
        inkart.write(pr, (x, TITLE_Y), t, 27, MINT, pen=2.7, seed=seed + 20 + i)


def deck_print(sc):
    pr = sc.print
    inkart.write(pr, (DECK[0] + 168, 63), "ammonitez", 52, MINT, pen=4.7, seed=77, wide=True)
    _shell(pr, (DECK[0] + 334, 58), 16, MINT, 9)
    pr.mark(gc_mark, 1180, 57, 92, PALE)
    _frames(pr, COL_X, HEADS["deck"], 80)


def more_print(sc):
    pr = sc.print
    inkart.write(pr, (MORE[0] + 132, 58), "ammonitez", 40, MINT, pen=3.8, seed=78, wide=True)
    inkart.write(pr, (MORE[0] + 470, 60), "the slow controls", 23, PALE, pen=2.3, seed=79, wide=True)
    _frames(pr, MORE_X, HEADS["more"], 90)
    x, y, w, h = PAINTING
    pr.paste(inkart.leaf(150, 120, seed=21), x + w - 206, y + h - 236)
    pr.paste(inkart.leaf(70, 56, seed=5), x + 440, y + 50)
    _shell(pr, (x + w * .415, y + h * .56), 152, INK, 17)
    _shell(pr, (x + w * .235, y + h * .165), 24, INK, 23, tilt=20)
    _shell(pr, (x + w * .12, y + h * .84), 21, INK, 31, tilt=-30)
    inkart.border(pr.d, PAINTING, INK, seed=11, inset=11, width=2.1)
    pr.mark(gc_mark, x + w - 92, y + h - 50, 0 + 104, INK)


def build(page, widgets):
    if page == "pedal":
        sc = _scene([_slab("pedal", PEDAL, .76), _slab("deck", DECK, .34)],
                    [dict(x=PEDAL[0] + 21, y0=PEDAL[1] + 50, y1=PEDAL[1] + 520, w=3.2, power=90),
                     dict(x=PEDAL[0] + 271, y0=PEDAL[1] + 20, y1=PEDAL[1] + 545, w=6, color=(120, 200, 255), power=24),
                     dict(x=PEDAL[0] + 449, y0=PEDAL[1] + 60, y1=PEDAL[1] + 520, w=2.8, power=90)])
        _paint(sc.print, [(PEDAL, SEA, 3, {}), (DECK, DEEP, 4, dict(edge=.35, amount=.7))])
        pedal_print(sc)
        deck_print(sc)
    else:
        sc = _scene([_slab("more", MORE, .34), _slab("painting", PAINTING, .34)],
                    [dict(x=PAINTING[0] + 27, y0=PAINTING[1] + 40, y1=PAINTING[1] + 510, w=3.4, power=90),
                     dict(x=PAINTING[0] + 330, y0=PAINTING[1] + 10, y1=PAINTING[1] + 560, w=11, color=(120, 200, 255), power=30),
                     dict(x=PAINTING[0] + 566, y0=PAINTING[1] + 50, y1=PAINTING[1] + 500, w=3.0, power=90)], sy=-.0175)
        _paint(sc.print, [(MORE, DEEP, 6, dict(edge=.35, amount=.7)), (PAINTING, SEA, 7, dict(centre=(.45, .42)))])
        more_print(sc)
    for w in widgets:
        if w.get("label"):
            inkart.write(sc.print, w["label_at"], w["label"], 23, PALE, pen=2.3, seed=int(w["label_at"][0] + w["label_at"][1]))
    skin.scene(sc, widgets, SEMI, window=GLASS, rim=(38, 92, 84), key=(16, 40, 42))
    return sc
