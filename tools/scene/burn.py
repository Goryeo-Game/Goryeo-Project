# 불타는 골목: build.py의 부품 위에 불, 숯, 무너진 자리를 더한다. (FIRE=1일 때만 쓴다)
# 묶음 번호: 게임에서 들보를 치우거나 불을 끌 때 함께 사라지는 불길, 빛, 막힌 자리를 묶는다. 0은 늘 있는 것
GROUP=[0];S.lg={};S.cg={};S.sg=[];S.zones=[];_light,_solid=S.light,S.solid
def light5(*a,**k): _light(*a,**k);S.lg[len(S.lights)-1]=GROUP[0]
def solid5(*a,**k): _solid(*a,**k);S.cg[len(S.col)-1]=GROUP[0]
S.light=light5;S.solid=solid5
S.sprites=[];_chunk,_put=S.chunk,S.put;MAP={};HOLES=[];DROP=set()
for k in('mudwall','fence','stone','wood','woodpale','giwa','thatch','straw','onggi'): S.surf[k]['snow']*=.30;S.surf[k]['tint']=tuple(np.asarray(S.surf[k]['tint'])*(.62 if k in('mudwall','fence') else .7)*A(.78,.97,1.22))
S.surf['ground']['tex']='groundash';S.surf['snow']['tint']=(.23,.215,.205);S.surf['paper']['tint']=(.62,.55,.45)
S.surface('coal','coal',(1,1,1),emit=3.2);S.surface('coalthatch','coal',(1.,.9,.85),emit=2.2,bump=1.3);S.surface('cinder','coal',(1,.9,.8),emit=1.6);S.surface('char','char',(1.1,1.05,1.02));S.surface('soot','mudwall',(.26,.22,.19));S.surface('blaze','hanji',(1,.34,.05),emit=7.)
S.chunk=lambda sf,k: _chunk(MAP.get(sf,sf),k)
def put(n,p,R=np.eye(3),sc=1.):
    if n in DROP or n=='sheet': return                     # 주울 수 없는 종이는 두지 않는다. 찾아야 할 글과 헷갈린다
    if n.startswith('tile'):
        for q,r in HOLES:
            d=np.hypot(p[0]-q[0],p[1]-q[1])*(1+.16*np.sin(np.arctan2(p[1]-q[1],p[0]-q[0])*5+q[0]))
            if d<r: return
            if d<r+45: p=p-A(0,0,rng.uniform(0,16));R=R@Rx(rng.normal()*13)@Rz(rng.normal()*9)
    _put(n,p,R,sc)
S.put=put
for k in range(5): S.proto(f'cinder{k}','cinder' if k<1 else 'char',rock(k+20,10))
def fire(p,h,cd=0,smoke=0,w=1.,shadow=0,rad=None):
    """불길 하나. 뿌리는 p에 있고 높이는 h(cm)"""
    p=np.asarray(p,float);S.sprites.append(('fire',p-A(0,0,h*.06),h*160/224*w,h,rng.random()));S.sg.append(GROUP[0])
    if cd: S.light(p+A(0,0,h*.33),(1,.40,.11),cd,rad or 900+h*3.2,.32,shadow,min(h*.09,40))
    if smoke: S.sprites.append(('smoke',p+A(0,0,h*.52),smoke*.9,smoke,rng.random()));S.sg.append(GROUP[0])
def smoke(p,h,w=1.): S.sprites.append(('smoke',np.asarray(p,float),h*.9*w,h,rng.random()));S.sg.append(GROUP[0])
def cinders(c,r,n,s=(.04,.14)):
    for _ in range(n): a=rng.random()*6.28;q=rng.random()**.7*r;k=rng.uniform(*s);_put(f'cinder{rng.integers(5)}',A(c[0]+np.cos(a)*q,c[1]+np.sin(a)*q,c[2]+k*18),R3(),(k*rng.uniform(.8,1.9),k,k*.7))
