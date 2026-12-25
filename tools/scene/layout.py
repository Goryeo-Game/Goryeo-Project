from build import *
# ---------- 땅
def ground(x0,x1,y0,y1,step,rot,key,amp=2.6,z=0.):
    nx,ny=int((x1-x0)/step),int((y1-y0)/step);x=np.linspace(x0,x1,nx+1);y=np.linspace(y0,y1,ny+1);X,Y=np.meshgrid(x,y,indexing='ij')
    Z=z+amp*fbm(X/170,Y/130,5)*.6-1.2;U=np.stack([Y/520+.5,-X/520],-1) if not rot else np.stack([X/610+.21,Y/610],-1)
    grid(S.chunk('ground',key),np.stack([X,Y,Z],-1),U)
ground(-420,5250,-262,262,34,0,'g0');ground(-1500,7600,-2300,-262,150,1,'g1',2);ground(-1500,7600,262,2300,150,1,'g1',2);ground(5250,12500,-262,262,90,0,'g2',2);ground(-1500,-420,-262,262,90,0,'g2',2)
ground(7600,12500,-2300,-262,200,1,'g3',2);ground(7600,12500,262,2300,200,1,'g3',2)
S.solid(A(5000,0,-51),(16000,6000,100))
# ---------- 오른쪽
if FIRE and not AFTER: BURN.update(h1=('fall',1.),h3=('fall',1.),bh1=('roof',1.25),bh2=('roof',1.1),bh4=('roof',1.4),bh5=('roof',1.2),h2=('roof',.8))
longer(fence,((-380,250,0),(520,250,0)),((-380,250,0),(537,250,0)),205,'tile','r0',1);gate((640,250,0),0,190,215,'tile','r0g',0,lamp=True)
longer(fence,((760,250,0),(1890,250,0)),((743,250,0),(1948,250,0)),200,'tile','r1',2);house((760,1050,0),0,900,210,235,'tile','bh1',5,lit=(1,));tree((1330,430,0),720,4)
house((2260,452,0),0,640,165,205,'thatch','h1',4,lit=(0,),door=2,seed=11)
longer(fence,((2650,250,0),(3560,250,0)),((2572,250,0),(3618,250,0)),182,'thatch','r2',3);house((3100,900,0),0,620,170,205,'thatch','bh2',3,lit=(2,),seed=12)
house((3990,475,0),0,760,185,232,'tile','h2',5,lit=(3,),door=2)
longer(fence,((4440,250,0),(5130,250,0)),((4362,250,0),(5272,250,0)),205,'tile','r3',4);tree((4760,470,0),640,9)
# ---------- 왼쪽
longer(fence,((-380,-250,0),(955,-250,0)),((-380,-250,0),(977,-250,0)),180,'thatch','l0',5);gate((1080,-250,0),180,190,205,'thatch','l0g',104)
house((1080,-1010,0),180,720,165,205,'thatch','h3',4,lit=(1,2),door=3,seed=13)
fence((470,-250,0),(470,-1250,0),180,'thatch','l0s',15);fence((1690,-275,0),(1690,-1250,0),180,'thatch','l0t',16)
longer(fence,((1205,-250,0),(2330,-250,0)),((1183,-250,0),(2348,-250,0)),200,'tile','l1',6);house((2050,-900,0),180,560,180,235,'tile','bh3',3)
fence((2330,-275,0),(2330,-960,0),200,'tile','l1s',7);fence((3380,-960,0),(3380,-275,0),200,'tile','l2s',8);fence((2330,-960,0),(3380,-960,0),200,'tile','l2b',17)
longer(fence,((3380,-250,0),(5130,-250,0)),((3362,-250,0),(5272,-250,0)),205,'tile','l2',9);house((4250,-1000,0),180,980,220,245,'tile','bh4',5,lit=(4,));tree((3620,-420,0),760,21)
fence((-380,-228,0),(-380,228,0),200,'tile','b0',10);house((-1000,0,0),90,760,200,235,'tile','bh5',4)
# ---------- 나라의 창고: 땅에서 띄운 판벽 창고
def granary(o,yaw,L,D,H,key):
    F=Frame(o,yaw);w=S.chunk('wood',key);z0=78
    for x in np.linspace(-L/2+20,L/2-20,5):
        for y in(-D+16,0,D-16): S.put(f'rock{rng.integers(5)}',F.p(x,y,3),R3(),(.6,.6,.3));tube(w,[F.p(x,y,8),F.p(x,y,z0)],15,11,100)
    for y in(-D+16,0,D-16): beam(w,F.p(-L/2-12,y,z0),F.p(L/2+12,y,z0),20,24,2)
    for k in range(int(2*D/27)): box(w,F.p(0,-D-34+27*(k+.5),z0+15),(L+16,26,6),F.R,.8,120)
    for x in(-L/2,-L/6,L/6,L/2):
        for y in(-D,D): beam(w,F.p(x,y,z0+16),F.p(x,y,z0+H),20,20,2)
    nb=int((H-34)/21)+1
    for k in range(nb):
        z=z0+28+21*k
        box(w,F.p(0,D,z),(L-14,7,20.4),F.R,.9,120)
        for s in(-1,1): box(w,F.p(s*L/2,0,z),(7,2*D-14,20.4),F.R,.9,120);box(w,F.p(s*L/3,-D,z+rng.normal()*.3),(L/3-20,7,20.4),F.R,.9,120)
    for s in(-1,1): beam(w,F.p(-L/2-30,s*D,z0+H),F.p(L/2+30,s*D,z0+H),20,26,2);beam(w,F.p(s*L/2,-D,z0+H-3),F.p(s*L/2,D,z0+H-3),18,24,2)
    for s,op in((-1,112),(1,96)):                       # 열린 창고 문
        Q=Frame(F.p(s*(L/6-11),-D-9,0),yaw+s*op)
        for k in range(4): box(w,Q.p(-s*((L/6-12)/4*(k+.5)),0,z0+22+(H-40)/2),((L/6-12)/4-1,5,H-42),Q.R,.8,120)
        for z in(.2,.8): box(w,Q.p(-s*(L/12-6),-4,z0+22+(H-40)*z),(L/6-15,5,10),Q.R,1,110)
    for k in range(3): box(w,F.p(0,-D-52-26*k,z0-4-24*k),(120,25,7),F.R,1,120);[beam(w,F.p(sx*50,-D-52-26*k,0),F.p(sx*50,-D-52-26*k,z0-8-24*k),9,9,1) for sx in(-1,1)]
    tiled_roof(F,L,D,z0+H+22,z0+H+D*.95+52,key)
    for x,y in((-150,40),(-150,90),(-100,95),(130,30),(135,85),(190,60)): R=F.R@Rz(rng.normal()*9)@Ry(90);S.put('sack',F.p(x,y,z0+40),R);S.put('sackrope',F.p(x,y,z0+40),R)
    lantern(F.p(38,-20,z0+H-34),9,900);S.solid(F.p(0,-D-20,z0/2+4),(L,44,z0+20),yaw)
    if FIRE:                                            # 불타는 골목에서는 안으로 들어갈 수 있다: 바닥과 벽을 따로 막는다
        zt=z0+20;S.solid(F.p(0,0,zt/2),(L,2*D+10,zt),yaw);S.solid(F.p(0,D+4,zt/2+170),(L+20,22,340),yaw)
        for s in(-1,1): S.solid(F.p(s*(L/2+4),0,zt/2+170),(22,2*D+10,340),yaw);S.solid(F.p(s*(L/3+2),-D,zt/2+170),(L/3-16,24,340),yaw)
        for x,y,a,b in((153,62,150,104),(-134,72,140,110)): S.solid(F.p(x,y,zt+28),(a,b,56),yaw)
    else: S.solid(F.p(0,20,(z0+H)/2+40),(L,2*D-10,z0+H+80),yaw)
    for k in range(3): S.solid(F.p(0,-D-52-26*k,(z0-24*k)/2),(120,27,z0-24*k),yaw)
    return F
