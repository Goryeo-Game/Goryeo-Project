"""에피소드 1-2 끌려가는 길. 낮은 눈 덮인 들판과 길, 밤은 숲가의 야영지다. 지형과 마을은 지어낸 것이다.
MARCH=day FIRE=1 AFTER=1 python3 export.py  →  MarchDay.scene
MARCH=night python3 export.py               →  MarchNight.scene"""
from build import *
import palace as P,re
MARCH=os.environ['MARCH'];DAY=MARCH=='day';put_=S.put;r_=np.random.default_rng(1011);ss=P.ss
for k,sf in(('field',.97),('trail',.36),('bank',.86)): S.surface(k,'ground',(.66,.69,.75) if DAY else (.60,.64,.70),snow=sf)
S.surface('ice','snow',(.23,.27,.31),rough=.28,snow=.0,bump=.8);S.surface('padded','hemp',(1.05,1.,.90),snow=.15);S.surface('bark','thatch',(.20,.155,.125),snow=.20);S.surface('needle','thatch',(.20,.25,.19),snow=.40);S.surface('shard','onggi',(1,1,1),snow=.12)
ROAD=(-1800,21500) if DAY else (-3000,3000)
def yc(x): return 150*np.sin(np.asarray(x,float)/2300)+70*np.sin(np.asarray(x,float)/870+1.3) if DAY else np.asarray(x,float)*0-900.      # 길의 가운데
CAMP=30.
def height(X,Y):
    d=np.abs(Y-yc(X));up=ss(330,1500,d);h=up*(70+95*fbm(X/1900,Y/1700,3))+up*26*fbm(X/420,Y/420,5)+ss(5000,16000,d)*1900*(1+.75*fbm(X/6500,Y/5200,8))
    if DAY: s=np.exp(-((X-8300-Y*.12)/210)**2);h=h*(1-.0*s)-s*(34*ss(200,420,d)+0)
    else: k=ss(520,1150,np.hypot(X-40,Y));h=h*k+CAMP*(1-k)                      # 앉은 자리 둘레는 밟혀 평평하다
    return h
BW=900 if DAY else 2700
def field():
    x=np.arange(ROAD[0],ROAD[1]+1,34. if DAY else 60.);y=np.r_[np.arange(-BW,-330,57.),np.arange(-330,331,20.),np.arange(387,BW+1,57.)] if DAY else np.arange(-BW,BW+1,60.);X,V=np.meshgrid(x,y,indexing='ij');Y=V+yc(X);d=np.abs(V);edge=ss(120,300,d+60*fbm(X/210,Y/180,7));Z=height(X,Y)-9+edge*(15+5*fbm(X/90,Y/90,9));grid(S.chunk('bank','near'),np.stack([X,Y,Z],-1),np.stack([Y/520,-X/520],-1))
    xr=np.arange(ROAD[0],ROAD[1]+1,45.);v=np.linspace(-330,330,23);X,V=np.meshgrid(xr,v,indexing='ij');Y=V+yc(X);grid(S.chunk('trail','road'),np.stack([X,Y,2.4*fbm(X/150,Y/110,5)-1.2],-1),np.stack([V/520+.5,-X/520],-1))
    for s in(-1,1):
        x=np.arange(ROAD[0]-14000,ROAD[1]+14001,500.);v=s*np.r_[(880,1050,1300,1650,2100,2650) if DAY else (2660,),3500,4600,6000,7800,10000,13000,17000,22000];X,V=np.meshgrid(x,v,indexing='ij');Y=V+yc(np.clip(X,*ROAD));grid(S.chunk('field','far%d'%s),np.stack([X,Y,height(X,Y)-14*(np.abs(V)<BW)],-1),np.stack([Y/900,-X/900],-1),flip=s<0)
    for e,sg in((ROAD[0],-1),(ROAD[1],1)):
        x=e+sg*np.r_[-60,200,700,1600,3200,6000,10000,14000];v=np.linspace(-BW,BW,13);X,V=np.meshgrid(np.sort(x),v,indexing='ij');Y=V+yc(np.clip(X,*ROAD));grid(S.chunk('field','end%d'%sg),np.stack([X,Y,height(X,Y)-14*(np.abs(X-e)<90)+ss(2000,14000,np.abs(X-e))*1500*(1+.6*fbm(X/6000,Y/900,8))],-1),np.stack([Y/900,-X/900],-1))
    S.solid(A((ROAD[0]+ROAD[1])/2,0,-51),(ROAD[1]-ROAD[0]+4000,9000,100))
