import sys,pickle
from garment import *;from geo import rng
TINT={}
def T(n,tex,tint,rough=1,bump=1): TINT[n]=(tex,tint,rough,bump);return n
T('robe_crimson','silk',(.42,.040,.065),1.55);T('cloak_crimson','hemp',(.46,.040,.060));T('robe_undyed','hemp',(1.02,.93,.78));T('robe_white','hemp',(1.28,1.25,1.18));T('robe_ochre','hemp',(.78,.55,.34));T('robe_green','hemp',(.40,.47,.31));T('robe_skirt','hemp',(.62,.60,.62));T('cord_dark','hemp',(.16,.13,.12))
T('armor_steel','steel',(.62,.64,.68));T('armor_dark','steel',(.34,.35,.38));T('brass','steel',(1.5,1.05,.48),.85);T('leather_red','leather',(.42,.075,.065));T('leather_black','leather',(.10,.09,.09));T('cord_red','hemp',(.60,.06,.06));T('hat_black','hemp',(.075,.07,.07),.8)
T('paper_old','hanji',(.62,.54,.42));T('paper_burnt','char',(1.,.95,.9))
T('robe_indigo','hemp',(.20,.25,.38));T('robe_madder','hemp',(.46,.23,.17));T('robe_ash','hemp',(.50,.45,.39));T('robe_grey','hemp',(.80,.79,.77));T('teeth','hanji',(.80,.72,.58),.75);T('hair','hair',(.040,.033,.030),.95);T('hair2','hair',(.040,.033,.030),.95);T('hairwhite','hair',(.95,.93,.90),1.05);T('plume','hair',(.62,.035,.045))
T('robe_clay','hemp',(.44,.33,.24));T('robe_moss','hemp',(.33,.34,.25));T('robe_dusk','hemp',(.27,.27,.31));T('robe_soot','hemp',(.30,.27,.24));T('robe_rust','hemp',(.40,.21,.14));T('robe_worn','hemp',(.64,.60,.53));T('robe_reed','hemp',(.55,.45,.29));T('rope','hemp',(1.35,1.10,.74));T('bandage','hemp',(.90,.86,.78))     # 포로들의 해진 옷과 줄
class Kit:
    def __init__(s): s.p={}
    def m(s,n): return s.p.setdefault(n,Mesh())
    def add(s,n,V,N,U,F): s.m(n).add(V,N,U,F)
    def obj(s,n,o): V,N,U,F=baked(o);s.add(n,V,N,np.c_[U[:,0],1-U[:,1]] if 0 else U,F)
class Sub:
    """머리를 따라 움직이는 물건을 따로 모은다."""
    def __init__(s,k): s.k=k
    def m(s,n): return s.k.m(n+'~h')
    def add(s,n,*a): s.k.add(n+'~h',*a)
def sl(h,s,R,r1=(8.5,8.5,9.5,11)):
    J=h.J;a,e,w=J['upperarm01.'+s],J['lowerarm01.'+s],J['wrist.'+s];c=J['shoulder01.'+s];a0=a*.55+c*.45+[0,0,-1];d=(w-e)/np.linalg.norm(w-e);return [a0,a,(a+e)/2,e+[0,0,-.6],w+d*1.5],r1
def cutw(h,s,rr=16): J=h.J;e,w=J['lowerarm01.'+s],J['wrist.'+s];d=(w-e)/np.linalg.norm(w-e);return (w+d*.8,d,rr)
def necktop(h): return h.J['neck01'][2]+4.2
def resample(P,N,step=1.4):
    P=np.asarray(P,float);N=np.asarray(N,float);L=np.r_[0,np.cumsum(np.linalg.norm(np.diff(P,axis=0),axis=1))];t=np.linspace(0,L[-1],max(6,int(L[-1]/step)));return [np.stack([np.interp(t,L,Q[:,k]) for k in range(3)],1) for Q in(P,N)]
def collar(K,surf,h,B,name,top,zend,w=5.,yend=9.,under=True,tile=26.,src=None):
    """천의 목둘레선을 그대로 따라가는 깃. 앞에서 엇갈려 허리까지 내려온다."""
    from garment import NECK
    P,N=NECK[src];c=P.mean(0);d=P-[c[0],c[1],P[:,2].min()-6];N=np.where((N*d).sum(1,keepdims=True)<0,-N,N);bk=int(np.argmin(P[:,0]));P=np.roll(P,-bk,0);N=np.roll(N,-bk,0);fr=int(np.argmin(P[:,2]-.02*P[:,0]));bot=P[fr]
    A=(P[:fr+1],N[:fr+1]);Z=(np.r_[P[:1],P[fr:][::-1]],np.r_[N[:1],N[fr:][::-1]])
    if A[0][:,1].mean()>Z[0][:,1].mean(): A,Z=Z,A       # A는 -y쪽, 위로 덮는 깃
    for lay,(p,n),sg in((0,Z,-1),(1,A,1)):
        p=list(p);n=list(n);ye=c[1]+sg*yend
        for t in np.linspace(.08,1 if lay else .35,13):
            q=surf.front(c[0],bot[1]*(1-t)+ye*t,bot[2]*(1-t)+zend*t)
            if q: p.append(q[0]);n.append(q[1])
        p,n=resample(p,n)
        for _ in range(3): n[1:-1]=(n[:-2]+n[1:-1]*2+n[2:])/4;p[1:-1]=(p[:-2]+p[1:-1]*2+p[2:])/4
        ribbon(K.m(name),p,n,w,.32,.40+.45*lay,tile)
