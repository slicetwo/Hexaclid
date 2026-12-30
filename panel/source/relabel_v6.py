#!/usr/bin/env python3
"""Relabel the finished Hexaclid panel files (v0.2.3 labels) in place.

Reads the previous SVG / GTO / DXF, removes the old GATE, PROB, RNDGATE, SWING
and CLK:B-mode labels, and writes the new ones as Barlow Condensed Bold outlines:
RNDGATE, GATE, PROB, SWING, MODE (in a box with a line to its button), CVDPTH
and B÷x, all 15 percent larger than before.

usage: relabel_v6.py <panel dir (previous files)> <out dir> <BarlowCondensed-Bold.ttf>
Needs fontTools. The generator for the first version (make_panel_v4.py) cannot
be re-run without the original Pachinko drill file, so this script edits the
finished artwork instead.
"""
import re, sys, os, math
from fontTools.ttLib import TTFont
from fontTools.pens.basePen import BasePen

src, out, fontfile = sys.argv[1:4]
S = 795.0 / 60.452            # SVG units per mm
OX, OY = 620.0, 170.0         # SVG viewBox origin
W, H = 60.452, 128.422        # panel size, mm
STROKE = 0.3 * S              # 3.94 units, same as the FILL and OUTPUTS boxes
EM = 22.5 * 1.15              # RNDGATE's old size plus 15 percent

font = TTFont(fontfile)
gs = font.getGlyphSet(); cmap = font.getBestCmap(); hmtx = font['hmtx']
UPM = font['head'].unitsPerEm

class Flat(BasePen):
    def __init__(self, gs):
        BasePen.__init__(self, gs); self.rings = []; self.cur = None
    def _moveTo(self, p): self.cur = [p]
    def _lineTo(self, p): self.cur.append(p)
    def _curveToOne(self, a, b, c):
        p0 = self.cur[-1]
        for i in range(1, 7):
            t = i / 6.0; u = 1 - t
            self.cur.append((u**3*p0[0]+3*u*u*t*a[0]+3*u*t*t*b[0]+t**3*c[0],
                             u**3*p0[1]+3*u*u*t*a[1]+3*u*t*t*b[1]+t**3*c[1]))
    def _qCurveToOne(self, a, b):
        p0 = self.cur[-1]
        for i in range(1, 7):
            t = i / 6.0; u = 1 - t
            self.cur.append((u*u*p0[0]+2*u*t*a[0]+t*t*b[0], u*u*p0[1]+2*u*t*a[1]+t*t*b[1]))
    def _closePath(self):
        if self.cur and len(self.cur) > 2: self.rings.append(self.cur)
        self.cur = None
    _endPath = _closePath

def text_rings(text, cx, baseline, em):
    """Rings of `text` in SVG units, centred on cx (advance width), y down."""
    k = em / UPM
    adv = sum(hmtx[cmap[ord(c)]][0] for c in text) * k
    x = cx - adv / 2; rings = []
    for c in text:
        g = cmap[ord(c)]; pen = Flat(gs); gs[g].draw(pen)
        for r in pen.rings:
            rings.append([(x + px * k, baseline - py * k) for px, py in r])
        x += hmtx[g][0] * k
    return rings, adv

def bbox(r):
    xs = [p[0] for p in r]; ys = [p[1] for p in r]
    return min(xs), min(ys), max(xs), max(ys)
def contains(poly, p):
    x, y = p; inside = False; n = len(poly)
    for i in range(n):
        x1, y1 = poly[i]; x2, y2 = poly[(i + 1) % n]
        if (y1 > y) != (y2 > y) and x < (x2 - x1) * (y - y1) / (y2 - y1) + x1: inside = not inside
    return inside
def depths(rings):
    return [sum(1 for j, q in enumerate(rings) if j != i and contains(q, r[0])) for i, r in enumerate(rings)]

# ---------------------------------------------------------------- the new labels
CAP = 0.7 * EM                       # Barlow cap height
NEW = [  # text, centre x, baseline (SVG units)
    ("GATE", 685.10, 547.83 + 66), ("PROB", 1353.16, 547.83 + 66),
    ("RNDGATE", 685.10, 890.14 + 66), ("SWING", 1019.13, 1148.03 + 66 + 26),
    ("CVDPTH", 1353.16, 890.14 + 66), ("B\u00f7x", 1353.16, 890.14 + 92)]