field();H=lambda x,y: float(height(np.array(float(x)),np.array(float(y))))-4
# 소나무 세 가지
def pine(k,h,far=''):
    q=np.random.default_rng(200+k);tr,lf=Mesh(),Mesh();b=A(q.normal()*30,q.normal()*30,0);pts=[b*(t/8)**1.6+A(q.normal()*7*(t>0),q.normal()*7*(t>0),h*t/8) for t in range(9)];tube(tr,pts,np.linspace(17,4,9),9,90)
    for t in np.linspace(.42,1.,9):
        i=t*8;c=np.array([np.interp(i,range(9),[p[j] for p in pts]) for j in range(3)]);n=5 if t<.9 else 3
        for a in np.arange(n)*2*np.pi/n+q.random()*6:
            L=(1.12-t)*h*q.uniform(.30,.46)+26;e=c+A(np.cos(a)*L,np.sin(a)*L,-L*.12+q.normal()*8);tube(tr,[c,(c+e)/2+A(0,0,L*.07),e],[5.2*(1.25-t),3.2*(1.25-t),1.4],5,60);w=L*.52
            for f in((.8,) if far else (.58,1.)):                          # 잎은 짧은 바늘 다발. 가운데의 뭉치가 눈을 받는다
                p=c+(e-c)*f+A(q.normal()*w*.25,q.normal()*w*.25,7+q.normal()*4);rr=w*q.uniform(.58,.80)*(1.25 if far else 1);lf.merge(P.lump(p-A(0,0,3),(rr*.36,rr*.36,rr*.13),int(q.integers(9999)),6));m=64 if far else 190;az=q.random(m)*6.28;el=q.uniform(-.35,1.05,m);d=np.stack([np.cos(az)*np.cos(el),np.sin(az)*np.cos(el),np.sin(el)],-1);o=p+d*[rr*.62,rr*.62,rr*.2]*q.uniform(.5,1.,(m,1));l=q.uniform(15,33,m)[:,None]*(1.3 if far else 1);wd=2.9 if far else 1.35;sd=np.cross(d,q.normal(size=(m,3)));sd/=np.linalg.norm(sd,axis=1,keepdims=True);V3=np.stack([o-sd*wd,o+sd*wd,o+d*l],1).reshape(-1,3);N3=np.repeat(d*.6+[0,0,.55],3,0);N3/=np.linalg.norm(N3,axis=1,keepdims=True);F3=np.arange(m*3).reshape(-1,3);U3=np.tile([[0,0],[.05,0],[.02,.3]],(m,1));lf.add(V3,N3,U3,F3)
    S.proto(f'pine{k}t'+far,'bark',tr);S.proto(f'pine{k}l'+far,'needle',lf)
for k,h in enumerate((620,760,540)): pine(k,h);pine(k,h,'f')      # f는 멀리 서는 것
def pines(n,x0,x1,d0,d1,sides=(-1,1),solid=False):
    for _ in range(n):
        x=r_.uniform(x0,x1);y=float(yc(x))+r_.choice(sides)*r_.uniform(d0,d1)**1.;k=int(r_.integers(3));R=Rz(r_.random()*360);sc=r_.uniform(.75,1.25);p=(x,y,H(x,y)-12);g='f' if not DAY or abs(y-float(yc(x)))>1050 else '';S.put(f'pine{k}t'+g,p,R,sc);S.put(f'pine{k}l'+g,p,R,sc)
def grass(n,x0,x1,d0,d1):
    for _ in range(n): x=r_.uniform(x0,x1);y=float(yc(x))+r_.choice((-1,1))*r_.uniform(d0,d1);S.put('reed',(x,y,H(x,y)+4),Rz(r_.random()*360),r_.uniform(.7,1.3))
