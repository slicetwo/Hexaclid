#!/usr/bin/env python3
"""Labeled mockup of the Pachinko panel for the six-channel Euclidean
sequencer (design spec v0.2). Control positions come from the Pachinko panel
photo; labels are the new functions. Writes euclid_panel_v2_mockup.svg."""

import sys; sys.path.insert(0, "/home/claude/panel_v3")
import exact as E, pos
DX, DY = 55, 40  # panel-pixel coordinates -> canvas coordinates
S = 795.0 / E.PW  # pixels per mm (exact panel width 60.45 mm = 795 px)
PH_PX = int(round(E.PH * S))
W, H = 2100, 2330 + (PH_PX - 1660)
def mm2px(mx, my):
    return 565.0 + mx * S, 130.0 + my * S
_K = {"RATE":(730,375),"TBIAS":(735,690),"JITTER":(725,1025),"SPREAD":(1195,345),"XBIAS":(1195,690),"STEPS":(1180,1030),"DEJAVU":(940,495),"LENGTH":(935,905)}
_B = {"E":(630,515),"B":(632,855),"M":(1295,515),"I":(1295,857),"EXT":(962,1115)}
_D = {"TDV":(880,315),"XDV":(1045,315)}
_J = {(692,1280):0,(855,1285):0,(1065,1285):0,(1230,1285):0,(628,1425):0,(760,1425):0,(893,1425):0,(1025,1425):0,(1165,1425):0,(1295,1425):0,(628,1595):0,(762,1595):0,(893,1595):0,(1027,1595):0,(1160,1595):0,(1297,1595):0}
_EX = {}
for _it, _h, _w in ((_K, E.POT_HOLES, "K"), (_B, E.BTN_HOLES, "B"), (_D, E.DV_HOLES, "D"),
                    ({str(k): k for k in _J}, E.JACK_HOLES, "J")):
    for _n, (_p, _d) in pos.snap(_it, _h, _w).items():
        _EX[_it[_n]] = mm2px(*_p)
def ex(x, y):
    return _EX[(x, y)]
FONT = "DejaVu Sans, Helvetica, Arial, sans-serif"

# Colours
PAPER = "#f4f2ee"
PANEL = "#17181c"
INK = "#1a1a1a"
SUB = "#444444"
LINE = "#8a8a8a"
T_COL = "#e0a030"   # T group (channels 1-3)
X_COL = "#4aa3df"   # X group (channels 4-6)
MOD = {
    "steps": "#3b82f6",
    "rot": "#14b8a6",
    "gate": "#f59e0b",
    "rand": "#ef4444",
    "prob": "#a855f7",
    "xmode": "#22c55e",
    "tap": "#e5e7eb",
}

out = []
def add(s): out.append(s)

def P(x, y):
    return x + DX, y + DY

ORX, ORY = 565 + DX, 130 + DY   # canvas pixel of the panel top-left
def esc(t):
    return t.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")

TS = 1.5  # on-panel text scale (v3: a little bigger)
import sys as _sys
INV = "--inverted" in _sys.argv
MODE = "words" if "--words" in _sys.argv else "digits"
SAIRA = "--saira" in _sys.argv
BEBAS = "--bebas" in _sys.argv
BARLOW = "--barlow" in _sys.argv or SAIRA or BEBAS   # either open-licence set: all caps, no added "1" flag
FONT_REG = "/home/claude/panel_v3/" + ("BebasNeue-Regular.ttf" if BEBAS else "SairaCondensed-Medium.ttf" if SAIRA else "BarlowCondensed-Medium.ttf" if BARLOW else "FontRegular.otf")
FONT_BOLD = "/home/claude/panel_v3/" + ("BebasNeue-Regular.ttf" if BEBAS else "SairaCondensed-Bold.ttf" if SAIRA else "BarlowCondensed-Bold.ttf" if BARLOW else "FontBold.otf")
_W = ["One", "Two", "Three", "Four", "Five", "Six"]
def nm(n): return _W[n - 1] if MODE == "words" else "0%d" % n
BG, TXT = ("#ffffff", "#000000") if INV else ("#000000", "#ffffff")
TRANSP = "--transparent" in _sys.argv
BOXED = "--boxed" in _sys.argv
SUFFIX = ("_bebas" if BEBAS else "_saira" if SAIRA else "_barlow" if BARLOW else "") + "_" + MODE + ("_boxed" if BOXED else "") + ("_inverted" if INV else "") + ("_transparent" if TRANSP else "")
LABELS = []; TICKS = []
import os, json as _json
JOVR = _json.load(open(f"jack_labels_{MODE}.json")) if os.path.exists(f"jack_labels_{MODE}.json") else {}
def bar(x1, y1, x2, y2, w=0.5):
    TICKS.append(dict(x1_mm=x1, y1_mm=y1, x2_mm=x2, y2_mm=y2, width_mm=w, cap='butt'))
    add(f'<line x1="{ORX + x1 * S:.1f}" y1="{ORY + y1 * S:.1f}" x2="{ORX + x2 * S:.1f}" y2="{ORY + y2 * S:.1f}" stroke="{TXT}" stroke-width="{w * S:.1f}" stroke-linecap="butt"/>')

