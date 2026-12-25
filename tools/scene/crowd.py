"""피란 행렬에서 걷는 사람들. 가까이 볼 수 없으므로 증언자들의 몸을 가볍게 줄이고, 짐과 등불과 말을 더한다.
python3 crowd.py 를 부르면 People/Walk_*.scene 을 만든다. 미리보기와 시작 영상은 build(이름)으로 모양만 가져다 쓴다."""
import pickle,numpy as np,sys
from scipy.spatial import cKDTree
from scipy.ndimage import gaussian_filter
from skimage.measure import marching_cubes
import fast_simplification as fs
from geo import Mesh,grid,lathe,tube,beam,box,A,Rx,Ry,Rz,basis,fbm
KEEP={'skin':3400,'robe':3600,'cloak':1500,'armor':3000,'cord':700,'leather':900,'hat':700,'brass':400,'rope':900,'bandage':400}
def smooth_normals(V,F):
    n=np.zeros_like(V);g=np.cross(V[F[:,2]]-V[F[:,0]],V[F[:,1]]-V[F[:,0]]);[np.add.at(n,F[:,k],g) for k in range(3)];return n/np.maximum(np.linalg.norm(n,axis=1,keepdims=True),1e-9)
def blob(P,cell,sig,lvl,target):
    """머리카락 가닥들을 한 덩어리로"""
    lo=P.min(0)-cell*5;I=((P-lo)/cell).astype(int);G=np.zeros(I.max(0)+7,'f4');np.add.at(G,tuple(I.T),1);G=gaussian_filter(np.minimum(G,14)/14,sig);v,f,_,_=marching_cubes(G,lvl);v=v*cell+lo;
    v,f=fs.simplify(v.astype('f4'),f.astype('i4'),target_count=min(target,len(f)-1));return v.astype(float),f
def outer(V,N,f):
    """두께가 있는 옷감은 안쪽 겹을 버린다. 두 겹을 함께 줄이면 서로 뚫고 나와 구멍이 난다."""
    h=len(f)//2;c=V[f].mean(1);n=N[f].mean(1);K=cKDTree(c[h:]);d,i=K.query(c[:h:7]);p=(np.einsum('ij,ij->i',n[:h:7],n[h:][i])<-.6)&(d<1.6)
    if p.mean()<.6: return f
    a=np.linalg.norm(np.cross(V[f[:,1]]-V[f[:,0]],V[f[:,2]]-V[f[:,0]]),axis=1);o=c-A(np.median(c[:,0]),0,0);w=np.einsum('ij,ij->i',o[:,:2],n[:,:2])*a;return f[:h] if w[:h].sum()>w[h:].sum() else f[h:]
_C={}
def body(k):
    """(이름, V, N, UV, F, M) 목록"""
    if k in _C: return _C[k]
    P=pickle.load(open(f'npc_{k}.pkl','rb'));Q=pickle.load(open(f'motion_{k}.pkl','rb'));o=[]
    for (n,V,N,U,f),M in zip(P,Q['M']):
        if n in('teeth','eye','plume') or (n.startswith('hair') and len(f)<30000): continue
        if n.startswith(('robe','cloak')): f=outer(V,N,f)
        T=cKDTree(V[np.unique(f)]);used=np.unique(f)
        if n.startswith('hair'):                            # 눈썹과 잔수염까지 뭉치면 얼굴이 가려지므로 얼굴 앞쪽은 뺀다
            q=V-Q['pivot'];face=(q[:,0]>1.5)&(q[:,2]<17.5)&(q[:,2]>(1. if k in('elder','makdong') else -30))
            if (~face).sum()<20000: continue                 # 투구 아래에는 머리카락이 보이지 않는다
            v,F=blob(V[~face],1.1,1.1,.10,2200)
        else:
            q,inv=np.unique(np.round(V,3),axis=0,return_inverse=True);g=inv.ravel()[f];g=g[(g[:,0]!=g[:,1])&(g[:,1]!=g[:,2])&(g[:,0]!=g[:,2])];t=next(c for p,c in KEEP.items() if n.startswith(p));v,F=(q,g) if len(g)<=t else fs.simplify(q.astype('f4'),g.astype('i4'),target_count=t);v=v.astype(float)
        _,i=T.query(v);i=used[i];nn=N[i] if not n.startswith('hair') else v-V.mean(0);nn=nn/np.maximum(np.linalg.norm(nn,axis=1,keepdims=True),1e-9)
        g=np.cross(v[F[:,2]]-v[F[:,0]],v[F[:,1]]-v[F[:,0]]);b=np.einsum('ij,ij->i',g,nn[F].mean(1))<0;F=F.copy();F[b]=F[b][:,[0,2,1]]
        m=M[i].copy();m[:,:6]=0;o.append((n,v,nn,U[i],F,m))
    _C[k]=(o,Q['pivot']);return _C[k]
