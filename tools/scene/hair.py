from human import *;from geo import Mesh,grid
import mathutils;from mathutils.bvhtree import BVHTree
class Head:
    """머리의 기본 자세 좌표에서 털을 심고, 끝에 실제 자세로 옮긴다."""
    def __init__(s,h,seed=1):
        s.h=h;f=F_(('body',),h=True);s.bvh=BVHTree.FromPolygons(h.V0.tolist(),[list(dict.fromkeys(q)) for q in f.tolist()]);G=base()[4];F=base()[2];s.eye=[]
        for n in('helper-l-eye','helper-r-eye'): p=h.V0[np.unique(F[G==n])];s.eye.append(p.mean(0))
        v=h.V0[np.unique(f)];s.top=v[:,2].max();s.c=np.array([(v[:,0].max()+v[:,0].min())/2-.5,0,s.eye[0][2]+2.]);s.back=v[:,0].min();s.w=abs(v[:,1]).max();s.r=np.random.default_rng(seed);s.k=(s.top-s.eye[0][2])/11.5
        o=[h.J0[k] for k in h.J0 if k.startswith('oris')];s.mouth=np.mean(o,0);s.v=v
        fr=v[(abs(v[:,1])<1.5)&(v[:,0]>s.c[0])];s.chin=fr[fr[:,0]>s.eye[0][0]-1.5][:,2].min();s.m=Mesh();s.rt=[];s.roots={}
    def hit(s,o,d):
        q=s.bvh.ray_cast(mathutils.Vector(o),mathutils.Vector(d));
        if q[0] is None: return None
        n=np.array(q[1]);d=np.array(d);return np.array(q[0]),(-n if n@d>0 else n)
    def ang(s,az,el):
        d=np.array([np.cos(az)*np.cos(el),np.sin(az)*np.cos(el),np.sin(el)]);return s.hit(s.c+d*60,-d)
    def strand(s,P,r,sides=3,tip=.25):
        P=np.asarray(P,float);n=len(P);d=np.gradient(P,axis=0);d/=np.maximum(np.linalg.norm(d,axis=1,keepdims=True),1e-9);a=np.cross(d,[.3,.5,.81]);a/=np.maximum(np.linalg.norm(a,axis=1,keepdims=True),1e-9);b=np.cross(d,a);t=np.arange(sides)*2*np.pi/sides;w=r*np.linspace(1,tip,n)**.8
        V=(P[:,None]+w[:,None,None]*(np.cos(t)[None,:,None]*a[:,None]+np.sin(t)[None,:,None]*b[:,None])).reshape(-1,3);N=(np.cos(t)[None,:,None]*a[:,None]+np.sin(t)[None,:,None]*b[:,None]).reshape(-1,3);u=s.r.random();U=np.c_[np.tile(u+np.arange(sides)*.01,n),np.repeat(np.linspace(0,.5,n),sides)]
        s.rt.append(np.repeat(P[:1],len(V),0));i=np.arange(n-1)[:,None]*sides+np.arange(sides)[None];j=np.arange(n-1)[:,None]*sides+(np.arange(sides)+1)[None]%sides;i,j=i.ravel(),j.ravel();s.m.add(V,N,U,np.concatenate([np.stack([i,j,j+sides],1),np.stack([i,j+sides,i+sides],1)]))
    def grow(s,p,n,d,L,r,g=.3,cur=.15,seg=4,lift=.35):
        d=np.asarray(d,float)+s.r.normal(size=3)*cur;d=d-n*(d@n)*.9+n*lift;d/=np.linalg.norm(d);P=[p-n*.08];
        for k in range(seg): P.append(P[-1]+d*L/seg);d=d+np.array([0,0,-g])*(k+1)/seg+s.r.normal(size=3)*cur*.25;d/=np.linalg.norm(d)
        s.strand(P,r)
    def brows(s,n=300,r=.030,L=.95,thick=1.):
        for sg,e in zip((-1,1),s.eye):
            for _ in range(n):
                t=s.r.beta(1.15,1.25);y=sg*(abs(e[1])-1.9+t*4.5*s.k);z=e[2]+(1.55+.75*np.sin(t*2.4)-.75*t*t)*s.k+s.r.normal()*.19*thick*(1.2-.75*t);q=s.hit([60,y,z],[-1,0,0])
                if q: s.grow(q[0],q[1],[0,sg*(.35+.9*t),.75-1.0*t],L*s.r.uniform(.6,1)*s.k,r,.1,.18,3,.22)
    def lashes(s,r=.016,n=7):
        G=base()[4];F=base()[2]
        for sd,e in zip('lr',s.eye):
            for g in('1','2'):
                for f in F[G==f'helper-{sd}-eyelashes-{g}']:
                    p=s.h.V0[f];o=np.argsort(np.linalg.norm(p-e,axis=1));a,b=p[o[:2]],p[o[2:]]
                    if np.linalg.norm(a[0]-b[0])>np.linalg.norm(a[0]-b[1]): b=b[::-1]
                    for t in s.r.random(n): x=a[0]*(1-t)+a[1]*t;y=b[0]*(1-t)+b[1]*t;s.strand([x,(x+y)/2,y+(y-x)*s.r.uniform(-.15,.1)],r,3)
    def beard(s,parts,r=.028):
        """parts: (개수, 각도 중심, 각도 폭, 높이 아래, 높이 위, 길이) 높이는 턱끝 0, 입 1, 코밑 1.6"""
        H=s.mouth[2]-s.chin
        for n,a0,aw,z0,z1,L in parts:
            for _ in range(n):
                sg=s.r.choice([-1,1]);az=sg*(a0+s.r.normal()*aw);z=s.chin+H*s.r.uniform(z0,z1);c=np.array([s.c[0]+2,0,z]);d=np.array([np.cos(az),np.sin(az),-.12 if z0<.3 else 0]);d/=np.linalg.norm(d);q=s.hit(c+d*40,-d)
                if q is None or q[1]@d<.05: continue
                if .86<(z-s.chin)/H<1.22 and abs(q[0][1])<2.6*s.k: continue
                mu=z0>1.2;out=q[1]*.25+np.array([0,sg*(1.15 if mu else .35)*min(abs(az)/(.10 if mu else .3),1),-.75 if mu else -1.]);s.grow(q[0],q[1],out,L*s.r.uniform(.55,1.1)*s.k,r,.35,.16,5,.28)
    def cap(s,line,off=.02,up=.17,nu=96,nv=22):
        """머리카락 사이로 맨살이 비치지 않게 두피를 덮는 얇은 바탕"""
        a=np.linspace(-np.pi,np.pi,nu+1);P=np.zeros((nu+1,nv,3));ph=s.r.normal(size=nu+1)*.012;ph[-1]=ph[0]
        for i,z in enumerate(a):
            e0=line(abs(z))+up+ph[i]
            for j,t in enumerate(np.linspace(0,1,nv)):
                q=s.ang(z,e0+(np.pi/2-.001-e0)*t);P[i,j]=q[0]+q[1]*off if q else P[i,j-1]
        U,W=np.meshgrid(a/(2*np.pi)*9,np.linspace(0,1.4,nv),indexing='ij');grid(s.m,P,np.stack([U,W],-1),closed_u=True);s.rt.append(s.m.v[-1])
        n=s.m.n[-1];
        if ((n*(s.m.v[-1]-s.c)).sum(1)<0).mean()>.5: s.m.n[-1]=-n;s.m.f[-1]=s.m.f[-1][:,[0,2,1]]
    def comb(s,n,goal,r=.035,line=None,rows=9,thick=.55,flat=1.,wild=.02,side=0):
        """머리선 안쪽에 심어 goal(머리 좌표) 쪽으로 빗어 넘긴다."""
        g=np.asarray(goal,float);gd=g-s.c;gd/=np.linalg.norm(gd);k=0;jt=s.r.gamma(1.3,.035,n*40)
        while k<n:
            az=s.r.uniform(-np.pi,np.pi);el=np.arcsin(s.r.uniform(-.62,1));lim=line(abs(az))+jt[s.r.integers(n*40)]-.03
            if el<lim or (side and az*side<-.02): continue
            k+=1;a=np.array([np.cos(az)*np.cos(el),np.sin(az)*np.cos(el),np.sin(el)]);P=[];fw=np.clip((a[0]+.35)/.5,0,1)*np.clip(1.25-abs(a[1]),0,1)*(side==0);md=np.array([.05,a[1]*.75,1.]);md/=np.linalg.norm(md);h=s.r.random()*thick;ph=s.r.normal()*.05
            for t in np.linspace(0,1,rows):
                w=np.arccos(np.clip(a@gd,-1,1));v=(np.sin((1-t)*w)*a+np.sin(t*w)*gd)/max(np.sin(w),1e-3);v=v*(1-fw)+fw*((1-t)**2*a+2*t*(1-t)*md*1.3+t*t*gd);v/=np.linalg.norm(v);q=s.hit(s.c+v*60,-v)
                if q is None: break
                P.append(q[0]+q[1]*(.13+h*min(t*5,1)*(.6+.4*np.sin(t*3+ph*20)))+s.r.normal(size=3)*wild*(t*2+.3))
            if len(P)<3: continue
            if any(abs(np.arctan2(q[1],q[0]-s.c[0]))<1.45 and np.arctan2(q[2]-s.c[2],np.hypot(q[0]-s.c[0],q[1]))<line(abs(np.arctan2(q[1],q[0]-s.c[0])))-.10 for q in P): k-=1;continue
            if len(P)==rows: P.append(P[-1]*.4+g*.6)
            s.strand(P,r,3,.7)
    def baby(s,n,line,goal):
        """이마와 관자놀이의 잔머리. 머리선이 칼로 자른 듯 보이지 않게 한다."""
        g=np.asarray(goal,float)
        for _ in range(n):
            az=s.r.uniform(-1.9,1.9);q=s.ang(az,line(abs(az))-abs(s.r.normal())*.075+.03)
            if q is None: continue
            d=g-q[0];d/=np.linalg.norm(d);d=d*.7+np.array([.0,np.sign(az)*.25,.75*(abs(az)<1.)]);s.grow(q[0],q[1],d,s.r.uniform(.7,2.1)*s.k,.012,.12,.30,4,.20)
    def bundle(s,P,R,n,r=.04,twist=0.,tip=.8):
        """P를 따라가는 머리 다발"""
        P=np.asarray(P,float);m=len(P);d=np.gradient(P,axis=0);d/=np.linalg.norm(d,axis=1,keepdims=True);a=np.cross(d,[.2,.3,.93]);a/=np.linalg.norm(a,axis=1,keepdims=True);b=np.cross(d,a);R=np.broadcast_to(R,m)
        for _ in range(n): q=s.r.random()*6.283;w=np.sqrt(s.r.random()*.75+.25);t=q+twist*np.linspace(0,1,m);s.strand(P+(w*R)[:,None]*(np.cos(t)[:,None]*a+np.sin(t)[:,None]*b)+s.r.normal(size=(m,3))*.02,r,3,tip)
    def braid(s,P,R,n,turns,r=.04):
        P=np.asarray(P,float);t=np.linspace(0,1,len(P));d=np.gradient(P,axis=0);d/=np.linalg.norm(d,axis=1,keepdims=True);a=np.cross(d,[.2,.3,.93]);a/=np.linalg.norm(a,axis=1,keepdims=True);b=np.cross(d,a);R=np.broadcast_to(R,len(P))
        for k in range(3): q=2*np.pi*(turns*t+k/3);s.bundle(P+(R*.62)[:,None]*(np.sin(q)[:,None]*a+.55*np.sin(2*q)[:,None]*b),R*.58,n,r,2.)
    def done(s,name='hair'):
        v,n,u,f=s.m.arrays();r=np.concatenate(s.rt);assert len(r)==len(v);s.roots[name]=r@s.h.hR.T+s.h.ht;s.rt=[];return v@s.h.hR.T+s.h.ht,n@s.h.hR.T,u,f
    def out(s,P): return np.asarray(P)@s.h.hR.T+s.h.ht
