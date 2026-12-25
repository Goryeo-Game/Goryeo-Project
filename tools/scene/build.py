import struct,sys
from geo import *
S=Scene()
S.surface('mudwall','mudwall',(1,.97,.93),snow=.0)
S.surface('fence','stonewall',(.95,.92,.88),snow=.55)
S.surface('stone','rock',(1,1,1),snow=.6)
S.surface('wood','wood',(1.15,1.1,1.05),snow=.25)
S.surface('woodpale','wood',(2.3,2.1,1.8),snow=.2)
S.surface('giwa','giwa',(1.15,1.15,1.15),snow=.62)
S.surface('thatch','thatch',(1.05,1,.93),snow=.60)
S.surface('straw','thatch',(1.35,1.25,1.05),snow=.12)
S.surface('ground','ground')
S.surface('snow','snow')
S.surface('hemp','hemp',(.85,.80,.72))
S.surface('hempred','hemp',(.62,.20,.15))
S.surface('onggi','onggi',(1,1,1),snow=.45)
S.surface('iron','onggi',(.35,.42,.5))
S.surface('paper','hanji')
S.surface('glow','hanji',(1,.60,.26),emit=5.)
S.surface('window','hanji',(1,.56,.24),emit=1.5)
S.surface('flame','hanji',(1,.42,.10),emit=38.)
S.surface('ember','hanji',(1,.20,.04),emit=7.)
S.surface('skin','snow',(.80,.52,.37))
S.surface('hair','thatch',(.10,.09,.09));S.surface('hairwhite','thatch',(1.5,1.55,1.7))
S.surface('clothindigo','hemp',(.13,.17,.30));S.surface('clothbrown','hemp',(.42,.29,.19));S.surface('clothwhite','hemp',(1.05,1.02,.96));S.surface('clothgreen','hemp',(.34,.38,.24));S.surface('clothdark','hemp',(.13,.12,.12))
S.surface('dark','wood',(.10,.09,.08))
WARM=(1,.61,.31)
# ---------- 원형 소품
m=Mesh();t=np.linspace(0,np.pi,9)      # 수키와
for r,fl in((8.2,1),(6.6,0)):
    P=np.stack([np.stack([np.cos(t)*rr,np.full(9,y),np.sin(t)*rr*.86],-1) for y,rr in((-17,r*.95),(0,r),(17,r*1.03))],1); U=np.stack([np.tile((t/np.pi*.3)[:,None],(1,3)),np.tile(np.array([0,.2,.4]),(9,1))],-1); grid(m,P,U,flip=not fl)
P=np.stack([np.stack([np.cos(t)*r,np.full(9,17.),np.sin(t)*r*.86],-1) for r in(6.8,8.45)],1); grid(m,P,np.zeros((9,2,2)),flip=True)
S.proto('tileA','giwa',m)
m=Mesh();t=np.linspace(-1,1,7)          # 암키와
P=np.stack([np.stack([t*12.5,np.full(7,y),t*t*4.6+z],-1) for y,z in((-18,0),(18,1.2))],1); grid(m,P,np.stack([np.tile((t*.25)[:,None],(1,2)),np.tile(np.array([0,.4]),(7,1))],-1))
P=np.stack([np.stack([t*12.5,np.full(7,18.),t*t*4.6+z],-1) for z in(1.2,-1.6)],1); grid(m,P,np.zeros((7,2,2)),flip=False)
S.proto('tileB','giwa',m)
m=Mesh();lathe(m,[(0.01,2.2),(5,2.6),(6.4,1.2),(7.2,2.4),(8.4,2.2),(8.6,0),(8.4,-3)],14,40,R=Rx(-90)); S.proto('tileEnd','giwa',m)   # 막새
for k in range(5): S.proto(f'rock{k}','stone',rock(k+3))
m=Mesh()
for k in range(26):                     # 처마 끝 볏짚
    x=rng.uniform(-14,14);L=rng.uniform(9,24);y=rng.uniform(-3,3);tube(m,[(x,y,3),(x+rng.normal()*1.5,y+2.5,-L*.5),(x+rng.normal()*3,y+3.5,-L)],[.55,.45,.12],3,30)
