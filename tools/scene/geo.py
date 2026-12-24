# 좌표: Unreal과 같다. cm, X 앞, Y 오른쪽, Z 위 (왼손 좌표계)
import numpy as np
rng=np.random.default_rng(1010)
A=lambda *v: np.array(v,float)
def Rz(d): a=np.radians(d); c,s=np.cos(a),np.sin(a); return np.array([[c,-s,0],[s,c,0],[0,0,1.]])
def Rx(d): a=np.radians(d); c,s=np.cos(a),np.sin(a); return np.array([[1,0,0],[0,c,-s],[0,s,c]])
def Ry(d): a=np.radians(d); c,s=np.cos(a),np.sin(a); return np.array([[c,0,s],[0,1,0],[-s,0,c]])
def basis(z,x=None):
    z=z/np.linalg.norm(z); x=A(1,0,0) if x is None else x
    if abs(np.dot(x/np.linalg.norm(x),z))>.98: x=A(0,1,0)
    y=np.cross(z,x); y/=np.linalg.norm(y); return np.stack([np.cross(y,z),y,z],1)
def quat(R):
    m=R; t=np.trace(m)
    if t>0: s=np.sqrt(t+1)*2; return A((m[2,1]-m[1,2])/s,(m[0,2]-m[2,0])/s,(m[1,0]-m[0,1])/s,.25*s)
    i=int(np.argmax(np.diag(m))); j,k=(i+1)%3,(i+2)%3; s=np.sqrt(max(1+m[i,i]-m[j,j]-m[k,k],1e-12))*2
    q=np.zeros(4); q[i]=.25*s; q[j]=(m[j,i]+m[i,j])/s; q[k]=(m[k,i]+m[i,k])/s; q[3]=(m[k,j]-m[j,k])/s; return q
class Mesh:
    def __init__(s): s.v=[];s.n=[];s.uv=[];s.f=[];s.c=0
    def add(s,v,n,uv,f):
        v=np.asarray(v,float);n=np.asarray(n,float);f=np.asarray(f,int)
        a,b,c=v[f[:,0]],v[f[:,1]],v[f[:,2]]; g=np.cross(c-a,b-a)   # Unreal 앞면
        flip=np.einsum('ij,ij->i',g,n[f].mean(1))<0; f=f.copy(); f[flip]=f[flip][:,[0,2,1]]
        s.v.append(v);s.n.append(n);s.uv.append(np.asarray(uv,float));s.f.append(f+s.c);s.c+=len(v)
    def merge(s,o,M=np.eye(3),t=0):
        v,n,uv,f=o.arrays(); s.v.append(v@M.T+t);s.n.append(n@M.T);s.uv.append(uv);s.f.append(f+s.c);s.c+=len(v)
    def arrays(s): return np.concatenate(s.v),np.concatenate(s.n),np.concatenate(s.uv),np.concatenate(s.f)
def box(m,c,size,R=np.eye(3),ch=1.0,tile=100.,off=None):
    """모서리를 깎은 상자. 질감의 결(V)은 가장 긴 방향을 따른다."""
    h=np.asarray(size,float)/2; ch=min(ch,h.min()*.45); off=rng.random(2) if off is None else off
    V=[];Nn=[];UV=[];F=[];idx={}
    longest=int(np.argmax(h))
    for ax in range(3):
        o=[i for i in range(3) if i!=ax]
        vv=longest if longest in o else (2 if 2 in o else o[1]); uu=[i for i in o if i!=vv][0]
        for sg in(-1,1):
            b=len(V)
            for su,sv in((-1,-1),(1,-1),(1,1),(-1,1)):
                p=np.zeros(3);p[ax]=sg*h[ax];p[uu]=su*(h[uu]-ch);p[vv]=sv*(h[vv]-ch)
                n=np.zeros(3);n[ax]=sg; s=np.zeros(3);s[ax]=sg;s[uu]=su;s[vv]=sv
                idx[(ax,tuple(s.astype(int)))]=len(V); V.append(p);Nn.append(n);UV.append([p[uu]/tile+off[0]+ax*.37,-p[vv]/tile+off[1]])
            F+=[[b,b+1,b+2],[b,b+2,b+3]]
    if ch>0:
        for ax in range(3):            # 모서리
            a,b=[i for i in range(3) if i!=ax]
            for sa in(-1,1):
                for sb in(-1,1):
                    s0=np.zeros(3,int);s0[ax]=-1;s0[a]=sa;s0[b]=sb;s1=s0.copy();s1[ax]=1
                    q=[idx[(a,tuple(s0))],idx[(a,tuple(s1))],idx[(b,tuple(s1))],idx[(b,tuple(s0))]];F+=[[q[0],q[1],q[2]],[q[0],q[2],q[3]]]
        for sx in(-1,1):
            for sy in(-1,1):
                for sz in(-1,1): F.append([idx[(k,(sx,sy,sz))] for k in range(3)])
    V=np.array(V);Nn=np.array(Nn); m.add(V@R.T+c,Nn@R.T,UV,F)
def beam(m,p,q,w,d,ch=1.,tile=100.,up=A(0,0,1)):
    p,q=np.asarray(p,float),np.asarray(q,float); R=basis(q-p,up); box(m,(p+q)/2,(w,d,np.linalg.norm(q-p)),R,ch,tile)
