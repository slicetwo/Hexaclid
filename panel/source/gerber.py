"""Write Gerber (RS-274X) files for the panel from the JSON: outline + top silkscreen.
usage: python3 gerber.py euclid_panel_v4_words.json outdir"""
import json, sys, os, math
import numpy as np
from matplotlib.textpath import TextPath, TextToPath
from matplotlib.font_manager import FontProperties

src, outdir = sys.argv[1], sys.argv[2]
d = json.load(open(src)); W, H = d["width_mm"], d["height_mm"]
os.makedirs(outdir, exist_ok=True)
U = 1e6
def X(x): return int(round(x * U))
def Y(y): return int(round((H - y) * U))   # board y is down; Gerber y is up

def header(func, name):
    return ["G04 Euclid sequencer panel, %s*" % name, "%TF.GenerationSoftware,Claude,panel gerber,1*%",
            "%TF.FileFunction," + func + "*%", "%FSLAX46Y46*%", "%MOMM*%", "G01*", "G75*"]

# ------------------------------------------------------------ outline
o = header("Profile,NP", "board outline and cut-outs")
o += ["%ADD10C,0.100*%", "D10*"]
def line_to(x, y): o.append("X%dY%dD01*" % (X(x), Y(y)))
def move_to(x, y): o.append("X%dY%dD02*" % (X(x), Y(y)))
move_to(0, 0); line_to(W, 0); line_to(W, H); line_to(0, H); line_to(0, 0)
n_circ = n_slot = 0
for h in d["holes"]:
    if h["kind"] == "slot":
        cx, cy, L, w = h["x_mm"], h["y_mm"], h["length_mm"], h["width_mm"]
        r = w / 2; a = L / 2 - r            # straight half-length
        gy = H - cy                      # Gerber y (up)
        o.append("X%dY%dD02*" % (X(cx - a), int(round((gy - r) * U))))
        o.append("X%dY%dD01*" % (X(cx + a), int(round((gy - r) * U))))
        o.append("G03*")
        o.append("X%dY%dI0J%dD01*" % (X(cx + a), int(round((gy + r) * U)), X(r)))
        o.append("G01*")
        o.append("X%dY%dD01*" % (X(cx - a), int(round((gy + r) * U))))
        o.append("G03*")
        o.append("X%dY%dI0J%dD01*" % (X(cx - a), int(round((gy - r) * U)), -X(r)))
        o.append("G01*")
        n_slot += 1
    else:
        r = h["diameter_mm"] / 2
        move_to(h["x_mm"] + r, h["y_mm"])
        o.append("G03*"); o.append("X%dY%dI%dJ0D01*" % (X(h["x_mm"] + r), Y(h["y_mm"]), X(-r))); o.append("G01*")
        n_circ += 1
o.append("M02*")

# ------------------------------------------------------------ silkscreen
s = header("Legend,Top", "top silkscreen")
# apertures for tick lines
widths = sorted(set(round(t["width_mm"], 3) for t in d["ticks"]))
ap = {}
for i, w in enumerate(widths):
    ap[w] = 10 + i; s.append("%%ADD%dC,%.3f*%%" % (10 + i, w))
def contains(poly, p):
    x, y = p; inside = False; n = len(poly)
    for i in range(n):
        x1, y1 = poly[i]; x2, y2 = poly[(i + 1) % n]
        if (y1 > y) != (y2 > y) and x < (x2 - x1) * (y - y1) / (y2 - y1) + x1: inside = not inside
    return inside
def area(poly):
    return 0.5 * sum(poly[i][0] * poly[(i + 1) % len(poly)][1] - poly[(i + 1) % len(poly)][0] * poly[i][1] for i in range(len(poly)))
def region(poly):
    s.append("G36*")
    s.append("X%dY%dD02*" % poly[0])
    for p in poly[1:] + [poly[0]]: s.append("X%dY%dD01*" % p)
    s.append("G37*")
n_text = 0
for l in d["labels"]:
    fp = FontProperties(fname=l["font_file"]) if l.get("font_file") else FontProperties(family="DejaVu Sans", weight=l["weight"])
    size = l["size_mm"]
    tp = TextPath((0, 0), l["text"], size=size, prop=fp)
    wid, _, _ = TextToPath().get_text_width_height_descent(l["text"], fp.copy(), False)
    # TextToPath works at the prop's own size; scale to size_mm
    fp2 = fp.copy(); fp2.set_size(size)
    wid, _, _ = TextToPath().get_text_width_height_descent(l["text"], fp2, False)
    off = -wid / 2 if l["anchor"] == "middle" else 0
    polys = [p for p in tp.to_polygons(closed_only=True)]
    P = [[(X(l["x_mm"] + off + px), int(round((H - l["y_mm"] + py) * U))) for px, py in p[:-1]] for p in polys if len(p) > 3]
    F = [[(a / U, b / U) for a, b in p] for p in P]
    depth = []
    for i, p in enumerate(F):
        depth.append(sum(1 for j, q in enumerate(F) if j != i and contains(q, p[0])))
    # outer contours first (dark), then holes (clear), then back to dark
    s.append("%LPD*%")
    for p, dp in zip(P, depth):
        if dp % 2 == 0: region(p)
    if any(dp % 2 for dp in depth):
        s.append("%LPC*%")
        for p, dp in zip(P, depth):
            if dp % 2 == 1: region(p)
        s.append("%LPD*%")
    n_text += 1
import math
for t in d["ticks"]:
    if t.get("cap") == "butt":
        dx = t["x2_mm"] - t["x1_mm"]; dy = t["y2_mm"] - t["y1_mm"]; L = math.hypot(dx, dy)
        if L == 0: continue
        nx = -dy / L * t["width_mm"] / 2; ny = dx / L * t["width_mm"] / 2
        pts = [(t["x1_mm"] + nx, t["y1_mm"] + ny), (t["x2_mm"] + nx, t["y2_mm"] + ny), (t["x2_mm"] - nx, t["y2_mm"] - ny), (t["x1_mm"] - nx, t["y1_mm"] - ny)]
        region([(X(a), Y(b)) for a, b in pts])
        continue
    s.append("D%d*" % ap[round(t["width_mm"], 3)])
    s.append("X%dY%dD02*" % (X(t["x1_mm"]), Y(t["y1_mm"])))
    s.append("X%dY%dD01*" % (X(t["x2_mm"]), Y(t["y2_mm"])))
s.append("M02*")

base = "euclid_panel"
open(os.path.join(outdir, base + ".GKO"), "w").write("\n".join(o) + "\n")
open(os.path.join(outdir, base + ".GTO"), "w").write("\n".join(s) + "\n")
print("outline:", n_circ, "round holes,", n_slot, "slots; silkscreen:", n_text, "labels,", len(d["ticks"]), "ticks")