S.proto('fringe','straw',m)
m=Mesh()
for k in range(46): a=rng.random()*6.28;r=rng.random()**.6*26;L=rng.uniform(8,26);b=rng.random()*6.28;tube(m,[(np.cos(a)*r,np.sin(a)*r,.5+rng.random()),(np.cos(a)*r+np.cos(b)*L*.5,np.sin(a)*r+np.sin(b)*L*.5,1.6+rng.random()*2),(np.cos(a)*r+np.cos(b)*L,np.sin(a)*r+np.sin(b)*L,.6)],[.4,.4,.15],3,30)
S.proto('litter','straw',m)
def jar(h,r,nk): z=np.linspace(0,1,13); p=np.array([.56,.70,.84,.94,.995,1,.98,.92,.82,.70,.60,.57,.57]); return [(0.01,0)]+[(r*a,h*b) for a,b in zip(p,z)]+[(r*.66,h*1.0),(r*.68,h*1.035),(r*.60,h*1.05),(r*.52,h*1.02),(r*.5,h*.8)]
m=Mesh();lathe(m,jar(86,34,0),28,70); S.proto('jarL','onggi',m)
m=Mesh();lathe(m,jar(52,24,0),24,60); S.proto('jarM','onggi',m)
m=Mesh();lathe(m,[(.01,9),(6,9.5),(8,8),(22,5.5),(25,4),(25.6,1.5),(24.8,0),(23,.5)],26,60); S.proto('lid','onggi',m)
m=Mesh();lathe(m,[(.01,1),(4,0),(5,1),(8.5,5),(9.6,8),(9.2,8),(8,5.5),(4,2),(.01,1.6)],18,30); S.proto('bowl','onggi',m)
m=Mesh();z=np.linspace(-46,46,15);lathe(m,[(.01,-47)]+[(21*(1-.16*abs(a/46)**5)+(1.6 if i%3==1 else 0),a) for i,a in enumerate(z)]+[(.01,47)],16,55,wob=.02); S.proto('sack','straw',m)   # 곡식 섬
m=Mesh()
for z0 in(-28,-10,10,28): tube(m,[(np.cos(a)*22.6,np.sin(a)*22.6,z0) for a in np.linspace(0,6.283,17)],1.1,5,20)
S.proto('sackrope','straw',m)
m=Mesh();u=np.linspace(0,2*np.pi,25);w=np.linspace(0,np.pi,15);U,W=np.meshgrid(u,w,indexing='ij');r=1+.09*np.sin(U*3+W*4)+.06*np.sin(U*7-W*5);P=np.stack([np.cos(U)*np.sin(W)*r*27,np.sin(U)*np.sin(W)*r*24,np.maximum(np.cos(W)*r*20,-13)+13],-1);grid(m,P,np.stack([U/3.14,W/1.57],-1),closed_u=True,flip=True)
for a in range(4): b=a*1.57;tube(m,[(0,0,31),(np.cos(b)*5,np.sin(b)*5,41),(np.cos(b)*14,np.sin(b)*14,38)],[4,3,5],6,30)
S.proto('bundle','hemp',m)              # 보따리
m=Mesh();lathe(m,[(0.01,0),(9.6,0),(9.4,6),(7.8,46),(7.4,50),(.01,50)],9,30,wob=.05); S.proto('log','woodpale',m)
m=Mesh();u=np.linspace(0,2*np.pi,17);v=np.linspace(0,1,9);U,VV=np.meshgrid(u,v,indexing='ij');wd=5*np.sin(np.pi*np.clip(VV*.94+.03,0,1))**.45
P=np.stack([np.cos(U)*wd,VV*27-13.5,np.maximum(np.sin(U)*3.2,-.6)+.6],-1);grid(m,P,np.stack([U/6.28,VV],-1),closed_u=True); S.proto('shoe','straw',m)   # 짚신
m=Mesh();u,v=np.linspace(-1,1,9),np.linspace(-1,1,7);U,VV=np.meshgrid(u,v,indexing='ij');grid(m,np.stack([U*17,VV*12,1+1.8*np.abs(U)**2.2+1.1*np.sin(U*3+VV*2)],-1),np.stack([U*.3,VV*.2],-1)); S.proto('sheet','paper',m)
# 등롱: 살, 종이, 지붕
m=Mesh()
for sx in(-1,1):
    for sy in(-1,1): beam(m,(sx*10,sy*10,-17),(sx*10.6,sy*10.6,17),1.8,1.8,.3)
for z,h in((-17,2),(17,2),(0,1)):
    for a in(0,90,180,270): box(m,Rz(a)@A(10.4,0,z),(h,22,h),Rz(a),.3)
