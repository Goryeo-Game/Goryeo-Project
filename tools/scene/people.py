from geo import *
def head(S,F,k,z,sc=1.,hair='hair',old=False,lean=0.):
    c=A(3+lean,0,z);u=np.linspace(0,2*np.pi,41);w=np.linspace(0,np.pi,33);U,W=np.meshgrid(u,w,indexing='ij')
    d=np.stack([np.cos(U)*np.sin(W),np.sin(U)*np.sin(W),np.cos(W)],-1);x,y,zz=d[...,0],d[...,1],d[...,2];g=lambda cy,cz,sy,sz:np.exp(-((y-cy)/sy)**2-((zz-cz)/sz)**2)*(x>0)
    r=np.ones(U.shape);r+=.26*g(0,-.20,.13,.17)+.10*g(0,.02,.09,.22)-.10*(g(.36,.06,.17,.10)+g(-.36,.06,.17,.10))+.05*g(0,.26,.5,.10)+.07*g(0,-.55,.22,.06)+.05*g(0,-.68,.22,.05)-.05*g(0,-.61,.3,.03)+.06*(g(.5,-.22,.2,.2)+g(-.5,-.22,.2,.2))+.09*g(0,-.86,.25,.13)
    r-=.05*(zz<-.3)*np.abs(y)
    P=d*r[...,None]*A(9.3,7.5,11.6)*sc;P[...,0]-=np.clip(-zz-.55,0,1)*(x<0)*3
    m=Mesh();grid(m,P+c,np.stack([U*.3,W*.3],-1),closed_u=True,flip=True)
    for s in(-1,1): tube(m,[c+A(-.5,s*7.2*sc,3*sc),c+A(-1.5,s*8.6*sc,1*sc),c+A(0,s*7.6*sc,-3.4*sc)],[1.2,1.9,1.1],6)
    tube(m,[c+A(-3.5,0,-19*sc),c+A(-2.5,0,-7*sc)],[5.2*sc,4.8*sc],10);S.chunk('skin',k).merge(m,F.R,F.o)
    e=Mesh()
    for s in(-1,1):
        tube(e,[c+A(8.05,s*4.1,1.0)*sc,c+A(8.6,s*2.8,.55)*sc,c+A(8.6,s*1.6,.7)*sc],[.18,.42,.2],5);tube(e,[c+A(7.9,s*4.6,3.3)*sc,c+A(9.0,s*2.9,3.9)*sc,c+A(9.35,s*1.4,3.4)*sc],[.15,.42,.25],5)
    tube(e,[c+A(8.2,-2.0,-7.1)*sc,c+A(9.25,0,-7.0)*sc,c+A(8.2,2.0,-7.1)*sc],[.1,.25,.1],5);S.chunk('clothdark',k).merge(e,F.R,F.o)
    m=Mesh();hx=P*1.075;hair_line=.40-.55*np.clip(-x+.18,0,1)*1.9;mask=np.clip((zz-hair_line)*9,0,1)[...,None];Q=P*.93*(1-mask)+hx*mask+c;grid(m,Q,np.stack([U*.6,W*.6],-1),closed_u=True,flip=True);S.chunk(hair,k).merge(m,F.R,F.o)
    return c
def robe(S,F,k,cloth,zs,fold=7,seed=0,lean=lambda z:0.,ph=0.):
    """zs: (높이, 앞뒤 반지름, 좌우 반지름)"""
    zs=np.array(zs,float);t=np.linspace(0,1,46);h=np.interp(t,np.linspace(0,1,len(zs)),zs[:,0]);a=np.interp(h,zs[:,0][::-1],zs[:,1][::-1]);b=np.interp(h,zs[:,0][::-1],zs[:,2][::-1]);u=np.linspace(0,2*np.pi,85);U,HH=np.meshgrid(u,h,indexing='ij')
    drop=np.clip((zs[:,0].max()-HH)/zs[:,0].max(),0,1)**1.7;f=1+drop*(.085*np.sin(U*fold+ph+1.3*np.sin(U*2+seed)+HH*.012)+.045*np.sin(U*(fold*2+1)+seed*2-HH*.02))+.014*np.sin(HH*.33+U*3+seed)
    P=np.stack([np.cos(U)*a*f+np.vectorize(lean)(HH),np.sin(U)*b*f,HH+drop*1.4*np.sin(U*fold+seed)],-1);m=Mesh();grid(m,P,np.stack([U/6.283*3,-HH/45],-1),closed_u=True,flip=True);S.chunk(cloth,k).merge(m,F.R,F.o)