def strands(k,o,part):
    """바로 앞에서 걷는 사람은 덩어리 머리 대신 진짜 머리카락의 일부를 쓴다"""
    from scipy.sparse import coo_matrix;from scipy.sparse.csgraph import connected_components
    P=pickle.load(open(f'npc_{k}.pkl','rb'));Q=pickle.load(open(f'motion_{k}.pkl','rb'));r=[]
    for q in o:
        if q[0]!='hair': r.append(q)
    for (n,V,N,U,f),M in zip(P,Q['M']):
        if n!='hair' or len(f)<30000: continue
        e=np.concatenate([f[:,:2],f[:,1:]]);c,l=connected_components(coo_matrix((np.ones(len(e)),(e[:,0],e[:,1])),(len(V),)*2),directed=False);keep=np.random.default_rng(4).random(c)<part;g=f[keep[l[f[:,0]]]];u=np.unique(g);m=np.full(len(V),-1);m[u]=np.arange(len(u));W=M[u].copy();W[:,:6]=0;r.append((n,V[u],N[u],U[u],m[g],W));print('머리카락',c,len(g))
    return r
def still(m): v,n,u,f=m.arrays();return v,n,u,f,np.zeros((len(v),7))
def hands(o):
    V=np.concatenate([p[1] for p in o if p[0].endswith('hands')]);r={}
    for s in(1,-1): q=V[(V[:,1]*s>6)&(V[:,2]<125)];r[s]=q[q[:,2]<q[:,2].min()+13].mean(0) if len(q) else A(10,s*20,90)
    return r
