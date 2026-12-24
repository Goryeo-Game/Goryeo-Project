# 불이 꺼진 뒤: burn.py 위에 덧씌워, 타던 집을 무너진 집으로 바꾼다. (FIRE=1 AFTER=1일 때만 쓴다)
for k in('fence','stone','giwa'): S.surf[k]['snow']=.58
for k in('mudwall','wood','woodpale','thatch','straw','onggi'): S.surf[k]['snow']=.42
S.surf['fence']['tint']=(.84,.96,1.16);S.surf['stone']['tint']=(.74,.73,.72);S.surf['giwa']['tint']=(.86,.86,.88);S.surf['mudwall']['tint']=(.66,.74,.86);S.surf['thatch']['tint']=(.62,.58,.54);S.surf['onggi']['tint']=(.62,.60,.60)
S.surf['ground']['tex']='groundash';S.surf['ground']['tint']=(4.3,4.55,4.9);S.surf['ground']['snow']=.0;S.surf['snow']['tint']=(.80,.80,.82)
S.surface('coal','char',(1.05,1.02,1.),snow=.30);S.surface('coalthatch','groundash',(.52,.50,.49),snow=.25,bump=1.5);S.surface('cinder','char',(.8,.78,.76),snow=.2);S.surface('char','char',(1.15,1.12,1.1),snow=.36);S.surface('soot','mudwall',(.62,.71,.84),snow=.36);S.surface('ash','groundash',(6.4,6.7,7.2),snow=.30,bump=1.3);S.surface('gatewood','wood',(1.25,1.16,1.06),snow=.22);DROP.update({'log','litter','bundle','sack','sackrope','fringe_'})
GATEKEYS={'l0g'};BURNTKEYS={'cart','tree','yard','jige','walkers','props'}
S.chunk=lambda sf,k: _chunk('gatewood' if k in GATEKEYS and sf=='wood' else 'char' if k in BURNTKEYS and sf in('wood','woodpale') else MAP.get(sf,sf),k)
def fire(*a,**k): pass
def wisp(p,h,w=.5): S.sprites.append(('smoke',np.asarray(p,float),h*.9*w,h,rng.random()));S.sg.append(GROUP[0])      # 잿더미에서 아직 오르는 가는 연기
def heap(F,X,Y,H0,key,sf='ash',seed=0,n=30,z0=0.,tiles=0,litter=True):
    """재와 부스러기가 쌓인 더미"""
    u=np.linspace(-1,1,n);v=np.linspace(-1,1,max(9,int(n*Y/X)+5));U,V=np.meshgrid(u,v,indexing='ij');e=np.clip(1-np.maximum(abs(U),abs(V))**2.4,0,1);z=lambda x,y:H0*np.clip(1-np.maximum(abs(x),abs(y))**2.4,0,1)*(.62+.34*fbm(x*2.3,y*2.1*Y/X+3,seed)+.13*fbm(x*9,y*8*Y/X,seed+1));Z=z(U,V)
    P=np.stack([U*X,V*Y,z0+Z-1.5],-1);grid(_chunk(sf,key),P@F.R.T+F.o,np.stack([U*X/210,V*Y/210],-1))
    top=lambda x,y: z0+float(z(np.array(x/X),np.array(y/Y)))
    for _ in range(tiles):
        x,y=rng.uniform(-.96,.96)*X,rng.uniform(-.96,.96)*Y;_put(rng.choice(['tileA','tileA','tileB']),F.p(x,y,top(x,y)+rng.uniform(1,7)),F.R@R3()@Rx(rng.normal()*40)@Ry(rng.normal()*25),1)
    if litter:
        for _ in range(int(X*Y/420)): x,y=rng.uniform(-.97,.97)*X,rng.uniform(-.97,.97)*Y;k=rng.uniform(.03,.15);_put(f'cinder{rng.integers(5)}',F.p(x,y,top(x,y)+k*14),R3(),(k*rng.uniform(.8,2.2),k,k*.7))
    return top