DISP = ({"F0%d" % i: _W[i - 1] for i in range(1, 7)} | {"SHF": "SHIFT", "Clock": "CLOCK", "TClk": "CLK:A", "XClk": "CLK:B"}) if MODE == "words" else {}   # v5: fill jacks labelled One..Six
# v5: rows 1 and 2 of jack labels sit ABOVE their jacks, centred on them (output row stays below)
_ABOVE = {"F01": (10.03, 87.15), "F02": (22.1, 87.15), "F05": (38.61, 87.15), "F06": (50.67, 87.15),
          "SHF": (4.95, 97.92), "TClk": (15.11, 97.94), "F03": (25.27, 97.94), "F04": (35.43, 97.94),
          "XClk": (45.59, 97.94), "Clock": (55.76, 97.94)}
for _k, (_jx, _jy) in _ABOVE.items():
    JOVR[_k] = dict(x_mm=_jx, y_mm=round(_jy - 4.72, 3), size_mm=2.1 if _jy < 90 else 2.0)
JOVR['Clock'].update(x_mm=53.6, size_mm=2.0)
JOVR['SHF'].update(x_mm=7.1, size_mm=2.0)
def text(x, y, s, size=18, fill="#fff", anchor="middle", weight="normal", font=None, font_file=None):
    size = round(size * TS, 1)
    if BARLOW: s = s.upper()
    if not font_file: font_file = FONT_BOLD if weight == "bold" else FONT_REG
    _e = dict(text=s, x_mm=round((x - ORX) / S, 3), y_mm=round((y - ORY) / S, 3),
                       size_px=size, size_mm=round(size / S, 2), anchor=anchor, weight=weight)
    if font_file: _e["font_file"] = font_file
    LABELS.append(_e)
    if font_file:   # draw from the real glyph outlines so the picture matches the Gerber
        from matplotlib.textpath import TextPath, TextToPath
        from matplotlib.font_manager import FontProperties
        _fp = FontProperties(fname=font_file); _mm = size / S
        _tp = TextPath((0, 0), s, size=_mm, prop=_fp)
        _f2 = _fp.copy(); _f2.set_size(_mm)
        _w, _, _ = TextToPath().get_text_width_height_descent(s, _f2, False)
        _off = -_w / 2 if anchor == "middle" else 0
        _d = ""
        for _poly in _tp.to_polygons(closed_only=True):
            _d += "M" + " L".join("%.2f,%.2f" % (x + (_off + px) * S, y - py * S) for px, py in _poly[:-1]) + " Z "
        add(f'<path d="{_d}" fill="{fill}" fill-rule="evenodd"/>')
        # Some fonts draw "1" as a bare bar: add a small flag to every 1
        if "1" in s and not BARLOW:
            _e1 = TextPath((0, 0), "1", size=_mm, prop=_fp).get_extents()
            _sw = _e1.width; _top = _e1.y1; _fl = _top * 0.25
            for _i, _ch in enumerate(s):
                if _ch != "1": continue
                _wp = 0.0 if _i == 0 else TextToPath().get_text_width_height_descent(s[:_i], _f2, False)[0]
                _gx = (x - ORX) / S + _off + _wp + _e1.x0 + _sw / 2     # stem centre, mm
                _gy = (y - ORY) / S - _top                               # top of the stem, mm (y down)
                _sx = _gx - _sw / 2 + 0.0
                bar(round(_gx, 3), round(_gy + _sw * 0.5, 3), round(_gx - _fl, 3), round(_gy + _fl, 3), round(_sw * 0.75, 3))
        return
    add(f'<text x="{x}" y="{y}" font-family="{font or FONT}" font-size="{size}" '
        f'font-weight="{weight}" fill="{fill}" text-anchor="{anchor}">{esc(s)}</text>')

