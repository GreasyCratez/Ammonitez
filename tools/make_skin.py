#!/usr/bin/env python3
"""Ammonitez skin: writes the Plugin Skins folder (TUI.json, Q-Links.json, every PNG) from code, plus screen previews.

  PEDAL  the hand-painted pedal (ten knobs, three switches, nine lamps) and a Q-Link deck of four columns.
  MORE   tape, motion and sound, three Q-Link columns beside a painted panel.
  BENT   the circuit-bent board (tools/bent_board.py + tools/bent_spec.py).

Usage:  make_skin.py <build/params.json> <out skins dir> [--preview <dir>] [--scene <dir> [--page more]]
MIT, (c) 2026 GreasyCratez.
"""
import argparse
import os
import shutil
import sys

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.environ.get("MPC_SDK") or os.path.join(HERE, "..", "..", ".."), "tools"))
from gen_ui import Obj, obj, dump_json, component_definition, knob_overlay_data, overlay_component, menu_overlay_data, entry, button_data  # noqa: E402
import bent_board  # noqa: E402
import bent_spec   # noqa: E402
import face3d as F  # noqa: E402
import params as T  # noqa: E402
import stomp3d     # noqa: E402
import skin        # noqa: E402

PAGES = ("pedal", "more")
TITLES = ("PEDAL", "MORE")
CHASSIS = {"pedal": "chassis", "more": "chassis_more"}
VALUE_COL = (222, 250, 238)
P = {n: i for i, n in enumerate(T.NAMES)}
BGC = "ff4a3424"                                        # the desk's brown, so a late picture never flashes grey

# Q-Link columns, top to bottom: knobs over switches, the first column is what one plays most
COLUMNS = {
    "pedal": [["Window", "Seek", "Mode", "Rate"], ["Glitch", "Bend", "Erode", "Fade"],
              ["Threshold", "Input", "Blend", "Output"], ["Direction", "Bend Lock", "Freeze", "Engage"]],
    "more": [["Tape", "Tape Sync", "Grab From", "Auto Grab"], ["Sweep Time", "Roam", "Bend Shape", "Speed"],
             ["Erode Type", "Tone", "Width", "Duck"]],
}
COL_X = {"pedal": F.COL_X, "more": F.MORE_X}
LABELS = {"Engage": "bypass", "Tape Sync": "sync"}
# keys: parameter -> (word unlit, word lit, lamp colour, momentary)
KEYS = {"Freeze": ("FREEZE", "FROZEN", (255, 96, 104), False), "Engage": ("BYPASS", "ON", (110, 240, 196), False)}
MENUS = ("Mode", "Rate", "Direction", "Bend Lock", "Tape Sync", "Grab From", "Auto Grab", "Bend Shape", "Speed", "Erode Type")
SIZES = 7                                               # the window covers 2 .. 8 lamps


def H(name):
    return "Parameter %d" % P[name]


def deck(wg, p, x, row):
    knob_y, name_y, val_y = F.ROW_KNOB[row], F.ROW_NAME[row], F.ROW_VAL[row]
    label = dict(label=LABELS.get(p, p.lower()), label_at=(x, name_y))
    if p in KEYS:
        off, on, col, mom = KEYS[p]
        wg.append(dict(kind="button", id="d " + p, param=p, cx=x, cy=val_y - 23, w=132, h=66, sizes=[23], text=off, text_on=on, lit=col,
                       color=(18, 50, 52), ink=F.PALE, ink_on=(4, 14, 14), off="key_%s_off.png" % p.lower(), on="key_%s_on.png" % p.lower(),
                       pad=4, pad_y=10, pure=1.05, glow=.62, momentary=mom))
    else:
        wg.append(dict(kind="knob", id="d " + p, param=p, cx=x, cy=knob_y, size=48, style="inlaylow", wy=val_y, ww=134, wh=24, **label,
                       **({"overlay": "menu overlay"} if p in MENUS else {})))


