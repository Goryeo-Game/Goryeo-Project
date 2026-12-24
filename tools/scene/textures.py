import numpy as np
from scipy.spatial import cKDTree
from scipy import ndimage as nd
from PIL import Image
N=1024
rng=np.random.default_rng(7)
fy=np.fft.fftfreq(N)[:,None]*N; fx=np.fft.rfftfreq(N)[None,:]*N
def noise(beta=1.0,lo=1,hi=512,sx=1,sy=1):
    """periodic spectral noise, normalised to 0..1; sx/sy stretch"""
    k=np.sqrt((fx*sx)**2+(fy*sy)**2); k[0,0]=1
    amp=np.where((k>=lo)&(k<=hi),k**-(beta+0.0),0); amp[0,0]=0
    s=np.fft.rfft2(rng.standard_normal((N,N)))*amp
    a=np.fft.irfft2(s,s=(N,N)); a=(a-a.mean())/a.std()
    return np.clip(a*0.2+0.5,0,1)
def ss(a,b,x): t=np.clip((x-a)/(b-a),0,1); return t*t*(3-2*t)
def lerp(a,b,t): return a+(b-a)*t[...,None]
C=lambda *c: np.array(c,float)
def voronoi(n,jx=1.0,jy=1.0):
    p=rng.random((n,2))*N
    P=np.concatenate([p+np.array([i,j])*N for i in(-1,0,1) for j in(-1,0,1)])
    idx=np.tile(np.arange(n),9)
    yy,xx=np.mgrid[0:N,0:N]
    q=np.stack([xx.ravel(),yy.ravel()],1)
    d,i=cKDTree(P*[jx,jy]).query(q*[jx,jy],k=2,workers=-1)
    return d[:,0].reshape(N,N),d[:,1].reshape(N,N),idx[i[:,0]].reshape(N,N)
SMALL={'hair','steel','leather','silk','giwa','hanji','hemp','onggi','snow','rock'}
def save(name,alb,h,rough,strength):
    gx=(np.roll(h,-1,1)-np.roll(h,1,1))*.5*strength; gy=(np.roll(h,-1,0)-np.roll(h,1,0))*.5*strength
    l=np.sqrt(gx*gx+gy*gy+1); n=np.stack([-gx/l,-gy/l,1/l],-1)*.5+.5
    a=np.dstack([np.clip(alb,0,1),np.clip(h,0,1)]); m=np.dstack([n,np.clip(rough,0.05,1)])
    for q,k in((a,'A'),(m,'N')):
        if name in SMALL: q=q.reshape(512,2,512,2,4).mean((1,3))
        Image.fromarray((q*255).astype('u1'),'RGBA').save(f'tex/{name}_{k}.png')
def strands(n,lmin,lmax,ang,spread,w=1):
    import cairocffi as cairo
    s=cairo.ImageSurface(cairo.FORMAT_A8,N,N); c=cairo.Context(s); 
    for _ in range(n):
        x,y=rng.random(2)*N; L=rng.uniform(lmin,lmax); a=ang+rng.normal()*spread
        dx,dy=np.cos(a)*L,np.sin(a)*L; v=rng.uniform(.35,1)
        c.set_source_rgba(1,1,1,v); c.set_line_width(rng.uniform(.6,1.6)*w)
        for ox in(-N,0,N):
            for oy in(-N,0,N):
                if -L<x+ox<N+L and -L<y+oy<N+L:
                    c.move_to(x+ox,y+oy); c.curve_to(x+ox+dx*.3+rng.normal()*2,y+oy+dy*.3,x+ox+dx*.7,y+oy+dy*.7+rng.normal()*2,x+ox+dx,y+oy+dy); c.stroke()
    b=np.frombuffer(s.get_data(),'u1').reshape(N,s.get_stride())[:,:N].astype(float)/255
    return b