labels = []
for t, cx, by in NEW:
    labels.append(text_rings(t, cx, by, EM)[0])
# MODE: centred under the FIVE knob label, centred on the button's height
mode_cx, mode_cy = 1252.95, 890.14
mr, madv = text_rings("MODE", mode_cx, mode_cy + CAP / 2, EM)
labels.append(mr)
bx0 = min(bbox(r)[0] for r in mr); bx1 = max(bbox(r)[2] for r in mr)
by0 = min(bbox(r)[1] for r in mr); by1 = max(bbox(r)[3] for r in mr)
padx, pady = 0.7 * S, 0.6 * S
h = STROKE / 2
# centre-line rectangle of the box
rx0, rx1 = bx0 - padx - h, bx1 + padx + h
ry0, ry1 = by0 - pady - h, by1 + pady + h
BTN_X, BTN_R = 1353.16, 35.38
line_x0 = rx1 + h; line_x1 = BTN_X - BTN_R - 0.5 * S
# butt-capped lines (x1,y1,x2,y2,width), edges overlap at the corners like the other boxes
lines = [(rx0 - h, ry0, rx1 + h, ry0, STROKE), (rx0 - h, ry1, rx1 + h, ry1, STROKE),
         (rx0, ry0 - h, rx0, ry1 + h, STROKE), (rx1, ry0 - h, rx1, ry1 + h, STROKE),
         (line_x0 - 1.0, mode_cy, line_x1, mode_cy, STROKE)]
print("MODE box x %.1f-%.1f y %.1f-%.1f, line to %.1f" % (rx0 - h, rx1 + h, ry0 - h, ry1 + h, line_x1))

# ---------------------------------------------------------------- old labels to drop
svg = open(os.path.join(src, "hexaclid_panel_barlow.svg")).read()
paths = list(re.finditer(r'<path d="([^"]+)"[^>]*/>\n?', svg))
def pbox(d):
    n = [float(v) for v in re.findall(r'-?\d+\.?\d*', d)]
    return min(n[0::2]), min(n[1::2]), max(n[0::2]), max(n[1::2])
OLD = {29: "GATE", 30: "RNDGATE", 31: "PROB", 32: "BMODE", 33: "BTIME", 35: "SWING"}
drop_boxes = []
for i, name in OLD.items():
    b = pbox(paths[i].group(1)); drop_boxes.append(b)
    print("drop", name, ["%.1f" % v for v in b])
def inside_any(b, pad=0.8):
    return any(b[0] >= d[0] - pad and b[1] >= d[1] - pad and b[2] <= d[2] + pad and b[3] <= d[3] + pad for d in drop_boxes)

# ---------------------------------------------------------------- SVG
def svg_path(rings):
    return '<path d="' + "".join("M" + " L".join("%.2f,%.2f" % p for p in r) + " Z " for r in rings) + '" fill="#ffffff" fill-rule="evenodd"/>\n'
def svg_line(l):
    return '<line x1="%.1f" y1="%.1f" x2="%.1f" y2="%.1f" stroke="#ffffff" stroke-width="3.9" stroke-linecap="butt"/>\n' % l[:4]
new_svg = svg
for i in sorted(OLD, reverse=True):
    m = paths[i]; new_svg = new_svg[:m.start()] + new_svg[m.end():]
add = "".join(svg_path(r) for r in labels) + "".join(svg_line(l) for l in lines)
new_svg = new_svg.replace("</svg>", add + "</svg>")
os.makedirs(out, exist_ok=True)
open(os.path.join(out, "hexaclid_panel_barlow.svg"), "w").write(new_svg)

# ---------------------------------------------------------------- Gerber (top silkscreen)
def mm(p): return ((p[0] - OX) / S, (p[1] - OY) / S)
def G(p):
    x, y = mm(p); return (int(round(x * 1e6)), int(round((H - y) * 1e6)))
gto = open(os.path.join(src, "gerber", "hexaclid_panel.GTO")).read().split("\n")
# split into top-level chunks: regions (G36..G37) and everything else
chunks = []; i = 0
while i < len(gto):
    if gto[i] == "G36*":
        j = i
        while gto[j] != "G37*": j += 1
        pts = [tuple(int(v) for v in re.match(r"X(-?\d+)Y(-?\d+)", l).groups()) for l in gto[i + 1:j]]
        chunks.append(("region", gto[i:j + 1], pts)); i = j + 1
    else:
        chunks.append(("line", [gto[i]], None)); i += 1
