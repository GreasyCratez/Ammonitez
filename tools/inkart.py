"""inkart.py - everything hand-made on Ammonitez, drawn from code: the pen lettering (our own stroke alphabet), the
ammonite built rib by rib along a spiral, the double border with its corner curls, the leaf of gold and the sponged
enamel. Nothing here is traced; every drawing is ours in ink on enamel.
MIT, (c) 2026 GreasyCratez."""
import math
import random

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

K = 4            # print pixels per flat page pixel (stomp3d.K)
INK = (9, 16, 18)

# ---- the pen alphabet: strokes on a grid, base line 0, small letters 1 high ------------------------------------------
_BOWL = [(.72, .84), (.42, 1.0), (.09, .66), (.12, .18), (.42, -.01), (.72, .26)]
G = {
    "a": (.92, [_BOWL, [(.74, 1.02), (.72, .5), (.75, .1), (.92, .02)]]),
    "b": (.84, [[(.07, 1.66), (.10, .9), (.09, .04)], [(.10, .62), (.42, 1.02), (.76, .74), (.72, .2), (.40, -.02), (.09, .14)]]),
    "c": (.76, [[(.70, .82), (.42, 1.02), (.09, .66), (.12, .18), (.42, -.01), (.74, .20)]]),
    "d": (.88, [[(.12, 1.62), (.48, 1.44), (.76, .92), (.74, .26), (.44, -.02), (.12, .22), (.12, .70), (.40, .98), (.74, .74)]]),
    "e": (.80, [[(.10, .50), (.68, .60), (.62, .92), (.36, 1.02), (.08, .62), (.14, .14), (.46, -.02), (.77, .18)]]),
    "f": (.66, [[(.74, 1.46), (.50, 1.62), (.32, 1.34), (.31, .5), (.24, -.36)], [(.03, .94), (.62, 1.0)]]),
    "g": (.86, [[(.72, .86), (.40, 1.02), (.08, .68), (.18, .16), (.52, .12), (.74, .46)], [(.75, 1.02), (.77, .2), (.64, -.42), (.32, -.52), (.06, -.34)]]),
    "h": (.84, [[(.07, 1.66), (.10, .8), (.08, 0)], [(.10, .58), (.40, 1.0), (.68, .78), (.68, .10), (.84, .01)]]),
    "i": (.34, [[(.08, 1.0), (.11, .45), (.15, .05), (.31, .01)], [(.10, 1.40), (.13, 1.44)]]),
    "j": (.40, [[(.24, 1.0), (.25, .1), (.12, -.44), (-.08, -.44)], [(.24, 1.40), (.27, 1.44)]]),
    "k": (.76, [[(.07, 1.66), (.10, .8), (.08, 0)], [(.66, 1.0), (.36, .66), (.12, .50)], [(.30, .60), (.52, .24), (.76, .0)]]),
    "l": (.40, [[(.09, 1.66), (.09, .5), (.15, .05), (.38, .02)]]),
    "m": (1.18, [[(.05, 1.0), (.10, .6), (.08, 0)], [(.10, .60), (.34, 1.0), (.55, .80), (.55, 0)], [(.55, .60), (.80, 1.0), (1.01, .78), (1.00, .10), (1.16, .01)]]),
    "n": (.84, [[(.05, 1.0), (.10, .6), (.08, 0)], [(.10, .58), (.40, 1.0), (.68, .78), (.68, .10), (.84, .01)]]),
    "o": (.84, [[(.46, 1.02), (.12, .74), (.10, .24), (.40, -.02), (.72, .24), (.74, .72), (.44, 1.02), (.32, .96)]]),
    "p": (.84, [[(.07, 1.02), (.10, .3), (.06, -.56)], [(.10, .62), (.42, 1.02), (.76, .74), (.72, .2), (.40, -.02), (.10, .16)]]),
    "q": (.86, [_BOWL, [(.75, 1.02), (.75, .1), (.78, -.56)]]),
    "r": (.62, [[(.05, 1.0), (.10, .6), (.09, 0)], [(.10, .56), (.32, .94), (.62, .94)]]),
    "s": (.70, [[(.64, .86), (.36, 1.02), (.10, .78), (.36, .52), (.64, .26), (.40, -.02), (.06, .14)]]),
    "t": (.64, [[(.28, 1.46), (.25, .5), (.33, .06), (.62, .06)], [(.01, .96), (.60, 1.0)]]),
    "u": (.86, [[(.07, 1.0), (.08, .32), (.32, -.01), (.66, .34)], [(.69, 1.0), (.68, .12), (.86, .01)]]),
    "v": (.74, [[(.04, 1.0), (.34, .0), (.70, 1.02)]]),
    "w": (1.10, [[(.04, 1.0), (.12, .16), (.32, .02), (.54, .74)], [(.55, .84), (.62, .14), (.82, .02), (1.02, .5), (1.02, 1.02)]]),
    "x": (.74, [[(.06, 1.0), (.40, .48), (.72, .0)], [(.68, 1.0), (.36, .5), (.04, .0)]]),
    "y": (.80, [[(.06, 1.0), (.10, .5), (.34, .26), (.66, .52)], [(.70, 1.02), (.66, .1), (.46, -.46), (.12, -.46)]]),
    "z": (.72, [[(.06, .96), (.64, .98), (.08, .04), (.70, .03)], [(.18, .50), (.54, .52)]]),
    "0": (.80, [[(.40, 1.36), (.09, .9), (.12, .2), (.40, 0), (.70, .3), (.68, 1.0), (.40, 1.36)]]),
    "1": (.48, [[(.05, 1.06), (.28, 1.36), (.27, 0)]]),
    "2": (.78, [[(.08, 1.08), (.36, 1.38), (.66, 1.08), (.46, .56), (.08, .04), (.72, .06)]]),
    "3": (.74, [[(.10, 1.26), (.44, 1.36), (.60, 1.04), (.28, .74), (.64, .46), (.44, .02), (.06, .10)]]),
    "4": (.84, [[(.46, 1.36), (.06, .48), (.76, .50)], [(.54, .90), (.53, 0)]]),
    "8": (.78, [[(.60, 1.14), (.36, 1.38), (.14, 1.10), (.36, .76), (.66, .40), (.40, 0), (.10, .34), (.36, .72), (.60, 1.14)]]),
    " ": (.44, []), "+": (.74, [[(.36, .90), (.36, .20)], [(.04, .55), (.70, .56)]]), "-": (.50, [[(.05, .52), (.46, .54)]]),
    "*": (.40, [[(.18, .56), (.21, .58)]]),
}


