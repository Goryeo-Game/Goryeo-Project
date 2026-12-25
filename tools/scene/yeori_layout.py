"""에피소드 1-2 여리참의 하루. 새벽과 낮은 같은 들판이고, 저녁은 눈보라 치는 숲이다. 지형은 지어낸 것이다.
YEORI=dawn|noon|evening FIRE=1 AFTER=1 python3 export.py  →  YeoriDawn.scene, YeoriNoon.scene, YeoriEvening.scene"""
from build import *
import palace as P,re
PART=os.environ['YEORI'];FIELD=PART!='evening';r_=np.random.default_rng(122);ss=P.ss
for k,sf in(('field',.97),('trail',.36),('bank',.86)): S.surface(k,'ground',(.66,.69,.75),snow=sf)
S.surface('ice','snow',(.25,.28,.31),rough=.42,bump=.8,snow=.34);S.surface('bark','thatch',(.20,.155,.125),snow=.20);S.surface('needle','thatch',(.20,.25,.19),snow=.40);S.surface('print','ground',(.40,.43,.50));S.surface('blade','steel',(.62,.64,.68),metal=.85,rough=.8)
S.surface('snowclump','snow',(.80,.84,.90));S.surface('slush','ground',(.60,.62,.67),snow=.66);S.surface('needle','thatch',(.17,.23,.17),snow=.30);S.surface('shaft','wood',(2.1,1.9,1.6));S.surface('feather','hemp',(.62,.60,.56));S.surface('bannerred','hemp',(.30,.07,.05),snow=.1);S.surface('bannerblue','hemp',(.08,.10,.15),snow=.1);S.surface('shieldwood','wood',(.85,.36,.26),snow=.3);S.surface('ironwork','steel',(.36,.37,.40),metal=.85,snow=.2)
from field_parts import *
for k,h in enumerate((620,760,540)): [pine_near(k,h,g) for g in('mz' if FIELD else 'nmz')]
R_=lambda: Rz(r_.random()*360)
# ---------- 게임에서 따로 움직이는 물건. 땅 밑에 숨겨 두고 모양만 빌려 쓴다
m=Mesh();tube(m,[A(-t*80,0,0) for t in np.linspace(0.02,1,7)],[.42]*7,7,60);lathe(m,[(.01,0),(.9,-3),(1.3,-6),(.55,-7.4),(.5,-10)],8,20,R=Ry(90),c=A(2,0,0));S.proto('prop_arrow','shaft',m)
def vanes():
    m=Mesh()
    for a in(0,120,240):
        u=np.linspace(0,1,7);v=np.linspace(0,1,3);U,V=np.meshgrid(u,v,indexing='ij');h=1.9*np.sin(np.pi*np.clip(U*.8+.18,0,1))**.7;G=np.stack([-60-U*17-V*2.4,0*U,.4+V*h],-1)@Rx(a).T;grid(m,G,np.stack([U,V],-1));grid(m,G,np.stack([U,V],-1),flip=True)
    return m
S.proto('prop_fletch','feather',vanes());S.proto('arrowS','shaft',S.meshes['prop_arrow'][1]);S.proto('arrowF','feather',vanes())
m=Mesh()                                                   # 눈에 눌린 짚신 자국. 앞(+X)이 넓다
for r0,z0,r1,z1 in((1.,.35,.82,.9),(.82,.9,.0,.55)):
    a=np.linspace(0,2*np.pi,25);t=np.linspace(0,1,3);AA,T=np.meshgrid(a,t,indexing='ij');r=r0+(r1-r0)*T;X=np.cos(AA)*14.5*r;Y=np.sin(AA)*(5.1+1.3*np.cos(AA))*r;grid(m,np.stack([X,Y,z0+(z1-z0)*T],-1),np.stack([X/90,Y/90],-1),closed_u=True,flip=True)
S.proto('prop_print','print',m)
for n in('prop_arrow','prop_fletch','prop_print'): S.put(n,A(0,0,-600))
def stick_arrow(x,y,z=0.,pitch=None,yaw=None):
    """땅이나 나무에 박힌 화살"""
    pitch=r_.uniform(28,62) if pitch is None else pitch;yaw=r_.normal(200,26) if yaw is None else yaw;R=Rz(yaw)@Ry(pitch);p=A(x,y,z-4);S.put('arrowS',p,R);S.put('arrowF',p,R)