G=(ruin_granary if AFTER else granary)((2855,-650,0),180,620,175,205,'gran')
if not AFTER: pile('sacks',A(3190,-400,0));pile('sacks',A(2470,-470,0))
for x,y,a in() if AFTER else ((3040,-352,70),(2700,-300,20),(3090,-300,140)): R=Rz(a)@Ry(90);S.put('sack',A(x,y,21),R);S.put('sackrope',A(x,y,21),R);S.solid(A(x,y,20),(80,50,40),a)
for _ in range(34): S.put('litter',A(2855+rng.normal()*210,-350+rng.normal()*80,.8),R3(),rng.uniform(.8,1.5))
# ---------- 할머니 집 마당
for x,y,n in((1390,-560,'jarL'),(1455,-590,'jarL'),(1425,-510,'jarM'),(1500,-530,'jarM'),(1520,-610,'jarL'),(700,-720,'jarM')): S.put(n,A(x,y,0),R3(),rng.uniform(.92,1.08));S.put('lid',A(x,y,(89 if n=='jarL' else 53)),R3(),(1.0 if n=='jarL' else .72));S.solid(A(x,y,45),(60,60,90))
lantern(A(1205,-770,205),6,800);torch(A(1225,-272+44,150),A(0,1,0))
box(S.chunk('wood','yard'),A(885,-560,40),(190,96,7),Rz(4),1.5,120)     # 평상
for sx in(-1,1):
    for sy in(-1,1): beam(S.chunk('wood','yard'),A(885+sx*82,-560+sy*36,0),A(885+sx*82,-560+sy*36,38),10,10,1)