# ---------------------------------------------------------------- canvas
add(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{ORX} {ORY} {795} {PH_PX}" width="{E.PW:.3f}mm" height="{E.PH:.3f}mm">')
HOLES = []
def hole(kind, d, x, y): HOLES.append(dict(kind=kind, diameter_mm=round(d, 2), x_mm=round(x, 3), y_mm=round(y, 3)))
for k, tl in (("pot", E.POT_HOLES), ("button", E.BTN_HOLES), ("deja_vu_button", E.DV_HOLES), ("jack", E.JACK_HOLES), ("led", E.LED_HOLES)):
    d = E.D[{"pot": "06", "button": "03", "deja_vu_button": "04", "jack": "05", "led": "01"}[k]]
    for h in tl:
        p = h[0] if isinstance(h[0], (tuple, list)) else h
        hole(k, d, p[0], p[1])
add('<defs><mask id="cut" maskUnits="userSpaceOnUse" x="{}" y="{}" width="795" height="{}"><rect x="{}" y="{}" width="795" height="{}" fill="#fff"/>'.format(ORX, ORY, PH_PX, ORX, ORY, PH_PX)
    + "".join(f'<circle cx="{ORX + h["x_mm"] * S:.2f}" cy="{ORY + h["y_mm"] * S:.2f}" r="{h["diameter_mm"] / 2 * S:.2f}" fill="#000"/>' for h in HOLES)
    + "@@SLOTS@@</mask></defs>")

# ---------------------------------------------------------------- panel
PX0, PY0 = P(565, 130)
PW, PH = 795, PH_PX
if not TRANSP:
    add(f'<rect x="{PX0}" y="{PY0}" width="{PW}" height="{PH}" rx="0" fill="{BG}" mask="url(#cut)"/>')
else:   # transparent: no panel, just hole outlines + text/ticks
    for _h in HOLES:
        add(f'<circle cx="{ORX + _h["x_mm"] * S:.2f}" cy="{ORY + _h["y_mm"] * S:.2f}" r="{_h["diameter_mm"] / 2 * S:.2f}" fill="none" stroke="{TXT}" stroke-width="1.6"/>')
    for (xa, ya), (xb, yb) in E.SLOTS:
        _sx, _sy = (xa + xb) / 2.0, (ya + yb) / 2.0
        _sl, _sw = abs(xa - xb) + E.D["02"], E.D["02"]
        add(f'<rect x="{ORX+(_sx-_sl/2)*S:.2f}" y="{ORY+(_sy-_sw/2)*S:.2f}" width="{_sl*S:.2f}" height="{_sw*S:.2f}" rx="{_sw/2*S:.2f}" fill="none" stroke="{TXT}" stroke-width="1.6"/>')
SLOT_MASK = ""
SLOTS_J = []
for (xa, ya), (xb, yb) in E.SLOTS:
    sx, sy = (xa + xb) / 2.0, (ya + yb) / 2.0
    sl, sw = abs(xa - xb) + E.D["02"], E.D["02"]
    SLOT_MASK += f'<rect x="{ORX+(sx-sl/2)*S:.2f}" y="{ORY+(sy-sw/2)*S:.2f}" width="{sl*S:.2f}" height="{sw*S:.2f}" rx="{sw/2*S:.2f}" fill="#000"/>'
    SLOTS_J.append(dict(kind="slot", length_mm=round(sl, 2), width_mm=round(sw, 2), x_mm=round(sx, 3), y_mm=round(sy, 3)))
out = [o.replace("@@SLOTS@@", SLOT_MASK) for o in out]




import math
SWEEP = 300.0  # degrees of knob travel centred on 12 o'clock (assumed)
RATIOS = ["/16", "/8", "/7", "/5", "/4", "/3", "/2", "x1", "x2", "x3", "x4"]
TICK = "#d6d6d6"

def _pol(cx, cy, r, frac):
    a = math.radians(-SWEEP / 2 + frac * SWEEP)
    return cx + r * math.sin(a), cy - r * math.cos(a)

def tick(cx, cy, frac, r1, r2, w=2.0):
    w = max(w, 0.2 * S)   # silkscreen: keep every line >= 0.2 mm (JLCPCB minimum is about 0.15)
    x1, y1 = _pol(cx, cy, r1, frac)
    x2, y2 = _pol(cx, cy, r2, frac)
    TICKS.append(dict(x1_mm=round((x1 - ORX) / S, 3), y1_mm=round((y1 - ORY) / S, 3), x2_mm=round((x2 - ORX) / S, 3), y2_mm=round((y2 - ORY) / S, 3), width_mm=round(w / S, 2)))
    add(f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" stroke="{TXT}" stroke-width="{w}" stroke-linecap="round"/>')

def tlabel(cx, cy, frac, r, s, size):
    x, y = _pol(cx, cy, r, frac)
    text(x, y + round(size * TS, 1) * 0.35, s, size, TXT, "middle", "bold")

def knob_ticks(cx, cy, kind):
    RIN = 70
    if kind == "generic":
        for i in range(11):
            major = i in (0, 5, 10)
            tick(cx, cy, i / 10, RIN, 98 if major else 84, 2.6 if major else 1.8)
    elif kind == "shuffle":
        for i in range(7):
            tick(cx, cy, i / 6, RIN, 90, 2.2)
        for i in range(6):
            tlabel(cx, cy, (i + 0.5) / 6, 112, str(i), 20)
    elif kind == "tempo":
        for i in range(11):
            tick(cx, cy, i / 10, RIN, 92, 2.4)
            tlabel(cx, cy, i / 10, 112, RATIOS[i], 16)
        for frac, txt in ((0.0, "30"), (0.5, "135"), (1.0, "300")):
            tick(cx, cy, frac, 134, 148, 2.6)
            tlabel(cx, cy, frac, 166, txt, 17)

# ------------------------------------------------------------ element draw
def knob(cx, cy, ring, r=46):
    return
    add(f'<circle cx="{cx}" cy="{cy}" r="{r+10}" fill="none" stroke="{ring}" stroke-width="5"/>')
    add(f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="#2b2d33" stroke="#3d4048" stroke-width="3"/>')
    add(f'<circle cx="{cx}" cy="{cy}" r="{r-14}" fill="#34363d"/>')
    add(f'<circle cx="{cx-r*0.45}" cy="{cy+r*0.45}" r="5" fill="#fff"/>')

def button(cx, cy, ring, big=False):
    return
    if big:
        add(f'<circle cx="{cx}" cy="{cy}" r="{E.D["04"]/2*S:.1f}" fill="#e8e6dc" stroke="{ring}" stroke-width="6"/>')
    else:
        add(f'<circle cx="{cx}" cy="{cy}" r="34" fill="#1e2026" stroke="{ring}" stroke-width="6"/>')
        add(f'<circle cx="{cx}" cy="{cy}" r="24" fill="#2b2d33"/>')

def jack(cx, cy, ring):
    return
    add(f'<circle cx="{cx}" cy="{cy}" r="38" fill="#b9bcc2" stroke="{ring}" stroke-width="4"/>')
    add(f'<circle cx="{cx}" cy="{cy}" r="25" fill="#16171a"/>')
    add(f'<circle cx="{cx}" cy="{cy}" r="9" fill="#6b6e75"/>')

def led(cx, cy, col="#d8d4b8"):
    return
    add(f'<circle cx="{cx}" cy="{cy}" r="11" fill="{col}" stroke="#000" stroke-width="1"/>')

# ---- knobs: photo coords
KN = {
    "RATE":   (730, 375, T_COL, nm(1)),
    "TBIAS":  (735, 690, T_COL, nm(2)),
    "JITTER": (725, 1025, T_COL, nm(3)),
    "SPREAD": (1195, 345, X_COL, nm(4)),
    "XBIAS":  (1195, 690, X_COL, nm(5)),
    "STEPS":  (1180, 1030, X_COL, nm(6)),
    "DEJAVU": (940, 495, "#c9c9c9", "SHIFT"),
    "LENGTH": (935, 905, "#c9c9c9", "TEMPO"),
}
KN = {k: (*ex(v[0], v[1]), v[2], v[3]) for k, v in KN.items()}
for name, (x, y, ring, lab) in KN.items():
    cx, cy = P(x, y)
    knob(cx, cy, ring)
    kind = "shuffle" if name == "DEJAVU" else ("tempo" if name == "LENGTH" else "generic")
    knob_ticks(cx, cy, kind)
    if name == "LENGTH":
        pass   # TEMPO label removed
    else:
        text(cx, cy + 122, lab, 22, TXT, "middle", "bold")

# ---- buttons
BT = {
    "TDV":  (880, 315, MOD["steps"], True, "STEPS"),
    "XDV":  (1045, 315, MOD["rot"], True, "ROTATE"),
    "E":    (630, 515, MOD["gate"], False, "GATE"),
    "B":    (632, 855, MOD["rand"], False, "RNDGATE"),
    "M":    (1295, 515, MOD["prob"], False, "PROB"),
    "I":    (1295, 857, MOD["xmode"], False, "BMODE"),
    "EXT":  (962, 1115, MOD["tap"], False, "TAP"),
}
BT = {k: (*ex(v[0], v[1]), v[2], v[3], v[4]) for k, v in BT.items()}
for name, (x, y, ring, big, lab) in BT.items():
    cx, cy = P(x, y)
    button(cx, cy, ring, big)
    if big:
        text(cx, cy - E.D["04"] / 2 * S - 16, lab, 17, TXT, "middle", "bold")
    else:
        text(cx, cy + 66, lab, 15 if lab == "RNDGATE" else 18, TXT, "middle", "bold")
        if name == "I":
            text(cx, cy + 66 + 26, "BTIME", 18, TXT, "middle", "bold")
        if name == "EXT":
            text(cx, cy + 66 + 22, "SWING", 14, TXT, "middle", "bold")   # TAP + hold a knob
# button LEDs
for (lx, ly) in E.LED_HOLES:
    led(*P(*mm2px(lx, ly)))

# ---- jacks
JK = [
    # photo x, y, label, kind
    (692, 1280, "F01", "in", T_COL), (855, 1285, "F02", "in", T_COL),
    (1065, 1285, "F05", "in", X_COL), (1230, 1285, "F06", "in", X_COL),
    (628, 1425, "SHF", "in", "#c9c9c9"), (760, 1425, "TClk", "clk", T_COL),
    (893, 1425, "F03", "in", T_COL), (1025, 1425, "F04", "in", X_COL),
    (1165, 1425, "XClk", "clk", X_COL), (1295, 1425, "Clock", "out", "#ffffff"),
    (628, 1595, nm(1), "out", T_COL), (762, 1595, nm(2), "out", T_COL),
    (893, 1595, nm(3), "out", T_COL), (1027, 1595, nm(4), "out", X_COL),
    (1160, 1595, nm(5), "out", X_COL), (1297, 1595, nm(6), "out", X_COL),
]
# white band behind the output row, like the original
bx, by = P(580, 1535)
add(f'<rect x="{bx}" y="{by}" width="{780}" height="{150}" rx="6" fill="#e6e4da" opacity="0"/>')
JK = [(*ex(j[0], j[1]), j[2], j[3], j[4]) for j in JK]
for (x, y, lab, kind, ring) in JK:
    cx, cy = P(x, y)
    jack(cx, cy, ring)
    disp = DISP.get(lab, lab)
    if lab in JOVR:
        o = JOVR[lab]
        for _i, _ln in enumerate(disp.split("\n")):
            text(ORX + o["x_mm"] * S, ORY + (o["y_mm"] + 1.3 * o["size_mm"] * _i) * S, _ln, o["size_mm"] * S / TS, TXT, "middle", "bold")
    elif kind == "out":
        text(cx, cy + 62, disp, 16, TXT, "middle", "bold")
    else:
        text(cx, cy - 52, disp, 16, TXT, "middle", "bold")

# ---- v5: output / fill brackets. FILL and OUTPUTS use the same type size; optional boxes (--boxed).
from matplotlib.textpath import TextPath as _TP
from matplotlib.font_manager import FontProperties as _FP
OUT_FONT = FONT_REG   # boxed words use the regular weight
BR_SIZE = 3.3            # mm, same for FILL and OUTPUTS
BOX_LW = 0.3; PADX = 0.7; PADY = 0.6; GAP = 0.6
def br_label(cx, cy, s, anchor_y):
    """draw s centred on cx; anchor_y='mid' centres the capitals on cy, 'top' puts the capital top at cy.
    returns (left, top, right, bottom) of the text (mm)."""
    e = _TP((0, 0), s, size=BR_SIZE, prop=_FP(fname=OUT_FONT)).get_extents()
    base = cy + e.y1 / 2 if anchor_y == "mid" else cy + e.y1
    text(ORX + cx * S, ORY + base * S, s, BR_SIZE * S / TS, TXT, "middle", "normal", font_file=OUT_FONT)
    return (cx - e.width / 2, base - e.y1, cx + e.width / 2, base - e.y0)
def box_outline(l, t, r, b):
    h = BOX_LW / 2
    bar(round(l - h, 3), round(t, 3), round(r + h, 3), round(t, 3), BOX_LW)
    bar(round(l - h, 3), round(b, 3), round(r + h, 3), round(b, 3), BOX_LW)
    bar(round(l, 3), round(t - h, 3), round(l, 3), round(b + h, 3), BOX_LW)
    bar(round(r, 3), round(t - h, 3), round(r, 3), round(b + h, 3), BOX_LW)
# output row
_xs = [4.95, 15.11, 25.27, 35.43, 45.59, 55.75]
for _a, _b in zip(_xs[:-1], _xs[1:]):
    bar(round(_a + 3.6, 3), 111.91, round(_b - 3.6, 3), 111.91)
_cx = round((45.59 + 55.75) / 2, 3)   # dead centre between XClk and Clock
bar(_cx, 111.91, _cx, round(97.94 - 0.25, 3))
bar(_cx, 97.94, round(55.75 - 3.6, 3), 97.94)
_top_out = 120.6
_l, _t, _r, _b = br_label(30.35, _top_out + (PADY if BOXED else 0), "OUTPUTS", "top")
if BOXED:
    box_outline(_l - PADX, _t - PADY, _r + PADX, _b + PADY); bar(30.35, 111.91, 30.35, round(_t - PADY, 3))
else:
    bar(30.35, 111.91, 30.35, round(_t - GAP, 3))
# fill row
_fy = 87.15; _sx = round((22.1 + 38.61) / 2, 3)
bar(round(10.03 + 3.6, 3), _fy, round(22.1 - 3.6, 3), _fy)
bar(round(38.61 + 3.6, 3), _fy, round(50.67 - 3.6, 3), _fy)
_l, _t, _r, _b = br_label(_sx, _fy, "FILL", "mid")
_pl, _pr, _pb = (_l - PADX, _r + PADX, _b + PADY) if BOXED else (_l - GAP, _r + GAP, _b + GAP)
bar(round(22.1 + 3.6, 3), _fy, round(_pl, 3), _fy)
bar(round(_pr, 3), _fy, round(38.61 - 3.6, 3), _fy)
if BOXED: box_outline(_pl, _t - PADY, _pr, _pb)
bar(_sx, round(_pb, 3), _sx, 97.94)
bar(round(25.27 + 3.6, 3), 97.94, round(35.43 - 3.6, 3), 97.94)
# ---- v5: module name
from matplotlib.textpath import TextPath as _TP2
_e = _TP2((0, 0), "HEXACLID", size=BR_SIZE, prop=_FP(fname=OUT_FONT)).get_extents()
_l, _t, _r, _b = br_label(30.35, 5.06 - _e.y1, "HEXACLID", "top")
if BOXED:
    box_outline(_l - PADX, _t - PADY, _r + PADX, _b + PADY)

add('</svg>')
open(f"euclid_panel_v4{SUFFIX}.svg", "w").write("\n".join(out))
import json
json.dump(dict(name="Hexaclid panel v5", units="mm", origin="top-left, y down",
   width_mm=round(E.PW, 3), height_mm=round(E.PH, 3), hp=12, background="white" if INV else "black", text_colour="black" if INV else "white",
   holes=HOLES + SLOTS_J, labels=LABELS, ticks=TICKS), open(f"euclid_panel_v4{SUFFIX}.json", "w"), indent=1)
print("written", len(HOLES), "holes", len(LABELS), "labels", len(TICKS), "ticks")
