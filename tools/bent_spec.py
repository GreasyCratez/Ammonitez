"""bent_spec.py - Ammonitez's BENT page: what goes on its board (drawn by tools/bent_board.py, the family's shared board;
this file only says what is on this plugin's board).

The bends are what goes wrong with a tape that is always being cut and wound:
  SPLICE    the joins open: gaps and hard edges       MAGNET   a magnet wanders along the tape
  STRETCH   the tape gives, the pitch sags and surges  CROSS    a second head bleeds in from the other side
  PINCH     the pinch roller sticks                    ADDRESS  the tape is memory, and one address line lies
  LEAK      the loop runs back into the recorder       BEND     the toggle that switches all of it in
Deep sea teal solder mask with foam print, a squid in the copper, REV GC-211.

Q-Links in COLUMNS; bent_board.py stays byte-identical to the family's master (layout registered at run time).
MIT, (c) 2026 GreasyCratez.
"""
import math

from PIL import Image, ImageDraw

import bent_board as bb

bb.MASKS["deepsea"] = dict(sub=(4, 40, 46), pour=(8, 74, 82), hi=(12, 90, 98), hi2=(40, 136, 138), hatch=(22, 108, 114),
                           panel=(3, 26, 32), line=(224, 252, 242), dim=(170, 222, 210), edge=(2, 20, 26), bevel=(36, 122, 126))

_mascot = bb.mascot_mask


def _mascot_mask(kind, x, y, s=1.0):
    if kind != "squid":
        return _mascot(kind, x, y, s)
    m = Image.new("L", (bb.W * bb.K, bb.H * bb.K), 0)
    d = ImageDraw.Draw(m)
    at = lambda px, py: (bb.P(x + px * s), bb.P(y + py * s))  # noqa: E731
    oval = lambda cx, cy, rx, ry, fill=255: d.ellipse([at(cx - rx, cy - ry), at(cx + rx, cy + ry)], fill=fill)  # noqa: E731
    line = lambda pts, wd, fill=255: d.line([at(*p) for p in pts], fill=fill, width=int(bb.P(wd * s)), joint="curve")  # noqa: E731
    cx = 80
    d.polygon([at(cx, -8), at(cx - 46, 34), at(cx - 22, 44), at(cx + 22, 44), at(cx + 46, 34)], fill=255)      # fins
    body = [(cx - 25, 78), (cx - 27, 50), (cx - 18, 20), (cx, -10), (cx + 18, 20), (cx + 27, 50), (cx + 25, 78)]
    d.polygon([at(*p) for p in body], fill=255)
    oval(cx, 80, 26, 17)
    for sx in (-1, 1):                                                                         # big eyes
        oval(cx + sx * 12, 78, 8.5, 8.5, 0)
        oval(cx + sx * 12 + 2, 76, 3.6, 3.6)
        line([(cx + sx * 20, 28), (cx + sx * 36, 33)], 2.4, 0)
    line([(cx - 8, 20), (cx - 10, 46)], 2.2, 0)
    line([(cx + 8, 20), (cx + 10, 46)], 2.2, 0)
    for i in range(6):                                                                         # six arms, curling
        t = (i - 2.5) / 2.5
        pts = []
        for q in range(25):
            u = q / 24
            pts.append((cx + t * 20 + t * 26 * u + 5 * math.sin(u * 7 + i * 1.7) * u, 92 + 44 * u * (1 - .18 * abs(t))))
        for a, b, w in zip(pts, pts[1:], range(24)):
            line([a, b], 6.2 * (1 - w / 24) + 1.8)
    for sx in (-1, 1):                                                                         # two long ones with clubs
        pts = [(cx + sx * (14 + 62 * (q / 24) ** 1.3), 90 + 62 * math.sin(q / 24 * 2.2)) for q in range(25)]
        line(pts, 3.2)
        oval(pts[-1][0], pts[-1][1], 6.5, 9.5)
        oval(pts[-1][0], pts[-1][1] - 2, 1.8, 1.8, 0)
        oval(pts[-1][0], pts[-1][1] + 4, 1.8, 1.8, 0)
    return m, [], []


bb.mascot_mask = _mascot_mask

# ---- the two-column layout -----------------------------------------------------------------------------------------
COL_X = (40, 962)
ROW_Y = (44, 186, 328, 470)


def _slot_box(row, col):
    return COL_X[row], ROW_Y[col], bb.SLOT_W, bb.SLOT_H


def _qlink_rects():
    return ["%d %d %d %d" % (x - 6, ROW_Y[0] - 6, bb.SLOT_W + 12, ROW_Y[3] + bb.SLOT_H - ROW_Y[0] + 12) for x in COL_X]


_layout = bb.control_layout


def _control_layout(ctl, row, col):
    out = _layout(ctl, row, col)
    for wd in out:
        if wd["kind"] == "bseg":
            wd.update(y=wd["y"] - 4, h=48)
    return out


bb.control_layout = _control_layout
bb.slot_box = _slot_box
bb.qlink_rects = _qlink_rects
bb.SLOT_X = list(COL_X)