def belt(K,surf,B,name,z,w=3.,th=.6,tilt=0,off=.2,slack=4.):
    c=B.slice(z);P=[];N=[]
    for az in np.linspace(0,2*np.pi,57): q=surf.inner((c[0],c[2]),az,z+tilt*np.cos(az));d=np.array([np.cos(az),np.sin(az),0]);P.append(q[0] if q else np.array([c[0],c[2],z])+d*20);N.append(d)
    P=np.array(P);r=np.linalg.norm(P[:,:2]-[c[0],c[2]],axis=1);D=(P[:,:2]-[c[0],c[2]])/r[:,None];r0=r;r=np.minimum(r,1/np.sqrt((D[:,0]/(c[1]+slack))**2+(D[:,1]/(c[3]+slack))**2));P[:,:2]=np.array([c[0],c[2]])+D*r[:,None];k=np.array([.1,.2,.4,.2,.1]);r2=np.convolve(np.r_[r[-3:-1],r,r[1:3]],k,'valid');P[:,:2]=np.array([c[0],c[2]])+(P[:,:2]-[c[0],c[2]])/r[:,None]*np.maximum(r2,r)[:,None]
    ribbon(K.m(name),P,N,w,th,off);return P
def tassel(K,name,p,n,L,r=.35,tail=5.):
    n=np.asarray(n,float);z=np.linspace(0,1,14);P=np.stack([p+n*(.8+.5*np.sin(t*3))+[0,.5*np.sin(t*4),-t*L] for t in z]);tube(K.m(name),P,r,7)
    for _ in range(46): a=rng.random()*6.28;q=P[-1];e=q+[np.cos(a)*.9,np.sin(a)*.9,-tail*rng.uniform(.8,1.05)];tube(K.m(name),[q,(q+e)/2+[np.cos(a)*.5,np.sin(a)*.5,0],e],[.13,.11,.05],3)
def shoes(K,h,name,up=16):
    for s in 'LR':
        f,t=h.J['foot.'+s],h.Jt['foot.'+s];d=t-f;d[2]=0;d/=np.linalg.norm(d);y=np.array([-d[1],d[0],0]);u=np.linspace(0,2*np.pi,25);v=np.linspace(0,1,15);U,V=np.meshgrid(u,v,indexing='ij');w=5.0*np.sin(np.pi*V)**.40;ht=np.interp(V,[0,.25,.45,.7,1],[8,9,6.5,5,3.2]);zz=np.maximum(np.sin(U)*ht,0)
        P=f*[1,1,0]+(V*27-7.5)[...,None]*d+(np.cos(U)*w)[...,None]*y+zz[...,None]*[0,0,1.];grid(K.m(name),P,np.stack([U/3,V],-1),closed_u=True);lathe(K.m(name),[(5.0,4),(5.3,9),(5.6,up),(6.0,up+1)],20,20,c=f*[1,1,0])
def trousers(B,h,name,z1,z0,ea=1.0):
    V=[];
    os=[]
    J=h.J;S=[([J['upperleg01.'+s]+[0,0,2],J['lowerleg01.'+s],J['foot.'+s]+[0,0,z0-J['foot.'+s][2]]],(8.4,7.0,5.8)) for s in 'LR']
    return garment(B,name,[(z1,ea,ea,8,12),(z1-14,ea,ea,8,12),(z1-22,ea,ea,8,12)],S,voxel=1.5,frames=0,core=None,zcut=z0)
# ------------------------------------------------ 네 사람
def under(B,h,K,*a): t=trousers(B,h,'tr',*a);K.obj('robe_white',t);t.modifiers.new('c','COLLISION');t.collision.thickness_outer=.004;t.collision.use_culling=False
def keeper(h,K):
    B=Body(h);B.collider();top=necktop(h);wz=h.J['spine03'][2]-1;c0=B.slice(wz);under(B,h,K,wz-8,9)
    o=garment(B,'po',[(top,.6,.6,6,6),(top-5,1.0,.9,7,9),(top-14,1.7,1.2,0,0),(wz+9,3.4,3.,0,0),(wz+3,2.0,1.6,0,0),(wz-3,2.0,1.6,0,0),(wz-14,3.6,4.2,0,0),(72,6.5,8.,15,21),(29,11,13,20,26)],[sl(h,'L',0,(6.4,6.1,5.8,6.0,6.9)),sl(h,'R',0,(6.4,6.1,5.8,6.0,6.9))],1.12,[cutw(h,'L',10),cutw(h,'R',10)],[(wz-2.2,wz+2.2,1.),(top-4,top,.7)],56,uvtile=26,vn=(5.0,12),shrink=-.085,bend=.05)
    K.obj('robe_white',under_v(B,top,14));K.obj('robe_undyed',o);S=Surf(o);collar(K,S,h,B,'robe_white',top,wz+1.5,4.6,9.5,src=o.name);p=belt(K,S,B,'cord_dark',wz,1.5,1.0,1.);k=np.argmax(p[:,0]);q=p[k]
    for dy,L in((-.9,30),(1.0,36)): tassel(K,'cord_dark',q+[.8,dy,0],[1,0,0],L)
    m=Mesh();lathe(m,[(.01,-1.7),(1.5,-1),(1.7,0),(1.4,1.1),(.01,1.6)],12,10,c=q+[1.2,0,0],R=Ry(90));K.m('cord_dark').merge(m)
    shoes(K,h,'leather_black',14)