m=Mesh();q=np.random.default_rng(8)                          # 눈 위로 솟은 마른 풀
for _ in range(26): a=q.random()*6.28;L=q.uniform(24,62);b=A(q.normal()*11,q.normal()*11,-6);tube(m,[b,b+A(np.cos(a)*L*.12,np.sin(a)*L*.12,L*.6),b+A(np.cos(a)*L*.42,np.sin(a)*L*.42,L)],[.55,.45,.12],3,30)
S.proto('reed','straw',m)
def trunk(c,yaw,L=150,r=25,key='trunk'):
    """걸터앉을 만한 쓰러진 나무"""
    R=Rz(yaw)@Ry(90);c=A(*c);z=np.linspace(-L/2,L/2,13);k=np.random.default_rng(int(abs(c[0])+abs(c[1])));m=Mesh();lathe(m,[(.01,-L/2-1)]+[(r*(1+.05*np.sin(i*1.9)+.03*k.normal()),a) for i,a in enumerate(z)]+[(.01,L/2+1)],16,80,c=c+A(0,0,r-3),R=R,wob=.05);S.chunk('bark',key).merge(m)
    for s in(-1,1): lathe(S.chunk('woodpale',key),[(.01,0),(r*.86,0),(r*.9,-1)],16,40,c=c+Rz(yaw)@A(s*(L/2+1.6),0,0)+A(0,0,r-3),R=Rz(yaw)@Ry(90*s))
