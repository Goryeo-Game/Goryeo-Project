import pickle,sys,numpy as np
from collections import deque
D=pickle.load(open(sys.argv[1],'rb'));C=np.array(D['c']);g=10;X=np.arange(-200,5400,g);Y=np.arange(-1500,900,g);PX,PY=np.meshgrid(X,Y,indexing='ij');bad=np.zeros(PX.shape,bool)
CG=D.get('cg') or [0]*len(C)
for r,g_ in zip(C,CG):
    if g_ and 'open' in sys.argv: continue
    x,y,z,qx,qy,qz,qw,sx,sy,sz=r
    if z+sz/2<45 or z-sz/2>190: continue
    a=np.arctan2(2*(qw*qz+qx*qy),1-2*(qy*qy+qz*qz));dx,dy=PX-x,PY-y;u=dx*np.cos(a)+dy*np.sin(a);v=-dx*np.sin(a)+dy*np.cos(a);ex=np.maximum(abs(u)-sx/2,0);ey=np.maximum(abs(v)-sy/2,0);bad|=np.hypot(ex,ey)<36
s=(26,150);seen=np.zeros_like(bad);seen[s]=1;q=deque([s])
while q:
    i,j=q.popleft()
    for a,b in((i+1,j),(i-1,j),(i,j+1),(i,j-1)):
        if 0<=a<len(X) and 0<=b<len(Y) and not bad[a,b] and not seen[a,b]: seen[a,b]=1;q.append((a,b))
print('start free',not bad[s],'reach x max',X[np.where(seen)[0].max()],{n:bool(seen[abs(X-p[0]).argmin()-12:abs(X-p[0]).argmin()+13,max(abs(Y-p[1]).argmin()-12,0):abs(Y-p[1]).argmin()+13].any()) for n,p,y in D['k']})
for x in(1400,1500,1600,2440,3640,5000): i=abs(X-x).argmin();print(x,'free y',Y[seen[i]&(abs(Y)<260)][[0,-1]] if (seen[i]&(abs(Y)<260)).any() else None, (~bad[i]&(abs(Y)<250)).sum()*g)
print('shadowed',sum(l[5] for l in D['l']),'lights',len(D['l']),'sprites',len(D.get('sp',[])))
if 'path' in sys.argv:
    par={s:None};q=deque([s]);t=(abs(X-4830).argmin(),abs(Y+100).argmin())
    while q:
        c=q.popleft()
        if c==t: break
        for a,b in((c[0]+1,c[1]),(c[0]-1,c[1]),(c[0],c[1]+1),(c[0],c[1]-1)):
            if 0<=a<len(X) and 0<=b<len(Y) and not bad[a,b] and (a,b) not in par: par[(a,b)]=c;q.append((a,b))
    c=t;L=[]
    while c: L.append((int(X[c[0]]),int(Y[c[1]])));c=par[c]
    print(L[::-1][::25])