def stub(F,p,q,h0,h1,T,key,sf='soot',seed=0):
    """타다 남아 들쭉날쭉한 벽. p에서 q까지, 높이는 h0와 h1 사이"""
    p,q=A(*p),A(*q);d=q-p;L=np.linalg.norm(d);d/=L;n=np.cross(A(0,0,1),d);nx=max(int(L/7),6);x=np.linspace(0,1,nx+1);r_=np.random.default_rng(seed+9);c=x*L/46+.35*fbm(x*L/60,3,seed);i_=np.floor(c).astype(int)-int(np.floor(c.min()));lv=np.clip(r_.beta(1.1,1.5,i_.max()+2),0,1);f_=c-np.floor(c);k_=np.clip((f_-.80)/.20,0,1);h=h0+(h1-h0)*(lv[i_]*(1-k_)+lv[i_+1]*k_);h=np.clip(h*(1+.06*fbm(x*L/16,1,seed+1))+3*fbm(x*L/9,2,seed+2),h0*.5,h1*1.05);m=_chunk(sf,key)
    v=np.linspace(0,1,7);Q=lambda s: np.array([[F.p(*(p+d*(a*L)+n*s*(T-2.2*b*b)+A(0,0,b*c))) for b in v] for a,c in zip(x,h)]);UV=np.array([[(a*L/190,-b*c/190) for b in v] for a,c in zip(x,h)])
    for s in(-1,1): grid(m,Q(s),UV,flip=(s>0))
    w=np.linspace(-1,1,5);grid(m,np.array([[F.p(*(p+d*(a*L)+n*b*(T-2.2)+A(0,0,c+1.6*(1-b*b)+rng.normal()*.7))) for b in w] for a,c in zip(x,h)]),np.array([[(a*L/190,b*T/190) for b in w] for a in x]))
def post(F,x,y,z,h,r=12.,key='ruin',lean_=3.):
    """끝이 뾰족하게 탄 기둥"""
    t=np.radians(rng.normal()*lean_);a=rng.random()*6.28;tp=A(np.cos(a)*np.sin(t)*h,np.sin(a)*np.sin(t)*h,h);P=[F.p(*(A(x,y,z)+tp*k)) for k in(0,.35,.7,1-13/max(h,30),1-6/max(h,30),1-2/max(h,30),1.)];w=rng.uniform(.75,1.1,7);tube(_chunk('char',key),P,[r,r*.96,r*.90,r*.84*w[3],r*.66*w[4],r*.44*w[5],r*.16],9,90)
def pot(c,r=26):
    """부뚜막과 가마솥. 집이 타도 솥은 남는다."""
    c=A(*c);box(_chunk('soot','hearth'),c+A(0,0,17),(78,66,34),Rz(rng.normal()*4),4,150);lathe(_chunk('iron','hearth'),[(.01,20),(r*.7,24),(r*.96,33),(r,40),(r*1.16,41),(r*1.16,43),(r*.97,44),(r*.92,40),(r*.80,31),(.01,27)],26,40,c=c)
def house(o,yaw,L,D,H,roof,key,bays=3,lit=(),door=None,seed=0,porch=False):
    return _ruin(o,yaw,L,D,H,roof,key,bays,seed+sum(map(ord,key)))