def page_widgets(page):
    wg = []
    if page == "pedal":
        for i, x in enumerate(F.LED_X):
            wg.append(dict(kind="led", id="eye %d" % i, param="Seek", cx=x, cy=F.LED_Y, r=6.2, colors=[F.ICE], clear=True, glow_box=44, strip="x.png", frames=2, part=True))
        wg.append(dict(kind="led", id="on lamp", param="Engage", cx=F.EYE_AT[0], cy=F.EYE_AT[1], r=6.2, colors=[F.ICE, F.CORAL], clear=True, glow_box=44, strip="led_on.png", frames=2))
        wg.append(dict(kind="ledover", id="freeze lamp", param="Freeze", also="Engage", base="on lamp", img="led_freeze.png", cx=0, cy=0))
        wg.append(dict(kind="lever", id="mode", param="Mode", cx=F.MODE_AT[0], cy=F.MODE_AT[1], pos=(-1, 0, 1), plain=dict(axis="y"), box=[60, 92], up=8))
        wg.append(dict(kind="lever", id="rate", param="Rate", cx=F.RATE_AT[0], cy=F.RATE_AT[1], pos=(-1, 0, 1), plain=dict(axis="x"), box=[80, 74], up=14))
        wg.append(dict(kind="lever", id="flip", param="Engage", cx=F.FLIP_AT[0], cy=F.FLIP_AT[1], pos=(-1, 1), s=1.3, plain=dict(axis="x", washer=True), box=[92, 92], up=14, flip=True))
        for p, (x, y, d, style) in F.FACE.items():
            wg.append(dict(kind="knob", id="p " + p, param=p, cx=x, cy=y, size=d, style=style, wy=None, pic=60 if style == "peg" else None))
        wg.append(dict(kind="button", id="grab", param="Grab", cx=F.DECK[0] + 478, cy=57, w=132, h=50, sizes=[24], text="GRAB", lit=(110, 240, 196),
                       color=(84, 212, 166), ink=(4, 20, 18), ink_on=(4, 20, 18), off="grab_off.png", on="grab_on.png", pad=4, pad_y=10, glow=.6, momentary=True))
    for c, names in enumerate(COLUMNS[page]):
        for r, p in enumerate(names):
            deck(wg, p, COL_X[page][c], r)
    return wg


def eye_strips(ch, save):
    """The eight lamps: one film strip per window size (2 .. 8 lamps lit side by side), its frames slide along with Seek."""
    b = [ch.patch("led", "eye %d" % i) for i in range(8)]
    x0, y0 = min(q[2][0] for q in b), min(q[2][1] for q in b)
    x1, y1 = max(q[2][0] + q[2][2] for q in b), max(q[2][1] + q[2][3] for q in b)
    box = [x0, y0, x1 - x0, y1 - y0]
    for n in range(2, 9):
        fr = 9 - n
        im = Image.new("RGBA", (box[2], box[3] * fr), (0, 0, 0, 0))
        for f in range(fr):
            one = Image.new("RGBA", (box[2], box[3]), (0, 0, 0, 0))
            for i in range(f, f + n):
                st, k, q = b[i]
                one.alpha_composite(stomp3d.frame(st, 1, k), (q[0] - x0, q[1] - y0))
            im.paste(one, (0, f * box[3]))
        save("eyes_%d.png" % n, im)
    return box


def parts(ch, face, save):
    skin.save_parts(ch, face, save, F.POINTERS, F.SEMI)