box(m,(0,0,20),(27,27,2.4),ch=.6);box(m,(0,0,23),(17,17,4),ch=1);tube(m,[(0,0,24),(1,0,34),(0,0,46)],.7,5)
S.proto('lampframe','wood',m)
m=Mesh();box(m,(0,0,0),(19.4,19.4,32),ch=.2,tile=40);S.proto('lamppaper','glow',m)
def flame(h,r,seed):
    m=Mesh();q=np.random.default_rng(seed)
    for k in range(5): z=np.linspace(0,1,9);a=q.random()*6.28;o=q.random()*r*.45;c=np.stack([np.cos(a)*o+q.normal()*r*.35*z*z,np.sin(a)*o+q.normal()*r*.35*z*z,z*h*q.uniform(.55,1)],-1);tube(m,c,r*q.uniform(.4,.75)*np.sin(np.pi*np.clip(z*.86+.12,0,1))**1.2+.05,7,30)
    return m
S.proto('flameS','flame',flame(26,6.5,3)); S.proto('flameL','flame',flame(58,19,5)); S.flick|={'flameS','flameL'};S.nosh|={'flameS','flameL','lamppaper','litter','fringe','sheet'}
R3=lambda: Rz(rng.random()*360)
def torch(p,out=A(0,-1,0)):
    c=S.chunk('wood','props');q=p+out*16+A(0,0,34);beam(c,p-out*4-A(0,0,10),q,4,4,1);m=Mesh();lathe(m,[(3,0),(5.5,3),(6,14),(4,17),(.01,17)],10,20);S.chunk('dark','props').merge(m,t=q-A(0,0,4))
    S.put('flameS',q+A(0,0,10));S.light(q+A(0,0,30),(1,.46,.16),15,1300,.35,1,5)
def lantern(p,cd=7,rad=950,shadow=1):
    R=Rz(rng.uniform(-14,14));S.put('lampframe',p,R);S.put('lamppaper',p,R);S.light(p-A(0,0,2),WARM,cd,rad,.05,shadow,9)