SURF={}                                                     # 이 파일에서만 쓰는 면: 이름 → 질감, 빛깔, 거칠기, 빛
def surf(n,tex,c,r=1.,e=0.): SURF[n]=(tex,c,r,e);return n
surf('w_wood','wood',(1.5,1.35,1.15));surf('w_dark','wood',(.55,.48,.42));surf('w_sack','hemp',(.72,.62,.46));surf('w_cloth1','hemp',(.42,.20,.16));surf('w_cloth2','hemp',(.24,.28,.36));surf('w_cloth3','hemp',(.60,.52,.40));surf('w_straw','thatch',(1.25,1.15,.95));surf('w_iron','steel',(.42,.43,.46));surf('w_paper','hanji',(1.,.60,.26),1.,7.);surf('w_flame','hanji',(1.,.36,.07),1.,26.)
surf('w_horse','leather',(.52,.26,.13));surf('w_horse2','leather',(.24,.14,.09));surf('w_horse3','leather',(.62,.56,.50));surf('w_mane','hair',(.05,.04,.035));surf('w_saddle','hemp',(.46,.06,.05));surf('w_silkdark','silk',(.14,.09,.16),1.3);surf('w_silkgreen','silk',(.10,.17,.12),1.3);surf('w_silkpurple','silk',(.20,.07,.13),1.3);surf('w_lacquer','wood',(.16,.05,.04),.6);surf('w_gold','steel',(1.3,.92,.42),.9);surf('w_curtain','silk',(.40,.05,.06),1.4)
def lump(c,r,seed,n=22,sq=(1,1,1)):
    m=Mesh();u=np.linspace(0,2*np.pi,n+1);w=np.linspace(0,np.pi,n//2+3);U,W=np.meshgrid(u,w,indexing='ij');d=np.stack([np.cos(U)*np.sin(W),np.sin(U)*np.sin(W),np.cos(W)],-1);k=1+.10*fbm(np.cos(U)*np.sin(W)*2+5,np.sin(U)*np.sin(W)*2+W,seed);grid(m,A(*c)+d*k[...,None]*A(*r)*A(*sq),np.stack([U*1.2,W*1.2],-1),closed_u=True,flip=True);return m
def bundle(c,r,seed,sf):
    m=lump(c,(r,r*1.1,r*.72),seed);c=A(*c);t=c+A(0,0,r*.66)
    for a in(20,130,250): tube(m,[t,t+Rz(a)@A(r*.3,0,r*.22),t+Rz(a)@A(r*.62,0,-r*.05)],[r*.10,r*.13,r*.05],7,30)
    return sf,m
def torch(h,L=74,tilt=(.16,0)):
    d=A(tilt[0],tilt[1],1);d/=np.linalg.norm(d);h=A(*h);w,f=Mesh(),Mesh();beam(w,h-d*22,h+d*L,3.6,3.6,.6);lathe(w,[(.01,0),(5.6,1),(6.4,8),(5.2,15),(.01,16)],10,30,c=h+d*(L-5),R=basis(d));t=h+d*(L+9)
    lathe(f,[(.01,-4),(6.4,0),(7.6,7),(6.0,17),(3.4,28),(1.2,37),(.01,42)],11,40,c=t,wob=.18);return [('w_wood',w),('w_flame',f)],t+A(0,0,14)
def lantern(h,drop=30):
    h=A(*h);w,p=Mesh(),Mesh();beam(w,h+A(-14,0,3),h+A(26,0,6),2.6,2.6,.5);tip=h+A(24,0,5);tube(w,[tip,tip-A(0,0,drop-12)],.5,5,20);c=tip-A(0,0,drop);lathe(p,[(4.5,-12),(9.2,-8),(10.2,0),(9.2,8),(4.5,12)],14,40,c=c)
    for z in(-12.5,12.5): lathe(w,[(.01,-1),(5.6,-1),(5.6,1),(.01,1)],12,30,c=c+A(0,0,z))
    return [('w_dark',w),('w_paper',p)],c
def spear(h,L=235):
    h=A(*h);w,i=Mesh(),Mesh();o=A(h[0]+3,h[1],0);beam(w,o+A(0,0,8),o+A(0,0,L),3.2,3.2,.6);lathe(i,[(2.2,-12),(2.4,0),(3.6,4),(3.0,14),(.01,36)],6,30,c=o+A(0,0,L));c=Mesh();lathe(c,[(2.6,8),(5,2),(6.4,-12),(4,-20),(.01,-20)],9,30,c=o+A(0,0,L-8));return [('w_dark',w),('w_iron',i),('w_saddle',c)]
def jige(seed):
    w=Mesh()
    for s in(-1,1): beam(w,A(-17,s*20,34),A(-20,s*11,150),5,6,1);beam(w,A(-18,s*17,72),A(-58,s*15,88),4.4,4.4,.8)
    for z,b in((52,17),(92,14),(128,12)): beam(w,A(-18,-b,z),A(-18,b,z),4,4,.8)
    o=[('w_wood',w),bundle((-42,0,104),25,seed,'w_sack'),bundle((-38,3,140),21,seed+1,'w_cloth2')];r=Mesh();[tube(r,[A(-20,y,128),A(-44,y*1.6,166),A(-70,y,116),A(-56,y,84)],1.1,6,20) for y in(-9,9)];return o+[('w_straw',r)]
def basket(c,seed):
    m=Mesh();lathe(m,[(.01,0),(18,0),(24,20),(25,24),(23,24),(17,4),(.01,4)],18,40,c=c);return [('w_straw',m),bundle((c[0],c[1],c[2]+24),19,seed,'w_cloth3')]
def stick(h,L=0):
    m=Mesh();h=A(*h);tube(m,[A(h[0]+10,h[1]+2,1),h+A(1,0,0),h+A(-1,0,14)],[1.5,1.7,1.9],7,40);return [('w_wood',m)]
# ---------- 말
def horse(col='w_horse',walk=0.):
    """매끄럽게 이은 타원과 원통으로 만든 말. 어깨 높이 132cm쯤의 작은 말이다."""
    S=[]
    def cap(a,b,ra,rb=None): S.append((A(*a),A(*b),ra,ra if rb is None else rb))
    cap((-42,0,104),(34,0,102),27,26);cap((-50,0,110),(-34,0,108),26,28);cap((34,0,108),(44,0,112),24,20);cap((30,0,122),(46,0,120),14,14)           # 몸통, 엉덩이, 가슴
    cap((42,0,118),(74,0,158),18.5,11.5);cap((60,0,134),(80,0,166),12,8.5);cap((80,0,163),(98,0,144),9.6,7.0);cap((98,0,144),(110,0,131),6.6,5.2);cap((83,0,157),(94,0,147),8.4,6.5)
    for s in(-1,1):
        cap((77,s*5.4,171),(75,s*7.6,186),3.4,.9)
        cap((40,s*13,100),(42,s*13,74),10,6.4);cap((42,s*13,74),(43,s*13,48),5.6,4.3);cap((43,s*13,48),(42,s*13,16),3.5,3.2);cap((42,s*13,16),(47,s*13,7),3.8,5.0)
        cap((-48,s*13,104),(-44,s*14,76),15,8);cap((-44,s*14,78),(-57,s*13.5,54),7.6,4.8);cap((-57,s*13.5,54),(-54,s*13.5,18),4.0,3.4);cap((-54,s*13.5,18),(-49,s*13.5,7),3.8,5.0)
    h=2.6;x,y,z=np.arange(-88,122,h),np.arange(-36,36.1,h),np.arange(-2,192,h);G=np.stack(np.meshgrid(x,y,z,indexing='ij'),-1);D=np.full(G.shape[:3],50.);k=5.5
    for a,b,ra,rb in S:
        ba=b-a;t=np.clip(((G-a)@ba)/max(ba@ba,1e-9),0,1);d=np.linalg.norm(G-a-t[...,None]*ba,axis=-1)-(ra+(rb-ra)*t);q=np.clip(.5+.5*(D-d)/k,0,1);D=D*(1-q)+d*q-k*q*(1-q)
    v,f,_,_=marching_cubes(D,0.);v=v*h+A(x[0],y[0],z[0]);v,f=fs.simplify(v.astype('f4'),f.astype('i4'),target_count=5200);v=v.astype(float);n=smooth_normals(v,f);
    if ((v-v.mean(0))*n).sum(1).mean()<0: n=-n
    m=Mesh();m.add(v,n,np.stack([v[:,0]/60,v[:,2]/60],1),f);mn=Mesh();r=np.random.default_rng(4)
    for i in range(120): t=i/119;p=A(44,0,131)*(1-t)+A(82,0,172)*t+A(-7*np.sin(np.pi*t)-3,0,4.5*np.sin(np.pi*t));e=p+A(-7,r.choice([-1,1])*r.uniform(5,10),-r.uniform(13,23));tube(mn,[p,(p+e)/2+A(-3,0,4),e],[2.6,2.4,.5],5,20)
    [tube(mn,[A(80,r.normal()*3,176),A(90,r.normal()*4,170),A(94,r.normal()*4.5,158)],[2.4,2.2,.5],5,20) for _ in range(9)]
    for i in range(16): a=A(-73,r.normal()*2.5,116);tube(mn,[a,a+A(-9,r.normal()*2,-8),a+A(-13,r.normal()*5,-38),a+A(-9,r.normal()*7,-72)],[3.4,3.6,2.8,.5],5,20)
    [mn.merge(lump((87,s*7.6,161.5),(2.3,1.2,1.9),2,10)) for s in(-1,1)]
    hf=Mesh();[lathe(hf,[(6.0,0),(5.0,7),(.01,8)],10,20,c=(xx,s*yy,0)) for xx,yy in((47,13),(-49,13.5)) for s in(-1,1)]
    sd,lt=Mesh(),Mesh();u=np.linspace(-1,1,15);w=np.linspace(-1,1,17);U,W=np.meshgrid(u,w,indexing='ij');a=W*1.75;P=np.stack([U*25-2,np.sin(a)*29.5,103+np.cos(a)*30.5],-1);grid(sd,P,np.stack([U*.4,W*.8],-1));o=lump((-4,0,136),(21,14,5),3);sd.merge(o)
    for s in(-1,1): tube(lt,[A(100,s*6.2,142),A(82,s*9.6,160),A(60,s*9,140),A(26,s*4,140)],.9,5,20);tube(lt,[A(8,s*28,112),A(9,s*32,84)],1.,5,20);lathe(lt,[(5,-2),(6,0),(5,2)],10,20,c=(9,s*32,80),R=Rx(90))
    tube(lt,[A(99+np.cos(q)*0,np.cos(q)*6.8,142+np.sin(q)*7.4) for q in np.linspace(0,6.283,17)],.9,5,20);tube(lt,[A(56,np.cos(q)*15,132+np.sin(q)*17) for q in np.linspace(0,6.283,21)],1.3,5,20)
    return [(col,m),('w_mane',mn),('w_mane',hf),('w_saddle',sd),('leather_black',lt)]
def ride(k,ren,robe,cut=88,seat=137):
    """몸의 윗부분만 말 위에 올리고, 옷자락과 다리는 새로 만든다."""
    o,pv=body(k);z=seat-cut+2;r=[]
    for n,V,N,U,f,M in o:
        s=V[:,2][f].min(1)>cut-(6 if n.startswith('robe') else 0)
        if n.startswith('leather') or not s.any(): continue
        ids=np.unique(f[s]);mp=np.full(len(V),-1);mp[ids]=np.arange(len(ids));r.append((ren.get(n,n),V[ids]+A(-3,0,z),N[ids],U[ids],mp[f[s]],M[ids]*0))
    m=Mesh();u=np.linspace(-1.62,1.62,25);v=np.linspace(0,1,13);UU,VV=np.meshgrid(u,v,indexing='ij');R=15+VV*17;P=np.stack([-3+(UU*0)+np.cos(UU*0)*0+(VV*18)*np.cos(UU*1.0)-2,np.sin(UU)*R,seat+14-VV*(20+38*np.abs(np.sin(UU))**1.4)],-1);grid(m,P,np.stack([UU,VV],-1));P2=P.copy();P2[...,0]=-3-(VV*20)*np.cos(UU)-2;grid(m,P2,np.stack([UU,VV],-1),flip=True);b=Mesh()
    for s in(-1,1): tube(m,[A(-4,s*8,seat+5),A(6,s*20,seat+1),A(14,s*29,seat-10),A(16,s*32,seat-22),A(13,s*33,seat-34),A(10,s*33,seat-46)],[10,10,9,7.6,6.4,5.4],14,30);tube(b,[A(11.4,s*33,seat-40),A(10,s*33,seat-47),A(8.5,s*33,seat-56),A(10,s*33,seat-60),A(16,s*33.4,seat-61),A(22,s*33.6,seat-60)],[6.3,5.9,4.6,4.4,3.7,1.5],11,30)
    return r+[(robe,)+still(m),('leather_black',)+still(b)],A(pv[0]-3,pv[1],pv[2]+z)
def palanquin(seed=0,cur='w_curtain'):
    w,c,g,t=Mesh(),Mesh(),Mesh(),Mesh()
    for s in(-1,1): beam(w,A(-150,s*31,96),A(150,s*31,96),7,7,1.5)
    box(w,A(0,0,92),(104,70,7),np.eye(3),1.5)
    for x in(-49,49):
        for y in(-33,33): beam(w,A(x,y,92),A(x,y,190),6,6,1)
    for z in(118,186): [beam(w,A(-49,y,z),A(49,y,z),5,5,1) for y in(-33,33)];[beam(w,A(x,-33,z),A(x,33,z),5,5,1) for x in(-49,49)]
    for ax,L in((1,98),(-1,98),(2,66),(-2,66)):
        u=np.linspace(-.5,.5,31);v=np.linspace(0,1,7);U,V=np.meshgrid(u,v,indexing='ij');fold=1.6*np.sin(U*34)*(.35+.65*V);X=U*L;Z=186-V*92
        P=np.stack([X,np.sign(ax)*(31+fold),Z],-1) if abs(ax)==1 else np.stack([np.sign(ax)*(47+fold),X,Z],-1);grid(c,P,np.stack([U*1.3,V*1.2],-1),flip=(ax in(1,-2)))
    for sx in range(4):                                   # 끝이 들린 네모 지붕
        R=Rz(90*sx);h=(66,50) if sx%2==0 else (50,66);u=np.linspace(-1,1,13);v=np.linspace(0,1,8);U,V=np.meshgrid(u,v,indexing='ij');e=1-V;X=e*h[0];Y=U*e*h[1];Z=190+30*V**.72+7*(np.abs(U)**3)*e**2;P=np.stack([X,Y,Z],-1)@R.T;grid(t,P,np.stack([U,V],-1),flip=False)
        a=[np.array(R@A(e_*h[0],e_*h[1],190+30*(1-e_)**.72+7*e_**2+1.5)) for e_ in np.linspace(1,0,8)];tube(g,a,1.8,6,20)
    lathe(g,[(.01,-2),(6,0),(4,5),(6.5,10),(3,16),(.01,20)],10,20,c=(0,0,220))
    for x in(-58,58):
        for y in(-42,42): tube(g,[A(x,y,192),A(x,y,178)],[.8,2.2],6,20)
    return [('w_lacquer',w),(cur,c),('w_gold',g),('w_lacquer',t)]
# ---------- 에피소드 1-2: 줄에 묶인 사람들과 거란 군사
surf('k_robe','hemp',(.20,.245,.215));surf('k_robe2','hemp',(.27,.215,.16));surf('k_fur','thatch',(.30,.235,.18));surf('k_fur2','thatch',(.16,.135,.12));surf('k_leather','leather',(.20,.13,.09))
def furring(prof,seg,c,R=np.eye(3),amp=.10,seed=1,sx=1.,sy=1.):
    """털이 부슬부슬한 고리나 모자. prof는 (반지름, 높이)"""
    m=Mesh();u=np.linspace(0,2*np.pi,seg+1);P=np.array(prof,float);t=np.linspace(0,1,len(P));U,T=np.meshgrid(u,t,indexing='ij');r=np.interp(T,t,P[:,0]);z=np.interp(T,t,P[:,1]);k=1+amp*fbm(np.cos(U)*5+T*7,np.sin(U)*5,seed)+amp*.6*fbm(np.cos(U)*17+T*13,np.sin(U)*17,seed+1);Q=np.stack([np.cos(U)*r*k*sx,np.sin(U)*r*k*sy,z+amp*8*fbm(np.cos(U)*9,np.sin(U)*9+T*5,seed+2)*.4],-1)@R.T+c;grid(m,Q,np.stack([U*1.3,T*1.2],-1),closed_u=True);return m
def khitan(p,fur='k_fur',seed=1):
    """털모자, 털목도리, 귀 앞으로 땋아 내린 머리"""
    c=p+A(5,0,17);o=[(fur,furring([(10.5,-5.5),(13.4,-4.6),(14.2,-1.),(13.6,2.6),(11.2,3.6)],36,c,seed=seed,sx=1.1)),('k_leather',furring([(10.8,2.),(10.4,6.5),(7.8,11.),(3.4,13.4),(.01,13.8)],28,c,amp=.02,seed=seed+3,sx=1.08)),(fur,furring([(9.6,-5.),(13.5,-3.5),(15.6,0),(14.4,4.),(10.2,5.4)],36,p+A(-1.5,0,-4),Ry(12),.13,seed+5))]
    b=Mesh()
    for s in(-1,1): tube(b,[c+A(3.5+.8*np.sin(t*3),s*(10.2+1.2*t),-3-t*17) for t in np.linspace(0,1,16)],[1.0+.22*np.sin(i*2.4) for i in range(16)],6,8)
    for s in(-1,1): m=furring([(3.2,0),(4.4,-3),(4.,-8),(2.2,-10.5),(.01,-11)],14,c+A(-1.5,s*10.8,-1),amp=.1,seed=seed+8,sy=.55);o.append((fur,m))
    return o+[('w_mane',b)]
def whisker(p,seed=0):
    """거란 군사의 콧수염과 턱수염. 같은 몸에서 나온 끝쇠와 다른 사람으로 보이게 한다"""
    m=Mesh();q=np.random.default_rng(seed)
    for s in(-1,1):
        for i in range(44): t=q.random();b=p+A(17.6-t*2.2-q.random()*.4,s*(.5+t*3.6),4.4-t*.9);tube(m,[b,b+A(.7,s*(.5+t*1.1),-1.1-t*1.2),b+A(.5,s*(.8+t*1.5),-1.9-t*1.6)],[.10,.08,.02],4,8)
    for i in range(80): a=q.normal()*.5;b=p+A(16.2-abs(a)*2.2,a*3.4,-1.2+q.normal()*.7);tube(m,[b,b+A(.7,a,-2.2),b+A(.1,a*1.3,-3.8-q.random()*1.6)],[.10,.08,.02],4,8)
    return [('w_mane',m)]
def saber(q,yaw=0): 
    m=Mesh();P=[q+Rz(yaw)@A(-t*78+8,0,-t*30+t*t*14) for t in np.linspace(0,1,14)];tube(m,P,[2.1]*13+[1.2],8,30);g=Mesh();tube(g,[q+Rz(yaw)@A(8+t*15,0,3.2+t*4) for t in np.linspace(0,1,6)],[1.5,1.4,1.4,1.4,1.5,1.9],8,20);return [('k_leather',m),('w_iron',g)]
def bowcase(q):
    m=Mesh();u=np.linspace(0,1,12);tube(m,[q+A(-14*t-10*t*t,0,-52*t) for t in u],[7.5,8,8,7.6,7,6.4,5.8,5.2,4.6,4,3.4,2],10,30);b=Mesh();tube(b,[q+A(3+9*np.sin(t*2.6),0,2+34*t) for t in u],[1.5,1.6,1.5,1.4,1.3,1.3,1.2,1.1,1.,.9,.8,.6],7,20);return [('k_leather',m),('w_wood',b)]
# ---------- 사람마다의 옷 빛깔과 짐
GUARD={'robe_crimson':'w_silkdark','cloak_crimson':'w_cloth2','cord_red':'cord_dark'}
def build(name):
    """(부분들, 목의 자리, 불빛의 자리 또는 None)"""
    L=None;ex=[];ren={}
    if name in('Walk_Guard','Walk_GuardTorch'):
        o,p=body('general');h=hands(o);ren=GUARD
        if name=='Walk_Guard': ex=spear(h[1])
        else: ex,L=torch(h[1]+A(8,0,16))
        o=[q for q in o if not q[0].startswith('cloak')]
    elif name in('Walk_Rider','Walk_RiderTorch'):
        r,p=ride('general',GUARD,'w_silkdark');ex=horse('w_horse2' if name=='Walk_Rider' else 'w_horse')
        if name=='Walk_RiderTorch': e,L=torch((24,30,158),70,(.3,.1));ex+=e
        o=r
    elif name=='Walk_King':
        o,p=ride('youth',{'robe_ash':'w_silkpurple','robe_white':'w_silkpurple'},'w_silkpurple');ex=horse('w_horse3');m=Mesh();c=p+A(5.5,0,21);lathe(m,[(26,-1),(25,.6),(11.5,3),(10.4,9),(8.2,13),(.01,14)],26,40,c=c);v=Mesh();u=np.linspace(-2.2,2.2,25);w=np.linspace(0,1,9);U,W=np.meshgrid(u,w,indexing='ij');R=13+W*17;grid(v,np.stack([p[0]+3-np.cos(U)*R*.85,np.sin(U)*R,p[2]+17-W*52+2*np.sin(U*9)*W],-1),np.stack([U,W],-1),flip=True);ex+=[('hat_black',m),('w_silkdark',v)]
    elif name in('Walk_Official','Walk_OfficialLamp'):
        o,p=body('elder' if name=='Walk_Official' else 'keeper');ren={'robe_grey':'w_silkgreen','robe_undyed':'w_silkpurple'};h=hands(o)
        if name=='Walk_OfficialLamp': ex,L=lantern(h[1]+A(4,0,4),26)
        else:
            m=Mesh();c=p+A(4,0,20);lathe(m,[(10.6,-3),(10.9,4),(9.6,10),(5,13),(.01,13.5)],20,40,c=c);box(m,c+A(-4,0,13),(9,15,11),np.eye(3),3);[beam(m,c+A(-8,s*8,3),c+A(-10,s*31,0),1.2,4.5,.4) for s in(-1,1)];ex=[('hat_black',m)]
    elif name=='Walk_Bearer':
        o,p=body('youth');ren={'robe_ash':'w_cloth2'};m=Mesh();lathe(m,[(9.9,-3),(10.2,2),(8,7),(.01,9)],16,40,c=p+A(5,0,19));ex=[('w_cloth3',m)]
    elif name=='Walk_Palanquin': return [(n,)+still(m) for n,m in palanquin()],A(0,0,14.),None
    elif name=='Walk_Palanquin2': return [(n,)+still(m) for n,m in palanquin(1,'w_silkgreen')],A(0,0,14.),None
    elif name=='Walk_Maid':
        o,p=body('woman');ren={'robe_madder':'w_silkdark','robe_indigo':'w_cloth1'};h=hands(o);ex,L=lantern(h[1]+A(4,0,2),24)
    elif name=='Walk_WomanLoad':
        o,p=body('woman');ex=basket((p[0]+5,0,p[2]+21),11)
    elif name=='Walk_WomanBaby':
        o,p=body('woman');ren={'robe_madder':'robe_ochre','robe_indigo':'robe_skirt'};c,cp=body('child');q=[]
        for n,V,N,U,f,M in c:
            s=V[:,2][f].min(1)>cp[2]-34;ids=np.unique(f[s]);mp=np.full(len(V),-1);mp[ids]=np.arange(len(ids))
            if len(ids): q.append((n,((V[ids]-cp)*.62)@Rx(9).T+A(-19,6,p[2]-6),N[ids],U[ids],mp[f[s]],M[ids]*0))
        ex=[('w_cloth3',lump((-17,0,p[2]-36),(17,20,23),5))];o=o+q
    elif name=='Walk_Jige': o,p=body('keeper');o=[q for q in o if not q[0].startswith('hat')];ren={'robe_undyed':'robe_ash'};ex=jige(21)
    elif name=='Walk_Sack': o,p=body('youth');m=lump((-6,14,p[2]+6),(35,14,13),9);ex=[('w_sack',m),bundle((22,-24,70),13,31,'w_cloth1')]
    elif name=='Walk_Elder': o,p=body('elder');ex=stick(hands(o)[1])
    elif name=='Walk_Grandma': o,p=body('grandmother');ex=[bundle((-22,0,112),20,41,'w_cloth3')]
    elif name=='Walk_Child': o,p=body('child');ex=[bundle((-15,0,76),11,51,'w_cloth1')]
    elif name=='Walk_TownLamp': o,p=body('keeper');ren={'robe_undyed':'w_cloth3'};e,L=lantern(hands(o)[1]+A(4,0,4),26);ex=e+[bundle((-24,0,120),22,61,'w_cloth2')]
    elif name in('March_Rider','March_Rider2'):
        k=name[-1]=='2';rb='k_robe2' if k else 'k_robe';o,p=ride('kkeut',{'robe_soot':rb,'robe_worn':rb},rb);o=[q for q in o if not q[0].startswith(('hair','rope'))];ex=horse('w_horse2' if k else 'w_horse')+khitan(p,'k_fur2' if k else 'k_fur',11+4*k)+whisker(p,k)+saber(A(-6,-27,p[2]-44))+bowcase(A(-10,30,p[2]-40))
    elif name in('March_Soldier','March_Soldier2','March_SoldierTorch'):
        k=name[-1]=='2';th=name.endswith('Torch');rb='k_robe' if k else 'k_robe2';o,p=body('kkeut');h=hands(o);ren={'robe_soot':rb,'robe_worn':rb,'cord_dark':'k_leather'};o=[q for q in o if not q[0].startswith(('hair','rope'))];ex=khitan(p,'k_fur' if k else 'k_fur2',21+4*k)+whisker(p,2+k)+(spear(h[1]) if not k and not th else [])+saber(A(-4,-21,p[2]-46))+bowcase(A(-9,23,p[2]-42))
        if th: e,L=torch(h[1]+A(8,0,16));ex+=e                # 눈보라 속을 뒤지는 군사
    elif name in('March_Man','March_Old','March_Woman','March_Youth'):
        k,ren,ex={'March_Man':('bau',{'robe_reed':'robe_grey'},[]),'March_Old':('makdong',{'robe_clay':'robe_ash'},[bundle((-22,0,108),17,71,'w_cloth3')]),'March_Woman':('gopdan',{'robe_moss':'robe_clay','robe_soot':'robe_rust'},[]),'March_Youth':('handol',{'robe_dusk':'robe_moss'},[])}[name];o,p=body(k);o=[q for q in o if q[0]!='bandage']
    elif name=='March_Horse': return [(n,)+still(m) for n,m in horse('w_horse')],A(60,0,150),None      # 주인을 잃은 말
    elif name in('March_Handol','March_Kkeutsoe'): o,p=body({'March_Handol':'handol','March_Kkeutsoe':'kkeut'}[name]);o=strands('handol',o,.65) if name=='March_Handol' else o      # 걷는 동안에는 거의 뒷모습만 보이는 두 사람
    parts=[(ren.get(q[0],q[0]),)+tuple(q[1:]) for q in o]+[(n,)+still(m) for n,m in ex];return parts,A(*p),None if L is None else A(*L)
NAMES=['Walk_Guard','Walk_GuardTorch','Walk_Rider','Walk_RiderTorch','Walk_King','Walk_Official','Walk_OfficialLamp','Walk_Bearer','Walk_Palanquin','Walk_Palanquin2','Walk_Maid','Walk_WomanLoad','Walk_WomanBaby','Walk_Jige','Walk_Sack','Walk_Elder','Walk_Grandma','Walk_Child','Walk_TownLamp']
MARCH=['March_Rider','March_Rider2','March_Soldier','March_Soldier2','March_Man','March_Old','March_Woman','March_Youth','March_Handol','March_Kkeutsoe','March_SoldierTorch','March_Horse']
def info(n):
    """질감, 빛깔, 거칠기, 도드라짐, 쇠, 살갗, 빛"""
    if n in SURF: t,c,r,e=SURF[n];return t,c,r,.6 if t=='hemp' else 1.,.85 if t=='steel' else 0.,0,e
    import person_info as I;t,c,r,b,m,s=I.surf(n);return t,c,r,b,m,s,0.
def export(name):
    import struct,zlib,person_info as I;P,piv,L=build(name);G={}
    for n,V,N,U,f,M in P: G.setdefault(n,[]).append((V,N,U,f,M))
    q,fstr,arr=I.q,I.fstr,I.arr;names=list(G);o=[struct.pack('<ii',0x4E435347,4),struct.pack('<i',len(names))];tri=0
    for n in names: t,c,r,b,me,sk,e=info(n);o+=[fstr('n_'+n),fstr(t),struct.pack('<8fi',*c,r,0.,e,b,me,sk)]
    o.append(struct.pack('<i',len(names)))
    for i,n in enumerate(names):
        k=0;X=[[],[],[],[],[]]
        for z in G[n]: [X[j].append(z[j]+(k if j==3 else 0)) for j in range(5)];k+=len(z[0])
        V,N,U,f,M=[np.concatenate(x) for x in X];a=V[f];f=f[np.linalg.norm(np.cross(a[:,1]-a[:,0],a[:,2]-a[:,0]),axis=1)>1e-4];N=N/np.maximum(np.linalg.norm(N,axis=1,keepdims=True),1e-9);N[np.linalg.norm(N,axis=1)<.5]=[1,0,0];T,sg=I.tangents(V,N,U,f);assert np.isfinite(V).all() and np.isfinite(T).all(),n
        R=np.c_[q(M[:,:6],1024),q(M[:,6],256),q(V-piv,256)];o+=[fstr('person_'+n),struct.pack('<iii',i,0,int(n not in('w_flame','w_paper'))),arr(q(V,256),w=3),arr(q(N,512),w=3),arr(np.c_[q(T,512),sg],w=4),arr(q(U,2048),w=2),arr(f,'<u4'),arr([[0,0,0,0,0,0,1,1,1,1.]]),arr(R)];tri+=len(f)
    mk=[('Neck',piv)]+([('Lamp',L)] if L is not None else []);o+=[arr(np.zeros((0,10))),struct.pack('<i',0),struct.pack('<i',len(mk))]
    for n,p in mk: o+=[fstr(n),struct.pack('<4f',*p,0)]
    o.append(struct.pack('<ii',0,0));b=b''.join(o);z=zlib.compress(b,9);open(f'People/{name}.scene','wb').write(struct.pack('<ii',0x5A435347,len(b))+z);print(name,'MB',round(len(z)/1e6,2),'삼각형',tri,'면',len(names),'빛',None if L is None else L.round())
if __name__=='__main__':
    for n in(MARCH if sys.argv[1:]==['march'] else sys.argv[1:] or NAMES): export(n)