if DAY:
    exec(re.search(r"def cart\(.*?return P,RR\n",open('layout.py').read(),re.S)[0].replace('P=lambda','Q=lambda').replace('P(','Q(').replace('return P','return Q'))
    grass(700,-1500,21000,340,1500);pines(26,-1500,3000,1500,5200);pines(40,4500,9000,1700,5200);pines(130,10800,13400,460,2600);pines(170,13200,16600,430,2600);pines(60,16600,21500,900,4200)
    # 첫째 날: 버려진 수레와 불탄 마을
    x=1950;cart((x,float(yc(x))-430,6),24,-9)
    for s,dx,dy in(('sack',40,130),('bundle',150,70),('bundle',210,140)): R=Rz(r_.random()*360)@(Ry(90) if s=='sack' else np.eye(3));S.put(s,(x+dx,float(yc(x))-430+dy,20 if s=='sack' else 3),R)
    for i,(x,dy,yw,L,D,h) in enumerate(((3150,-820,186,560,170,205),(3900,-1250,176,640,180,210),(3500,900,8,600,170,205),(4350,760,-6,520,165,205),(4950,-760,172,560,170,205),(4700,1450,4,600,180,205))): house((x,float(yc(x))+dy,H(x,yc(x)+dy)),yw,L,D,h,'thatch','v%d'%i,3,seed=60+i)
    for x0,x1,dy in((2820,3500,-470),(4060,4640,470)): fence((x0,float(yc(x0))+dy,2),(x1,float(yc(x1))+dy*1.02,2),165,'thatch','vf%d'%x0,x0,solid=False)
    for x,dy,h in((3100,-850,1000),(3950,-1240,1300),(4400,800,900),(5000,-800,1100)): wisp(A(x,float(yc(x))+dy,120),h,.45)
    for x,dy,h in((15000,-9000,5200),(19500,-7600,4200),(4000,9000,4600)): wisp(A(x,dy,H(x,dy)),h,.30)
    # 둘째 날: 언 개울과 무너진 다리, 깨진 독, 짚신 한 짝
    x=np.linspace(-1,1,9);v=np.arange(-2600,2601,130.);U,V=np.meshgrid(x,v,indexing='ij');X=8300+U*215+V*.12;grid(S.chunk('ice','creek'),np.stack([X,V+float(yc(8300)),0*X-1.5+ss(420,260,np.abs(V))*3.2-6*ss(260,420,np.abs(V))],-1),np.stack([X/420,V/420],-1),flip=True)
    w=S.chunk('wood','bridge');b=lambda dx,dy,z: A(8300+dx,float(yc(8300))-470+dy,z)
    for dx in(-190,-70,60,185):
        for dy in(-55,55): e=r_.uniform(35,96);beam(w,b(dx,dy,-30),b(dx+r_.normal()*9,dy+r_.normal()*9,e),15,15,3)
    for i in range(9): dx=-200+i*24;beam(w,b(dx,-80,86+r_.normal()*3),b(dx+r_.normal()*8,80,84-i*1.5+r_.normal()*4),21,7,1.2)
    for i in range(5): beam(w,b(20+i*38,-70+r_.normal()*40,4+r_.random()*8),b(95+i*34,60+r_.normal()*40,9+r_.random()*26),20,7,1.2)
    for dy in(-50,50): beam(w,b(-205,dy,78),b(30,dy+4,66),13,15,2)
    px,py=9760,float(yc(9760))+330                            # 막동의 독. 바닥에 엄지 자국이 있다
    for i in range(3): S.put('jarL' if i else 'jarM',(px+130+i*66,py+70+(i%2)*46,2),Rz(i*80)@Rx(0 if i<2 else 88),1);S.put('lid',(px+120+i*70,py+10,2),Rx(180 if i==1 else 8))
    m=S.chunk('shard','jar');c=A(px,py,3.)
    lathe(m,[(.01,2.2),(15,2.0),(18.5,.6),(19.4,1.8),(20.5,6),(23,13)],40,40,c=c,R=Rx(-10)@Ry(-8))                    # 뒤집히지 않고 남은 바닥
    q=np.random.default_rng(3)
    for _ in range(34):
        a=q.random()*6.28;d=q.uniform(20,95);r=q.uniform(5,17);u=np.linspace(-1,1,7);U,V=np.meshgrid(u,u,indexing='ij');k=np.clip(1.15-np.hypot(U,V)*q.uniform(.7,1.)-.22*fbm(U*2,V*2,int(q.integers(99))),0,1)>0
        z=34-np.sqrt(np.maximum(34**2-(U*r)**2,1));G=np.stack([U*r,V*r*q.uniform(.6,1),-z],-1)@(Rz(q.random()*360)@Rx(q.normal()*18)).T+c+A(np.cos(a)*d,np.sin(a)*d,1.5);grid(m,G,np.stack([U*.2,V*.2],-1));grid(m,G-A(0,0,1.2),np.stack([U*.2,V*.2],-1),flip=True)
    t=S.chunk('dark','jar');lathe(t,[(.01,.9),(1.7,.9),(2.5,.55)],14,20,c=c+A(4,-3,2.0),R=Rx(-10)@Ry(-8)@Rz(30))
    x=7560;S.put('shoe',(x,float(yc(x))+150,3),Rz(40),1.05)
    # 셋째 날: 가지에 걸린 솜옷 조각, 갈림길의 돌무더기
    x=15000;y=float(yc(x))+430;put_('pine1t',(x,y+40,-8),Rz(20),.9);put_('pine1l',(x,y+40,-8),Rz(20),.9);tube(S.chunk('bark','rag'),[A(x,y+30,215),A(x-20,y-60,198),A(x-28,y-130,176)],[4.5,3,1.4],6,60)
    m=S.chunk('padded','rag');u=np.linspace(0,1,15);v=np.linspace(-1,1,13);U,V=np.meshgrid(u,v,indexing='ij');ed=1+.18*np.sin(U*13)+.1*np.sin(U*29);G=np.stack([x-26+V*27*ed*(1-.25*U),y-92+7*np.sin(V*3+U*4)*U+4*np.cos(V*7)*.5,190-U*74*(1+.12*np.sin(V*9))],-1);grid(m,G,np.stack([V*.7,U*1.3],-1));grid(m,G+A(0,3,0),np.stack([V*.7,U*1.3],-1),flip=True)
    x=17350;y=float(yc(x))-490;q=np.random.default_rng(12)
    for i in range(150): z=q.random()**1.5*118;a=q.random()*6.28;rr=(1-z/135)*82*q.random()**.4;k=q.uniform(.42,.95)*(1-.3*z/118);S.put(f'rock{q.integers(5)}',(x+np.cos(a)*rr,y+np.sin(a)*rr,z+3),Rz(q.random()*360)@Rx(q.normal()*30),k)
    m=S.chunk('trail','fork');u=np.linspace(0,1,40);v=np.linspace(-1,1,9);U,V=np.meshgrid(u,v,indexing='ij');X=17000+U*2600;Y=yc(17000)-150-U*2100-90*np.sin(U*5)+V*120;grid(m,np.stack([X,Y+0*X,height(X,Y)+9-10*np.abs(V)**3],-1),np.stack([V*.23+.5,-U*5],-1),flip=False)
    for i,x in enumerate(np.arange(0,20001,400.)): S.mark('Road_%d'%i,(x,float(yc(x)),0),0)
    for n,x,dy,z in(('Hint_Village',3500,-600,60),('Hint_Shoe',7560,150,8),('Hint_Jar',9760,330,8),('Hint_Cloth',15000,340,150),('Hint_Fork',17350,-490,70)): S.mark(n,(x,float(yc(x))+dy,z),0)
    S.mark('Player',(0,float(yc(0))+58,0),0)