def sleeve(S,F,k,cloth,s,sh,el,ha,r=(6.6,7.4,9.6),seed=0):
    p=[A(sh[0],sh[1]*.62,sh[2]+3.5),A(*sh)*.5+A(*el)*.5+A(-1,s*1.5,0),A(*el),A(*el)*.45+A(*ha)*.55+A(0,0,-2.5),A(*ha)];q=np.array(p);t=np.linspace(0,1,15);pts=np.stack([np.interp(t,np.linspace(0,1,5),q[:,i]) for i in range(3)],1);rad=np.interp(t,[0,.07,.5,1],(.4,r[0],r[1],r[2]))*(1+.05*np.sin(t*31+seed));m=Mesh();tube(m,pts,rad,16,45);S.chunk(cloth,k).merge(m,F.R,F.o)
    m=Mesh();d=pts[-1]-pts[-2];d/=np.linalg.norm(d);tube(m,[pts[-1]-d*3,pts[-1]+d*1.5,pts[-1]+d*6,pts[-1]+d*8],[3.2,3.8,3.1,1.2],9);S.chunk('skin',k).merge(m,F.R,F.o)
def ring(S,F,k,surf,z,a,b,r,x=0.,tilt=0):
    m=Mesh();tube(m,[(x+np.cos(q)*a,np.sin(q)*b,z+np.cos(q)*tilt) for q in np.linspace(0,2*np.pi,37)],r,7,30);S.chunk(surf,k).merge(m,F.R,F.o)
def collar(S,F,k,surf,z0,z1,w=2.0,lean=lambda z:0.,dep=11.5):
    za=[96,104,112,130,142,147,151];aa=[15.5,15,15,14.8,12.9,9.8,5.8];bb=[20,19,19.5,22,20,13.5,6.6]
    for s in(1,-1):
        m=Mesh();P=[]
        for q,z in zip(np.linspace(0,1,14),np.linspace(z0+.6,z1,14)):
            y=s*(5.9-q*(11.5 if s>0 else 8.)) ;av,bv=np.interp(z,za,aa),np.interp(z,za,bb);P.append((lean(z)+av*np.sqrt(max(1-(y/bv)**2,0.05))+(.9 if s>0 else 1.5),y,z))
        tube(m,P,w*.82,7,30);S.chunk(surf,k).merge(m,F.R,F.o)
def feet(S,F,k,surf='straw'):
    for s in(-1,1): m=Mesh();u=np.linspace(0,2*np.pi,17);v=np.linspace(0,1,9);U,V=np.meshgrid(u,v,indexing='ij');w=4.6*np.sin(np.pi*np.clip(V*.94+.03,0,1))**.45;grid(m,np.stack([V*25-7,np.cos(U)*w+s*8,np.maximum(np.sin(U)*5+2.5,0)],-1),np.stack([U/6,V],-1),closed_u=True);S.chunk(surf,k).merge(m,F.R,F.o)
