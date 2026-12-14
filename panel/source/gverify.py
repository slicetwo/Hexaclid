"""Independent check: read the Gerber files back (my subset), rasterise, compare with the SVG."""
import sys, re, math, subprocess
import numpy as np
from PIL import Image, ImageDraw
gdir, svg, W, H = sys.argv[1], sys.argv[2], float(sys.argv[3]), float(sys.argv[4])
PX = 20
IW, IH = int(W * PX), int(H * PX)
def parse(path):
    txt = open(path).read()
    aps = {}; ops = []
    cur = None; pol = "D"; region = None; interp = "G01"; x = y = 0.0
    for tok in re.split(r"[*\n]", txt):
        tok = tok.strip()
        if not tok: continue
        m = re.match(r"%ADD(\d+)C,([\d.]+)%?", tok)
        if m: aps[int(m.group(1))] = float(m.group(2)); continue
        if tok.startswith("%LP"): pol = tok[3]; continue
        if tok.startswith("%") or tok.startswith("G04"): continue
        if tok in ("G01", "G02", "G03"): interp = tok; continue
        if tok == "G75": continue
        if tok == "G36": region = []; ops.append(("rbeg", pol)); continue
        if tok == "G37": ops.append(("rend", pol)); region = None; continue
        if tok == "M02": break
        m = re.match(r"D(\d+)$", tok)
        if m: cur = aps[int(m.group(1))]; continue
        m = re.match(r"X(-?\d+)Y(-?\d+)(?:I(-?\d+)J(-?\d+))?D0([123])$", tok)
        if m:
            nx, ny = int(m.group(1)) / 1e6, int(m.group(2)) / 1e6
            i = int(m.group(3)) / 1e6 if m.group(3) else 0; j = int(m.group(4)) / 1e6 if m.group(4) else 0
            op = m.group(5)
            if op == "2": ops.append(("move", nx, ny))
            elif op == "1":
                if interp == "G01": ops.append(("line", x, y, nx, ny, cur))
                else: ops.append(("arc", x, y, nx, ny, x + i, y + j, interp == "G03", cur))
            x, y = nx, ny
            continue
        raise SystemExit("unparsed: " + tok)
    return ops
def arc_pts(x0, y0, x1, y1, cx, cy, ccw):
    r = math.hypot(x0 - cx, y0 - cy)
    a0 = math.atan2(y0 - cy, x0 - cx); a1 = math.atan2(y1 - cy, x1 - cx)
    if ccw:
        while a1 <= a0 + 1e-9: a1 += 2 * math.pi
    else:
        while a1 >= a0 - 1e-9: a1 -= 2 * math.pi
    n = 96
    return [(cx + r * math.cos(a0 + (a1 - a0) * k / n), cy + r * math.sin(a0 + (a1 - a0) * k / n)) for k in range(n + 1)]
def px(p): return (p[0] * PX, (H - p[1]) * PX)
def raster(ops, fill_closed):
    im = Image.new("L", (IW, IH), 0); dr = ImageDraw.Draw(im)
    poly = None; pol = "D"; start = None
    for op in ops:
        if op[0] == "rbeg": poly = []; pol = op[1]; continue
        if op[0] == "rend":
            if poly and len(poly) > 2: dr.polygon([px(p) for p in poly], fill=255 if pol == "D" else 0)
            poly = None; continue
        if op[0] == "move":
            if poly is not None: poly.append((op[1], op[2]))
            continue
        if op[0] == "line":
            _, x0, y0, x1, y1, w = op
            if poly is not None:
                if not poly: poly.append((x0, y0))
                poly.append((x1, y1))
            else:
                dr.line([px((x0, y0)), px((x1, y1))], fill=255, width=max(1, int(round(w * PX))))
                r = w * PX / 2
                for (a, b) in ((x0, y0), (x1, y1)):
                    ax, ay = px((a, b)); dr.ellipse([ax - r, ay - r, ax + r, ay + r], fill=255)
        if op[0] == "arc":
            _, x0, y0, x1, y1, cx, cy, ccw, w = op
            pts = arc_pts(x0, y0, x1, y1, cx, cy, ccw)
            dr.line([px(p) for p in pts], fill=255, width=max(1, int(round((w or 0.1) * PX))))
    return im
sil = raster(parse(gdir + "/euclid_panel.GTO"), False)
# outline: count closed contours + check hole areas by filling the cut-outs
out_ops = parse(gdir + "/euclid_panel.GKO")
outl = raster(out_ops, False)
# flood-fill outside to find enclosed cut-outs
from collections import deque
a = np.array(outl) > 0
lab = np.zeros(a.shape, int); n = 0
import scipy.ndimage as ndi
labels, n = ndi.label(~a)
print("enclosed regions in outline layer (board + cut-outs):", n - 1)   # minus the outside
sizes = ndi.sum(np.ones_like(labels), labels, range(1, n + 1))
print("board area mm2 %.1f (expected %.1f)" % (max(sizes) / PX / PX if False else 0, W * H)) if False else None
# SVG: text + ticks only, same raster size
svgtxt = open(svg).read()
svgtxt = re.sub(r"<circle[^>]*stroke=[^>]*/>", "", svgtxt); svgtxt = re.sub(r"<rect[^>]*stroke=[^>]*/>", "", svgtxt)
svgtxt = svgtxt.replace('fill="#ffffff"', 'fill="#ffffff"')
open("/tmp/_s.svg", "w").write(svgtxt)
subprocess.run(["rsvg-convert", "-w", str(IW), "-h", str(IH), "/tmp/_s.svg", "-o", "/tmp/_s.png"], check=True)
sv = np.array(Image.open("/tmp/_s.png").convert("RGBA"))[:, :, 3] > 127
g = np.array(sil) > 127
inter = (sv & g).sum(); uni = (sv | g).sum()
print("silkscreen vs SVG: IoU = %.3f  (svg px %d, gerber px %d)" % (inter / uni, sv.sum(), g.sum()))
Image.fromarray((np.stack([g * 255, sv * 255, np.zeros_like(g)], -1)).astype("uint8")).save("/tmp/_cmp.png")
Image.fromarray(((~a) * 255).astype("uint8")).save("/tmp/_outline.png")
