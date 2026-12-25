"""골목 너머 산자락에 멀리 보이는 궁궐과 송악산, 그 아래의 집들. mode는 night, fire, after 가운데 하나다.
개경의 궁궐은 송악산 남쪽 비탈에 층층이 쌓은 축대 위에 있었다. 건물의 자리와 크기는 지어낸 것이다."""
import numpy as np
from geo import Mesh,grid,box,beam,tube,lathe,A,Rx,Ry,Rz,fbm
C=A(28500,-6100,0);YAW=180.                                 # 앞마당이 골목 쪽을 본다. 앞이 +x인 좌표에서 지어 돌려 놓는다
def lump(c,r,seed,n=7):
    m=Mesh();u=np.linspace(0,2*np.pi,n+1);w=np.linspace(0,np.pi,n//2+3);U,W=np.meshgrid(u,w,indexing='ij');d=np.stack([np.cos(U)*np.sin(W),np.sin(U)*np.sin(W),np.cos(W)],-1);k=1+.32*fbm(np.cos(U)*np.sin(W)*3+5,np.sin(U)*np.sin(W)*3+W,seed);grid(m,A(*c)+d*k[...,None]*A(*r),np.stack([U*1.2,W*1.2],-1),closed_u=True,flip=True);return m
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
def ridge(y): return 13500+3600*np.exp(-((y+9000)/9000)**2)+2600*np.exp(-((y-9000)/7000)**2)+2100*np.exp(-((y+27000)/8000)**2)+1500*fbm(y/5200,3,9)+520*fbm(y/1500,5,10)
def terrain(X,Y):
    d=X-14000;base=3300*ss(0,11500,d)*(.80+.2*np.exp(-((Y+6000)/11000)**2))+230*fbm(X/3600,Y/3600,3)*ss(0,4000,d)
    up=ss(33500,62000,X);h=base+up*(ridge(Y)-base)*(.93+.10*fbm(X/6200,Y/4200,4))+up*650*fbm(X/2100,Y/1900,6)
    flat=ss(9500,6200,np.abs(Y-C[1]))*ss(24300,25300,X)*ss(37500,33500,X);return h*(1-flat)+3300*flat
class Fr:
    def __init__(s,o,yaw): s.o=A(*o);s.R=Rz(yaw)
    def p(s,x,y,z): return s.o+s.R@A(x,y,z)
def roof(S,F,L,D,ze,zr,over=190,lift=70,key='pal',rl=.66,sag=0.,seed=0):
    """네 귀가 들린 기와지붕. L은 좌우(y), D는 앞뒤(x)"""
    a,b=D/2+over,L/2+over;rb=L/2*rl;m=S.chunk('farroof',key);w=S.chunk('farwood',key)
    for s in(1,-1):
        u=np.linspace(-1,1,33);v=np.linspace(0,1,9);U,V=np.meshgrid(u,v,indexing='ij');e=1-V;half=b*e+rb*V;Z=ze+(zr-ze)*V**1.35+lift*np.abs(U)**3.5*e**2-sag*np.exp(-((U-.2)/.35)**2)*V;P=np.stack([s*(a*e+18*V),U*half,Z],-1);Q=P@F.R.T+F.o;grid(m,Q,np.stack([U*half/420,V*2.2],-1),flip=s>0);grid(w,Q-A(0,0,26),np.stack([U*6,V],-1),flip=s<0)
        u=np.linspace(-1,1,17);U,V=np.meshgrid(u,v,indexing='ij');e=1-V;Z=ze+(zr-ze)*V**1.35+lift*np.abs(U)**3.5*e**2-sag*.3*V;P=np.stack([U*(a*e+18*V),s*(b*e+rb*V),Z],-1);Q=P@F.R.T+F.o;grid(m,Q,np.stack([U*a*e/420,V*2.2],-1),flip=s<0);grid(w,Q-A(0,0,26),np.stack([U*4,V],-1),flip=s>0)
        for t in(1,-1):
            q=[F.p(s*(a*(1-v_)+18*v_),t*(b*(1-v_)+rb*v_),ze+(zr-ze)*v_**1.35+lift*(1-v_)**2+16) for v_ in np.linspace(0,1,9)];tube(m,q,[26]*9,6,200)
    tube(m,[F.p(0,y,zr+30-sag*np.exp(-((y/max(rb,1)-.2)/.35)**2)+26*(abs(y)/max(rb,1))**4) for y in np.linspace(-rb-40,rb+40,17)],38,7,200)
    for t in(1,-1): beam(m,F.p(0,t*(rb+30),zr+30),F.p(0,t*(rb+10),zr+165),44,60,6)
def hall(S,o,L,D,H,floors=1,base=170,bays=9,lit=0,key='pal',seed=0,open_=False,yaw=0,state=''):
    L,D,H=L*1.18,D*1.2,H*1.25;F=Fr(o,YAW+yaw);r=np.random.default_rng(seed+3);st,wd,wl=S.chunk('farstone',key),S.chunk('farwood',key),S.chunk('farwall',key);box(st,F.p(0,0,base/2-60),(D+420,L+420,base+120),F.R,6,400)
    for k in range(5): box(st,F.p(D/2+250+k*42,0,base*(4.5-k)/5-20),(46,L*.18,base/5+44),F.R,3,300)
    z=base;ys=np.linspace(-L/2,L/2,bays+1)
    if state=='ruin':                                      # 타고 남은 기둥과 재
        for y in ys:
            for x in(-D/2,0,D/2):
                h=H*r.choice([.12,.3,.55,.85,1.0],p=[.25,.25,.2,.2,.1]);beam(S.chunk('farchar',key),F.p(x,y,z),F.p(x+r.normal()*h*.06,y+r.normal()*h*.06,z+h),34,34,5)
        u=np.linspace(-1,1,40);v=np.linspace(-1,1,16);U,V=np.meshgrid(u,v,indexing='ij');e=np.clip(1-np.maximum(abs(U),abs(V))**3,0,1);grid(S.chunk('farash',key),np.stack([V*(D/2+110),U*(L/2+110),z-20+e*(120+150*np.abs(fbm(U*4,V*2,seed))+60*fbm(U*13,V*6,seed+1))],-1)@F.R.T+F.o,np.stack([U*L/600,V*D/600],-1),flip=True)
        for _ in range(int(L/330)): c=A(r.uniform(-.5,.5)*D,r.uniform(-.5,.5)*L,z+r.uniform(60,190));d=A(r.normal(),r.normal(),r.normal()*.35);d/=np.linalg.norm(d);l=r.uniform(180,420);beam(S.chunk('farchar',key),F.p(*(c-d*l)),F.p(*(c+d*l)),30,34,5)
        return
    for f in range(floors):
        sc=1-.17*f;LL,DD,HH=L*sc,D*(1-.24*f),H*(1 if f==0 else .72);ys=np.linspace(-LL/2,LL/2,bays+1)
        for y in ys:
            for x in(-DD/2,DD/2): beam(wd,F.p(x,y,z),F.p(x,y,z+HH),44,44,6)
        for s in(1,-1):
            beam(wd,F.p(s*DD/2,-LL/2,z+HH-25),F.p(s*DD/2,LL/2,z+HH-25),40,60,4);beam(wd,F.p(-DD/2,s*LL/2,z+HH-25),F.p(DD/2,s*LL/2,z+HH-25),40,60,4);box(wl,F.p(0,s*(LL/2-8),z+HH/2),(DD,14,HH),F.R,2,300)
            if not(open_ and f==0): box(wd,F.p(s*(DD/2-26),0,z+HH/2),(12,LL,HH),F.R,2,260)
        for k in range(bays):
            if r.random()<lit: y=(ys[k]+ys[k+1])/2;box(S.chunk('farlit',key),F.p(DD/2-16,y,z+HH*.46),((LL/bays)*0+10,LL/bays*.62,HH*.52),F.R,1,200)
        z+=HH;roof(S,F,LL,DD,z-30,z+DD*.42+190,190-20*f,80,key,.70 if L>1500 else .5,sag=0);z+=(DD*.42+190)*.42 if f<floors-1 else 0
def corridor(S,p,q,H,key,state='',seed=0):
    p,q=A(*p),A(*q);d=q-p;L=np.linalg.norm(d);yaw=np.degrees(np.arctan2(d[1],d[0]))-90;F=Fr((p+q)/2,yaw);r=np.random.default_rng(seed)
    if state=='ruin':
        for y in np.arange(-L/2,L/2,330): h=H*r.choice([0.1,.35,.7,1.]);beam(S.chunk('farchar',key),F.p(0,y,0),F.p(r.normal()*20,y,h),26,26,4)
        return
    box(S.chunk('farstone',key),F.p(0,0,15),(420,L,90),F.R,4,400);box(S.chunk('farwall',key),F.p(0,0,H/2+50),(190,L,H),F.R,3,300)
    m=S.chunk('farroof',key);u=np.linspace(-.5,.5,max(int(L/600),2)+1);v=np.linspace(-1,1,9);U,V=np.meshgrid(u,v,indexing='ij');P=np.stack([V*270,U*(L+160),H+60+175*(1-np.abs(V)**.8)],-1)@F.R.T+F.o;grid(m,P,np.stack([U*L/420,V*1.6],-1),flip=True);grid(m,P-A(0,0,20),np.stack([U*L/420,V*1.6],-1));tube(m,[F.p(0,-L/2-60,H+245),F.p(0,L/2+60,H+245)],26,6,200)
def build(S,mode,rng=None):
    snow=dict(night=.22,fire=.30,after=.50)[mode];S.surface('farroof','giwa',(.80,.82,.88) if mode!='night' else (.34,.36,.42),snow=snow);S.surface('farwood','wood',(.62,.40,.34));S.surface('farwall','mudwall',(.62,.60,.58));S.surface('farstone','rock',(.62,.62,.64),snow=.42);S.surface('farhill','rock',(.42,.44,.47) if mode!='after' else (.62,.64,.68),snow=dict(night=.76,fire=.45,after=.62)[mode]);S.surface('farpine','thatch',(.16,.19,.17),snow=.30);S.surface('farchar','char',(.8,.78,.76));S.surface('farash','groundash',(2.2,2.3,2.5),snow=.25)
    S.surface('farlit','hanji',(1.,.50,.18),emit=4.) if mode!='fire' else S.surface('farlit','hanji',(1.,.30,.06),emit=16.)
    r=np.random.default_rng(1009);st='ruin' if mode=='after' else '';fire=mode=='fire'
    x=np.concatenate([np.linspace(12400,34000,50),np.linspace(35200,70000,38)]);y=np.concatenate([np.linspace(-52000,-19000,30),np.linspace(-17800,9000,60),np.linspace(10500,44000,30)]);X,Y=np.meshgrid(x,y,indexing='ij');Z=terrain(X,Y)-8;grid(S.chunk('farhill','hill'),np.stack([X,Y,Z],-1),np.stack([Y/5200+.35*fbm(X/7000,Y/7000,41),-X/5200+.35*fbm(X/6500,Y/6500,42)],-1))
    o=lambda dx,dy,dz=0.: A(C[0]+dx,C[1]+dy,3300+dz)     # dx가 커질수록 산 쪽
    w=S.chunk('farstone','palwall')                       # 궁성의 축대와 담
    for k,(dx,h,half) in enumerate(((-2900,420,6200),(-1300,640,5300),(900,760,4700),(3000,700,3800))):
        z=sum((420,640,760,700)[:k]);box(w,o(dx+2600,0,z+h/2-60),(5200,2*half,h+120),np.eye(3),10,520)
    z0,z1,z2,z3=420,1060,1820,2520;lit=0. if mode=='after' else .9 if fire else .22
    hall(S,o(-2100,0,z0),1900,560,430,2,170,5,lit*.8,'pal0',1,True,state=st)                        # 두 층 문루
    for s in(-1,1): corridor(S,o(-2250,s*1050,z0),o(-2250,s*5300,z0),330,'pal0',st,5+s);hall(S,o(-2250,s*5300,z0),700,520,390,2,120,3,lit*.4,'pal0',7+s,state=st)
    hall(S,o(-450,0,z1),1250,480,360,1,150,5,lit,'pal1',2,True,state=st)
    for s in(-1,1): corridor(S,o(-500,s*700,z1),o(-500,s*4300,z1),310,'pal1',st,9+s);corridor(S,o(-500,s*4300,z1),o(1500,s*4300,z1),310,'pal1',st,11+s);hall(S,o(250,s*2900,z1),1500,560,360,1,130,5,lit*.7,'pal1',13+s,state=st)
    hall(S,o(2000,0,z2),3300,1050,560,2,330,9,lit,'pal2',3,state=st)                                # 가장 큰 전각
    for s in(-1,1): hall(S,o(1900,s*2900,z2),1300,640,420,1,180,5,lit*.8,'pal2',17+s,state=st)
    hall(S,o(4100,300,z3),2300,820,480,1,240,7,lit*.7,'pal3',4,state=st);hall(S,o(4300,-2300,z3),1200,700,400,2,200,3,lit,'pal3',21,state=st);hall(S,o(4200,2700,z3),1500,600,400,1,160,5,lit*.5,'pal3',23,state=st)
    # 산자락의 집들
    hm,hw,hl=Mesh(),Mesh(),Mesh();box(hw,A(0,0,95),(330,520,230),np.eye(3),4,200)
    for s in(1,-1): u=np.linspace(-1,1,5);v=np.linspace(0,1,5);U,V=np.meshgrid(u,v,indexing='ij');grid(hm,np.stack([s*250*(1-V),U*330,205+170*V**1.2+22*np.abs(U)**3*(1-V)],-1),np.stack([U,V],-1),flip=s>0)
    S.proto('farhouse_r','farroof',hm);S.proto('farhouse_w','farwall',hw);box(hl,A(-168,60,120),(8,90,80),np.eye(3),1,100);S.proto('farhouse_l','farlit',hl);S.nosh.update({'farhouse_l'})
    n=0
    for _ in range(420):
        px,py=r.uniform(12900,25200),r.uniform(-17500,7500)
        if abs(py-(-300))<1100 and px<13200: continue
        k=r.uniform(.8,1.35);q=(px,py,float(terrain(np.array(px),np.array(py)))-15);R=Rz(r.choice([0,90])+r.normal()*9)
        if mode=='after' and r.random()<.7:
            if r.random()<.5: S.put('farhouse_w',q,R,(k,k,k*r.uniform(.25,.6)))
            continue
        S.put('farhouse_r',q,R,k);S.put('farhouse_w',q,R,k);n+=1
        if r.random()<(.5 if fire else .10 if mode=='night' else 0): S.put('farhouse_l',q,Rz(0),k)
        if n>190: break
    # 소나무
    S.surface('fartrunk','thatch',(.13,.09,.07))
    for k in range(3):                                      # 줄기가 굽고 잎이 층층이 뭉친 소나무
        q=np.random.default_rng(70+k);tr,lf=Mesh(),Mesh();pts=[A(q.normal()*12*t,q.normal()*12*t,95*t) for t in range(6)];tube(tr,pts,[15,13,11,9,7,4],3,400)
        for t,rad in((2.0,105),(2.7,125),(3.5,112),(4.3,90),(5.1,62)):
            for _ in range(2 if rad>80 else 1): a=q.random()*6.28;c=A(np.cos(a)*rad*.62,np.sin(a)*rad*.62,95*t+q.normal()*12)+pts[int(t)]*A(1,1,0);lf.merge(lump(c,(rad*q.uniform(.7,.95),rad*q.uniform(.7,.95),rad*.30),int(q.integers(999))))
        S.proto(f'farpine{k}','farpine',lf);S.proto(f'fartrunk{k}','fartrunk',tr);S.nosh|={f'farpine{k}',f'fartrunk{k}'}
    c=0
    for _ in range(9000):
        px,py=r.uniform(15000,60000),r.uniform(-36000,28000)
        if 24300<px<37500 and abs(py-C[1])<7600 or 37000<px<47500 and abs(py-C[1])<5200*(1+.25*np.sin(px/900)) and r.random()<.93 or px<25000 and r.random()<.95: continue
        if fbm(np.array(px/4200),np.array(py/4200),12)<r.uniform(-.25,.12): continue
        k=int(r.integers(3));q=(px,py,float(terrain(np.array(px),np.array(py)))-20);R=Rz(r.random()*360);sc=r.uniform(.8,1.5)*(1 if px<38000 else 1.35);S.put(f'farpine{k}',q,R,sc);S.put(f'fartrunk{k}',q,R,sc);c+=1
        if c>(1500 if mode=='night' else 1100): break
    if fire:
        for dx,dy,z,h,w_ in((-2100,0,z0+1150,1700,1.5),(-2250,2700,z0+380,1100,1.6),(-2250,-3600,z0+380,1300,1.5),(250,2900,z1+560,1500,1.3),(250,-2900,z1+520,1250,1.4),(2000,-900,z2+1500,2600,1.2),(2000,1000,z2+1400,2300,1.3),(2000,100,z2+1900,2100,1.1),(4100,300,z3+950,1800,1.4),(4300,-2300,z3+900,1700,1.1),(4200,2700,z3+700,1500,1.2),(1900,-2900,z2+700,1500,1.3)): h*=1.55;S.sprites.append(('fire',o(dx-300,dy,z-200),h*w_*.75,h,r.random()));S.sg.append(0)
        for dx,dy,z,h in((-2000,1500,1500,6500),(2000,-1500,3300,9500),(2200,1500,3200,10500),(4300,-300,3600,8800),(0,-3400,2000,7000)): S.sprites.append(('smoke',o(dx+300,dy,z),h*.85,h,r.random()));S.sg.append(0)
        for px,py,h in((14800,-2600,900),(17500,-9500,1100),(19500,1800,1000),(21800,-3600,1200),(16200,3900,850),(22500,-12500,1100)): z=float(terrain(np.array(px*1.),np.array(py*1.)));S.sprites.append(('fire',A(px,py,z+180),h*.8,h,r.random()));S.sg.append(0);S.sprites.append(('smoke',A(px+200,py,z+500),h*3.4,h*4.2,r.random()));S.sg.append(0)
    if mode=='after':
        for dx,dy,z,h in((-2000,900,900,3400),(2000,-900,2000,5200),(4200,1200,2600,4200),(200,-2900,1300,3000)): S.sprites.append(('smoke',o(dx,dy,z),h*.30,h,r.random()));S.sg.append(0)