big=noise(1.6,1,24); mid=noise(1.2,6,120); fine=noise(.5,60,512)
# --- 흙벽
st=strands(2600,10,46,0,1.6)
d1,d2,_=voronoi(60); crack=1-ss(0.6,3.2,d2-d1+ (mid-.5)*22); crack*=ss(.45,.62,noise(1.4,2,30))
h=.55+.22*(big-.5)+.18*(mid-.5)+.10*(fine-.5)+.06*st-.35*crack
alb=lerp(C(.36,.27,.18),C(.50,.39,.27),ss(.3,.7,big*.6+mid*.4)); alb=lerp(alb,C(.62,.52,.34),st*.45); alb*= (1-.55*crack)[...,None]*(0.88+.24*fine)[...,None]
save('mudwall',alb,h,.93-.05*fine,14)
# --- 돌을 박은 흙담
d1,d2,i=voronoi(210,1,1.75); e=nd.gaussian_filter(d2-d1,3.2,mode='wrap')+(mid-.5)*13; shr=rng.uniform(5,26,400)[i]; keep=(rng.random(400)>.10)[i]; stone=ss(0,11,e-nd.gaussian_filter(shr,2,mode='wrap'))*nd.gaussian_filter(keep.astype(float),2,mode='wrap')
tone=rng.random(400)[i]; hue=rng.random(400)[i]
sc=lerp(C(.25,.24,.22),C(.45,.42,.37),tone*.7+.3*mid); sc=lerp(sc,sc*C(1.14,1.0,.83),hue)
mud=lerp(C(.30,.22,.145),C(.43,.33,.225),mid); mud=lerp(mud,C(.56,.46,.30),strands(1600,8,32,0,1.6)*.4)
h=stone*(.45+.28*tone)+.16*mid+.09*fine+ .20*ss(0,34,e-shr)*stone
save('stonewall',lerp(mud,sc,stone)*(0.85+.3*fine)[...,None],h,.90+.06*fine-.08*stone,20)
# --- 묵은 나무 (결은 세로)
g=noise(1.0,3,400,sx=1,sy=14); g2=noise(.6,30,512,sx=1,sy=26); x=np.arange(N)[None,:]
ring=.5+.5*np.sin((x/N*2*np.pi*22)+ (noise(1.7,1,10,sx=1,sy=3)-.5)*26)
ck=ss(.70,.80,noise(.9,20,300,sx=1,sy=40))
h=.5+.25*(g-.5)+.2*(g2-.5)+.08*ring-.45*ck
alb=lerp(C(.115,.075,.047),C(.27,.185,.12),g*.6+ring*.4); alb=lerp(alb,C(.31,.27,.22),ss(.52,.75,big)*.5); alb*=(1-.7*ck)[...,None]*(.8+.4*g2)[...,None]
save('wood',alb,h,.80+.12*g2,13)
# --- 기와
sp=ss(.66,.78,noise(.8,30,300)); mo=ss(.58,.72,noise(1.3,4,60))
alb=lerp(C(.085,.09,.098),C(.17,.175,.185),mid*.6+big*.4); alb=lerp(alb,C(.29,.29,.27),sp*.35); alb=lerp(alb,C(.12,.13,.075),mo*.35)
save('giwa',alb*(0.8+.4*fine)[...,None],.5+.2*(mid-.5)+.2*(fine-.5)+.06*sp,.66+.2*mid,7)
# --- 볏짚 (결은 세로)
s1=strands(5200,120,330,np.pi/2,.07,1.5); s2=strands(4200,70,220,np.pi/2,.13,1.2)
h=.25+.5*s1*.6+.4*s2*.6+.1*g2
alb=lerp(C(.13,.10,.06),C(.40,.32,.20),s1*.8+.1); alb=lerp(alb,C(.54,.45,.30),s2*.42); alb=lerp(alb,C(.19,.17,.145),ss(.48,.7,big)*.55)
save('thatch',alb,h,.94+0*h,16)
# --- 눈
h=.5+.35*(noise(1.7,2,40)-.5)+.1*(fine-.5)
save('snow',lerp(C(.66,.71,.78),C(.84,.87,.91),h)*(.95+.1*fine)[...,None],h,.72+.2*fine,9)
# --- 얼어붙은 골목 바닥: 진흙, 밟힌 눈, 수레바퀴 자국(세로)
yy,xx=np.mgrid[0:N,0:N]; wob=(noise(1.8,1,6,sx=9,sy=1)-.5)*70
def rut(c,w): d=np.abs(((xx+wob-c+N/2)%N)-N/2); return np.exp(-(d/w)**2), np.exp(-((d-w*1.7)/(w*.6))**2)
hh=.5+.30*(big-.5)+.22*(mid-.5)+.10*(fine-.5)
for c in(330,690): a,b=rut(c,17); hh+=-.26*a*(.7+.6*mid)+.10*b
foot=np.zeros((N,N)); rim=np.zeros((N,N))
for k in range(150):
    cx,cy=rng.random(2)*N; a=rng.choice([0,0,0,np.pi])+rng.normal()*.22; s=rng.uniform(.8,1.1)
    dx=((xx-cx+N/2)%N)-N/2; dy=((yy-cy+N/2)%N)-N/2
    u=(dx*np.cos(a)+dy*np.sin(a))/(6.6*s); v=(-dx*np.sin(a)+dy*np.cos(a))/(16*s); r=np.sqrt(u*u+v*v)
    foot=np.maximum(foot,1-ss(.75,1.05,r)); rim=np.maximum(rim,np.exp(-((r-1.2)/.17)**2))