# ---------- 지붕
def tiled_roof(F,L,D,ze,zr,key,eave=70):
    """맞배 기와지붕. L 길이(x), D 앞뒤 절반 깊이. 처마 끝이 살짝 들린다."""
    X=L/2+45;Y=D+eave
    def surf(x,t,s): lift=26*(abs(x)/X)**3.2*(1-max(t,0))**1.6; return A(x,s*Y*(1-t),ze+(zr-ze)*(max(t,0)**1.28)+lift)
    ncol=int(2*X/25);nrow=int(np.hypot(Y,zr-ze)/29); under=S.chunk('mudwall',key);wood=S.chunk('wood',key)
    for s in(-1,1):
        xs=np.linspace(-X,X,25);ts=np.linspace(0,1,11);P=np.array([[F.p(*(surf(x,t,s)-A(0,0,5))) for t in ts] for x in xs]);U=np.array([[(x/150,t*1.8) for t in ts] for x in xs])
        grid(under,P,U,flip=(s>0));grid(S.chunk('giwa',key),P+A(0,0,3),U,flip=(s<0))
        for x in np.arange(-X+18,X-10,31):   # 서까래
            a,b=surf(x,-.035,s)-A(0,0,13),surf(x,.55,s)-A(0,0,15);tube(wood,[F.p(*a),F.p(*b)],[6.2,7],8,90)
            m=Mesh();lathe(m,[(.01,0),(6.2,0)],8,30,R=basis(a-b),c=a);wood.merge(m,F.R,F.o)
        for i in range(ncol+1):
            x=-X+i*(2*X/ncol)
            for j in range(nrow):
                t0=(j+.5)/nrow;p=surf(x,t0,s);q=surf(x,min(t0+.03,1),s);dn=p-q;dn/=np.linalg.norm(dn);yv=dn;zv=A(0,-dn[2]*s*-1,0);xv=A(1,0,0)*(1 if s>0 else -1);zv=np.cross(xv,yv);xv=np.cross(yv,zv)
                R=F.R@np.stack([xv,yv,zv],1); jit=Rz(rng.normal()*1.1)@Rx(rng.normal()*1.0)
                broken=rng.random()<.006
                if not broken: S.put('tileA',F.p(*(p+zv*(6.2+rng.normal()*.35))),R@jit,(1,1.02,1))
                if i<ncol: pp=surf(x+X/ncol,t0,s);S.put('tileB',F.p(*(pp+zv*2.2)),R@jit)
                if j==0: S.put('tileEnd',F.p(*(p+yv*17+zv*8.5)),R)
        # 박공
        for sx in(-1,1):
            pts=[F.p(*(surf(sx*(X-3),t,s)+A(sx*3,0,-12))) for t in np.linspace(-.02,1,9)]
            for a,b in zip(pts[:-1],pts[1:]): beam(wood,a,b+(b-a)*.05,24,5,1)
    c=S.chunk('giwa',key);zz=zr+10                 # 용마루
    for k in range(5):
        for x in np.arange(-X+14,X-13,28): r=26*(abs(x)/X)**3.2*.35;box(c,F.p(x,rng.normal()*.5,zz+k*4.1+r),(27.4,25-k*1.7+rng.normal(),3.5),F.R,.7,60)
    for x in np.arange(-X+16,X-15,33): r=26*(abs(x)/X)**3.2*.35;S.put('tileA',F.p(x,0,zz+20+r),F.R@Rz(90),(1.35,1.02,1.2))
    for sx in(-1,1): S.put('tileEnd',F.p(sx*(X-4),0,zz+17),F.R@Rz(-90*sx),(2.1,2,2.1))
    keep=rng.bit_generator.state                    # 아래는 나중에 더한 것이다. 다른 물건의 자리가 바뀌지 않게 난수의 차례를 되돌려 둔다
    fill=wood if key=='gran' else under
    def both(P,U,out,flip): grid(fill,P,U,flip=flip);grid(fill,P-F.R@A(*out)*4,U,flip=not flip)      # 겉과, 4cm 안쪽의 속
    top=lambda x,y: surf(x,1-abs(y)/Y,1)[2]
    for s in(-1,1):                                 # 처마도리와, 서까래 사이를 메운 흙(당골막이)
        zc=top(0,D)-30.5;tube(wood,[F.p(x,s*D,zc) for x in np.linspace(-X+7,X-7,9)],11,12,100)
        for sx in(-1,1): m=Mesh();lathe(m,[(.01,0),(11,0)],12,30,R=basis(A(sx,0,0)),c=A(sx*(X-7),s*D,zc));wood.merge(m,F.R,F.o)
        x=np.linspace(-L/2-5,L/2+5,max(int(L/24),6));P=np.array([[F.p(a,s*(D+4.5),b) for b in np.linspace(ze-22,top(a,D+4.5)-4,5)] for a in x]);both(P,np.array([[(a/190,b*.35) for b in np.linspace(0,1,5)] for a in x]),(0,s,0),s>0)
    for sx in(-1,1):                                # 박공벽. 들보 위에서 지붕 밑까지 빈틈없이 막는다
        y=np.linspace(-D-4.5,D+4.5,31);P=np.array([[F.p(sx*(L/2+4.5),b,ze-28+(top(L/2+4.5,b)-4-ze+28)*a) for a in np.linspace(0,1,9)] for b in y]);both(P,np.array([[(b/190,(ze-28+(top(L/2,b)-ze+24)*a)/190) for a in np.linspace(0,1,9)] for b in y]),(sx,0,0),sx<0)
        if D>60:                                    # 드러난 대들보와 대공
            h=ze+(zr-ze)*.30;w_=Y*(1-(.30+22/(zr-ze))**(1/1.28))-6;beam(wood,F.p(sx*(L/2+6),-w_,h),F.p(sx*(L/2+6),w_,h),13,18,1.4)
            beam(wood,F.p(sx*(L/2+6),0,h),F.p(sx*(L/2+6),0,zr-22),13,15,1.2)
            for y0 in(-w_*.55,w_*.55): beam(wood,F.p(sx*(L/2+6),y0,ze-10),F.p(sx*(L/2+6),y0,h),11,12,1.)
    rng.bit_generator.state=keep