def _ruin(o,yaw,L,D,H,roof,key,bays,seed):
    F=Frame(o,yaw);z0=34;q=np.random.default_rng(seed);box(_chunk('fence',key),F.p(0,0,z0/2-6),(L+74,2*D+74,z0+12),F.R,4,170)
    for x in np.arange(-L/2-28,L/2+30,37): _put(f'rock{rng.integers(5)}',F.p(x,-D-39,14+rng.normal()*3),R3(),(rng.uniform(.34,.46),.24,rng.uniform(.26,.36)))
    xs=np.linspace(-L/2,L/2,bays+1);HH={}
    for i,x in enumerate(xs):
        for y in(-D,D):
            _put(f'rock{rng.integers(5)}',F.p(x,y,z0+3),R3(),(.42,.42,.2))
            if q.random()<.86: h=H*(q.uniform(.86,1.) if q.random()<.30 else q.uniform(.14,.62));HH[i,y]=h;post(F,x,y,z0+3,h,12,key)
    for (i,y),h in HH.items():                                    # 아직 걸려 있는 도리 하나둘
        g=HH.get((i+1,y))
        if g and h>H*.8 and g>H*.8: beam(_chunk('char',key),F.p(xs[i]-14,y,z0+min(h,g)-6),F.p(xs[i+1]+14,y,z0+min(h,g)-9),15,20,1.5)
        elif h>H*.8 and i<bays and q.random()<.8: beam(_chunk('coal',key),F.p(xs[i],y,z0+h-10),F.p(xs[i+1]*.96+xs[i]*.04,y*.8,z0+24),14,18,1.6)      # 한쪽 끝이 내려앉은 도리
    stub(F,(-L/2,D,z0),(L/2,D,z0),34,H*.80,5,key,seed=seed)
    for s in(-1,1): stub(F,(s*L/2,-D,z0),(s*L/2,D,z0),24,H*.66,5,key,seed=seed+3+s)
    for b in range(bays):
        if q.random()<.62: stub(F,(xs[b]+9,-D,z0),(xs[b+1]-9,-D,z0),14,H*.36,5,key,seed=seed+20+b)
    tl=int(L*D/(520 if roof=='tile' else 1e9));top=heap(F,L/2+8,D+10,58 if roof=='tile' else 46,key,seed=seed,n=int(L/19),z0=z0,tiles=tl)
    for _ in range(int(L/46)):                                    # 재 위로 드러난 서까래와 들보
        x,y=q.uniform(-.45,.45)*L,q.uniform(-.8,.8)*D;a=q.uniform(0,np.pi);l=q.uniform(70,210)*.5;t=q.uniform(.0,.42);d=A(np.cos(a)*np.cos(t),np.sin(a)*np.cos(t)*.6,np.sin(t))*l;c=A(x,y,top(x,y)+q.uniform(0,16)+l*np.sin(t)*.7);tube(_chunk('char' if q.random()<.6 else 'coal',key),[F.p(*(c-d)),F.p(*c),F.p(*(c+d*.8)),F.p(*(c+d))],[7,6.6,5.2,1.6],8,70)
    if roof=='tile':
        for _ in range(int(L/7)): x=rng.uniform(-.55,.55)*L;s=rng.choice([-1,1]);_put(rng.choice(['tileA','tileB']),F.p(x,s*(D+rng.uniform(20,105)),3+rng.random()*4 if abs(s)*(D+40)>D+37 else z0+4),F.R@R3()@Rx(rng.normal()*22),1)
    if key in('h1','h3'): pot(F.p(L*.36,D*.30,z0+top(L*.36,D*.30)*.0+8))
    c=F.p(-L/2+30,D+46,0);n=13;lathe(_chunk('fence',key),[(30,0),(27,60),(25,120),(23.5,H*.86),(17,H*.86),(16,H*.6),(.01,H*.6)],16,150,c=c,wob=.05)    # 굴뚝은 무너지지 않고 남는다
    S.solid(F.p(0,0,(z0+H)/2+40),(L+66,2*D+66,z0+H+80),yaw)
    if q.random()<.75: wisp(F.p(q.uniform(-.3,.3)*L,q.uniform(-.3,.3)*D,z0+36),q.uniform(330,560),q.uniform(.30,.46))
    return F