def grid(m,P,uv,flip=False,closed_u=False):
    """P[i,j] 점 격자 -> 부드러운 면"""
    P=np.asarray(P,float); du=np.gradient(P,axis=0); dv=np.gradient(P,axis=1)
    if closed_u: Q=np.concatenate([P[-2:-1],P,P[1:2]]); du=np.gradient(Q,axis=0)[1:-1]
    n=np.cross(du,dv); l=np.linalg.norm(n,axis=-1,keepdims=True); n=n/np.maximum(l,1e-9)*(-1 if flip else 1)
    a,b=P.shape[:2]; i,j=np.meshgrid(np.arange(a-1),np.arange(b-1),indexing='ij'); k=(i*b+j).ravel()
    F=np.concatenate([np.stack([k,k+b,k+b+1],1),np.stack([k,k+b+1,k+1],1)])
    m.add(P.reshape(-1,3),n.reshape(-1,3),np.asarray(uv).reshape(-1,2),F)
def lathe(m,prof,seg=20,tile=60.,c=(0,0,0),R=np.eye(3),wob=0):
    prof=np.asarray(prof,float); t=np.linspace(0,2*np.pi,seg+1); s=np.concatenate([[0],np.cumsum(np.linalg.norm(np.diff(prof,axis=0),axis=1))])
    w=1+wob*np.sin(t*3+1)+wob*.6*np.sin(t*5); P=np.stack([np.outer(np.cos(t)*w,prof[:,0]),np.outer(np.sin(t)*w,prof[:,0]),np.tile(prof[:,1],(seg+1,1))],-1)
    r=prof[:,0].max(); U=np.stack([np.tile((t/(2*np.pi)*max(1,round(2*np.pi*r/tile)))[:,None],(1,len(prof))),np.tile(-s/tile,(seg+1,1))],-1)
    grid(m,P@np.asarray(R).T+np.asarray(c),U,closed_u=True)
def tube(m,pts,rad,seg=7,tile=40.):
    pts=np.asarray(pts,float); rad=np.broadcast_to(rad,len(pts)); d=np.gradient(pts,axis=0); t=np.linspace(0,2*np.pi,seg+1); up=A(.31,.2,.93); P=[]
    for p,r,q in zip(pts,rad,d): B=basis(q,up); P.append(p+r*(np.outer(np.cos(t),B[:,0])+np.outer(np.sin(t),B[:,1])))
    P=np.array(P).transpose(1,0,2); s=np.concatenate([[0],np.cumsum(np.linalg.norm(np.diff(pts,axis=0),axis=1))])
    U=np.stack([np.tile((t/(2*np.pi))[:,None],(1,len(pts))),np.tile(-s/tile,(seg+1,1))],-1); grid(m,P,U,closed_u=True)
def fbm(x,y,seed=0):
    r=np.random.default_rng(seed); o=0;a=1.;f=1.
    for _ in range(4):
        p=r.random(4)*6.28; th=r.random()*6.28; o=o+a*(np.sin((x*np.cos(th)+y*np.sin(th))*f+p[0]+1.3*np.sin(y*f*.7+p[1]))+np.sin((-x*np.sin(th)+y*np.cos(th))*f*1.13+p[2]))*.5; a*=.5;f*=2.07
    return o
def rock(seed,sub=14):
    r=np.random.default_rng(seed); m=Mesh(); u=np.linspace(0,2*np.pi,sub+1); w=np.linspace(0,np.pi,sub//2+3)
    U,W=np.meshgrid(u,w,indexing='ij'); d=np.stack([np.cos(U)*np.sin(W),np.sin(U)*np.sin(W),np.cos(W)],-1); q=np.ones(U.shape)
    for _ in range(9): n=r.normal(size=3);n/=np.linalg.norm(n); q=np.minimum(q,r.uniform(.62,.95)/np.maximum(d@n,1e-3))
    grid(m,d*np.minimum(q,1.05)[...,None]*50,np.stack([U/2/np.pi*2,W/np.pi],-1),closed_u=True,flip=True); return m
class Scene:
    def __init__(s): s.surf={};s.meshes={};s.inst={};s.chunks={};s.col=[];s.lights=[];s.marks=[];s.flick=set();s.nosh=set()
    def surface(s,name,tex,tint=(1,1,1),rough=1.,snow=0.,emit=0.,bump=1.,metal=0.,skin=0): s.surf[name]=dict(metal=metal,skin=skin,tex=tex,tint=tint,rough=rough,snow=snow,emit=emit,bump=bump)
    def chunk(s,surf,key): return s.chunks.setdefault((surf,key),Mesh())
    def proto(s,name,surf,mesh): s.meshes[name]=(surf,mesh); s.inst.setdefault(name,[])
    def put(s,name,p,R=np.eye(3),sc=1.): s.inst[name].append(np.concatenate([p,quat(R),np.broadcast_to(sc,3)]))
    def solid(s,c,size,yaw=0): s.col.append(np.concatenate([c,quat(Rz(yaw)),np.asarray(size,float)]))
    def light(s,p,color,cd,radius,flick=0.,shadow=1,size=4.): s.lights.append((np.asarray(p,float),color,cd,radius,flick,shadow,size))
    def mark(s,name,p,yaw): s.marks.append((name,np.asarray(p,float),float(yaw)))
class Frame:
    """건물마다 쓰는 자기 좌표. 앞(-Y 쪽 골목)을 보는 방향을 yaw로 돌린다."""
    def __init__(s,o,yaw): s.o=np.asarray(o,float);s.R=Rz(yaw);s.yaw=yaw
    def p(s,*v): return s.o+s.R@A(*v)