def hat(K,H,h):   # 챙 달린 검은 갓
    k=H.k;c=np.array([H.c[0]+.4,0,H.top-5.6*k]);R=h.hR@Ry(-4);cc=H.out(c);r=H.w*1.09+.4
    lathe(K.m('hat_black'),[(r*1.95,-.9),(r*1.6,-.1),(r*1.25,.25),(r*1.02,.35),(r*1.0,1.2),(r*.99,4),(r*.95,6.6),(r*.84,8.6),(r*.6,9.9),(r*.3,10.4),(.01,10.5)],56,26,c=cc,R=R,wob=.012);lathe(K.m('hat_black'),[(r*.98,.1),(r*1.25,-.05),(r*1.6,-.4),(r*1.95,-1.15),(r*1.965,-1.0),(r*1.95,-.9)],56,26,c=cc,R=R,wob=.012);lathe(K.m('cord_dark'),[(r*1.03,.45),(r*1.045,1.1),(r*1.03,2.3),(r*1.01,2.6)],56,26,c=cc,R=R,wob=.012)
def child(h,K):
    B=Body(h);B.collider();top=necktop(h)-.6;wz=h.J['spine03'][2]-1;under(B,h,K,wz-6,8,.8)
    o=garment(B,'po',[(top,.6,.6,5,5),(top-4,.9,.8,5,7),(top-11,1.5,1.1,0,0),(wz+7,3.,2.8,0,0),(wz+2.4,1.7,1.5,0,0),(wz-2.4,1.7,1.5,0,0),(wz-10,3.4,3.8,0,0),(46,6.5,7.5,13,17),(38,7.5,8.5,14,18)],[sl(h,'L',0,(4.7,4.5,4.4,4.6,5.4)),sl(h,'R',0,(4.7,4.5,4.4,4.6,5.4))],.95,[cutw(h,'L',8.5),cutw(h,'R',8.5)],[(wz-1.8,wz+1.8,1.),(top-3,top,.7)],56,uvtile=22,vn=(3.9,9.5),shrink=-.085,bend=.05)
    K.obj('robe_white',under_v(B,top,11,.8));K.obj('robe_green',o);S=Surf(o);collar(K,S,h,B,'robe_white',top,wz+1.5,3.8,7,tile=22,src=o.name);p=belt(K,S,B,'cord_red',wz,1.8,.7,.8);q=p[np.argmax(p[:,0])];tassel(K,'cord_red',q+[.6,.6,0],[1,0,0],15,.3,3);tassel(K,'cord_red',q+[.6,-.8,0],[1,0,0],12,.3,3)
    shoes(K,h,'leather_black',10)
def grandmother(h,K):
    B=Body(h);B.collider();top=necktop(h)-1;wz=h.J['spine03'][2]+2
    s=garment(B,'chima',[(wz+7,1.2,1.2,0,0),(wz+1,1.8,1.8,0,0),(wz-9,4,5,0,0),(55,10,12,20,25),(4,17,18,29,33)],[],1.55,[],[(wz+3,wz+9,1.)],46,uvtile=26,mass=.4,core=None);K.obj('robe_skirt',s);s.modifiers.new('c','COLLISION');s.collision.thickness_outer=.004
    o=garment(B,'jeo',[(top,.6,.6,6,6),(top-5,1.0,.9,7,9),(top-14,1.7,1.2,0,0),(wz+6,3.6,3.2,0,0),(wz-1,2.9,2.7,0,0),(wz-6,2.9,2.7,0,0),(wz-15,5.4,6.,0,0),(wz-27,9.5,10.5,17,22)],[sl(h,'L',0,(5.7,5.4,5.2,5.4,6.2)),sl(h,'R',0,(5.7,5.4,5.2,5.4,6.2))],1.08,[cutw(h,'L',9),cutw(h,'R',9)],[(wz-5.5,wz-1.5,1.),(top-4,top,.7)],56,uvtile=26,vn=(4.9,11.5),shrink=-.08,bend=.05)
    K.obj('robe_white',under_v(B,top,13))
    c=B.slice(wz-3);c=np.array([c[0],c[2]]);neckline(o,30,True);outside(o,s,c,wz-4);neckline(o,14,True);outside(o,s,c,wz-4,rounds=2);K.obj('robe_ochre',o);S=Surf(o);collar(K,S,h,B,'robe_white',top,wz+3,4.8,7.5,src=o.name)
    p=belt(K,S,B,'robe_white',wz-3.5,2.6,.5,1.2);q=p[np.argmax(p[:,0])]
    for sg,L in((-1,27),(1,21)):
        P=[[q[0]+.9+.4*np.sin(t*3)-1.2*t*t,sg*(.7+2.4*t),q[2]-t*L] for t in np.linspace(0,1,12)];ribbon(K.m('robe_white'),P,[[1,sg*.2,.05]]*12,2.5,.25,.5)
    m=Mesh();lathe(m,[(.01,-1.4),(1.5,-.9),(1.8,0),(1.4,.9),(.01,1.3)],14,10,c=q+[1.1,0,0],R=Ry(90)@Rx(20));K.m('robe_white').merge(m);shoes(K,h,'robe_white',9)