def thatch_roof(F,L,D,ze,zr,key,eave=62,seed=0):
    X=L/2+eave;Y=D+eave;n=2.7
    def H(x,y): r=np.clip((np.abs(x/X)**n+np.abs(y/Y)**n)**(1/n),0,1);rx=np.clip((np.abs(x)-(X-Y)*.75)/(X-(X-Y)*.75),0,1);q=np.sqrt(rx**2+(y/Y)**2);q=np.maximum(np.clip(q,0,1),r**7);return ze+(zr-ze)*(1-q**1.65)+7*fbm(x/90,y/70,seed)+3.4*np.abs(np.sin(q*np.pi*6.5))*(q>.08)
    a=np.linspace(0,2*np.pi,113);rr=np.linspace(0,1,27)
    ex=lambda t: A(np.sign(np.cos(t))*abs(np.cos(t))**(2/3.6)*X,np.sign(np.sin(t))*abs(np.sin(t))**(2/3.6)*Y)
    P=np.zeros((113,31,3));U=np.zeros((113,31,2));arc=0;pe=ex(0)
    for i,t in enumerate(a):
        e=ex(t);arc+=np.linalg.norm(e-pe);pe=e
        for j,r in enumerate(rr): x,y=e*r;P[i,j]=(x,y,H(x,y));U[i,j]=(arc/120,-(1-r)*Y/120)
        for j,(o,dz) in enumerate(((1.02,-7),(1.0,-19),(.90,-24),(.55,-6))): x,y=e*o;P[i,27+j]=(x,y,H(*(e*.985))+dz);U[i,27+j]=(arc/120,.1+j*.12)
    P[-1]=P[0];Q=P@F.R.T+F.o;grid(S.chunk('thatch',key),Q,U,closed_u=True,flip=False)
    for i in np.arange(0,2*np.pi,.052): e=ex(i);e2=ex(i+.02);g=e2-e;y=np.degrees(np.arctan2(g[1],g[0]));S.put('fringe',F.p(e[0]*.995,e[1]*.995,H(*(e*.98))-13+rng.normal()*2),F.R@Rz(y+180),(1,1,rng.uniform(.75,1.2)))
    rope=S.chunk('straw',key)                        # 새끼줄
    for k,x0 in enumerate(np.arange(-X*.86,X*.87,46)):
        v=np.linspace(-1,1,25);lim=(1-min(abs(x0)/X,1)**3.6)**(1/3.6);tube(rope,[F.p(x0,y*Y*lim*.99,H(x0,y*Y*lim*.99)+1.4) for y in v],1.5,5,14)
    for y0 in np.arange(-Y*.75,Y*.76,48): lim=(1-min(abs(y0)/Y,1)**3.6)**(1/3.6);tube(rope,[F.p(x*X*lim*.99,y0,H(x*X*lim*.99,y0)+2.4) for x in np.linspace(-1,1,33)],1.5,5,14)
    for s in(-1,1):
        for x in np.arange(-L/2-20,L/2+21,38): tube(S.chunk('wood',key),[F.p(x+rng.normal()*3,s*(Y-10),ze-16),F.p(x,s*D*.5,ze+30)],[4.2,5],7,90)