def region_box_svg(pts):
    xs = [p[0] / 1e6 * S + OX for p in pts]; ys = [(H - p[1] / 1e6) * S + OY for p in pts]
    return min(xs), min(ys), max(xs), max(ys)
kept = []; removed = 0
for kind, ls, pts in chunks:
    if kind == "region" and inside_any(region_box_svg(pts)):
        removed += 1; continue
    kept += ls
# drop the end-of-file marker, append new items, close
while kept and kept[-1] == "": kept.pop()
assert kept[-1] == "M02*"; kept.pop()
def region(pts):
    r = ["G36*", "X%dY%dD02*" % pts[0]] + ["X%dY%dD01*" % p for p in pts[1:] + [pts[0]]] + ["G37*"]
    return r
for rings in labels:
    dp = depths(rings); P = [[G(p) for p in r] for r in rings]
    kept.append("%LPD*%")
    for p, d in zip(P, dp):
        if d % 2 == 0: kept += region(p)
    if any(d % 2 for d in dp):
        kept.append("%LPC*%")
        for p, d in zip(P, dp):
            if d % 2 == 1: kept += region(p)
        kept.append("%LPD*%")
kept.append("%LPD*%")
def quad(l):
    x1, y1, x2, y2, w = l; L = math.hypot(x2 - x1, y2 - y1)
    nx, ny = -(y2 - y1) / L * w / 2, (x2 - x1) / L * w / 2
    return [(x1 + nx, y1 + ny), (x2 + nx, y2 + ny), (x2 - nx, y2 - ny), (x1 - nx, y1 - ny)]
for l in lines: kept += region([G(p) for p in quad(l)])
kept.append("M02*")
os.makedirs(os.path.join(out, "gerber"), exist_ok=True)
open(os.path.join(out, "gerber", "hexaclid_panel.GTO"), "w").write("\n".join(kept) + "\n")
print("GTO: removed", removed, "regions")

# ---------------------------------------------------------------- DXF label artwork
dxf = open(os.path.join(src, "dxf", "hexaclid_barlow_labels_artwork.dxf")).read().split("\n")
# entities start at '0' followed by an entity name
ents = []; k = 0
while dxf[k:k + 2] != ["0", "LWPOLYLINE"]: k += 1
head = dxf[:k]; body = dxf[k:]
idx = [j for j in range(0, len(body) - 1) if body[j] == "0" and body[j + 1] in ("LWPOLYLINE", "ENDSEC")]
ents = [body[idx[a]:idx[a + 1]] for a in range(len(idx) - 1)]
tail = body[idx[-1]:]
maxh = 0; kept_e = []; dropped = 0
for e in ents:
    if e[1] != "LWPOLYLINE": kept_e.append(e); continue
    layer = e[e.index("8") + 1] if "8" in e else ""
    hh = int(e[e.index("5") + 1], 16); maxh = max(maxh, hh)
    xs = []; ys = []
    for a in range(len(e) - 1):
        if e[a] == "10": xs.append(float(e[a + 1]))
        if e[a] == "20": ys.append(float(e[a + 1]))
    b = (min(xs) * S + OX, (H - max(ys)) * S + OY, max(xs) * S + OX, (H - min(ys)) * S + OY)
    if layer == "LABELS" and inside_any(b): dropped += 1; continue
    kept_e.append(e)
cnt = [maxh]
def hnd():
    cnt[0] += 1; return "%X" % cnt[0]
def dpoly(pts, layer):
    o = ["0", "LWPOLYLINE", "5", hnd(), "100", "AcDbEntity", "8", layer, "100", "AcDbPolyline", "90", str(len(pts)), "70", "1"]
    for x, y in pts: o += ["10", "%.4f" % x, "20", "%.4f" % (H - y)]
    return o
new_e = []
for rings in labels:
    for r in rings: new_e.append(dpoly([mm(p) for p in r], "LABELS"))
for l in lines: new_e.append(dpoly([mm(p) for p in quad(l)], "TICKS"))
os.makedirs(os.path.join(out, "dxf"), exist_ok=True)
flat = head + [x for e in kept_e + new_e for x in e] + tail
open(os.path.join(out, "dxf", "hexaclid_barlow_labels_artwork.dxf"), "w").write("\n".join(flat))
print("DXF: removed", dropped, "polylines")