def smooth(p, n=9):
    """Catmull-Rom through the points."""
    if len(p) < 3:
        return list(p)
    q = [p[0]] + list(p) + [p[-1]]
    out = []
    for a, b, c, d in zip(q, q[1:], q[2:], q[3:]):
        for i in range(n):
            t = i / n
            out.append(tuple(.5 * (2 * b[k] + (c[k] - a[k]) * t + (2 * a[k] - 5 * b[k] + 4 * c[k] - d[k]) * t * t + (3 * b[k] - a[k] - 3 * c[k] + d[k]) * t ** 3) for k in (0, 1)))
    return out + [p[-1]]


def _pen(d, pts, width, fill, taper=.82):
    """A felt pen: round, a touch thinner where the stroke leaves."""
    n = len(pts)
    for i in range(n - 1):
        (x0, y0), (x1, y1) = pts[i], pts[i + 1]
        w = width * (taper + (1 - taper) * math.sin(math.pi * min(1, (i + 1) / n * 1.15)))
        steps = max(1, int(math.hypot(x1 - x0, y1 - y0) / 1.2))
        for s in range(steps + 1):
            x, y = x0 + (x1 - x0) * s / steps, y0 + (y1 - y0) * s / steps
            d.ellipse([x - w / 2, y - w / 2, x + w / 2, y + w / 2], fill=fill)


def width_of(s, size, track=.16):
    x = size * .5
    return sum(G[c][0] + track for c in s) * x - track * x


def lettering(s, size, fill, pen=None, seed=1, track=.16, wob=.022):
    """A word in our pen alphabet: (picture at K x, offset of its centre line). size: like a font size, small letters size / 2 high."""
    r = random.Random(seed * 7919 + len(s))
    xh = size * .5 * K
    pen = (pen or size * .098) * K
    w = int(width_of(s, size, track) * K + 2 * xh)
    im = Image.new("RGBA", (w, int(xh * 3.6)), tuple(fill[:3]) + (0,))
    d = ImageDraw.Draw(im)
    x, base = xh, xh * 2.35
    for c in s:
        adv, strokes = G[c]
        lift, lean = r.uniform(-.03, .03), r.uniform(-.03, .03)
        for st in strokes:
            q = [(px + r.uniform(-wob, wob), py + r.uniform(-wob, wob) + lift) for px, py in st]
            _pen(d, [(x + (px + py * lean) * xh, base - py * xh) for px, py in smooth(q)], pen, tuple(fill[:3]) + (255,))
        x += (adv + track) * xh
    return im, base


def write(pr, xy, s, size, fill=INK, pen=None, seed=1, check=True, wide=False, track=.16):
    """Print a word with the middle of its small letters on xy."""
    im, base = lettering(s, size, fill, pen, seed, track)
    pr.paste(im, xy[0] - im.width / K / 2, xy[1] - (base / K - size * .25))
    if check:
        w = width_of(s, size, track)
        up = size * (.58 if any(c in "bdfhklt0123456789" for c in s) else .26)
        dn = size * (.52 if any(c in "gpqyjf" for c in s) else .26)
        pr.note(s, (xy[0] - w / 2, xy[1] - up, xy[0] + w / 2, xy[1] + dn), size, fill, wide)