# ---------- 몸채
def house(o,yaw,L,D,H,roof,key,bays=3,lit=(),door=None,seed=0,porch=False):
    """앞면은 -Y. 방 칸마다 살창을 내고 lit에 든 칸은 안에서 불빛이 샌다."""
    F=Frame(o,yaw);w=S.chunk('wood',key);mu=S.chunk('mudwall',key);st=S.chunk('stone',key);z0=34
    box(S.chunk('fence',key),F.p(0,0,z0/2-6),(L+74,2*D+74,z0+12),F.R,4,170)
    for x in np.arange(-L/2-28,L/2+30,37): S.put(f'rock{rng.integers(5)}',F.p(x,-D-39,14+rng.normal()*3),R3(),(rng.uniform(.34,.46),.24,rng.uniform(.26,.36)))
    xs=np.linspace(-L/2,L/2,bays+1)
    for x in xs:
        for y in(-D,D):
            S.put(f'rock{rng.integers(5)}',F.p(x,y,z0+3),R3(),(.42,.42,.2));tube(w,[F.p(x,y,z0+4),F.p(x,y,z0+H*.5),F.p(x,y,z0+H)],[12,12.6,11],12,100)
    for s in(-1,1):
        beam(w,F.p(-L/2-26,s*D,z0+H-2),F.p(L/2+26,s*D,z0+H-2),17,24,1.5);beam(w,F.p(-L/2,s*D,z0+12),F.p(L/2,s*D,z0+12),13,17,1.2)
        beam(w,F.p(s*L/2,-D,z0+H-6),F.p(s*L/2,D,z0+H-6),15,22,1.5);beam(w,F.p(s*L/2,-D,z0+12),F.p(s*L/2,D,z0+12),13,17,1.2);beam(w,F.p(s*L/2,0,z0+10),F.p(s*L/2,0,z0+H),13,13,1.2)
        box(mu,F.p(s*L/2,0,z0+H/2),(8,2*D-10,H-10),F.R,.5,190)
    box(mu,F.p(0,D,z0+H/2),(L-10,8,H-10),F.R,.5,190)
    for b in range(bays):
        a,c=xs[b],xs[b+1];mid=(a+c)/2;W=c-a-20
        if door==b:
            for sx in(-1,1):
                for k in range(4): box(w,F.p(mid+sx*(6+k*(W/8-1.5)),-D+2+rng.normal()*.3,z0+18+(H-44)/2),(W/8-2,4,H-46),F.R,.6,110)
                for z in(.25,.75): box(w,F.p(mid+sx*W/4,-D-2,z0+18+(H-44)*z),(W/2-10,4.5,7),F.R,.8,110)
                tube(S.chunk('iron',key),[F.p(mid+sx*8+np.cos(q)*5,-D-5,z0+H*.48+np.sin(q)*5) for q in np.linspace(0,6.28,13)],.8,5)
            keep=rng.bit_generator.state;box(w,F.p(mid,-D+1,z0+H-20),(W+6,11,17),F.R,1.2,110);box(w,F.p(mid,-D+1,z0+17),(W+6,11,10),F.R,1.2,110)      # 문틀의 위아래와 옆
            for sx in(-1,1): box(w,F.p(mid+sx*(W/2-2),-D+1,z0+H/2),(9,11,H-20),F.R,1.2,110)
            box(S.chunk('dark',key),F.p(mid,-D+7,z0+H/2),(W+8,2,H-12),F.R,.1,70);rng.bit_generator.state=keep      # 널 사이로 뒤가 비치지 않게 막는다
        else:
            ww,wh,wz=min(W*.62,118),62,z0+H*.56
            box(mu,F.p(mid,-D,z0+(H*.56-wh/2)/2+2),(W,8,H*.56-wh/2-6),F.R,.4,190);box(mu,F.p(mid,-D,z0+H*.56+wh/2+(H*.44-wh/2)/2),(W,8,H*.44-wh/2-6),F.R,.4,190)
            for s in(-1,1): e=(W-ww)/2;box(mu,F.p(mid+s*(ww/2+e/2),-D,wz),(e,8,wh+8),F.R,.4,190);box(w,F.p(mid+s*(ww/2),-D-2,wz),(8,14,wh+14),F.R,1,100);box(w,F.p(mid,-D-2,wz+s*(wh/2+2)),(ww+16,14,8),F.R,1,100)
            for x in np.arange(-ww/2+9,ww/2-4,9.4): box(w,F.p(mid+x,-D-1,wz),(3.1,3.1,wh),F.R@Rz(45),.4,90)
            box(S.chunk('window' if b in lit else 'dark',key),F.p(mid,-D+4,wz),(ww,1.5,wh),F.R,.1,70)
            if b in lit: S.light(F.p(mid,-D-34,wz),WARM,2.2,420,.08,0,20)
    ze=z0+H+20
    if roof=='tile': tiled_roof(F,L,D,ze,ze+D*.95+30,key)
    else: thatch_roof(F,L,D,ze,ze+D*.88+22,key,seed=seed)
    S.solid(F.p(0,0,(z0+H)/2+40),(L+66,2*D+66,z0+H+80),yaw)
    return F
