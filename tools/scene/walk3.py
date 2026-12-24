"""높이까지 따져 걸어서 갈 수 있는지 살핀다. 45cm까지는 딛고 올라간다. python3 walk3.py fire.pkl 반지름 [open]"""
import pickle,sys,numpy as np
from collections import deque
D=pickle.load(open(sys.argv[1],'rb'));rad=float(sys.argv[2]);C=D['c'];CG=D['cg'];g=10;X=np.arange(-100,5400,g);Y=np.arange(-1000,400,g);PX,PY=np.meshgrid(X,Y,indexing='ij');top=np.zeros(PX.shape)
for r,k in zip(C,CG):
    if k and 'open' in sys.argv: continue
    x,y,z,qx,qy,qz,qw,sx,sy,sz=r
    if z-sz/2>200: continue
    a=np.arctan2(2*(qw*qz+qx*qy),1-2*(qy*qy+qz*qz));dx,dy=PX-x,PY-y;u=dx*np.cos(a)+dy*np.sin(a);v=-dx*np.sin(a)+dy*np.cos(a);t=z+sz/2;rr=rad if t>100 else rad*.35
    h=np.hypot(np.maximum(abs(u)-sx/2,0),np.maximum(abs(v)-sy/2,0))<rr;top[h]=np.maximum(top[h],t)
s=(16,100);seen=np.zeros(PX.shape,bool);seen[s]=1;q=deque([s])
while q:
    i,j=q.popleft()
    for a,b in((i+1,j),(i-1,j),(i,j+1),(i,j-1)):
        if 0<=a<len(X) and 0<=b<len(Y) and not seen[a,b] and top[a,b]-top[i,j]<=45 : seen[a,b]=1;q.append((a,b))
print('max x',X[np.where(seen)[0].max()])
for n,p,y in D['k']:
    i,j=abs(X-p[0]).argmin(),abs(Y-p[1]).argmin();d=np.hypot(PX-p[0],PY-p[1]);print(n,'그 자리',bool(seen[i,j]),'가장 가까이',round(float(d[seen].min())),'높이',top[i,j])