# ---------- 싸움터에 버려진 것
m=Mesh();lathe(m,[(.01,7),(9,6.4),(24,3.6),(36,0),(37,-1.6),(35.5,-1.4),(23,2.),(.01,5.2)],30,50);S.proto('shield','shieldwood',m)
m=Mesh();lathe(m,[(.01,12.5),(6,12),(8.6,9.2),(9,8.4)],16,20);tube(m,[(np.cos(a)*36.6,np.sin(a)*36.6,-.8) for a in np.linspace(0,6.2832,41)],1.2,6,20);S.proto('shieldiron','ironwork',m)
m=Mesh();lathe(m,[(13.5,0),(13.8,4),(12.8,12),(9.4,19),(3.6,24),(1.4,25),(1.2,30),(.01,33)],20,30);lathe(m,[(13.5,0),(12.6,.6),(12.,8),(8.6,17),(.01,22)],20,30);S.proto('helm','ironwork',m)
m=Mesh();tube(m,[(0,0,z) for z in np.linspace(0,226,6)],[1.7,1.7,1.65,1.6,1.5,1.45],8,60);S.proto('spearpole','wood',m)
m=Mesh();lathe(m,[(1.6,224),(2.2,226),(1.6,229),(2.6,236),(1.9,250),(.01,262)],8,20);S.proto('spearhead','ironwork',m)
def spear(p,R): S.put('spearpole',p,R);S.put('spearhead',p,R)
def shield(p,R): S.put('shield',p,R);S.put('shieldiron',p,R)
S.surface('pole','wood',(.55,.42,.32))
exec(re.search(r"def flag\(.*?(?=^def )",open('film.py').read(),re.S|re.M)[0].replace('def flag(S,','def flag(S_,').replace('S.chunk','S_.chunk'))
exec(re.search(r"def cart\(.*?return P,RR\n",open('layout.py').read(),re.S)[0].replace('P=lambda','Q=lambda').replace('P(','Q(').replace('return P','return Q'))
def chest(x,y,yaw,tilt=0):
    R=Rz(yaw)@Rx(tilt);c=A(x,y,24+abs(tilt)*.25);box(S.chunk('wood','chest'),c,(86,48,44),R,1.6,110);[box(S.chunk('ironwork','chest'),c+R@A(s*28,0,0),(6,49.4,45.4),R,.6,60) for s in(-1,1)];S.solid(A(x,y,28),(90,56,56),yaw)
def boulder(x,y,k,sz,yaw,solid=True):
    """눈을 인 바위. sz는 반지름쯤의 크기(cm)"""
    S.put(f'rock{k%5}',A(x,y,sz[2]*.28),Rz(yaw)@Rx(8),np.array(sz)/44.)
    if solid: S.solid(A(x,y,sz[2]*.5),(sz[0]*1.55,sz[1]*1.55,sz[2]*1.5),yaw)
def drift(x,y,L,W,h,yaw):
    """바람에 쌓인 눈 둔덕"""
    u=np.linspace(-1,1,25);v=np.linspace(-1,1,17);U,V=np.meshgrid(u,v,indexing='ij');q=np.clip(1-np.hypot(U,V)**2,0,1);Z=h*q**1.2*(1+.16*fbm(U*3+x,V*3+y,5))-3;F=Frame((x,y,0),yaw);grid(S.chunk('bank','drift'),np.stack([U*L,V*W+18*q,Z],-1)@F.R.T+F.o,np.stack([V*W/420,-U*L/420],-1))
def trees(n,f,near,solid=0,close=0):
    """f()가 돌려주는 자리에 소나무를 세운다. near보다 가까우면 자세한 것"""
    for _ in range(n):
        q=f()
        if q is None: continue
        x,y,d=q;k=int(r_.integers(3));R=R_();sc=r_.uniform(.8,1.3);g='n' if d<close else 'm' if d<near else 'z';p=(x,y,float(height(np.array(x),np.array(y)))-12);S.put(f'pine{k}t'+g,p,R,sc);S.put(f'pine{k}l'+g,p,R,sc);g!='z' and S.put(f'pine{k}s'+g,p,R,sc)
        if d<solid: S.solid(A(x,y,150),(34,34,300),0)