S.solid(A(885,-560,22),(190,96,44),4);S.put('bowl',A(850,-545,44));S.put('bundle',A(930,-575,44),R3(),.8)
# ---------- 버리고 간 수레
def cart(o,yaw,pitch):
    F=Frame(o,yaw);T=Ry(pitch);P=lambda *v:F.o+F.R@(T@A(*v)+A(0,0,64));RR=F.R@T;w=S.chunk('wood','cart');wp=S.chunk('woodpale','cart')
    for s in(-1,1): beam(w,P(-105,s*42,0),P(235,s*36,4),9,12,1.2)
    for x in np.linspace(-95,85,9): box(wp,P(x,0,9),(19.5,104,4),RR@Rz(rng.normal()*.8),.7,110)
    for s in(-1,1):
        for z in(24,40): beam(w,P(-104,s*51,z),P(92,s*51,z),5,6,.8)
        for x in(-100,-5,88): beam(w,P(x,s*51,4),P(x,s*51,46),6,6,.8)
    beam(w,P(231,-44,4),P(231,44,4),8,8,1);beam(w,P(0,-84,-4),P(0,84,-4),11,11,1.5)
    for s in(-1,1):
        c=P(0,s*70,-4);M=RR@Rx(90);tube(w,[c+M@A(np.cos(a)*57,np.sin(a)*57,0) for a in np.linspace(0,2*np.pi,41)],5.4,8,90);tube(S.chunk('iron','cart'),[c+M@A(np.cos(a)*62.5,np.sin(a)*62.5,0) for a in np.linspace(0,2*np.pi,41)],2.4,6)
        lathe(w,[(.01,-15),(10,-13),(13,-5),(13,5),(10,13),(.01,15)],14,50,c=c,R=M)
        for a in np.arange(0,360,30): r=np.radians(a+7);beam(wp,c+M@A(np.cos(r)*10,np.sin(r)*10,0),c+M@A(np.cos(r)*55,np.sin(r)*55,0),5,6.5,.8)
    S.solid(P(0,0,8),(215,130,70),yaw);return P,RR
