"""Generate disposable AE contour previews. Production export always carries the PNG + effect intent.
Usage: python PrepareImagePreview.py logo.png [output.json]
Requires Pillow and numpy. Does not alter the source PNG.
"""
from pathlib import Path
from collections import defaultdict, deque
import hashlib, json, sys
import numpy as np
from PIL import Image

def loops(mask):
 h,w=mask.shape
 # Clockwise pixel-cell boundaries, with deterministic right-turn preference at touching corners.
 edges=defaultdict(list)
 for y,x in zip(*np.nonzero(mask)):
  x,y=int(x),int(y)
  if y==0 or not mask[y-1,x]:edges[(x,y)].append((x+1,y))
  if x==w-1 or not mask[y,x+1]:edges[(x+1,y)].append((x+1,y+1))
  if y==h-1 or not mask[y+1,x]:edges[(x+1,y+1)].append((x,y+1))
  if x==0 or not mask[y,x-1]:edges[(x,y+1)].append((x,y))
 result=[]
 while edges:
  start=next(iter(edges));p=start;previous=(p[0]-1,p[1]);points=[]
  while True:
   points.append(p);options=edges[p];dx,dy=p[0]-previous[0],p[1]-previous[1]
   def rank(q):
    ex,ey=q[0]-p[0],q[1]-p[1];cross=dx*ey-dy*ex;dot=dx*ex+dy*ey
    return 0 if cross>0 else 1 if dot>0 else 2 if cross<0 else 3
   q=min(options,key=rank);options.remove(q)
   if not options:del edges[p]
   previous,p=p,q
   if p==start:break
  # Remove collinear points only; do not smooth or invent team-specific geometry.
  reduced=[]
  for i,b in enumerate(points):
   a,c=points[i-1],points[(i+1)%len(points)]
   if (b[0]-a[0])*(c[1]-b[1])!=(b[1]-a[1])*(c[0]-b[0]):reduced.append(b)
  if len(reduced)>=3:result.append(reduced)
 if sum(map(len,result))>100000:raise ValueError('Contour preview exceeds 100,000 vertices')
 return result

def prepare(source,destination):
 source=Path(source).resolve();image=Image.open(source)
 if image.format!='PNG' or max(image.size)>2048:raise ValueError('Use a PNG no larger than 2048 pixels per axis')
 a=np.array(image.convert('RGBA'))[:,:,3];mask=a>=128
 if not mask.any() or mask.all():raise ValueError('Nonempty alpha with a transparent background required')
 h,w=mask.shape;outside=np.zeros_like(mask);queue=deque()
 for x in range(w):
  for y in (0,h-1):
   if not mask[y,x] and not outside[y,x]:outside[y,x]=True;queue.append((x,y))
 for y in range(h):
  for x in (0,w-1):
   if not mask[y,x] and not outside[y,x]:outside[y,x]=True;queue.append((x,y))
 while queue:
  x,y=queue.popleft()
  for xx,yy in ((x-1,y),(x+1,y),(x,y-1),(x,y+1)):
   if 0<=xx<w and 0<=yy<h and not mask[yy,xx] and not outside[yy,xx]:outside[yy,xx]=True;queue.append((xx,yy))
 ys,xs=np.nonzero(a)
 result=dict(version=1,source=str(source).replace('\\','/'),size=[w,h],alphaBounds=[int(xs.min()),int(ys.min()),int(xs.max()+1),int(ys.max()+1)],sourceSHA256=hashlib.sha256(source.read_bytes()).hexdigest(),sourceLength=source.stat().st_size,sourceModified=int(source.stat().st_mtime*1000),all=loops(mask),exterior=loops(~outside))
 destination=Path(destination);destination.parent.mkdir(parents=True,exist_ok=True);destination.write_text(json.dumps(result,separators=(',',':')),encoding='utf-8')
 return result
if __name__=='__main__':
 result=prepare(sys.argv[1],sys.argv[2] if len(sys.argv)>2 else sys.argv[1]+'.venue-image.json')
 print(json.dumps({k:result[k] for k in ['source','size','alphaBounds','sourceSHA256']}))