def lathed(S,F,k,surf,prof,c,seg=24,R=np.eye(3),wob=0): m=Mesh();lathe(m,prof,seg,40,c=c,R=R,wob=wob);S.chunk(surf,k).merge(m,F.R,F.o)
def scaled(F,s): G=type(F)(F.o,F.yaw);G.R=F.R*s;return G
def person(S,F,kind,k):
    k='npc_'+k
    if kind=='general':
        robe(S,F,k,'clothindigo',[(151,5,6),(147,9,13),(142,11,20),(130,13,21),(104,12.5,17.5),(98,13,18),(60,17,22),(26,19,24)],7,1)
        for s in(-1,1): sleeve(S,F,k,'clothindigo',s,(0,s*20,141),(-2,s*28,114),(13,s*24,98) if s>0 else (12,s*20,106),(7.4,7.2,6.2),s)
        ir=S.chunk('iron',k);re=S.chunk('hempred',k)       # 미늘 갑옷
        for j,z in enumerate(np.arange(137,44,-6.6)):
            a=np.interp(z,[44,98,130,140],[20.5,14.6,15.0,13]);b=np.interp(z,[44,98,130,140],[25.5,19.6,22.6,20.5]);n=int(2*np.pi*np.sqrt((a*a+b*b)/2)/5.2)
            for i in range(n):
                q=(i+.5*(j%2))/n*2*np.pi
                if z<94 and abs(np.cos(q))<.16: continue
                nn=A(np.cos(q)/a,np.sin(q)/b,0);y=np.degrees(np.arctan2(nn[1],nn[0]));box(ir,F.p(np.cos(q)*a,np.sin(q)*b,z),(1.1,4.8,8),F.R@Rz(y)@Ry(-9),.35,30)
        ring(S,F,k,'hempred',99,15.6,20.6,2.4);ring(S,F,k,'hempred',42,21,26,1.5)
        for s in(-1,1):
            for j in range(4): 
                for i in range(5): box(ir,F.p(-5+i*4.6-2,s*(24+j*2.1-abs(i-2)*.6),142-j*6.6),(4.4,1.1,7.6),F.R@Rx(s*(18+j*2)),.35,30)
        head(S,F,k,164);lathed(S,F,k,'iron',[(10.6,-1),(10.9,1),(10.7,5),(9.3,10),(6,14),(2.4,16),(1.5,20),(.01,25)],(2,0,168));ring(S,F,k,'hempred',168,11.6,10.6,1.1,2)
        for j in range(3):
            for i in range(11): q=np.radians(70+i*22);r=11+j*1.4;box(ir,F.p(2+np.cos(q)*r,np.sin(q)*(r-1),164-j*5.4),(1,4.4,6.4),F.R@Rz(np.degrees(q))@Ry(-12),.3,30)
        beam(S.chunk('wood',k),F.p(20,-27,104),F.p(-52,-31,72),2.6,4.6,.8,40);beam(S.chunk('hempred',k),F.p(20,-27,104),F.p(37,-26,111.5),2.8,3.6,.9,30);lathed(S,F,k,'iron',[(.01,-1),(4.4,-.8),(4.4,.8),(.01,1)],(20.5,-27,104.2),14,R=Ry(68))
        feet(S,F,k,'clothdark')
    elif kind=='grandmother':
        G=scaled(F,.90);le=lambda z:max(z-88,0)*.30;robe(S,G,k,'clothbrown',[(104,14,17),(98,16.5,19),(70,21,24),(36,25,28),(5,27.5,30.5)],10,3,lean=lambda z:max(z-88,0)*.30)
        robe(S,G,k,'clothwhite',[(151,5.5,6.5),(147,9,13),(141,12,19),(126,14.5,20.5),(108,16,20),(96,18,22)],6,5,lean=le);collar(S,G,k,'clothbrown',151,112,1.7,le,11)
        for s in(-1,1): sleeve(S,G,k,'clothwhite',s,(16,s*18,139),(17,s*26,114),(35,s*5,106),(7,8,9.6),s+2)
        ring(S,G,k,'clothbrown',109,17,21,1.3,6.5);head(S,G,k,163,.97,'hairwhite',lean=20);lathed(S,G,k,'hairwhite',[(.01,-5),(4,-3.5),(5.4,0),(4,3.6),(.01,5)],(12,0,160),14);feet(S,G,k)
        robe(S,G,k,'hemp',[(153,8.5,9.5),(149,13,16),(142,16,23),(130,17.5,24.5),(119,18.5,24.5)],5,9,lean=le,ph=1.)
    elif kind=='keeper':
        robe(S,F,k,'clothbrown',[(151,5.5,6.5),(147,9.5,14),(142,12.5,20.5),(130,14.5,22),(104,14.5,19),(98,15.5,20),(74,19,23.5),(58,20.5,25)],7,2);robe(S,F,k,'clothwhite',[(66,15,20),(40,14.5,20.5),(18,12.5,19),(10,10,16)],5,4)
        collar(S,F,k,'clothwhite',151,112,1.8);ring(S,F,k,'clothdark',101,16,20.5,1.9)
        sleeve(S,F,k,'clothbrown',1,(0,20,141),(3,29,115),(30,16,112),(7.2,8,8.6),1);sleeve(S,F,k,'clothbrown',-1,(0,-20,141),(-4,-29,114),(10,-25,94),(7.2,8,8.6),4)
        head(S,F,k,164);lathed(S,F,k,'clothdark',[(9.9,-2),(10.3,1),(10,6),(8.6,11),(5,14.5),(.01,15.5)],(1.6,0,167),wob=.02);lathed(S,F,k,'clothdark',[(.01,-3),(3.4,-1.5),(3.2,3),(.01,5)],(0,0,184),12);feet(S,F,k)
        for q in(0,1): m=Mesh();tube(m,[(16,9+q*3,100),(18,9.5+q*3,90),(17.5,10+q*4,80-q*5)],[.7,.8,1.3],6);S.chunk('iron',k).merge(m,F.R,F.o)
    else:
        G=scaled(F,.68);robe(S,G,k,'clothgreen',[(150,5.5,6.5),(146,10,13),(140,13,18.5),(126,15,20),(104,15,18.5),(98,16,19.5),(76,20,23),(62,21.5,25)],6,6);robe(S,G,k,'clothwhite',[(70,16,20),(42,15.5,21),(18,14,20),(9,11,17)],5,8)
        collar(S,G,k,'clothwhite',150,112,1.9);ring(S,G,k,'hempred',101,16.5,20,1.8);head(S,G,k,165,1.19)
        for s in(-1,1): sleeve(S,G,k,'clothgreen',s,(0,s*18,138),(3,s*25,114),(23,s*(7 if s>0 else 5),109),(7,8,9),s+7);lathed(S,G,k,'hair',[(.01,-4.6),(4,-3),(5,0),(4,3.2),(.01,4.6)],(0,s*8.5,177),12);ring_c=0
        feet(S,G,k)
def walker(S):
    m=Mesh()
    z=[(3,24),(40,20),(98,15),(128,20),(142,18),(149,7),(153,5.4),(156,8),(164,9.4),(173,8),(177,.01)];lathe(m,[(r,h) for h,r in z],14,50,wob=.03);lathe(m,[(15,169),(9,171.5),(7,180),(.01,182)],14,40);S.proto('walker','clothdark',m)