def hairline(front=.62,temple=.30,ear=-.12,nape=-.62): return lambda a: np.interp(a,[0,.3,.58,.80,1.0,1.2,1.36,1.52,1.75,2.3,3.15],[front-.015,front,front+.01,front-.07,temple+.13,temple+.02,temple-.13,ear-.12,ear,nape*.8,nape])
def groom(h,kind):
    H=Head(h,{'general':1,'grandmother':2,'keeper':3,'child':4,'woman':5,'youth':6,'elder':7}[kind]);H.line=hairline(.50,.24,-.1,-.62);O={};k=H.k;top=lambda x,z:np.array([H.c[0]+x*k,0,H.top+z*k])
    if kind=='general':
        H.brows(520,.017,.85,1.25);H.beard([(560,.20,.13,1.30,1.62,1.9),(1500,.0,.30,-.08,.72,3.9),(1500,.75,.38,-.02,.62,2.3),(900,1.25,.20,.5,2.6,1.1)],.016);O['hair']=H.done();H.m=Mesh();H.comb(2600,top(-1.5,1.),.035,hairline(.50,.24,-.1,-.62));O['hair2']=H.done('hair2')
    elif kind in('grandmother','woman'):
        H.brows(*((130,.012,.62,.8) if kind=='grandmother' else (300,.013,.66,.85)));hl=hairline(.47,.16,-.12,-.6);H.line=hl;H.cap(hl);[H.comb(3500,[H.back+1.,q*5.5*k,H.c[2]-1.5],.027,hl,rows=8,thick=.42,wild=.05,side=q) for q in(-1,1)];H.baby(900,hl,[H.back-1.5,0,H.c[2]+1.])
        t=np.linspace(-np.pi-.12,np.pi+.12,64);P=[]
        for q in t: g=H.ang((q+np.pi)%(2*np.pi)-np.pi,.80+.10*np.cos(q)+.02*np.sin(3*q));P.append(g[0]+g[1]*.75*k)
        P=np.array(P);kk=np.hanning(9);kk/=kk.sum();P=np.stack([np.convolve(np.r_[P[:4,i][::-1]*0+P[0,i],P[:,i],P[-1,i]*np.ones(4)],kk,'valid') for i in range(3)],1);H.braid(P,1.15*k,130,11,.036);q='hair' if kind=='woman' else 'hairwhite';O[q]=H.done(q)
    elif kind=='keeper':
        H.brows(460,.016,.8,1.2);H.beard([(420,.17,.13,1.28,1.55,1.1),(620,.0,.28,-.06,.6,1.5),(420,.8,.38,0,.5,.7),(260,1.2,.25,.4,2.,.45)],.014);hl=hairline(.50,.18,-.14,-.62);H.line=hl;H.cap(hl);H.comb(5200,top(-1.5,1.),.027,hl,rows=7,wild=.05);H.baby(700,hl,top(-1.5,1.));O['hair']=H.done()
    elif kind in('youth','elder'):
        old=kind=='elder';H.brows(*((360,.017,1.0,1.2) if old else (460,.015,.8,1.15)))
        if old: H.beard([(700,.18,.13,1.28,1.60,2.6),(1500,.0,.26,-.08,.60,8.5),(700,.7,.35,-.02,.6,3.4),(500,1.2,.22,.5,2.4,1.4)],.018)
        else: H.beard([(260,.17,.13,1.28,1.55,.6),(300,.0,.28,-.06,.6,.7)],.012)
        hl=hairline(.56 if old else .47,.24 if old else .17,-.13,-.62);H.line=hl;H.cap(hl);t0=top(-1.8,.6);H.comb(4600 if old else 5200,t0,.027,hl,rows=7,wild=.06);H.baby(900,hl,t0)
        a=np.linspace(0,2*np.pi*1.6,30);P=np.stack([t0[0]+np.cos(a)*1.35*k,np.sin(a)*1.35*k,t0[2]-.4*k+a*.42*k],1);H.bundle(np.r_[[t0-[0,0,1.2*k]],P],1.15*k,130,.034,2.);q='hairwhite' if old else 'hair';O[q]=H.done(q)          # 상투
    else:
        H.brows(520,.014,.72,1.35);nape=np.array([H.back+.4,0,H.c[2]-6.5*k]);hl=hairline(.45,.16,-.14,-.55);H.line=hl;H.cap(hl);H.comb(7000,nape,.027,hl,rows=7,thick=.5,wild=.07);H.baby(1100,hl,nape);z=np.linspace(0,1,42);P=np.stack([nape[0]-1.0-2.2*np.sin(z*2.2),0*z+.5*np.sin(z*5),nape[2]-z*21*k],1);H.braid(P,1.55*k*np.interp(z,[0,.8,1],[1,.8,.45]),80,6,.036);O['hair']=H.done();O['_tie']=H.out(P[-7])
    return O,H

LASH={'general':(.010,9),'grandmother':(.009,4),'keeper':(.010,8),'child':(.008,4),'woman':(.010,9),'youth':(.009,6),'elder':(.008,4)}
def lashes(h,kind):
    """속눈썹은 눈꺼풀과 함께 움직여야 하므로 따로 만든다. 같은 씨앗이라 표정이 달라도 가닥의 순서가 같다."""
    H=Head(h,77);H.lashes(*LASH[kind]);return H.done()