else:
    grass(260,-1500,2500,60,1500);pines(150,-2600,2800,1300,3600,(1,))
    for _ in range(46):                                        # 앉은 자리 둘레의 숲
        a=r_.random()*2*np.pi;d=r_.uniform(760,1650)
        if np.cos(a)>.72 and d<2600: continue
        x,y=np.cos(a)*d,np.sin(a)*d;k=int(r_.integers(3));R=Rz(r_.random()*360);sc=r_.uniform(.8,1.3);S.put(f'pine{k}t',(x,y,H(x,y)-12),R,sc);S.put(f'pine{k}l',(x,y,H(x,y)-12),R,sc)
    # 밟혀 다져진 야영지와 걸터앉을 나무. 자리마다 사람이 바라보는 쪽(yaw)을 함께 적는다
    u=np.linspace(0,2*np.pi,49);v=np.linspace(0,1,12);U,V=np.meshgrid(u,v,indexing='ij');rr=V*(430+40*np.sin(U*3)+25*np.sin(U*7));X,Y=np.cos(U)*rr+60,np.sin(U)*rr;grid(S.chunk('trail','camp'),np.stack([X,Y,height(X,Y)*0+H(0,0)+12-13*V**4],-1),np.stack([X/520,Y/520],-1),closed_u=True)
    z0=H(0,0)+11;SEAT=((205,-130,150),(250,85,196),(70,235,-108),(120,-262,112),(-150,170,-50),(-125,-190,52))
    for i,(x,y,yw) in enumerate(SEAT): d=Rz(yw)@A(-6,0,0);trunk((x+d[0],y+d[1],z0-3),yw+90,140 if i<4 else 170,25 if i!=2 else 17);S.mark('Seat_%d'%i,(x,y,z0),yw)
    trunk((-14,0,z0-3),90,150,24);S.mark('Player',(0,0,z0),0);S.solid(A(40,0,z0-50),(1400,1400,100))      # 앉은 자리는 길보다 높다
    # 군사들의 화톳불. 가까운 하나와 멀리 여럿
    def camp(c,k,cd,near):
        c=A(*c);
        for a in range(6): b=np.radians(a*60+14);beam(S.chunk('dark','camp'),c+A(np.cos(b)*34,np.sin(b)*34,4),c+A(-np.cos(b)*5,-np.sin(b)*5,28),9,9,2)
        for a in range(3): S.put('flameL',c+A(np.cos(a*2.1)*11,np.sin(a*2.1)*11,14),R3(),k*r_.uniform(.8,1.15))
        S.light(c+A(0,0,75),(1,.44,.15),cd,near,.32,1 if near>2000 else 0,14)
    z=lambda x,y:H(x,y)
    camp((1180,-420,z(1180,-420)),1.25,60,2600);camp((2250,330,z(2250,330)),1.2,45,1500)
    t=Mesh();lathe(t,[(205,0),(196,60),(150,150),(40,238),(16,250),(.01,252)],18,150,wob=.03);S.surface('felt','hemp',(.44,.40,.35),snow=.42);S.proto('yurt','felt',t)
    for x,y,k in((1500,-900,1.),(1980,-650,1.05),(1900,60,.95),(2600,-200,1.1),(2550,760,1.),(3150,-700,1.1),(3300,420,1.05),(2900,1250,1.),(3900,-100,1.1),(4100,900,1.1)): S.put('yurt',(x,y,z(x,y)-6),Rz(r_.random()*360),k)
    for x,y in((2900,250),(3350,-250),(3600,900),(4300,300),(4700,-600),(5200,700),(5800,-100)): S.put('flameL',(x,y,z(x,y)+6),R3(),1.6)
    for x,y in((2900,250),(3600,900),(4300,300)): S.light(A(x,y,z(x,y)+130),(1,.44,.15),70,1500,.2,0,20)
    for i,(x,y,yw) in enumerate(((760,-250,176),(1060,-560,30),(1290,-290,200),(690,390,205))): S.mark('Guard_%d'%i,(x,y,z(x,y)+6),yw)
    S.light(A(40,20,240),(.55,.70,1.),1.6,900,0,0,60)          # 눈에 되비친 달빛