def loosebeam(name,a,b,t,glow):
    """게임에서 따로 밀어낼 수 있는 들보. 이름은 prop_으로 시작한다."""
    a,b=np.asarray(a,float),np.asarray(b,float);d=b-a;l=np.linalg.norm(d);x=d/l;y=np.cross([0,0,1.],x);y/=np.linalg.norm(y);m=Mesh();beam(m,A(-l/2,0,0),A(l/2,0,0),t,t*rng.uniform(.85,1.15),1.6,90);S.proto(name,'coal' if glow else 'char',m);_put(name,(a+b)/2,np.stack([x,y,np.cross(x,y)],1))
def charbeam(a,b,t=15,glow=.35):
    """탄 들보. 끝이나 가운데 한 토막에서 숯불이 비친다."""
    a,b=np.asarray(a,float),np.asarray(b,float);d=b-a;beam(_chunk('coal' if glow else 'char','wreck'),a,b,t,t*rng.uniform(.85,1.15),1.6,90)
def wreck(i,x,y,yaw,n=5,L=300,fires=2):
    """무너져 길을 막은 들보 더미"""
    F=Frame((x,y,0),yaw);GROUP[0]=i
    for k in range(n):
        a=rng.normal()*16;l=L*rng.uniform(.62,1.05);z=10+k*13;up=rng.uniform(0,62) if k>1 else 0;R=Rz(a);m=A(rng.normal()*26,rng.normal()*16,0);loosebeam(f'prop_wreck{i}_{k}',F.p(*(R@A(-l/2,0,0)+m+A(0,0,z))),F.p(*(R@A(l/2,0,0)+m+A(0,0,z+up))),rng.uniform(12,20),.3 if k%2==0 else 0)
    for _ in range(26): _put(rng.choice(['tileA','tileB']),F.p(rng.normal()*L*.33,rng.normal()*52,5+rng.random()*9),R3()@Rx(rng.normal()*50),1)
    for _ in range(9): _put(f'rock{rng.integers(5)}',F.p(rng.normal()*L*.3,rng.normal()*40,6),R3(),rng.uniform(.16,.34))
    cinders((x,y,0),L*.45,60)
    for k in range(fires): q=F.p((k-(fires-1)/2)*L*.36+rng.normal()*12,rng.normal()*14,8);fire(q,rng.uniform(95,165),42 if k==0 else 0,170 if k==0 else 0)
    S.solid(A(x,0,90),(120,560,180),0);GROUP[0]=0
def burnt_roof(F,L,D,ze,zr,key,eave=50,seed=0):
    """지붕이 타 내려앉아 서까래만 남은 모습"""
    X=L/2+30;Y=D+eave;w=_chunk('char',key);g=_chunk('coal',key);sag=lambda x:-58*np.exp(-((x-L*.08)/(L*.17))**2)
    rx=np.linspace(-X,X,13);tube(w,[F.p(x,0,zr+sag(x)) for x in rx],12,9,90)
    for x in np.arange(-X+16,X-10,36):
        for s in(-1,1):
            if rng.random()<.30: continue
            t=1 if rng.random()<.62 else rng.uniform(.35,.8);a=A(x+rng.normal()*4,0,zr+sag(x)-4);b=A(x+rng.normal()*12,s*Y,ze+sag(x)*.12-6);e=a+(b-a)*t if rng.random()<.5 else a*(1-t)+b*t
            p,q=(a,e) if abs(e[1])>abs(a[1])+30 else (b,e);tube(w if rng.random()<.72 else g,[F.p(*p),F.p(*((p+q)/2+A(0,0,rng.normal()*4))),F.p(*q)],[6.4,5.8,4.2],7,70)
    for s in(-1,1):
        for t in(.33,.7):
            for x0 in np.arange(-X+30,X-120,130):
                if rng.random()<.62: tube(w,[F.p(x,s*Y*t,ze+(zr-ze)*(1-t)+sag(x)*(1-t)+6) for x in np.linspace(x0,x0+130,5)],3.6,6,60)
    for k in range(10):                                   # 덜 탄 이엉 뭉치
        x0=rng.uniform(-X*.85,X*.85);s=rng.choice([-1,1]);t0=rng.uniform(.25,.85);u=np.linspace(-1,1,13);v=np.linspace(-1,1,9);U,V=np.meshgrid(u,v,indexing='ij');q=1-np.clip(np.hypot(U,V)*(1+.25*np.sin(np.arctan2(V,U)*4+k)),0,1);xx=x0+U*rng.uniform(50,95);tt=np.clip(t0+V*.24,0,1.05)
        P=np.stack([xx,s*Y*tt,ze+(zr-ze)*(1-tt)+sag(xx)*(1-tt)+2+22*q**.5+5*fbm(U*3,V*3,k+seed)*q],-1);grid(_chunk('coalthatch',key),P@F.R.T+F.o,np.stack([U*.6,V*.4],-1),flip=(s>0))
    for _ in range(7): x=rng.uniform(-X*.8,X*.8);charbeam(F.p(x,rng.uniform(-D,D)*.7,40),F.p(x+rng.normal()*90,rng.uniform(-D,D)*.7,ze-rng.uniform(0,60)),11,.4)