def general(h,K,H):
    B=Body(h);B.collider();top=necktop(h)-1;wz=h.J['spine03'][2]-2
    o=garment(B,'po',[(top,.5,.5,6,6),(top-5,1.2,1.4,8,11),(top-14,1.5,1.5,0,0),(wz+8,1.8,1.6,0,0),(wz,1.5,1.3,0,0),(wz-12,2.6,3.,0,0),(70,6.5,8.,16,21),(17,11,13,21,26)],[sl(h,'L',0,(8.2,8.4,8.6,8.8,5.2)),sl(h,'R',0,(8.2,8.4,8.6,8.8,5.2))],1.5,[cutw(h,'L',7),cutw(h,'R',7)],[(wz-3,wz+10,1.),(top-4,top,.8)],48,uvtile=22)
    K.obj('robe_crimson',o);S=Surf(o)
    # 갑옷이 놓일 매끈한 겉면
    az=np.linspace(0,2*np.pi,73)[:-1];Zs=np.arange(48,top-6,3.);RR=[];CC=[]
    for z in Zs:
        c=B.slice(min(z,125)) if z>85 else B.slice(90);e=[];CC.append((c[0],c[2]))
        for q in az:
            r=S.around(CC[-1],q,z);b=np.hypot(r[0][0]-c[0],r[0][1]-c[2]) if r else 20.
            if z>wz+6: s2=B.slice(z);lim=1/np.sqrt((np.cos(q)/(s2[1]+3.4))**2+(np.sin(q)/(s2[3]+3.0))**2);b=lim
            e.append(b)
        f=np.fft.rfft(e);f[6:]=0;RR.append(np.fft.irfft(f,72)+1.3)
    RR=np.array(RR);k=np.array([.2,.6,.2]);RR[1:-1]=RR[:-2]*.2+RR[1:-1]*.6+RR[2:]*.2;CC=np.array(CC)
    def sf(q,z,off=0.):
        z2=np.clip(z,Zs[0],Zs[-1]);i=(q%(2*np.pi))/(2*np.pi)*72;i0=int(i)%72;t=i-int(i);r=[np.interp(z2,Zs,RR[:,j]) for j in(i0,(i0+1)%72)];r=r[0]*(1-t)+r[1]*t+off;return np.array([np.interp(z2,Zs,CC[:,0])+np.cos(q)*r,np.interp(z2,Zs,CC[:,1])+np.sin(q)*r,z])
    def frame(fn,q,z,e=.03): p=fn(q,z);u=fn(q+e,z)-fn(q-e,z);v=fn(q,z+1)-fn(q,z-1);u/=np.linalg.norm(u);n=np.cross(u,v);n/=np.linalg.norm(n);n=n if n@(p-fn(q,z,-5))>0 else -n;v=np.cross(n,u);return p,u,(v if v[2]>0 else -v),n
    def plate(p,u,v,n,w,hh,tilt=7,mat='armor_steel',rv=True):
        tl=np.radians(tilt+rng.normal()*1.5);n2=n*np.cos(tl)+v*np.sin(tl);v2=v*np.cos(tl)-n*np.sin(tl);u2=np.cross(v2,n2);u2=u2 if u2@u>0 else -u2;R=np.stack([u2,v2,n2],1);box(K.m(mat if rng.random()>.14 else 'armor_dark'),p+n*.35,(w,hh,.34),R,.17,30)
        if rv:
            for a in(-.27,.27): box(K.m('cord_red'),p+n*.62+u2*w*a+v2*hh*.27,(.32,1.35,.24),R,.1,20)
            for a in(-.0,): lathe(K.m('armor_steel'),[(.30,0),(.26,.14),(.01,.22)],7,20,c=p+n2*.55+u2*w*a-v2*hh*.30,R=R)
    def band(fn,q0,q1,z,w,mat='leather_red',stud=True,off=.9,n=40):
        P=[];N=[]
        for q in np.linspace(q0,q1,n): p,u,v,nn=frame(fn,q,z);P.append(p);N.append(nn)
        ribbon(K.m(mat),P,N,w,.45,off,20)
        if stud:
            L=np.r_[0,np.cumsum(np.linalg.norm(np.diff(np.array(P),axis=0),axis=1))]
            for s1 in np.arange(1.6,L[-1]-1,3.1): p=np.array([np.interp(s1,L,np.array(P)[:,k]) for k in range(3)]);nn=np.array([np.interp(s1,L,np.array(N)[:,k]) for k in range(3)]);nn/=np.linalg.norm(nn);lathe(K.m('armor_steel'),[(.62,0),(.56,.3),(.3,.52),(.01,.6)],10,20,c=p+nn*(off+.45),R=basis(nn))
    def lame(fn,q0,q1,z0,z1,w=3.9,dz=5.0,hh=6.5,gap=None):
        for j,z in enumerate(np.arange(z0,z1,-dz)):
            P=[fn(q,z) for q in np.linspace(q0,q1,60)];L=np.r_[0,np.cumsum(np.linalg.norm(np.diff(P,axis=0),axis=1))];n=max(1,int(round(L[-1]/w)))
            for i in range(n): q=np.interp((i+.5)*L[-1]/n,L,np.linspace(q0,q1,60));p,u,v,nn=frame(fn,q,z);plate(p+nn*(.18*(i%2)),u,v,nn,L[-1]/n*1.03,hh)
    ztop=top-13.5
    lame(sf,0,2*np.pi,ztop-2,wz+3)
    band(sf,0,2*np.pi,ztop+3.,3.4,n=70);
    for s in(-1,1):                                     # 어깨끈
        P=[];N=[]
        for t in np.linspace(0,1,15): a=np.pi*t;zc=ztop+2;p=np.array([1.5+np.cos(a)*(11.5),s*(12.5-1.5*np.sin(a)),zc+np.sin(a)*(top-zc+.8)]);P.append(p);N.append([np.cos(a),0,np.sin(a)+.1])
        ribbon(K.m('leather_red'),P,N,5.4,.6,.6,20)
        for t in(2,4,6,8,10,12): lathe(K.m('armor_steel'),[(.6,0),(.5,.35),(.01,.55)],10,20,c=np.array(P[t])+np.array(N[t])*1.2,R=basis(np.array(N[t],float)))
    sk=lambda q,z,off=0.: sf(q,z,off+np.clip((wz-z)*.045,0,3)+.4)     # 치마처럼 늘어진 갑옷 네 폭
    for c,w2 in((0,.60),(np.pi/2,.78),(np.pi,.60),(-np.pi/2,.78)):
        lame(sk,c-w2,c+w2,wz-6,60 if abs(np.cos(c))<.5 else 66);zb=(60 if abs(np.cos(c))<.5 else 66)-3.5;band(sk,c-w2-.02,c+w2+.02,zb,5.2)
        for e in(-1,1):
            P=[];N=[]
            for z in np.linspace(wz-3,zb,16): p,u,v,n=frame(sk,c+e*(w2+.02),z);P.append(p);N.append(n)
            ribbon(K.m('leather_red'),P,N,1.7,.45,.9,20)
    band(sf,0,2*np.pi,wz,6.2,'leather_black',False,1.3,70);p,u,v,n=frame(sf,0,wz);R=np.stack([u,v,n],1)
    lathe(K.m('brass'),[(.01,1.3),(1.6,1.2),(2.3,.8),(3.3,.7),(3.7,.3),(3.8,0)],26,20,c=p+n*1.8,R=R)
    for i in range(8): a=i*np.pi/4;lathe(K.m('brass'),[(.55,0),(.45,.4),(.01,.6)],8,20,c=p+n*2.4+u*np.cos(a)*2.75+v*np.sin(a)*2.75,R=R)
    for q in np.linspace(.45,2*np.pi-.45,13): p,u,v,n=frame(sf,q,wz);box(K.m('brass'),p+n*1.85,(2.6,3.4,.35),np.stack([u,v,n],1),.3,20)
    J=h.J
    for s,sg in(('L',-1),('R',1)):                      # 어깨 갑옷과 팔뚝 갑옷
        a,e,w=J['upperarm01.'+s],J['lowerarm01.'+s],J['wrist.'+s];d=(e-a)/np.linalg.norm(e-a);out=np.array([0,sg,0.])-d*(sg*d[1]);out/=np.linalg.norm(out);sd=np.cross(d,out)
        def sh(q,z,off=0.,a=a,d=d,out=out,sd=sd): t=z;r=10.4+off+t*.03+max(0,3-t)*-.8;return a-d*3.5+d*t+(np.cos(q)*out+np.sin(q)*sd)*r+out*.6
        def fr2(q,t): p=sh(q,t);u=sh(q+.05,t)-sh(q-.05,t);u/=np.linalg.norm(u);v=sh(q,t-1)-sh(q,t+1);v/=np.linalg.norm(v);n=np.cross(u,v);n=n if n@(p-a-d*t)>0 else -n;return p,u,v,n
        for t in(1,5.6,10.2,14.8):
            for q in np.linspace(-1.32,1.32,8): p,u,v,n=fr2(q,t);plate(p,u,v,n,3.95,6.3,8)
        for t,wd in((-2.4,2.6),(20.2,5.6)):
            P=[];N=[]
            for q in np.linspace(-1.55,1.55,24): p,u,v,n=fr2(q,t);P.append(p);N.append(n)
            ribbon(K.m('leather_red'),P,N,wd,.5,.7,20)
            if wd>3:
                for i in range(1,23,3): lathe(K.m('armor_steel'),[(.62,0),(.5,.4),(.01,.6)],10,20,c=np.array(P[i])+np.array(N[i])*1.25,R=basis(np.array(N[i])))
        d=(w-e)/np.linalg.norm(w-e);M=basis(d);LL=np.linalg.norm(w-e)
        rad=lambda t:np.interp(t,[0,LL],[8.0,5.3])
        for t in np.arange(8,LL-3,4.3):
            n=11
            for i in range(n): q=(i+.5*(int(t)%2))/n*2*np.pi;nn=M@np.array([np.cos(q),np.sin(q),0]);uu=M@np.array([-np.sin(q),np.cos(q),0]);plate(e+d*t+nn*(rad(t)+.4),uu,-d,nn,2*np.pi*rad(t)/n*1.02,5.4,5,rv=False)
        for t in(5.4,LL-1.6): P=[e+d*t+M@np.array([np.cos(q),np.sin(q),0])*(rad(t)+.5) for q in np.linspace(0,6.283,25)];ribbon(K.m('leather_red'),P,[M@np.array([np.cos(q),np.sin(q),0]) for q in np.linspace(0,6.283,25)],2.4,.5,.4,20)
    # 목도리깃
    P=[];N=[];c=B.slice(top-1);
    for q in np.linspace(.35,2*np.pi-.35,30): P.append([c[0]+np.cos(q)*9.2,np.sin(q)*9.2,top-.5-1.5*np.cos(q)]);N.append([np.cos(q),np.sin(q),.5])
    ribbon(K.m('leather_black'),P,N,5.5,.5,.4,20)
    # 투구
    K=Sub(K)
    k=H.k;hc=H.out([H.c[0]+.2,0,H.top-6.3*k]);R=h.hR;r=H.w*1.10+1.0;m=K.m('armor_steel');dome=[(r*1.12,0),(r*1.13,.4),(r*1.12,2.4),(r*1.09,5),(r*1.0,8.4),(r*.80,11.6),(r*.50,14),(r*.22,15.4),(r*.13,16.0)]
    sx=lambda q:1.14 if 0 else 1.
    def el(pr,seg,surf): t=Mesh();lathe(t,pr,seg,30);v,n,u,f=t.arrays();v=v*[1.17,1,1];n=n/[1.17,1,1];n/=np.linalg.norm(n,axis=1,keepdims=True);K.m(surf).add(v@R.T+hc,n@R.T,u,f)
    el(dome,48,'armor_dark');el([(r*1.15,-.9),(r*1.19,-.4),(r*1.19,2.9),(r*1.15,3.3),(r*1.12,3.2)],56,'armor_steel');el([(r*1.20,2.2),(r*1.215,2.55),(r*1.20,2.9)],56,'brass');el([(r*1.20,-.5),(r*1.215,-.1),(r*1.20,.3)],56,'brass')
    pt=lambda q,z,off=0.: np.array([np.cos(q)*1.17,np.sin(q),0])*(np.interp(z,[p[1] for p in dome[1:]],[p[0] for p in dome[1:]])+off)+[0,0,z]
    for i in range(8):
        q=i*np.pi/4;P=[pt(q,z,.1) for z in np.linspace(3,15.6,12)];N=[np.array([np.cos(q),np.sin(q),.2+.09*z]) for z in np.linspace(3,15.6,12)];t=Mesh();ribbon(t,P,N,np.linspace(2.2,.9,12),.35,.1,20);K.m('armor_steel').merge(t,R,hc)
        for z in np.linspace(4.5,13,6): p=pt(q,z,.5);n=np.array([np.cos(q),np.sin(q),.09*z+.1]);n/=np.linalg.norm(n);t=Mesh();lathe(t,[(.42,0),(.36,.26),(.01,.4)],8,20,c=p+n*.1,R=basis(n));K.m('brass').merge(t,R,hc)
    for q in np.linspace(0,2*np.pi,25)[:-1]: n=np.array([np.cos(q),np.sin(q),0]);t=Mesh();lathe(t,[(.42,0),(.36,.28),(.01,.42)],8,20,c=np.array([np.cos(q)*1.17,np.sin(q),0])*r*1.19+[0,0,1.2],R=basis(n));K.m('armor_steel').merge(t,R,hc)
    t=Mesh();u=np.linspace(-1.05,1.05,31);v=np.linspace(0,1,7)
    for up in(0,.35): P=np.array([[np.array([np.cos(q)*1.17,np.sin(q),0])*(r*1.17+w*3.4*np.cos(q*1.35)**.7)+[0,0,-.2-w*w*1.3+up] for w in v] for q in u]);grid(t,P,np.stack(np.meshgrid(u,v,indexing='ij'),-1)*.4,flip=(up==0))
    K.m('armor_steel').merge(t,R,hc)
    t=Mesh();lathe(t,[(2.1,15.2),(2.3,16),(1.5,16.6),(1.1,17.4),(1.7,18.2),(1.1,19),(.7,21),(.62,24),(.9,24.6),(.01,25.2)],18,20);K.m('brass').merge(t,R,hc)
    def nk(q,z,off=0.): return R@(np.array([np.cos(q)*1.17,np.sin(q),0])*(r*1.12+(-z)*.20+off)+[0,0,z])+hc
    for q0,q1 in((1.12,2.25),(2.32,3.96),(4.03,5.16)):
        for z in(-3.0,-7.3,-11.6):
            P=[nk(q,z) for q in np.linspace(q0,q1,40)];L=np.r_[0,np.cumsum(np.linalg.norm(np.diff(P,axis=0),axis=1))];n=int(round(L[-1]/3.4))
            for i in range(n): q=np.interp((i+.5)*L[-1]/n,L,np.linspace(q0,q1,40));p,u,v,nn=frame(nk,q,z);plate(p,u,v,nn,L[-1]/n*1.03,5.9,6)
        band(nk,q0,q1,-15.6,3.2,off=.7,n=20)
        for q in(q0,q1): fr=[frame(nk,q,z) for z in np.linspace(-1,-15.6,9)];ribbon(K.m('leather_red'),[f[0] for f in fr],[f[3] for f in fr],1.4,.45,.8,20)
    from hair import Head
    X=Head(h,9);b=np.array([H.c[0]+.2,0,H.top-6.3*k])
    for _ in range(620):                              # 붉은 술
        a=X.r.random()*6.283;q=X.r.random()**.6;L=X.r.uniform(20,31);d=np.array([-.75-.35*q*np.cos(a),q*np.sin(a)*.62,.0]);t=np.linspace(0,1,9)[:,None];P=b+[0,0,23.6]+np.array([np.cos(a),np.sin(a),0])*.5+[0,0,1]*(6.5*t*(1-t*.2))*(1-.5*q)*1.0+d*t**.8*7.5+np.array([0,0,-1])*L*t**2.1;X.strand(P,.075,3,.5)
    v,n,u,f=X.m.arrays();K.add('plume',(v)@h.hR.T+h.ht,n@h.hR.T,u,f)
    K=K.k
    # 망토
    hb=Mesh();qs=np.linspace(0,2*np.pi,49);zz=np.linspace(50,ztop+4,24);grid(hb,np.array([[sf(q,z,2.6+(np.clip((wz-z)*.045,0,3) if z<wz else 0)) for z in zz] for q in qs]),np.zeros((49,24,2)),closed_u=True);v,_,_,f=hb.arrays();co=obj('ac',v,f);co.modifiers.new('c','COLLISION');co.collision.thickness_outer=.01
    for s in 'LR':
        a,e=J['upperarm01.'+s],J['lowerarm01.'+s];hb=Mesh();tube(hb,[a+(a-e)*.12+[0,0,1],a,(a+e)/2,e],[9,12.6,12.6,10.5],20);v,_,_,f=hb.arrays();co=obj('as',v,f);co.modifiers.new('c','COLLISION');co.collision.thickness_outer=.008
    nu,nv=70,84;tt=np.linspace(-1,1,nu);G=np.zeros((nu,nv,3));UV=np.zeros((nu,nv,2))
    for i,t in enumerate(tt):
        an=np.pi+t*1.85;top3=np.array([2.+np.cos(an)*13.2,np.sin(an)*21.5,top-2.6+1.5*np.cos(t*3)])
        for j in range(nv): w=j/(nv-1);G[i,j]=top3+np.array([np.cos(an)*(7+20*w)*min(1,w*6),np.sin(an)*(5+11*w)*min(1,w*6),-w*118]);G[i,j,:2]+=np.array([np.cos(an),np.sin(an)])*2.6*np.sin(t*21)*w;UV[i,j]=(t*3.2,w*4.4)
    F=[[i*nv+j,(i+1)*nv+j,(i+1)*nv+j+1,i*nv+j+1] for i in range(nu-1) for j in range(nv-1)];ck=obj('cloak',G.reshape(-1,3),F,(np.c_[UV.reshape(-1,2)[:,0],1-UV.reshape(-1,2)[:,1]],F));g=ck.vertex_groups.new(name='pin');[g.add([i*nv+j],1,'REPLACE') for i in range(nu) for j in(0,1)]
    c=ck.modifiers.new('cloth','CLOTH');s=c.settings;s.quality=6;s.mass=.45;s.tension_stiffness=s.compression_stiffness=16;s.bending_stiffness=1.2;s.air_damping=1.5;s.vertex_group_mass='pin';c.collision_settings.distance_min=.006;c.point_cache.frame_end=60;sc=bpy.context.scene;sc.frame_end=60
    for fr in range(1,61): sc.frame_set(fr)
    bpy.context.view_layer.objects.active=ck;bpy.ops.object.modifier_apply(modifier='cloth');q=ck.modifiers.new('k','SOLIDIFY');q.thickness=.005;K.obj('cloak_crimson',ck)
    P=G[:,0]+[0,0,.6];N=np.stack([np.cos(np.pi+tt*1.85),np.sin(np.pi+tt*1.85),np.full(nu,.9)],1);ribbon(K.m('leather_red'),P,N,3.4,.6,.3,20)
    for i in(2,-3): lathe(K.m('brass'),[(2.2,0),(2.1,.5),(1.2,1.0),(.01,1.2)],18,20,c=P[i]+N[i]*.8,R=basis(N[i]))
    # 허리에 찬 칼
    hd=J['wrist.L']+(h.Jt['wrist.L']-J['wrist.L'])*.8;ax=np.array([.80,-.10,.42]);ax/=np.linalg.norm(ax);g0=hd-[0,0,4.6];t=np.linspace(0,1,24)[:,None];cv=np.cross(ax,[0,1.,0]);cv=cv*np.sign(cv[2]);P=g0-ax*4-ax*t*84+cv*(4*4.*t*(t-1))*-1*.0-np.array([0,0,1])*0+cv*7*(t**2);
    N=np.tile(np.array([0,-1.,0]),(24,1));sd=Mesh();ribbon(sd,P,N,np.linspace(4.6,3.6,24),2.2,-1.1,20);K.m('leather_red').merge(sd)
    for i,wd in((0,3.2),(5,1.8),(13,1.8),(23,3.4)): j=min(i,22);sd=Mesh();dd=P[j+1]-P[j];dd/=np.linalg.norm(dd);ribbon(sd,[P[i]-dd*wd/2,P[i],P[i]+dd*wd/2],N[:3],5.0-i*.045,2.7,-1.35,20);K.m('brass').merge(sd)
    Hn=[g0-ax*3.4+ax*x for x in np.linspace(0,21,12)];tube(K.m('leather_black'),Hn,[1.45,1.5,1.45,1.4,1.4,1.4,1.4,1.4,1.45,1.5,1.6,1.65],12,20);M=basis(ax,cv);lathe(K.m('brass'),[(.01,-.4),(4.1,-.35),(4.3,0),(4.1,.35),(.01,.4)],26,20,c=g0-ax*3.6,R=M);lathe(K.m('brass'),[(1.7,-1),(2.1,0),(1.9,1.2),(.01,1.9)],16,20,c=Hn[-1],R=M)
    for i in range(1,11): lathe(K.m('cord_red'),[(1.5,-.35),(1.66,0),(1.5,.35)],12,20,c=Hn[i],R=M)
    shoes(K,h,'leather_black',30)