hh+=-.17*foot+.06*rim
snow=ss(.44,.62,noise(1.5,2,40)*.62+hh*.30+.08*fine); snow*=1-.75*foot
for c in(330,690): snow*=1-.85*rut(c,19)[0]
wet=ss(.40,.24,hh) if False else 1-ss(.24,.40,hh)
mudc=lerp(C(.105,.076,.052),C(.215,.160,.112),mid*.7+fine*.3); mudc*=(1-.4*wet)[...,None]
sn=lerp(C(.52,.55,.60),C(.80,.83,.88),hh)
pe=ss(.74,.80,noise(.8,40,220)); mudc=lerp(mudc,C(.27,.25,.225),pe*.7)
save('ground',lerp(mudc,sn,snow*.93),hh+.10*snow+.07*pe,(.92-.34*wet*(1-snow))-.12*snow*fine,17)
# --- 머리카락, 갑옷 쇠, 가죽, 비단
hs=noise(.7,30,512,sx=1,sy=60); save('hair',lerp(C(.30,.30,.30),C(.62,.62,.62),hs),.5+0*hs,.46+.12*hs,0)
sc=strands(420,20,130,.6,1.2,.5); rs=ss(.60,.78,noise(1.2,3,90)); st=lerp(C(.23,.235,.245),C(.40,.405,.41),mid*.6+fine*.4); st=lerp(st,C(.15,.085,.05),rs*.75); st=lerp(st,C(.62,.62,.62),sc*.35)
save('steel',st,.5+.12*(mid-.5)+.05*(fine-.5)-.05*sc,.40+.30*rs+.12*fine-.08*sc,5)
d1,d2,i=voronoi(5200); cr=1-ss(0,3.2,d2-d1); save('leather',lerp(C(.30,.29,.28),C(.44,.43,.42),mid)*(1-.35*cr)[...,None],.5-.25*cr+.15*(mid-.5),.52+.18*cr+.1*fine,4)
tw=.5+.5*np.sin((xx+yy)/N*2*np.pi*170); save('silk',lerp(C(.42,.42,.42),C(.56,.56,.56),tw*.35+big*.65),.5+.12*tw+.1*mid,.50+.12*fine,2)
# --- 냇돌
v=ss(.62,.8,noise(.4,90,512)); d=ss(.62,.8,noise(.4,90,512))
al=lerp(C(.27,.255,.235),C(.42,.40,.37),mid*.6+big*.4); al=lerp(al,C(.60,.58,.54),v*.4); al=lerp(al,C(.10,.095,.09),d*.45)
save('rock',al,.5+.3*(mid-.5)+.2*(fine-.5),.86+.08*fine,10)
# --- 한지, 삼베, 옹기, 쇠
s=strands(900,30,120,0,2,.8)
save('hanji',lerp(C(.80,.70,.52),C(.93,.86,.70),mid)*(1-.16*s)[...,None],.5+.1*s+.1*fine,.9+0*s,4)
w=.5+.25*np.sin(xx/N*2*np.pi*128)*np.where((yy//4)%2,1,-1)+.25*np.sin(yy/N*2*np.pi*128)
save('hemp',lerp(C(.40,.35,.27),C(.64,.58,.47),w*.5+mid*.5)*(.9+.2*big)[...,None],.4*w+.3*mid,.95+0*w,6)
dr=ss(.5,.75,noise(1.1,3,80,sx=3,sy=.6))
save('onggi',lerp(C(.085,.042,.024),C(.20,.105,.055),mid*.6+dr*.4),.5+.08*(mid-.5)+.05*fine,.30+.28*mid,4)
W,H=4,3; names=['mudwall','stonewall','wood','giwa','thatch','snow','ground','hanji','hemp','onggi','rock']
sh=Image.new('RGB',(4*360,3*360))
for k,n in enumerate(names):
    A=np.asarray(Image.open(f'tex/{n}_A.png')).astype(float)/255; M=np.asarray(Image.open(f'tex/{n}_N.png')).astype(float)/255
    nn=M[...,:3]*2-1; L=np.array([-.55,-.45,.7]); lit=np.clip(nn@L,0,1)[...,None]*1.25+.12
    im=(np.clip(A[...,:3]*lit,0,1)**(1/1.6)*255).astype('u1'); sh.paste(Image.fromarray(im).resize((356,356)),((k%4)*360,(k//4)*360))
sh.save('tex_sheet.jpg',quality=88)