def page_children(page, face, eyes):
    order = {"led": 0, "ledover": 1, "lever": 2, "knob": 3, "button": 4}
    out = []
    R = lambda b: "%d %d %d %d" % tuple(b)  # noqa: E731
    if page == "pedal":
        for n in range(2, 9):                                # the lamps the window covers
            out.append(entry("eyes %d" % n, "Image", obj(("version", 2), ("imageType", "FilmStrip"), ("colour", "0"), ("image", "eyes_%d.png" % n),
                                                         ("numFrames", 9 - n), ("handleName", "Data")), R(eyes), "No", "Hide", "Always",
                             remap=[("Data", H("Seek"))], invalidating=["IndexedEnabling/%d/%d/%s" % (n - 2, SIZES, H("Window"))]))
    for w in sorted((w for w in face if not w.get("part")), key=lambda w_: order[w_["kind"]]):
        if w.get("flip"):                                    # the big switch: a picture, and one tap flips it
            out.append(entry("flip picture", "Image", obj(("version", 2), ("imageType", "FilmStrip"), ("colour", "0"), ("image", w["strip"]), ("numFrames", 2),
                                                          ("handleName", "Data")), R(w["box"]), "No", "Hide", "Always", remap=[("Data", H(w["param"]))]))
            x, y, bw, bh = w["box"]
            out.append(entry("flip", "Button", button_data("clear.png", "clear.png", 1, 1), R((x + 12, y + 10, bw - 24, bh - 20)), "No", "Hide", "Always", remap=[("Data", H(w["param"]))]))
        else:
            out.append(skin.entry_for(w, H, [("Data", H(w["param"]))]))
    return out


def rects_of(page, face):
    """One frame per Q-Link column, just inside the drawn one: round its live parts with the same room on every side."""
    out = []
    for c in COLUMNS[page]:
        x, y, w, h = map(int, skin.qrect([w for w in face if " d " in w["id"]], c, pad=3).split())
        out.append("%d %d %d %d" % (x, y, w, min(626, y + h) - y))
    return out


def build_tui(faces, cells, rects, eyes):
    defs = list(cells.items())
    defs.append(("menu overlay", overlay_component("MenuOverlay", menu_overlay_data(), BGC)))
    defs.append(("knob overlay", overlay_component("KnobOverlay", knob_overlay_data(False), BGC)))

    def tab(name, i, kids, bg, q):
        return obj(("version", 1), ("tabName", name), ("fnKeyIndex", i), ("fnKeySubIndex", 0),
                   ("componentDefinition", component_definition([], kids, BGC, bg_image=bg)), ("qlinkBoundsData", q))
    tabs = [tab(t, i, page_children(p, faces[p], eyes), "bg_%s.png" % p, rects[p]) for i, (p, t) in enumerate(zip(PAGES, TITLES))]
    bdefs, bchildren, brects = bent_board.tui_page(bent_spec.SPEC, H)
    defs.extend(bdefs.items())
    tabs.append(tab("BENT", len(PAGES), bchildren, "bg_bent.png", brects))
    replacements = [obj(("key", H(n)), ("value", list(c))) for n, c in T.CHOICES.items()]
    replacements += [obj(("key", H(n)), ("value", ["Off", "On"])) for n in T.BOOLS]
    names = [k for k, _ in defs]
    if len(set(names)) != len(names):
        sys.exit("make_skin: a definition name is used twice")
    return obj(("pageData", obj(("version", 1),
               ("componentDefinitions", obj(("version", 2), ("importFiles", []), ("localComponentDefinitions", [obj(("key", k), ("value", v)) for k, v in defs]))),
               ("replacementStrings", replacements), ("info", obj(("version", 1), ("type", "CompleteDescription"))), ("tabs", tabs))))


def build_qlinks():
    def qmap(cols):
        m = {}
        for c, params in enumerate(cols):
            for r, p in enumerate(params):
                m[13 + c - 4 * r] = P[p]
        return Obj(("Q-Link %d" % q, m.get(q, -1)) for q in range(1, 17))

    pages = [(i + 1, COLUMNS[p]) for i, p in enumerate(PAGES)] + [(len(PAGES) + 1, bent_spec.qlink_columns(bent_spec.SPEC))]
    entries = [obj(("Tab", t), ("SubTab", 1), ("Bank Direction", "Column"), ("Q-Links", qmap(c))) for t, c in pages]
    return obj(("version", 4), ("info", obj(("version", 1), ("type", "CompleteDescription"))),
               ("Screen Mode Q-Links", obj(("version", 4), ("map", entries))), ("Program Mode Q-Links", qmap(COLUMNS["pedal"])))