def qlink_columns(spec):
    return [[c["param"] for c in spec["top"]], [c["param"] for c in spec["bottom"]]]


LPAD = bb.SLOT_W + 14
RPAD = -14


def lpad(k):
    return (COL_X[0] + LPAD, ROW_Y[k] + bb.SLOT_H + 14)


def rpad(k):
    return (COL_X[1] + RPAD, ROW_Y[k] - 14)


def parts(d, lyr):
    _ = lyr
    ink = (224, 252, 242, 255)
    coral, sun = (255, 122, 118, 255), (255, 214, 120, 255)
    d.rounded_rectangle([bb.P(486), bb.P(556), bb.P(954), bb.P(587)], radius=bb.P(10), fill=(3, 26, 32, 255))
    for i, t in enumerate(("RAM 0", "RAM 1", "RAM 2", "RAM 3")):                  # the tape is memory
        bb.dip(d, 500 + 92 * i, 116, 8, 66, 40, (t,), socket=False, print_size=13)
    for xy, t, c in (((640, 162), "ONE SECOND OF TAPE", ink), ((452, 74), "open join", coral), ((562, 447), "sags", ink), ((884, 498), "sticks", sun), ((862, 290), "bleed", ink)):
        bb.silk_text(d, xy, t, 17, fill=c, bold=True, anchor="mm")
    pts = [(bb.P(446 + 5 * k), bb.P(212 + 15 * math.sin(k / 63 * 25) * math.exp(-((k - 30) / 18) ** 2))) for k in range(64)]     # a grain, in silkscreen
    d.line(pts, fill=coral, width=int(bb.P(2.4)))
    bb.dip(d, 494, 470, 8, 80, 34, ("MOTOR",), socket=False, print_size=13)
    bb.dip(d, 800, 470, 8, 80, 34, ("HEADS",), socket=False, print_size=13)
    bb.trimpot(d, 806, 260, 28, 65)
    bb.ceramic(d, 472, 300, 13, "47p")
    bb.glass_diode(d, 470, 380, (178, 110, 80), (30, 30, 30))
    bb.film_box(d, 788, 350, 50, 26, "BIAS")


SPEC = dict(
    mask="deepsea",
    title="AMMONITEZ",
    rev="REV GC-211",
    mascot=("squid", 572, 240, .98),
    seed=211,
    top=[
        dict(kind="knob", param="Splice", name="Splice", pad_dx=LPAD, to=(470, 380), path=[lpad(0), (384, lpad(0)[1]), (384, 364), (400, 380), (470, 380)]),
        dict(kind="knob", param="Magnet", name="Magnet", pad_dx=LPAD, to=(470, 116), path=[lpad(1), (366, lpad(1)[1]), (366, 136), (386, 116), (470, 116)]),
        dict(kind="knob", param="Stretch", name="Stretch", pad_dx=LPAD, to=(459, 300), path=[lpad(2), (366, lpad(2)[1]), (402, 300), (459, 300)]),
        dict(kind="knob", param="Pinch", name="Pinch", pad_dx=LPAD, to=(474, 500), path=[lpad(3), (366, lpad(3)[1]), (400, 540), (454, 540), (474, 520), (474, 500)]),
    ],
    bottom=[
        dict(kind="knob", param="Crosstalk", name="Crosstalk", pad_dx=RPAD, to=(806, 246), path=[rpad(0), (906, rpad(0)[1]), (906, 230), (890, 246), (806, 246)]),
        dict(kind="knob", param="Address", name="Address", pad_dx=RPAD, to=(838, 470), path=[rpad(1), (920, rpad(1)[1]), (920, 454), (904, 470), (838, 470)]),
        dict(kind="knob", param="Leak", name="Leak", pad_dx=RPAD, to=(813, 350), path=[rpad(2), (936, rpad(2)[1]), (936, 366), (920, 350), (813, 350)]),
        dict(kind="toggle", param="Bent", name="BEND"),
    ],
    traces=[
        [(532, 116), (560, 116)], [(624, 116), (652, 116)], [(716, 116), (744, 116)],
        [(534, 470), (760, 470)],
        [(486, 300), (540, 300), (560, 320)],
        [(792, 260), (760, 260), (730, 290)],
        [(762, 350), (720, 350)],
    ],
    vias=[(560, 320), (730, 290)],
    parts=parts,
    tape=[],
    wires=[((494, 500), (600, 548), (742, 452), (788, 366), (255, 122, 118))],
    leads=[],
    glue=[],
    kapton=[],
    sticker=(706, 50, 5),
    notes=[],
    arrows=[],
    skulls=[(650, 514, 11)],
    stars=[(560, 52), (930, 560)],
    tag=(744, 512),
    legend=(574, 566),
)

PRODUCT = "Ammonitez"
TABS = ["PEDAL", "MORE", "BENT"]
ACTIVE = 2
DEMO = {"Splice": (0.35, "35 %"), "Magnet": (0.5, "50 %"), "Stretch": (0.15, "15 %"), "Pinch": (0.0, "Off"),
        "Crosstalk": (0.45, "45 %"), "Address": (0.6, "60 %"), "Leak": (0.2, "20 %"), "Bent": (1, "")}