# ---- the ammonite ----------------------------------------------------------------------------------------------------
def ammonite(R, seed=5, fill=INK, dens=1.0, tilt=0.0):
    """A shell of tapered pen strokes. R = the radius of its last whorl (flat px). Returns (picture at K x, its half size)."""
    r = random.Random(seed)
    half = R * 1.95
    S = int(half * 2 * K)
    im = Image.new("RGBA", (S, S), tuple(fill[:3]) + (0,))
    d = ImageDraw.Draw(im)
    c = S / 2
    turns, grow = 3.6, math.log(2.35) / math.tau
    end = math.radians(24 + tilt)                                      # the mouth looks up to the right

    def outer(u):                                                      # u = turns back from the mouth
        k = math.exp(-grow * u * math.tau)
        flare = 1 + .64 * max(0, 1 - u / .27) ** 1.55                  # the last quarter opens like a horn
        return R * 1.16 * k * flare

    def at(rad, ang):
        return c + rad * K * math.cos(ang), c - rad * K * math.sin(ang)

    u = 0.0
    i = 0
    while u < turns:
        ro = outer(u)
        ri = outer(u + 1) if u + 1 < turns else 0
        near = max(0, 1 - u / .27)
        ri = max(ri * 1.02, ro * .16) if u < turns - .5 else ro * .30
        if near:
            ri = max(ri, R * (.50 + .06 * near))
        ang = end + u * math.tau
        step = (R * .064 / max(min(ro, R), R * .16)) / math.tau * (1.0 + .52 * near) / dens
        ln = ro - ri
        a0, a1 = ri + ln * r.uniform(.02, .13), ro - ln * r.uniform(0, .05)
        if r.random() < .13:                                           # a rib that starts late
            a0 += ln * r.uniform(.15, .4)
        sweep = .15 + .26 * near                                       # ribs lean, and lean more towards the mouth
        n = 22
        lefts, rights = [], []
        wmax = R * (.040 + .026 * near) * (.62 + .55 * min(1, ro / R)) * r.uniform(.85, 1.15)
        ph, wb = r.uniform(0, 6), R * .006
        for k in range(n + 1):
            t = k / n
            rad = a0 + (a1 - a0) * t
            an = ang + sweep * (t - .5) ** 2 * 1.5 - sweep * t * .55 + math.sin(ph + t * 6) * wb * 1.8 / max(rad, 4)
            w = wmax * (math.sin(math.pi * min(1, t * .62 + .10)) ** .7) * (.42 + .75 * t) * (1 if t < .96 else (1 - t) / .04 * .45 + .55)
            nx, ny = -math.sin(an), -math.cos(an)
            x, y = at(rad, an)
            lefts.append((x + nx * w * K / 2, y + ny * w * K / 2))
            rights.append((x - nx * w * K / 2, y - ny * w * K / 2))
        d.polygon(lefts + rights[::-1], fill=tuple(fill[:3]) + (255,))
        if r.random() < .10 and not near:                              # the print skipped here
            t = r.uniform(.3, .8)
            x, y = at(a0 + (a1 - a0) * t, ang - sweep * t * .4)
            q = R * .022 * K
            d.ellipse([x - q, y - q * .7, x + q, y + q * .7], fill=tuple(fill[:3]) + (0,))
        u += step
        i += 1
    q = R * .018 * K
    d.ellipse([c - q, c - q, c + q, c + q], fill=tuple(fill[:3]) + (255,))
    return im, half


# ---- the border -------------------------------------------------------------------------------------------------------
def border(d, rect, fill=INK, seed=3, inset=9, width=1.7, curls=True, gap_at=None):
    """Two pen lines round the face that turn into a run of curls at each corner."""
    r = random.Random(seed)
    x, y, w, h = rect
    col = tuple(fill[:3]) + (255,)
    for off, wd in ((inset, width), (inset + 4.6, width * .72)):
        a, b, c, e = x + off, y + off, x + w - off, y + h - off
        gap = 36 if curls else 0
        top = [((a + gap, b), (gap_at[0], b)), ((gap_at[1], b), (c - gap, b))] if gap_at else [((a + gap, b), (c - gap, b))]
        for p, q in (*top, ((c, b + gap), (c, e - gap)), ((c - gap, e), (a + gap, e)), ((a, e - gap), (a, b + gap))):
            L = math.hypot(q[0] - p[0], q[1] - p[1])
            n = int(L / 16)
            nx, ny = -(q[1] - p[1]) / L, (q[0] - p[0]) / L
            pts = []
            v = 0
            for i in range(n + 1):
                v = v * .7 + r.uniform(-.55, .55)
                pts.append((p[0] + (q[0] - p[0]) * i / n + nx * v, p[1] + (q[1] - p[1]) * i / n + ny * v))
            d.line(smooth(pts, 5), fill=col, width=wd)
    if not curls:
        return
    m = inset + 2.6
    for cx, cy, sx, sy in ((x + m, y + m, 1, 1), (x + w - m, y + m, -1, 1), (x + w - m, y + h - m, -1, -1), (x + m, y + h - m, 1, -1)):
        pts = []                                                       # a looping scrawl that goes in along one side, out along the other
        for i in range(150):
            t = i / 149
            along = 40 * (1 - 2 * t)
            bx, by = (along, 0) if along > 0 else (0, -along)
            amp = 6.4 + 3.0 * math.sin(math.pi * t)
            ph = t * math.tau * 5.5
            pts.append((cx + sx * (bx + amp * math.cos(ph) * .8 + 6 * math.sin(math.pi * t) + 3), cy + sy * (by + amp * math.sin(ph) * .8 + 6 * math.sin(math.pi * t) + 3)))
        d.line(pts, fill=col, width=width * .95)