_house,_tiled,_thatch=house,tiled_roof,thatch_roof
BURN={}
def house(o,yaw,L,D,H,roof,key,bays=3,lit=(),door=None,seed=0,porch=False):
    """BURN에 적힌 집은 태운다. 'fall'은 지붕이 내려앉은 집, 'roof'는 지붕이 타는 집."""
    global tiled_roof,thatch_roof
    st=BURN.get(key)
    if not st: return _house(o,yaw,L,D,H,roof,key,bays,(),door,seed,porch)
    how,scale=st;F=Frame(o,yaw);ze=34+H+20;zr=ze+(D*.95+30 if roof=='tile' else D*.88+22)
    MAP.update({'mudwall':'soot','wood':'char','woodpale':'char','window':'blaze','thatch':'coalthatch','straw':'char'});DROP.update({'fringe'})
    if how=='fall': tiled_roof=lambda F,L,D,a,b,k,**q: burnt_roof(F,L,D,a,b,k,seed=seed);thatch_roof=tiled_roof
    elif roof=='tile':
        for _ in range(3): q=F.p(rng.uniform(-.36,.36)*L,rng.uniform(-.8,.3)*D,0);HOLES.append((q,rng.uniform(80,135)));fire(q+A(0,0,(ze+zr)/2-30),rng.uniform(300,440)*scale,0)
    n0=len(S.lights);r=_house(o,yaw,L,D,H,roof,key,bays,tuple(b for b in range(bays) if b!=door),door,seed,porch);del S.lights[n0:];tiled_roof,thatch_roof=_tiled,_thatch
    MAP.clear();DROP.clear();n=max(2,int(L/210))
    for k in range(n):
        x=(-.5+(k+.5)/n)*L*.92+rng.normal()*18;h=rng.uniform(330,500)*scale;y=rng.uniform(-.55,.15)*D;z=(zr-46 if how=='roof' else ze-36)
        fire(F.p(x,y,z),h,260*scale if k==n//2 else 0,(1150*scale if k%2==0 else 0),1.05,shadow=int(k==n//2),rad=2700)
    if how=='fall':
        for b in range(bays):
            if rng.random()<.8: x=(-.5+(b+.5)/bays)*L;fire(F.p(x,-D-10,40 if b==door else 34+H*.42),rng.uniform(190,270),60 if b==bays//2 else 0,0,.8)
    return r
def torch(p,out=A(0,-1,0)): pass
lantern0=lantern;put0=_put
def lantern(p,cd=7,rad=950,shadow=1): pass