# ---------- 담장
def fence(p,q,H=195,cap='tile',key='f',seed=0,solid=True):
    p,q=A(*p),A(*q);d=q-p;L=np.linalg.norm(d);d/=L;n=np.cross(A(0,0,1),d);T=22;nx=max(int(L/26),4);rows=11
    for s in(-1,1):
        P=np.zeros((nx+1,rows,3));U=np.zeros((nx+1,rows,2))
        for i in range(nx+1):
            for j in range(rows):
                x=i/nx*L;z=j/(rows-1)*H;b=3.4*fbm(x/70+seed*7,z/60+s*3,seed);P[i,j]=p+d*x+n*s*(T+7*(1-z/H)+b)+A(0,0,z+1.5*fbm(x/120,0,seed+2)*(z/H));U[i,j]=(x/175+seed*.31,-z/175)
        grid(S.chunk('fence',key),P,U,flip=(s>0))
    for e,sg in((p,-1),(q,1)): box(S.chunk('fence',key),e+A(0,0,H/2)-d*sg*3,(8,2*T+6,H),np.stack([d,n,A(0,0,1)],1),1,175)
    for x in np.arange(14,L-8,34):
        for s in(-1,1): S.put(f'rock{rng.integers(5)}',p+d*(x+rng.normal()*5)+n*s*(T+7)+A(0,0,7+rng.normal()*3),R3(),(rng.uniform(.3,.44),rng.uniform(.18,.26),rng.uniform(.22,.34)))
    R=np.stack([d,n,A(0,0,1)],1)
    if cap=='tile':
        box(S.chunk('mudwall',key),p+d*L/2+A(0,0,H+5),(L+6,2*T+10,12),R,1.5,190)
        for i in range(int(L/25)+1):
            x=12+i*25.
            if x>L-6: break
            for s in(-1,1):
                dn=n*s*np.cos(.52)-A(0,0,1)*np.sin(.52);xv=d*(1 if s>0 else -1);zv=np.cross(xv,dn);RR=np.stack([xv,dn,zv],1);c0=p+d*x+n*s*25+A(0,0,H+15)
                if rng.random()>.02: S.put('tileA',c0+zv*5+dn*rng.normal(),RR@Rz(rng.normal()*2),(1,1.25,1));S.put('tileEnd',c0+dn*21+zv*7,RR)
                S.put('tileB',c0+d*12.5+zv*1,RR,(1,1.25,1))
        for x in np.arange(16,L-10,33): S.put('tileA',p+d*x+A(0,0,H+31),R@Rz(90)@Rx(rng.normal()*1.5),(1.3,1.02,1.15))
        box(S.chunk('giwa',key),p+d*L/2+A(0,0,H+25),(L,13,12),R,2,60)
    else:
        nx=max(int(L/18),6);aa=np.linspace(-1.35,1.35,13);P=np.array([[p+d*(i/nx*L)+n*np.sin(a)*(43+3*fbm(i*.5,a*3,seed))+A(0,0,H-14+(38+3.5*fbm(i*.4,a*2,seed+1))*np.cos(a)) for a in aa] for i in range(nx+1)]);U=np.array([[(i/nx*L/120,a*.36) for a in aa] for i in range(nx+1)]);grid(S.chunk('thatch',key),P,U)
        for x in np.arange(12,L-6,23):
            for s in(-1,1): S.put('fringe',p+d*x+n*s*42+A(0,0,H-3),np.stack([d*(1 if s>0 else -1),n*s,A(0,0,1)],1)if s>0 else np.stack([-d,-n,A(0,0,1)],1),(1,1,rng.uniform(.6,1)))
    # 담 밑에 쌓인 눈
    for s in(-1,1):
        nx2=max(int(L/22),4);v=np.linspace(0,1,7);P=np.array([[p+d*(i/nx2*L)+n*s*(T+3+a*(34+13*fbm(i*.35,0,seed+s+9)))+A(0,0,(17+8*fbm(i*.45,1,seed+s+5))*(1-a)**1.6-1.2) for a in v] for i in range(nx2+1)]);grid(S.chunk('snow',key),P,np.array([[(i/nx2*L/140,a*.4) for a in v] for i in range(nx2+1)]),flip=(s>0))
    if solid: S.solid(p+d*L/2+A(0,0,150),(L,2*T+16,300),np.degrees(np.arctan2(d[1],d[0])))