# ---- noise, enamel, leaf ---------------------------------------------------------------------------------------------
def noise(w, h, cell, rng):
    """Soft value noise 0..1, features about `cell` px."""
    g = rng.random((int(h / cell) + 3, int(w / cell) + 3)).astype(np.float32)
    im = Image.fromarray((g * 255).astype(np.uint8)).resize((int(g.shape[1] * cell), int(g.shape[0] * cell)), Image.BICUBIC)
    return np.asarray(im, np.float32)[:h, :w] / 255


def sponge(w, h, rng, S):
    """The sponge: coarse clouds broken by fine open pores, about -1..1."""
    n = .24 * noise(w, h, 46 * S, rng) + .30 * noise(w, h, 13 * S, rng) + .46 * noise(w, h, 4.4 * S, rng)
    f = noise(w, h, 2.1 * S, rng)
    n = (n - n.mean()) / n.std()
    return np.clip(n * .5 + (f - .5) * .95, -1.4, 1.4)


def enamel(w, h, seed, dark, mid, light, S=2, edge=.55, centre=(.5, .30), amount=1.0):
    """Sponged paint for a w x h slab at S x: darker round the edges, lighter high in the middle."""
    rng = np.random.default_rng(seed)
    W, H = int(w * S), int(h * S)
    n = sponge(W, H, rng, S)
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    u, v = xx / W, yy / H
    e = np.minimum(np.minimum(u * w, (1 - u) * w), np.minimum(v * h, (1 - v) * h))
    drift = noise(W, H, 120 * S, rng) - .5
    lift = np.exp(-(((u - centre[0]) / .46) ** 2 + ((v - centre[1]) / .46) ** 2))
    t = .46 + .30 * lift - .20 * edge - edge * .62 * np.exp(-e / 26) + drift * .42 + n * .25 * amount
    t = np.clip(t, 0, 1)[..., None]
    a, b, c = (np.array(q, np.float32) for q in (dark, mid, light))
    col = np.where(t < .5, a + (b - a) * t * 2, b + (c - b) * (t - .5) * 2)
    spots = (noise(W, H, 3.2 * S, rng) > .90)[..., None] * np.clip(1.2 - t * 1.5, 0, 1)
    col = col * (1 - .34 * spots)
    return Image.fromarray(np.clip(col, 0, 255).astype(np.uint8))


def leaf(w, h, seed=8, col=(200, 190, 136)):
    """A torn scrap of metal leaf: ragged, cracked, thin at the rim. RGBA at K x."""
    rng = np.random.default_rng(seed)
    W, H = int(w * K), int(h * K)
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    u, v = xx / W * 2 - 1, yy / H * 2 - 1
    ang = math.radians(-24)
    p, q = u * math.cos(ang) - v * math.sin(ang), u * math.sin(ang) + v * math.cos(ang)
    body = 1.02 - np.hypot(p / .82, q / .52)
    f = body + (noise(W, H, 22 * K / 2, rng) - .5) * 1.5 + (noise(W, H, 7 * K / 2, rng) - .5) * .85 + (noise(W, H, 2.4 * K / 2, rng) - .5) * .42
    al = np.clip((f - .22) * 9, 0, 1)
    crack = np.abs(noise(W, H, 13 * K / 2, rng) - .5)
    al *= np.clip((crack - .020) * 40, .12, 1)
    lum = .80 + .36 * noise(W, H, 5 * K / 2, rng)
    rgb = np.clip(np.array(col, np.float32)[None, None] * lum[..., None], 0, 255)
    return Image.fromarray(np.dstack([rgb, al * 235]).astype(np.uint8), "RGBA").filter(ImageFilter.GaussianBlur(.6))