def reeds(n,f):
    for _ in range(n):
        q=f()
        if q is not None: S.put('reed',(q[0],q[1],float(height(np.array(q[0]),np.array(q[1])))+4),R_(),r_.uniform(.8,1.5))
def terrain(x,y,sf,key,uv=520.,dz=0.,flip=False):
    X,Y=np.meshgrid(x,y,indexing='ij');grid(S.chunk(sf,key),np.stack([X,Y,height(X,Y)+dz],-1),np.stack([Y/uv,-X/uv],-1),flip=flip)
if FIELD:
    NOON=PART=='noon'
    X0,X1,Y0,Y1=-1600.,7200.,-1300.,4300.
    def height(X,Y):
        d=np.maximum(np.maximum(X0-X,X-X1),np.maximum(Y0-Y,Y-Y1));d=np.maximum(d,0);h=4*fbm(X/210,Y/180,7);return h+ss(0,2200,d)*(120+90*fbm(X/1900,Y/1700,3))+ss(200,5200,Y-Y1)*900*(1+.4*fbm(X/2300,Y/1800,6))+ss(5000,16000,d)*2100*(1+.75*fbm(X/6500,Y/5200,8))
    y=np.arange(Y0-300,Y1+301,58.);x=np.arange(X0-300,X1+301,58.);terrain(x,y,'bank','near')
    # 둘레의 들과 산. 가까운 땅의 가장자리보다 조금 낮게 겹쳐 틈이 보이지 않게 한다
    for k,(a,b,c,d) in enumerate(((X0-24000,X0-240,Y0-20000,Y1+20000),(X1+240,X1+24000,Y0-20000,Y1+20000),(X0-300,X1+300,Y0-20000,Y0-240),(X0-300,X1+300,Y1+240,Y1+20000))):
        nx,ny=max(int((b-a)/520),18),max(int((d-c)/520),18);terrain(np.linspace(a,b,nx),np.linspace(c,d,ny),'field','far%d'%k,900.,-12)
    xr=np.arange(X0,X1+1,45.);v=np.linspace(-300,300,21);X,V=np.meshgrid(xr,v,indexing='ij');e=np.abs(V)/300;grid(S.chunk('trail','road'),np.stack([X,V+30*fbm(X/420,V/300,4),height(X,V)+3.4-9*np.clip(e+.30*fbm(X/130,V/90,6),0,1.4)**4+2*fbm(X/150,V/110,5)],-1),np.stack([V/520+.5,-X/520],-1))
    v=np.linspace(-470,470,25);X,V=np.meshgrid(xr,v,indexing='ij');e=np.abs(V)/470;grid(S.chunk('slush','road'),np.stack([X,V,height(X,V)+2.2-9*np.clip(e+.34*fbm(X/160,V/120,9),0,1.4)**4],-1),np.stack([V/520+.5,-X/520],-1))
    # 달아난 사람들과 말이 흩트려 놓은 자리
    for cx,cy,a in((900,1100,60),(2600,900,75),(3300,2700,82),(4600,1500,100),(5200,600,-60)):
        for sf,big,up in(('trail',1.,2.8),('slush',1.32,2.0)):
            u=np.linspace(-1,1,91);v=np.linspace(-1,1,27);U,V=np.meshgrid(u,v,indexing='ij');q=np.hypot(U**3,V);F=Frame((cx,cy,0),a);G=np.stack([U*620*big,V*(105+30*np.sin(U*4+a))*big+60*np.sin(U*3+a),0*U],-1)@F.R.T+F.o;n1=fbm(G[...,0]/105,G[...,1]/105,3);n2=fbm(G[...,0]/34,G[...,1]/34,5);G[...,2]=height(G[...,0],G[...,1])+up-13*np.clip(q+.62*n1+.22*n2-.30,0,1.3)**1.25-9*np.clip(q-.80,0,1);grid(S.chunk(sf,'path'),G,np.stack([V*.2*big+.5,-U*1.3*big],-1))
    # 들을 가로지르는 언 개울
    xs=np.arange(X0-300,X1+301,90.);cy=lambda x:1950+150*np.sin(x/900+.6)+60*np.sin(x/310);v=np.linspace(-1,1,9);X,V=np.meshgrid(xs,v,indexing='ij');Y=cy(X)+V*(88+22*np.sin(X/270));grid(S.chunk('ice','creek'),np.stack([X,Y,height(X,Y)+2.8-7*np.abs(V)**4],-1),np.stack([X/420,V*.4],-1),flip=True)
    reeds(260,lambda:(lambda x:(x,float(cy(x))+r_.choice((-1,1))*r_.uniform(95,175)))(r_.uniform(X0,X1)));reeds(330,lambda:(r_.uniform(X0-2500,X1+2500),r_.uniform(Y0-1500,Y1)))
    # 멈춰 선 수레들
    for (x,y0,yw,pt) in((620,215,-8,0),(1960,-330,166,9),(3380,240,-14,-8),(4900,-300,24,20),(-900,-260,10,0)): cart((x,y0,3),yw,pt)
    for x,y0,s in((560,390,'sack'),(690,420,'sack'),(1770,-190,'bundle'),(1850,-110,'bundle'),(2140,-220,'sack'),(3300,430,'bundle'),(3480,410,'sack'),(4760,-120,'bundle'),(5060,-150,'sack'),(1230,320,'bundle'),(2700,160,'bundle')):
        R=R_()@(Ry(90) if s=='sack' else np.eye(3));S.put(s,(x,y0,21 if s=='sack' else 2),R)
        if s=='sack': S.put('sackrope',(x,y0,21),R)
    chest(770,330,20);chest(2020,-150,-35,0);chest(3560,300,70,0);chest(4690,-190,10,0)
    for x,y0,k in((1880,-20,'jarM'),(3630,180,'jarM')): S.put(k,A(x,y0,18),R_()@Ry(96),1);S.put('lid',A(x+50,y0+30,2),R_(),.72)
    flag(S,(420,-250,-10),430,165,'bannerred','flag',0,8);flag(S,(2500,-270,-10),410,150,'bannerblue','flag',2,0);flag(S,(4350,-240,-10),440,170,'bannerred','flag',4,5)
    # 몸을 숨길 바위와 눈 둔덕
    for i,(x,y0,k,s,yw) in enumerate(((560,1330,0,(150,105,96),20),(760,1420,3,(92,80,64),70),(1750,1180,1,(140,100,88),-15),(3050,1420,2,(160,110,100),35),(3230,1520,4,(86,70,60),0),(4250,980,0,(130,96,86),80),(5450,1180,3,(150,110,96),-30),(2300,2480,1,(150,104,92),10),(3700,2850,4,(160,120,105),50),(2720,3380,2,(150,110,98),-40),(4900,2550,0,(140,100,90),25),(1200,2750,3,(150,120,104),60))): boulder(x,y0,k,s,yw);drift(x-60,y0+40,s[0]*2.0,s[1]*1.8,s[2]*.42,yw+14)
    for x,y0,L,W,h,yw in((1500,700,260,90,34,12),(2600,1500,320,110,40,-8),(4300,2100,300,100,38,18),(1900,3100,340,120,46,5),(3300,3500,300,110,42,-12),(5600,2300,320,120,44,22),(300,2300,300,110,40,-6)): drift(x,y0,L,W,h,yw)
    trunk((2060,2350,0),14,230,26,'log');S.solid(A(2060,2350,25),(230,60,60),14);trunk((3950,3380,0),-28,260,30,'log');S.solid(A(3950,3380,28),(260,66,62),-28)
    # 숲의 가장자리. 가운데(3000 안팎)만 사람이 드나들 만큼 비어 있다
    def edge():
        x=r_.uniform(X0-900,X1+900);y=Y1-420+abs(r_.normal())*r_.uniform(150,1500)
        if abs(x-3000)<330 and y<Y1+700: return None
        return x,y,y-(Y1-420)
    trees(230,edge,520,260);trees(260,lambda:(r_.uniform(X0-6000,X1+6000),Y1+r_.uniform(1200,5200),9e9),0);trees(60,lambda:(r_.uniform(X0-5000,X1+5000),Y0-r_.uniform(2200,6500),9e9),0);trees(12,lambda:(r_.uniform(X0,X1),r_.uniform(-1200,-700),0),900,900)
    for x0,x1 in((X0,2670),(3330,X1)): S.solid(A((x0+x1)/2,Y1+140,150),(x1-x0,60,300),0);S.solid(A(x1 if x0==X0 else x0,Y1+440,150),(60,640,300),0)
    for x in(X0,X1): S.solid(A(x,(Y0+Y1)/2,150),(60,Y1-Y0+400,300),0)
    S.solid(A((X0+X1)/2,Y0+420,150),(X1-X0,60,300),0)
    # 새벽에는 아직 화살이 날아오지 않았고, 낮에는 들판 곳곳에 박혀 있다
    n=130 if NOON else 0
    for _ in range(n): c=((700,150),(1900,-100),(3300,300),(4800,-150),(2500,1300),(4200,700))[int(r_.integers(6 if NOON else 2))];stick_arrow(c[0]+r_.normal()*330,c[1]+r_.normal()*260)
    if NOON:
        for x,y0,z0,p_,yw in((560,270,86,38,215),(640,262,84,44,190),(700,150,72,30,205),(3350,285,88,36,200),(3420,160,70,52,222)): stick_arrow(x,y0,z0,p_,yw)
        for x,y0,a,b in((1100,-60,78,30),(2380,420,84,200),(2900,-120,70,110),(4080,350,82,300),(3700,-60,86,20),(5200,220,75,150)): spear(A(x,y0,3),Rz(b)@Ry(a))
        for x,y0,a,t in((1330,60,20,6),(2450,250,80,0),(3130,520,10,172),(4420,180,50,8),(2820,980,0,4)): shield(A(x,y0,4 if t<90 else 8),Rz(a)@Rx(t))
        for x,y0,a,t in((1420,140,0,80),(2980,60,40,95),(4520,60,10,70),(3010,820,0,100)): S.put('helm',A(x,y0,11),Rz(a)@Rx(t))
        for x,y0,h in((2600,-4200,2600),(6400,-5200,3000)): wisp(A(x,y0,float(height(np.array(float(x)),np.array(float(y0))))),h,.40)
    S.solid(A(3000,Y1+720,150),(720,60,300),0)      # 숲길 안쪽도 멀리 가지 못하게 막는다
    # 자리
    S.mark('Player',(0,0,0),0) if not NOON else S.mark('Player',(560,1150,0),-80)
    for n,x,y0,yw in(('Cart_Cover',560,390,0),('Knife',1010,-120,40),('Edge',3000,4060,-90),('Guide',2960,3820,-95)): S.mark(n,(x,y0,0),yw)
    for i,(x,y0) in enumerate(((1750,950),(1960,1130),(2230,1010),(2480,1240),(1560,1220))): S.mark('Fog_%d'%i,(x,y0,0),200)
    for i,(a,b) in enumerate((((5200,760),(-2300,560)),((-2300,-150),(6800,-170)),((5600,1300),(-2300,1010)))): S.mark('Lane_%da'%i,(*a,0),0);S.mark('Lane_%db'%i,(*b,0),0)      # 새벽에 말이 달리는 길
    for i,(a,b) in enumerate((((8200,-20),(-2600,-60)),((-2600,1720),(8200,1720)),((8200,3000),(-2600,3130)))): S.mark('Sweep_%da'%i,(*a,0),0);S.mark('Sweep_%db'%i,(*b,0),0)      # 낮에 들판을 훑는 길
    for i,(x,y0,yw) in enumerate(((1180,330,60),(1290,410,85),(2560,640,80),(2690,700,110),(4180,470,95),(5600,1020,170))): S.mark('Tied_%d'%i,(x,y0,0),yw)
    for i,(x,y0) in enumerate(((1500,900),(1900,1450),(2350,2100),(2700,2900),(2960,3700),(3010,4500))): S.mark('Flee_%d'%i,(x,y0,0),0)      # 풀려난 사람이 숲으로 달아나는 길
    for i,(x,y0) in enumerate(((2400,-3300),(3900,-3700),(5300,-3000))): S.mark('Clash_%d'%i,(x,y0,float(height(np.array(float(x)),np.array(float(y0))))),0)      # 먼 곳에서 말 탄 군사들이 부딪치는 자리
    if not NOON:                                               # 눈 위에 떨어진 짧은 칼
        kn=A(1010,-120,1.8);RR=Rz(40)@Rx(84);m=Mesh();u=np.linspace(0,1,9);G=np.array([[A(4+a*19,b*1.35*(1-a**3*.95),s*.22*(1-abs(b))) for b in(-1,0,1)] for a in u for s in(1,)]);grid(m,G,np.zeros((9,3,2)));grid(m,G*[1,1,-1],np.zeros((9,3,2)),flip=True);S.proto('prop_knife_blade','blade',m);m=Mesh();tube(m,[(4,0,0),(3.4,0,0),(0,0,0),(-8,0,0),(-9.4,.3,0)],[1.5,1.7,1.25,1.4,1.1],9,20);S.proto('prop_knife_grip','leatherwrap',m);S.surface('leatherwrap','leather',(.30,.17,.10))
        for n in('prop_knife_blade','prop_knife_grip'): S.put(n,kn,RR,1.25)
        S.light(A(1010,-120,60),(.75,.86,1.),1.2,260,0,0,20)
