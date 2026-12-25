"""여리참의 자리마다 걸어서 갈 수 있는지 살핀다. python3 walk_yeori.py dawn|noon|evening"""
import pickle,sys
import numpy as np
from scipy.ndimage import label
D=pickle.load(open(f'yeori_{sys.argv[1]}.pkl','rb'));g=10.;X=np.arange(-1800,10800,g);Y=np.arange(-1600,5200,g);PX,PY=np.meshgrid(X,Y,indexing='ij');wall=np.zeros(PX.shape,bool)
for r in D['c']:
    x,y,z,qx,qy,qz,qw,sx,sy,sz=r
    if z+sz/2<45: continue
    a=np.arctan2(2*(qw*qz+qx*qy),1-2*(qy*qy+qz*qz));u=(PX-x)*np.cos(a)+(PY-y)*np.sin(a);v=-(PX-x)*np.sin(a)+(PY-y)*np.cos(a);wall|=np.hypot(np.maximum(abs(u)-sx/2,0),np.maximum(abs(v)-sy/2,0))<42
L,_=label(~wall);at=lambda p:(abs(X-p[0]).argmin(),abs(Y-p[1]).argmin());home=L[at([p for n,p,y in D['k'] if n=='Player'][0])];ok=L==home
print('닿는 범위 x',X[ok.any(1)][[0,-1]],'y',Y[ok.any(0)][[0,-1]])
for n,p,y in D['k']:
    if n.split('_')[0] in('Clash','Sweep','Lane'): continue
    d=np.hypot(PX-p[0],PY-p[1]);m=float(d[ok].min())
    if m>15: print(n,p[:2].round(),'가장 가까이',round(m))
if len(sys.argv)>2:
    import cv2;cv2.imwrite(sys.argv[2],np.where(wall,0,np.where(ok,255,120)).astype('u1').T[::4,::4])