# ---------- 대문
def gate(o,yaw,W,H,roof,key,open_deg=0,lamp=True,solid=True):
    F=Frame(o,yaw);w=S.chunk('wood',key)
    for s in(-1,1):
        beam(w,F.p(s*W/2,0,0),F.p(s*W/2,0,H+16),20,24,2);S.put('rock1',F.p(s*W/2,0,4),R3(),(.5,.5,.22));S.solid(F.p(s*W/2,0,H/2),(24,28,H),yaw)
        Q=Frame(F.p(s*(W/2-11),4,0),yaw+(s*-1)*open_deg*(1));n=6;pw=(W/2-13)/n        # 문짝
        for k in range(n): box(w,Q.p(-s*(pw*(k+.5)),0,H/2+4),(pw-1,5,H-22),Q.R,.7,120)
        for z in(.18,.5,.82):
            box(w,Q.p(-s*pw*n/2,5,z*(H-20)+12),(pw*n-3,5,11),Q.R,1,120)
            for k in range(n): m=Mesh();lathe(m,[(3.4,0),(2.9,1.6),(.01,2.6)],8,20,R=Q.R@Rx(90),c=Q.p(-s*(pw*(k+.5)),-2.4,z*(H-20)+12));S.chunk('iron',key).merge(m)
        tube(S.chunk('iron',key),[Q.p(-s*(pw*n-9)+np.cos(q)*6,-5.5,H*.5+np.sin(q)*6) for q in np.linspace(0,6.28,15)],1,6)
        keep=rng.bit_generator.state;box(w,Q.p(-s*pw*n/2,3.4,H/2+4),(pw*n-1,1.8,H-23),Q.R,.3,120)      # 널 사이가 비치지 않게 뒤에 댄 널
        if not open_deg and s>0: box(w,F.p(0,6.2,H/2+4),(13,2.4,H-23),F.R,.5,120)
        rng.bit_generator.state=keep
        if solid: S.solid(Q.p(-s*pw*n/2,0,H/2),(pw*n,12,H),Q.yaw)
    beam(w,F.p(-W/2-34,0,H+4),F.p(W/2+34,0,H+4),22,26,2);beam(w,F.p(-W/2,0,9),F.p(W/2,0,9),16,18,3)
    if roof=='tile': tiled_roof(Frame(F.p(0,0,0),yaw),W+40,34,H+34,H+92,key,eave=52)
    else: thatch_roof(Frame(F.p(0,0,0),yaw),W+30,30,H+30,H+88,key,eave=48,seed=4)
    keep=rng.bit_generator.state
    if roof=='tile': box(w,F.p(0,0,H+19),(W+48,78,5),F.R,1,120)
    else:                                                  # 들보와 이엉 사이를 흙으로 메운다
        box(S.chunk('mudwall',key),F.p(0,0,H+34),(W+26,11,38),F.R,1,190)
    rng.bit_generator.state=keep
    if lamp: lantern(F.p(W/2-2,-52,H-26));beam(w,F.p(W/2-2,0,H+14),F.p(W/2-2,-60,H+17),6,6,1)
    return F
def tree(o,h,seed,key='tree'):
    r=np.random.default_rng(seed);m=S.chunk('wood',key)
    def br(p,d,L,rad,k):
        pts=[p];q=p.copy();dd=d.copy()
        for _ in range(5): dd=dd+r.normal(size=3)*.17+A(0,0,.05);dd/=np.linalg.norm(dd);q=q+dd*L/5;pts.append(q.copy())
        tube(m,pts,np.linspace(rad,rad*.55,6),max(4,9-k*2),60)
        if k<4:
            for _ in range(3 if k<3 else 2): i=r.integers(2,6);a=r.normal(size=3);a[2]=abs(a[2])*.5;e=dd*.75+a*.62;br(pts[i],e/np.linalg.norm(e),L*r.uniform(.56,.78),rad*.5,k+1)
    br(A(*o),A(.06,.04,1.),h*.42,15,0);S.solid(A(*o)+A(0,0,100),(34,34,200))
def pile(kind,p): # 짐
    if kind=='sacks':
        for i,(x,y,z) in enumerate(((0,0,21),(4,46,21),(-3,92,21),(2,24,58),(1,70,58))): R=Ry(90)@Rx(rng.normal()*4);R=Rz(rng.normal()*5)@R;S.put('sack',p+A(x,y,z),R);S.put('sackrope',p+A(x,y,z),R)
        S.solid(p+A(0,46,40),(96,140,80))
import os
FIRE=bool(os.environ.get('FIRE'))
AFTER=bool(os.environ.get('AFTER'))      # 불이 꺼진 뒤. FIRE=1과 함께 준다
if FIRE: exec(open('burn.py').read())
if AFTER: exec(open('ruin.py').read())
def longer(fn,old,new,*a,**k):
    """담의 끝을 옮긴다. 옛 자리로 한 번 놓아 본 뒤 거두고 새 자리에 놓아, 뒤에 놓이는 물건들의 난수 차례를 그대로 둔다"""
    st=rng.bit_generator.state;L=[S.col,S.lights]+[getattr(S,n) for n in('sprites','sg') if hasattr(S,n)];n0=[len(x) for x in L];C={q:(len(m.v),m.c) for q,m in S.chunks.items()};I={q:len(v) for q,v in S.inst.items()}
    fn(*old,*a,**k);end=rng.bit_generator.state
    for x,n in zip(L,n0): del x[n:]
    for q,m in list(S.chunks.items()):
        n,c=C.get(q,(0,0));m.c=c
        for x in(m.v,m.n,m.uv,m.f): del x[n:]
        if q not in C: del S.chunks[q]
    for q,v in S.inst.items(): del v[I.get(q,0):]
    rng.bit_generator.state=st;fn(*new,*a,**k);rng.bit_generator.state=end