def dressed(name,cast_=None):
    from cast import cast;from faces import head_hands,SHORT;from hair import groom
    c=(cast_ or cast())[name];s=SHORT[name];reset();h=Human(c['T'],c['pose'],c.get('head',1.));K=Kit();hh=head_hands(h,s,c,0);O,H=groom(h,s)
    if s=='general': general(h,K,H)
    elif s=='keeper': keeper(h,K);hat(Sub(K),H,h)
    elif s in('grandmother','woman'): grandmother(h,K)
    elif s in('youth','elder'): keeper(h,K)
    else:
        child(h,K);t=O.pop('_tie');q=Sub(K);lathe(q.m('cord_red'),[(.01,-1.4),(1.4,-1),(1.6,0),(1.4,1),(.01,1.4)],14,10,c=t)
        for sg in(-1,1): ribbon(q.m('cord_red'),[t+[-.6,sg*(.3+a*1.6),-a*9] for a in np.linspace(0,1,8)],[[-1,0,0]]*8,1.6,.2,.3,20)
    # 얼굴의 움직임: 눈을 감은 얼굴과 입을 벌린 얼굴을 따로 만들어 그 차이를 정점에 적는다
    from hair import lashes
    from scipy.spatial import cKDTree
    T0=c['T'];Tb={k:v for k,v in T0.items() if 'opened-up' not in k};X='expression/units/asian/'
    for d in('left','right'): Tb[X+f'eye-{d}-closure']=1.
    Tm=dict(T0);Tm[X+'mouth-open']=1.
    hb,hm=[Human(t,c['pose'],c.get('head',1.)) for t in(Tb,Tm)]
    def skinv(q):
        V,UV,f,ft=q.part(lambda c3,u:u[:,0]>.60);o=obj('q',V,f);m=o.modifiers.new('s','SUBSURF');m.levels=m.render_levels=1;e=o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh();v=np.zeros(len(e.vertices)*3);e.vertices.foreach_get('co',v);bpy.data.objects.remove(o);return v.reshape(-1,3)*[100,-100,100]
    A0,A1,A2=skinv(h),skinv(hb),skinv(hm);kd=cKDTree(A0);G=base()[4];bi=np.unique(base()[2][G=='body']);kw=cKDTree(h.V[bi])
    def mot(V,root=None,rigid=None):
        r=V if root is None else root;_,i=kd.query(r);M=np.zeros((len(V),7),'f4');M[:,:3]=(A1-A0)[i];M[:,3:6]=(A2-A0)[i]
        d,j=kw.query(r,k=4);w=1/(d+.05);M[:,6]=(h.hw[bi][j]*w).sum(1)/w.sum(1)
        if rigid is not None: M[:,:6]=0;M[:,6]=rigid
        return M
    P=[];MO=[]
    for q in hh: P.append(q);MO.append(mot(q[1],None,1. if q[0]=='eye' else None))
    l0,l1,l2=[lashes(q,s) for q in(h,hb,hm)];assert len(l0[0])==len(l1[0])==len(l2[0]);z=mot(l0[0]);z[:,:3]=l1[0]-l0[0];z[:,3:6]=l2[0]-l0[0];P.append(('hair',)+l0);MO.append(z)
    for g in('helper-upper-teeth','helper-lower-teeth'):
        f=base()[2][G==g];i,v=np.unique(f,return_inverse=True);v=v.reshape(-1,4);f3=np.concatenate([v[:,[0,1,2]],v[:,[0,2,3]]]);p=h.V[i];n=p-p.mean(0);n/=np.linalg.norm(n,axis=1,keepdims=True);z=mot(p,None,1.);z[:,3:6]=hm.V[i]-p;P.append(('teeth',p,n,p[:,1:]*.05,f3));MO.append(z)
    RN={'woman':{'robe_ochre':'robe_indigo','robe_skirt':'robe_madder'},'youth':{'robe_undyed':'robe_ash'},'elder':{'robe_undyed':'robe_grey'}}.get(s,{})
    for n,m in K.p.items():
        if m.v: a=m.arrays();b=n.split('~')[0];P.append((RN.get(b,b),)+a);MO.append(mot(a[0],None,1. if '~h' in n else 0.))
    for n,v in O.items():
        if n[0]!='_': P.append((n,)+v);MO.append(mot(v[0],H.roots[n]))
    pivot=h.J['neck02'];pickle.dump(dict(M=MO,pivot=pivot),open(f'motion_{s}.pkl','wb'));return h,P
if __name__=='__main__':
    from faces import *;import pickle,time
    for n in SHORT:
        s=SHORT[n]
        if len(sys.argv)>1 and s not in sys.argv[1:]: continue
        t0=time.time();h,P=dressed(n);pickle.dump(P,open(f'npc_{s}.pkl','wb'));reset();M={}
        def mt(k):
            if k not in M:
                if k in TINT: M[k]=bmat(k,TINT[k][0],0,TINT[k][1])
                else: M[k]=bmat(k,k,0 if k=='eye' else .25)
                if 'armor' in k or k=='brass': M[k].node_tree.nodes['Principled BSDF'].inputs['Metallic'].default_value=.85
            return M[k]
        show(P,mt);e=h.eyes()[0][0];z=e[2];H_=z+12;studio([(s+'_b',(300,-95,H_*.62),(2,0,H_*.52),36),(s+'_c',(e[0]+92,-30,z+2),(e[0]-9,0,z-9),32)],28,480,640);print(s,'초',round(time.time()-t0),'삼각형',sum(len(p[4]) for p in P),flush=True)