P,RR=cart((1985,74,0),-158,11)
R=RR@Rz(8)@Ry(90);S.put('sack',P(-55,-12,32),R);S.put('sackrope',P(-55,-12,32),R);S.put('bundle',P(20,20,11),RR@Rz(40),1.1);S.put('bundle',P(34,-26,11),RR@Rz(130),.9)
for x,y,s,a in((1845,150,1.15,20),(2140,128,.95,70),(1790,-92,1.,190),(3480,120,1.1,40),(4310,-140,1.,10),(430,140,.9,250),(4840,-120,1.1,77)): S.put('bundle',A(x,y,-1),Rz(a)@Rx(rng.normal()*9),s)
for x,y,a in((1720,-60,30),(1742,-22,200),(2440,-70,110),(3260,60,-40),(560,-50,80),(4480,40,15)): S.put('shoe',A(x,y,1),Rz(a)@Rx(rng.choice([0,0,170])),1)
for _ in range(17): S.put('sheet',A(330+rng.random()*820,rng.normal()*105,1.),R3()@Rx(rng.normal()*7),rng.uniform(.8,1.1))
for _ in range(46): S.put('litter',A(rng.uniform(-200,5050),rng.choice([-1,1])*rng.uniform(40,195),.8),R3(),rng.uniform(.6,1.25))
S.put('jarM',A(2175,176,20),Rz(20)@Ry(96),1);S.put('lid',A(2120,100,1),Rz(70),.72);S.put('bowl',A(1835,40,1),Rx(150)+0,1)
for j in range(4):                                       # 장작
    for i in range(9-j): S.put('log',A(3420+i*19.5+j*9.7,188,11+j*16.6),R3()@np.eye(3)@Rx(0) if 0 else Rx(90)@Rz(rng.random()*360),(1,1,rng.uniform(.85,1.05)))
S.solid(A(3500,206,35),(190,56,70))
for j in range(3):
    for i in range(10-j): S.put('log',A(120+i*19.5+j*9.7,-186,11+j*16.6),Rx(-90)@Rz(rng.random()*360),(1,1,rng.uniform(.85,1.05)))
S.solid(A(215,-206,28),(205,56,56))
w=S.chunk('wood','jige')                                  # 지게
for s in(-1,1): beam(w,A(1560+s*26,212,0),A(1560+s*12,236,138),6,7,1);beam(w,A(1560+s*20,220,58),A(1560+s*17,168,82),5,5,1)
for z,b in((40,22),(80,18),(118,14)): beam(w,A(1560-b,212+z*.17,z),A(1560+b,212+z*.17,z),5,5,1)
beam(w,A(1512,196,0),A(1548,236,170),4,4,1)
for x,y,s in((1185,-205,.6),(1240,-190,.42),(2600,205,.7),(3625,-196,.55),(5060,200,.75),(5085,-196,.6),(2385,-215,.5),(-300,190,.8)): S.put(f'rock{rng.integers(5)}',A(x,y,12*s),R3(),s)
torch(A(2355,-222,165),A(0,1,0));torch(A(3560,222,160));torch(A(4425,216,165));lantern(A(1700,190,196),7,800)
beam(w,A(1700,236,214),A(1700,188,246),5,5,1);beam(w,A(1700,226,0),A(1700,232,250),9,9,1.4)
# ---------- 큰길로 나가는 문, 멀어지는 행렬의 횃불
gate((5250,0,0),-90,330,275,'tile','main',96,lamp=False)
for s in(-1,1): longer(fence,((5250,s*212,0),(5250,s*262,0)),((5250,s*173,0),(5250,s*262,0)),215,'tile','m%d'%s,30+s,solid=False);S.solid(A(5250,s*225,150),(40,60,300));torch(A(5205,s*192,178),A(-1,0,0))
for x,y in() if 1 else ((7400,-60),(7560,70),(7900,-40),(8150,50),(8600,-20),(8900,30)): S.put('flameS',A(x,y,215),R3(),1.3);beam(S.chunk('wood','walkers'),A(x,y,95),A(x,y,216),4,4,1)
for i,(x,y,yw,L,D,h) in enumerate(((6880,-760,180,820,210,240),(6990,820,0,900,220,245),(8180,-800,180,760,200,235),(8420,860,0,900,210,240),(10400,-300,90,1900,420,520))): house((x,y,0),yw,L,D,h,'tile','far%d'%i,5,lit=(1,) if i<2 else ())
S.mark('Player',(60,0,0),0)
for x in(1545,615): S.solid(A(x,-1010,110),(460,40,260),0)      # 할머니 집 옆으로 돌아 골목 뒤로 빠져나가지 못하게 막는다
from people import walker
import pickle as _p,ast,re,os
def npc_surfaces():
    for n,t,c,r,b in re.findall(r"T\('(\w+)','(\w+)',(\([^)]*\))(?:,([\d.]+))?(?:,([\d.]+))?\)",open('dress.py').read()):
        S.surface('n_'+n,t,ast.literal_eval(c),float(r or 1),0,0,.6 if t=='hemp' else 1.,metal=.85 if n.startswith('armor') or n=='brass' else 0)