def render_preview(bg, face, assets, rects=(), demo=None, texts=None, eyes=None):
    norm = lambda p: float((demo or {}).get(p, T.DEFAULTS.get(p, 0)))  # noqa: E731
    text = {**T.TEXTS, **(texts or {})}
    im = bg.convert("RGBA")
    font = ImageFont.truetype(F.SEMI, 22)
    n = int(round(norm("Window") * (SIZES - 1))) + 2
    if eyes:
        im.alpha_composite(stomp3d.frame(assets["eyes_%d.png" % n], int(round(norm("Seek") * (8 - n))), 9 - n), tuple(eyes[:2]))
    for w in face:
        if w.get("part"):
            continue
        skin.preview(im, w, assets, norm, text.get(w["param"], ""), font, VALUE_COL)
    for q in rects:
        x, y, w_, h = map(int, q.split())
        ImageDraw.Draw(im).rounded_rectangle([x, y, x + w_, y + h], radius=10, outline=(255, 162, 26, 255), width=3)
    return im


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("params")
    ap.add_argument("out")
    ap.add_argument("--preview")
    ap.add_argument("--scene")
    ap.add_argument("--page")
    a = ap.parse_args()
    if a.scene:
        page = a.page or "pedal"
        F.build(page, [{k: v for k, v in w.items() if k != "draw"} for w in page_widgets(page)]).export(a.scene)
        return
    if os.path.isdir(a.out):
        shutil.rmtree(a.out)
    os.makedirs(a.out)
    assets = {}

    def save(name, im):
        assets[name] = im
        im.save(os.path.join(a.out, name), optimize=True)

    faces, bgs, rects, eyes = {}, {}, {}, None
    for p in PAGES:
        ch = stomp3d.Chassis(os.path.join(HERE, CHASSIS[p]))
        face = skin.place(ch, page_widgets(p))
        for w in face:
            if w.get("part"):
                continue
            if w["kind"] == "button":
                w["on"], w["off"] = p + "_" + w["on"], p + "_" + w["off"]
            if w["kind"] == "led":
                w["strip"] = p + "_" + w["strip"]
            if w["kind"] == "knob":
                w["strip"] = p + "_" + w["strip"]
        parts(ch, [w for w in face if not w.get("part")], save)
        if p == "pedal":
            eyes = eye_strips(ch, save)
        for w in face:                                        # two pages share one component list
            w["id"] = "%s %s" % (p, w["id"])
        faces[p] = face
        rects[p] = rects_of(p, face)
        bgs[p] = ch.background()
        bgs[p].convert("RGB").save(os.path.join(a.out, "bg_%s.png" % p), optimize=True)
    bg_bent = bent_board.render_page(bent_spec.SPEC)
    bg_bent.save(os.path.join(a.out, "bg_bent.png"), optimize=True)
    for n, im in bent_board.make_assets(bent_spec.SPEC).items():
        save(n, im)

    cells = {}
    for p in PAGES:
        cells.update(skin.defs([w for w in faces[p] if not w.get("flip")], VALUE_COL, height=25.0))
    tui = build_tui(faces, cells, rects, eyes)
    for name, data in (("TUI.json", tui), ("Q-Links.json", build_qlinks())):
        with open(os.path.join(a.out, name), "w", encoding="utf-8", newline="\n") as f:
            f.write(dump_json(data) + "\n")

    if a.preview:
        if os.path.isdir(a.preview):
            shutil.rmtree(a.preview)
        os.makedirs(a.preview)
        shots = []
        for p, t in zip(PAGES, TITLES):
            shots.append((t, render_preview(bgs[p], faces[p], assets, eyes=eyes if p == "pedal" else None)))
            shots.append((t + " (Q-Links)", render_preview(bgs[p], faces[p], assets, rects[p], eyes=eyes if p == "pedal" else None)))
        shots.append(("BENT", bent_board.page_with_widgets(bg_bent, bent_spec.SPEC, assets, bent_spec.DEMO)))
        for name, im in shots:
            im.convert("RGB").save(os.path.join(a.preview, "Ammonitez - %s.png" % name))
    total = sum(os.path.getsize(os.path.join(a.out, n)) for n in os.listdir(a.out))
    print("make_skin: %d files, %.1f KB" % (len(os.listdir(a.out)), total / 1024))


if __name__ == "__main__":
    main()