else:
    yc=lambda x: 260*np.sin(np.asarray(x,float)/1300)+120*np.sin(np.asarray(x,float)/560+.8)-120*np.sin(.8);L=9600.
    def height(X,Y):
        d=Y-yc(np.clip(X,-800,L+900));return 5*fbm(X/190,Y/170,7)-ss(720,1900,-d)*520+ss(620,2300,d)*620*(1+.3*fbm(X/900,Y/800,4))+ss(300,1600,X-L-300)*520
    x=np.arange(-900,L+1000,52.);v=np.arange(-780,781,52.);X,V=np.meshgrid(x,v,indexing='ij');Y=V+yc(np.clip(X,-800,L+900));grid(S.chunk('bank','near'),np.stack([X,Y,height(X,Y)],-1),np.stack([Y/520,-X/520],-1))
    for s in(-1,1): v=s*np.r_[760,900,1100,1400,1800,2300,3000,4200];X,V=np.meshgrid(np.arange(-3000,L+3001,220.),v,indexing='ij');Y=V+yc(np.clip(X,-800,L+900));grid(S.chunk('field','side%d'%s),np.stack([X,Y,height(X,Y)-8*(np.abs(V)<800)],-1),np.stack([Y/900,-X/900],-1),flip=s<0)
    for e,sg in((-900,-1),(L+960,1)): X,V=np.meshgrid(np.sort(e+sg*np.r_[-60,300,900,2000]),np.linspace(-800,800,15),indexing='ij');Y=V+yc(np.clip(X,-800,L+900));grid(S.chunk('field','end%d'%sg),np.stack([X,Y,height(X,Y)-6],-1),np.stack([Y/900,-X/900],-1))
    LOST=(3650.,float(yc(3650))+430);ROCK=(L+120.,float(yc(L))+60)
    def wood():
        x=r_.uniform(-700,L+500);s=r_.choice((-1,1));d=215+abs(r_.normal())*330;y=float(yc(x))+s*d
        if np.hypot(x-LOST[0],y-LOST[1])<150 or np.hypot(x-ROCK[0],y-ROCK[1])<620 or (s<0 and 1900<x<3900 and d<700): return None      # 군사들이 횃불을 들고 지나는 자리는 비워 둔다
        return x,y,d
    trees(190,wood,900,560,290);trees(330,lambda:(lambda x,s:(x,float(yc(np.clip(x,-800,L+900)))+s*r_.uniform(750,2600),9e9))(r_.uniform(-2500,L+2500),r_.choice((-1,1))),0)
    reeds(200,lambda:(lambda x:(x,float(yc(x))+r_.choice((-1,1))*r_.uniform(120,600)))(r_.uniform(-700,L+300)))
    for i in range(26): x=r_.uniform(0,L-300);s=r_.choice((-1,1));y=float(yc(x))+s*r_.uniform(230,560);drift(x,y,r_.uniform(140,280),r_.uniform(60,110),r_.uniform(24,46),r_.uniform(-30,30))
    for i,(x,d) in enumerate(((700,-290),(1650,300),(2450,310),(4700,-300),(6100,320),(7300,-280),(8300,300))): boulder(x,float(yc(x))+d,i,(r_.uniform(90,150),r_.uniform(70,110),r_.uniform(60,100)),r_.random()*360)
    # 길에서 벗어나 아주 멀리 가지 못하게 막는다
    for x in np.arange(-800,L+600,400.):
        a=np.degrees(np.arctan2(float(yc(x+400)-yc(x)),400.))
        for s in(-1,1): S.solid(A(x+200,float(yc(x+200))+s*690,150),(440,60,300),a)
    S.solid(A(-640,0,150),(60,2600,300),0);S.solid(A(L+620,float(yc(L)),150),(60,2600,300),0)
    # 노인이 기대앉은 쓰러진 나무
    trunk((LOST[0]+46,LOST[1]+26,0),62,250,30,'log');S.solid(A(LOST[0]+46,LOST[1]+26,28),(240,58,60),62)
    # 바람을 막아 주는 바위. 앞으로 기운 큰 바위 아래에 여럿이 들어앉을 수 있다
    rx,ry=ROCK;m=S.chunk('stone','rockface')
    def big(c,r,seed,tilt=0,yaw=0):
        u=np.linspace(0,2*np.pi,169);w=np.linspace(0,np.pi,97);U,W=np.meshgrid(u,w,indexing='ij');d=np.stack([np.cos(U)*np.sin(W),np.sin(U)*np.sin(W),np.cos(W)],-1);q=np.random.default_rng(seed);k=np.ones(U.shape)
        for _ in range(19): n=q.normal(size=3)*[1,1,.8];n/=np.linalg.norm(n);k=np.minimum(k,q.uniform(.68,.95)/np.maximum(d@n,1e-3))
        f=lambda z,s2: fbm((d[...,0]*r[0]+d[...,2]*r[2]*.6)/z+seed,(d[...,1]*r[1]-d[...,2]*r[2]*.8)/z,seed+s2)      # 갈라지고 떨어져 나간 면
        k=np.minimum(k,1.05)*(1+.075*f(150,0)-.085*np.abs(f(95,1))**.7+.030*f(38,2)-.028*np.clip(1-9*np.abs(f(120,3)),0,1)+.010*f(13,4));m2=(r[0]+r[1])/2;grid(m,(d*k[...,None]*A(*r))@(Rz(yaw)@Ry(tilt)).T+A(*c),np.stack([U*m2/170,W*r[2]*1.2/170],-1),closed_u=True,flip=True)
    big((rx+390,ry+10,200),(250,520,340),3,-10);big((rx+60,ry+400,90),(260,170,190),5,-8,30);big((rx+70,ry-390,80),(230,160,170),7,-6,-24);big((rx+130,ry+20,378),(390,440,112),9,-9)
    S.solid(A(rx+360,ry,200),(330,900,400),0);S.solid(A(rx+80,ry+410,100),(330,230,260),30);S.solid(A(rx+80,ry-400,100),(300,220,260),-24)
    for i,(a,b,yw) in enumerate(((20,-215,160),(35,-120,175),(28,150,195),(40,240,205),(-70,-250,120),(-90,250,-130),(-40,60,180))): S.mark('Rock_%d'%i,(rx+a,ry+b,0),yw)
    for i in range(int(L/400)+1): x=i*400.;S.mark('Road_%d'%i,(x,float(yc(x)),0),0)
    S.mark('Player',(0,float(yc(0)),0),0);S.mark('Lost',(LOST[0],LOST[1],0),-118);S.mark('Rock',(rx-60,ry,0),0)
    S.mark('Torch_a',(4300,float(yc(4300))-640,0),0);S.mark('Torch_b',(1500,float(yc(1500))-560,0),0);S.mark('Scout_a',(rx-1500,ry-460,0),0);S.mark('Scout_b',(rx-330,ry-90,0),0)
S.solid(A(3500,1500,-51) if FIELD else A(L/2,0,-51),(16000,12000,100))
