# MakeHuman(CC0) 인체로 얼굴과 손을 만든다. 결과 좌표: cm, X 앞, Y 오른쪽, Z 위
import numpy as np,json,os
from functools import lru_cache
D='/home/claude/mh/makehuman/makehuman/data/'
@lru_cache
def base():
    V=[];UV=[];F=[];FT=[];G=[];g=''
    for l in open(D+'3dobjs/base.obj'):
        p=l.split()
        if not p: continue
        if p[0]=='v': V.append([float(x) for x in p[1:4]])
        elif p[0]=='vt': UV.append([float(x) for x in p[1:3]])
        elif p[0]=='g': g=p[1]
        elif p[0]=='f': q=[x.split('/') for x in p[1:]];F.append([int(x[0])-1 for x in q]);FT.append([int(x[1])-1 for x in q]);G.append(g)
    return np.array(V),np.array(UV),np.array([f+[f[-1]]*(4-len(f)) for f in F]),np.array([f+[f[-1]]*(4-len(f)) for f in FT]),np.array(G)
@lru_cache
def target(n):
    I=[];X=[]
    for l in open(D+'targets/'+n+'.target'):
        if l[0]=='#' or not l.strip(): continue
        p=l.split();I.append(int(p[0]));X.append([float(x) for x in p[1:4]])
    return np.array(I,int),np.array(X,float).reshape(-1,3)
def shape(T):
    V=base()[0].copy()
    for n,w in T.items():
        for m in ([n] if '~' not in n else [n.replace('~','l'),n.replace('~','r')]):
            if not os.path.exists(D+'targets/'+m+'.target'): print('없음',m);continue
            i,x=target(m);V[i]+=x*w
    return V
def macro(sex,ages,race='asian',muscle='averagemuscle',weight='averageweight',height=0.):
    T={}
    for a,w in ages.items():
        T[f'macrodetails/{race}-{sex}-{a}']=w;T[f'macrodetails/universal-{sex}-{a}-{muscle}-{weight}']=w
        T[f'macrodetails/proportions/{sex}-{a}-{muscle}-{weight}-idealproportions']=.35*w
        if height: T[f"macrodetails/height/{sex}-{a}-{muscle}-{weight}-{'max' if height>0 else 'min'}height"]=abs(height)*w
    return T
SK=json.load(open(D+'rigs/default.mhskel'));WT=json.load(open(D+'rigs/default_weights.mhw'))['weights']
def rot(a,b):
    a=a/np.linalg.norm(a);b=b/np.linalg.norm(b);v=np.cross(a,b);c=a@b;K=np.array([[0,-v[2],v[1]],[v[2],0,-v[0]],[-v[1],v[0],0]]);return np.eye(3)+K+K@K/(1+c+1e-9)
def axisrot(a,d): a=a/np.linalg.norm(a);t=np.radians(d);K=np.array([[0,-a[2],a[1]],[a[2],0,-a[0]],[-a[1],a[0],0]]);return np.eye(3)+np.sin(t)*K+(1-np.cos(t))*K@K
def F_(names,h=False):
    B0,UV,F,FT,G=base();m=np.isin(G,names);f,ft=F[m],FT[m]
    if h: c=UV[ft].mean(1);q=B0[f].mean(1);f=f[(c[:,0]>.635)&(np.abs(q[:,0])<1.15)&(q[:,1]>B0[f][:,:,1].max()-3.2)]
    return f
@lru_cache
def headw(n):
    """정점마다 머리를 따라 움직이는 정도(0~1). 목에서 서서히 줄어든다."""
    B=SK['bones'];w=np.zeros(n);al=np.zeros(n)
    def isin(b,a):
        while b:
            if b==a: return True
            b=B[b]['parent']
        return False
    for b,l in WT.items():
        k=1. if isin(b,'head') else {'neck03':.75,'neck02':.5,'neck01':.2}.get(b,0.)
        for i,q in l: w[int(i)]+=k*q;al[int(i)]+=q
    return w/np.maximum(al,1e-6)
class Human:
    def __init__(s,T,pose,head=1.):
        """pose: 뼈 이름 -> 함수(현재 방향) 또는 회전행렬. MakeHuman 좌표(X 왼쪽, Y 위, Z 앞)"""
        V=shape(T);s.hw=headw(len(V))
        if head!=1: c=V[SK['joints'][SK['bones']['neck02']['head']]].mean(0);V=V+(V-c)*((head-1)*np.clip(s.hw,0,1))[:,None]
        J={k:V[v].mean(0) for k,v in SK['joints'].items()};B=SK['bones'];M={}
        def world(n):
            if n in M: return M[n]
            b=B[n];P=world(b['parent']) if b['parent'] else np.eye(4);h=J[b['head']];t=J[b['tail']];R=np.eye(4);q=pose.get(n)
            if q is not None:
                if callable(q): q=q(P[:3,:3]@(t-h),P)
                q=np.asarray(q);
                if q.ndim==1: q=rot(P[:3,:3]@(t-h),q)
                # 세계 좌표에서의 회전을 부모 기준으로
                R3=P[:3,:3].T@q@P[:3,:3];R[:3,:3]=R3;R[:3,3]=h-R3@h
            M[n]=P@R;return M[n]
        W=np.zeros((len(V),1));out=np.zeros((len(V),3));Vh=np.c_[V,np.ones(len(V))]
        for n,l in WT.items():
            if not l: continue
            i=np.array([int(x[0]) for x in l]);w=np.array([x[1] for x in l]);out[i]+=w[:,None]*(Vh[i]@world(n).T)[:,:3];W[i,0]+=w
        out=np.where(W>1e-6,out/np.maximum(W,1e-6),V)
        s.J={n:(world(n)@np.r_[J[B[n]['head']],1])[:3] for n in B};s.Jt={n:(world(n)@np.r_[J[B[n]['tail']],1])[:3] for n in B}
        G=base()[4];foot=out[np.unique(base()[2][G=='body'])][:,1].min()
        s.cv=lambda P:np.stack([P[...,2],-P[...,0],P[...,1]-foot],-1)*10.
        s.V=s.cv(out);s.V0=s.cv(V);s.J={k:s.cv(v) for k,v in s.J.items()};s.Jt={k:s.cv(v) for k,v in s.Jt.items()}
        hv=np.unique(F_(('body',),h=True));a,b=s.V0[hv],s.V[hv];ca,cb=a.mean(0),b.mean(0);U,_,Vt=np.linalg.svd((a-ca).T@(b-cb));Dg=np.diag([1,1,np.sign(np.linalg.det(Vt.T@U.T))]);s.hR=Vt.T@Dg@U.T;s.ht=cb-s.hR@ca   # 머리의 자세
        s.J0={k:s.cv(J[b2['head']]) for k,b2 in B.items()}
    def part(s,keep):
        """keep(면 중심들)->bool. 정점은 UV 이음매에서 나뉜다. (V,UV,quad) 돌려줌"""
        V0,UV,F,FT,G=base();m=(G=='body');f,ft=F[m],FT[m];k=keep(s.V[f].mean(1),UV[ft].mean(1));f,ft=f[k],ft[k];return s.V,UV,f,ft
    def eyes(s):
        _,_,F,_,G=base();r=[]
        for n in('helper-l-eye','helper-r-eye'): i=np.unique(F[G==n]);p=s.V[i];c=p.mean(0);r.append((c,np.linalg.norm(p-c,axis=1).max()))
        return r
