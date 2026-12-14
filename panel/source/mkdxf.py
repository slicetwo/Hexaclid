"""DXF (R2000 ASCII, mm) for Front Panel Designer. usage: mkdxf.py panel.json outdir name"""
import json, sys, os, math
from matplotlib.textpath import TextPath, TextToPath
from matplotlib.font_manager import FontProperties
src, outdir, name = sys.argv[1:4]
d = json.load(open(src)); W, H = d["width_mm"], d["height_mm"]
os.makedirs(outdir, exist_ok=True)
def head():
    return ["0","SECTION","2","HEADER","9","$ACADVER","1","AC1015","9","$INSUNITS","70","4",
            "9","$MEASUREMENT","70","1","0","ENDSEC","0","SECTION","2","ENTITIES"]
cnt=[0x100]
def hnd():
    cnt[0]+=1; return "%X"%cnt[0]
def poly(pts, layer, closed=True, bulges=None):
    o=["0","LWPOLYLINE","5",hnd(),"100","AcDbEntity","8",layer,"100","AcDbPolyline",
       "90",str(len(pts)),"70","1" if closed else "0"]
    for i,(x,y) in enumerate(pts):
        o+=["10","%.4f"%x,"20","%.4f"%(H-y)]
        if bulges and bulges[i]: o+=["42","%.6f"%bulges[i]]
    return o
def circle(x,y,r,layer):
    return ["0","CIRCLE","5",hnd(),"100","AcDbEntity","8",layer,"100","AcDbCircle",
            "10","%.4f"%x,"20","%.4f"%(H-y),"30","0","40","%.4f"%r]
tail=["0","ENDSEC","0","EOF"]
# ---- panel: outline + cut-outs (y flipped to bottom-left origin)
o=head()
o+=poly([(0,0),(W,0),(W,H),(0,H)],"OUTLINE")
for h in d["holes"]:
    if h["kind"]=="slot":
        cx,cy,L,w=h["x_mm"],h["y_mm"],h["length_mm"],h["width_mm"]; r=w/2; a=L/2-r
        # board coords y down; y flip reverses arc sense, so use -1 bulge here
        pts=[(cx-a,cy-r),(cx+a,cy-r),(cx+a,cy+r),(cx-a,cy+r)]
        o+=poly(pts,"CUTOUTS",True,[0,-1,0,-1])
    else:
        o+=circle(h["x_mm"],h["y_mm"],h["diameter_mm"]/2,"CUTOUTS")
open(os.path.join(outdir,name+"_panel_cutouts.dxf"),"w").write("\n".join(o+tail)+"\n")
# ---- artwork: label outlines + ticks as closed polygons
def contains(p,q):
    x,y=q;ins=False;n=len(p)
    for i in range(n):
        x1,y1=p[i];x2,y2=p[(i+1)%n]
        if (y1>y)!=(y2>y) and x<(x2-x1)*(y-y1)/(y2-y1)+x1: ins=not ins
    return ins
o=head(); nl=0
for l in d["labels"]:
    fp=FontProperties(fname=l["font_file"]) if l.get("font_file") else FontProperties(family="DejaVu Sans",weight=l["weight"]); size=l["size_mm"]
    tp=TextPath((0,0),l["text"],size=size,prop=fp)
    fp2=fp.copy(); fp2.set_size(size)
    wid,_,_=TextToPath().get_text_width_height_descent(l["text"],fp2,False)
    off=-wid/2 if l["anchor"]=="middle" else 0
    for p in tp.to_polygons(closed_only=True):
        if len(p)<4: continue
        pts=[(l["x_mm"]+off+px, l["y_mm"]-py) for px,py in p[:-1]]   # back to y-down
        o+=poly(pts,"LABELS")
    nl+=1
for t in d["ticks"]:
    x1,y1,x2,y2,w=t["x1_mm"],t["y1_mm"],t["x2_mm"],t["y2_mm"],t["width_mm"]
    dx,dy=x2-x1,y2-y1;L=math.hypot(dx,dy);nx,ny=-dy/L*w/2,dx/L*w/2
    o+=poly([(x1+nx,y1+ny),(x2+nx,y2+ny),(x2-nx,y2-ny),(x1-nx,y1-ny)],"TICKS")
open(os.path.join(outdir,name+"_labels_artwork.dxf"),"w").write("\n".join(o+tail)+"\n")
print(nl,"labels",len(d["ticks"]),"ticks")