if os.environ.get('PEOPLE'): npc_surfaces();S.surface('n_eye','eye')
CAST=(('GranaryKeeperAfter',(2855,-392,0),90,'keeperafter'),('NeighborElderAfter',(4130,-104,0),168,'elder'),('NeighborYouthAfter',(3735,128,0),205,'youth'),('NeighborWomanAfter',(2085,-122,0),160,'woman')) if AFTER else (('OpenGateGrandmother',(1010,-160,0),65,'grandmother'),('ChildLearningLetters',(958,-128,0),40,'child'),('GranaryKeeper',(2985,-215,0),-125,'keeper')) if FIRE else (('JiChaemun',(830,55,0),180,'general'),('OpenGateGrandmother',(1010,-160,0),65,'grandmother'),('GranaryKeeper',(2975,-300,0),80,'keeper'),('ChildLearningLetters',(1640,140,0),-100,'child'))
PEOPLE=bool(os.environ.get('PEOPLE'))                       # 미리보기에서만 사람을 장소에 함께 세운다. 게임은 People 폴더의 파일을 쓴다.
for n,p,y,k in CAST:
    S.mark(n,p,y);F=Frame(p,y)
    if not PEOPLE: continue
    for q,V,N,U,f in _p.load(open(f'npc_{k}.pkl','rb')):
        sf='n_'+q
        if q.startswith('skin_') and sf not in S.surf: S.surface(sf,q,(1,1,1),skin=1)
        S.chunk(sf,'npc_'+n).add(V@F.R.T+F.o,N@F.R.T,U,f)
if not FIRE:
    S.mark('Exit',(5130,0,0),0)                             # 골목 끝의 문. 밤을 마치는 자리다
    S.solid(A(5264,0,150),(20,330,300))                     # 행렬이 지나는 큰길로는 나가지 못한다
    for i,(x,y) in enumerate(((5800,-1250),(5850,-600),(5900,0),(5960,620),(6030,1250))): S.mark('Road_%d'%i,(x,y,0),0)      # 피란 행렬이 왼쪽(궁궐 쪽)에서 오른쪽(동쪽)으로 지나는 큰길
for i in range(0 if FIRE else 15): rng.normal();rng.normal();rng.normal();rng.uniform(.94,1.04)      # 예전 행렬 그림의 자리. 난수의 차례를 그대로 둔다
if not FIRE:
    import snow_letters
    snow_letters.build(S)
import palace
palace.build(S,'after' if AFTER else 'fire' if FIRE else 'night')
if FIRE: exec(open('after_layout.py' if AFTER else 'fire_layout.py').read())
# 큰길 양쪽 멀리 보이는 집. 난수의 차례를 바꾸지 않으려고 맨 끝에 둔다
for i,(x,y,yw,L,D,h) in enumerate(((6900,-2050,180,900,210,240),(7050,2150,0,900,220,240),(5500,-2300,90,900,210,240),(5560,2500,90,900,210,240))): house((x,y,0),yw,L,D,h,'tile','side%d'%i,5,lit=(2,) if not FIRE and i==1 else ())
# 길가 담의 끝과 집 모서리 사이. 담은 집 벽보다 앞으로 나와 있으므로 꺾어 붙인다
keep=rng.bit_generator.state
for x,y1,h,k in() if AFTER else ((1940,300,200,'r1'),(2580,300,182,'r2'),(3610,303,182,'r2'),(4370,303,205,'r3')): box(S.chunk('fence',k),A(x,(250+y1)/2,h/2-1),(26,y1-250,h),np.eye(3),1,175,off=A(.2,.4,0))
rng.bit_generator.state=keep