_fence=fence
def rubble(p,q,h,key,seed=0):
    """무너져 낮게 깔린 담. 넘어 다닐 수 있다."""
    p,q=A(*p),A(*q);d=q-p;L=np.linalg.norm(d);F=Frame((p+q)/2,np.degrees(np.arctan2(d[1],d[0])));heap(F,L/2+20,46,h,key,'ash',seed,int(L/14),litter=False)
    for _ in range(int(L/7)): x=rng.uniform(-.5,.5)*L;y=rng.normal()*21;_put(f'rock{rng.integers(5)}',F.p(x,y,h*.45*np.exp(-(y/30)**2)+rng.uniform(0,6)),R3(),(rng.uniform(.16,.40),rng.uniform(.16,.30),rng.uniform(.12,.28)))
def fence(p,q,H=195,cap='tile',key='f',seed=0,solid=True):
    if key=='l0': fence(p,(430,-250,0),H,cap,'l0x',seed);rubble((430,-250,0),(948,-250,0),24,key,seed+1);return
    if key=='l1': rubble((1212,-250,0),(1672,-250,0),27,key,seed+1);_fence((1672,-250,0),q,H,cap,key,seed,solid);return
    if cap=='tile': return _fence(p,q,H,cap,key,seed,solid)
    p,q=A(*p),A(*q);d=q-p;L=np.linalg.norm(d);F=Frame(p,np.degrees(np.arctan2(d[1],d[0])));stub(F,(0,0,0),(L,0,0),H*.62,H*.98,24,key,'fence',seed)        # 이엉이 타 버린 돌담
    for x in np.arange(14,L-8,34):
        for s in(-1,1): _put(f'rock{rng.integers(5)}',F.p(x+rng.normal()*5,s*31,7+rng.normal()*3),R3(),(rng.uniform(.3,.44),rng.uniform(.18,.26),rng.uniform(.22,.34)))
    if solid: S.solid(F.p(L/2,0,150),(L,64,300),F.yaw)
def ruin_granary(o,yaw,L,D,H,key):
    """땅에서 띄워 지은 창고라 바닥까지 무너져 재만 남았다."""
    F=Frame(o,yaw);q=np.random.default_rng(77)
    for x in np.linspace(-L/2+20,L/2-20,5):
        for y in(-D+16,0,D-16): _put(f'rock{rng.integers(5)}',F.p(x,y,5),R3(),(.62,.62,.34));post(F,x,y,10,q.uniform(28,92),15,key,6)
    for x in(-L/2,-L/6,L/6,L/2):
        for y in(-D,D): post(F,x,y,0,q.uniform(.30,1.)*(H+70) if q.random()<.62 else q.uniform(40,90),11,key,5)
    stub(F,(-L/2,D,0),(L/2,D,0),14,96,4,key,'char',5)
    top=heap(F,L/2+26,D+30,74,key,'ash',9,40,tiles=360)
    for _ in range(30): x,y=q.uniform(-.47,.47)*L,q.uniform(-.9,.9)*D;a=q.uniform(0,np.pi);l=q.uniform(60,190)*.5;t=q.uniform(0,.5);d=A(np.cos(a)*np.cos(t),np.sin(a)*np.cos(t)*.7,np.sin(t))*l;c=A(x,y,top(x,y)+q.uniform(0,18)+l*np.sin(t)*.6);beam(_chunk('char' if q.random()<.6 else 'coal',key),F.p(*(c-d)),F.p(*(c+d)),q.uniform(8,17),q.uniform(6,15),1.4)
    for x,y in((-150,40),(-120,86),(130,30),(160,75),(40,-40),(-40,95)): R=F.R@Rz(rng.normal()*30)@Ry(90)@Rx(rng.normal()*8);MAP['straw']='char';_put('sackash',F.p(x,y,top(x,y)+8),R,(rng.uniform(.75,1.),1.,1.))    # 타 버린 곡식 자루
    MAP.clear();S.solid(F.p(0,10,120),(L+20,2*D+20,240),yaw);wisp(F.p(-90,20,50),520,.42);wisp(F.p(150,-30,44),400,.36);return F

S.proto('sackash','char',S.meshes['sack'][1])
