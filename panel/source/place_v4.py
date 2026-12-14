import json,sys,itertools
R=float(sys.argv[1]) if len(sys.argv)>1 else 4.8
MODE=sys.argv[2]
_W=['One','Two','Three','Four','Five','Six']
def nm(n): return _W[n-1] if MODE=='words' else '0%d'%n     # jack nut clearance radius (mm) - ASSUMED
d=json.load(open(f'euclid_panel_v4_{MODE}.json')); W=d['width_mm']; H=d['height_mm']
KW=0.58
DISP={'F0%d'%i:_W[i-1] for i in range(1,7)} if MODE=='words' else {}
def box(text,x,y,size,anchor='middle'):
    text=DISP.get(text,text)
    ls=text.split('\n'); w=max(len(t) for t in ls)*size*KW; h=size*0.73
    a=x-w/2 if anchor=='middle' else x
    return (a,y-h,a+w,y+1.3*size*(len(ls)-1))
def gap_pt(px,py,b):
    dx=max(b[0]-px,0,px-b[2]); dy=max(b[1]-py,0,py-b[3]); return (dx*dx+dy*dy)**.5
def gap_box(a,b):
    dx=max(a[0]-b[2],b[0]-a[2],0); dy=max(a[1]-b[3],b[1]-a[3],0); return (dx*dx+dy*dy)**.5
holes=d['holes']
KEEP={'pot':6.3,'button':3.4,'deja_vu_button':3.4,'led':2.0,'jack':R}
jacks=[h for h in holes if h['kind']=='jack']
names={}  # jack position -> label text (from make script ordering)
labels=d['labels']
# jack labels = those whose text is in this set
JL={"Clock","Out","F02","F03","F06","F05","SHF","TClk","F01","F04","XClk",nm(6),nm(1),nm(2),nm(3),"Clock\nOut",nm(4),nm(5)}
others=[l for l in labels if not (l['text'] in JL and l['y_mm']>84)]
fixed=[(30.0,86.0,30.7,98.2),(10.0,86.8,50.7,87.5),(25.0,97.6,35.6,98.3),(50.3,97.5,51.05,112.2),(50.3,97.5,52.9,98.4)]+[box(l['text'],l['x_mm'],l['y_mm'],l['size_mm'],l['anchor']) for l in others]
def ok(b,own=None,placed=()):
    if b[0]<1.2 or b[2]>W-1.2 or b[1]<1.2 or b[3]>H-1.2: return False
    for h in holes:
        if h['kind']=='slot':
            sb=(h['x_mm']-h['length_mm']/2-0.5,h['y_mm']-h['width_mm']/2-0.5,h['x_mm']+h['length_mm']/2+0.5,h['y_mm']+h['width_mm']/2+0.5)
            if gap_box(b,sb)<0.01: return False
        else:
            if gap_pt(h['x_mm'],h['y_mm'],b)<KEEP[h['kind']]: return False
    for f in fixed+list(placed):
        if gap_box(b,f)<0.5: return False
    return True
# natural label of each jack: nearest label text by name in mockup order
order=[ (10.03,87.15,"F01"),(22.1,87.15,"F02"),(38.61,87.15,"F05"),(50.67,87.15,"F06"),
 (4.95,97.92,"SHF"),(15.11,97.94,"TClk"),(25.27,97.94,"F03"),(35.43,97.94,"F04"),(45.59,97.94,"XClk"),(55.76,97.94,"Clock"),
 (4.95,111.91,nm(1)),(15.11,111.91,nm(2)),(25.27,111.91,nm(3)),(35.43,111.91,nm(4)),(45.59,111.91,nm(5)),(55.75,111.91,nm(6))]
res={}; placed=[]; fails=[]
size0=2.1
for (jx,jy,t) in order:
    best=None
    for size in (size0,size0*0.9,size0*0.8):
        for dyi in range(-120,121):
            for dxi in range(-100,101):
                x=jx+dxi*0.1; y=jy+dyi*0.1
                if 97<jy<99 and y<102: continue   # middle row: label goes BELOW its jack, never in the strip above it
                b=box(t,x,y,size)
                if not ok(b,placed=placed): continue
                # keep it associated: centre of text within 9 mm of jack
                cx=(b[0]+b[2])/2; cy=(b[1]+b[3])/2
                dist=((cx-jx)**2+(cy-jy)**2)**.5
                if dist>9.5: continue
                cost=dist+abs(dxi*0.1)*1.0+(size0-size)*30+(8 if y<jy else 0)
                if best is None or cost<best[0]: best=(cost,x,y,size,b)
        if best: break
    if best: res[t]=dict(x_mm=round(best[1],2),y_mm=round(best[2],2),size_mm=round(best[3],2)); placed.append(best[4]); print(f"{t:9s} jack({jx},{jy}) -> ({best[1]:.1f},{best[2]:.1f}) size {best[3]:.2f} dist {best[0]:.1f}")
    else: fails.append(t); print("NO PLACE",t)
json.dump(res,open(f'jack_labels_{MODE}.json','w'),indent=1)
print("fails",fails)
