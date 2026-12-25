"""시작 영상의 옛 지도. 해안선은 Natural Earth(공개 자료), 강과 산줄기와 성의 자리는 어림해서 그렸다.
Map_Base.jpg(지도)와, 진군로를 그릴 화면 좌표를 만든다. 좌표는 PrologueShots.cpp에 옮겨 적는다."""
import json,numpy as np,cv2,cairocffi as ca,math
W,H=2048,1152;LON0,LAT0=126.0,39.42;S=2048/7.3           # 가로 7.3도
def xy(lo,la): return (W/2+(lo-LON0)*S*math.cos(math.radians(39.3)),H/2-(la-LAT0)*S)
T=json.load(open('film_land.json'));sc,tr=T['transform']['scale'],T['transform']['translate'];arcs=[]
for a in T['arcs']: q=np.cumsum(np.array(a),0);arcs.append(q*sc+tr)
def ring(r): return np.concatenate([arcs[i] if i>=0 else arcs[~i][::-1] for i in r])
rings=[]
for g in T['objects']['land']['geometries']:
    for poly in(g['arcs'] if g['type']=='MultiPolygon' else [g['arcs']]):
        p=ring(poly[0])
        if p[:,0].max()>121 and p[:,0].min()<131 and p[:,1].max()>35 and p[:,1].min()<44: rings.append(p)
r=np.random.default_rng(5);rnd=lambda s:cv2.resize(cv2.GaussianBlur(r.random((H//s+2,W//s+2)).astype('f4'),(0,0),1.2),(W,H),interpolation=cv2.INTER_CUBIC)
def cs(): s=ca.ImageSurface(ca.FORMAT_ARGB32,W,H);return s,ca.Context(s)
def alpha(s): return np.frombuffer(s.get_data(),'u1').reshape(H,W,4)[...,3].astype('f4')/255
land,c=cs();c.set_source_rgba(0,0,0,1)
for p in rings:
    for i,q in enumerate(p): (c.line_to if i else c.move_to)(*xy(*q))
    c.close_path()
c.fill();L=alpha(land)
# 종이
pap=np.ones((H,W,3),'f4')*np.array([.57,.78,.90],'f4')      # BGR
n=.5*rnd(160)+.3*rnd(40)+.2*rnd(8);pap*=(.80+.40*n)[...,None]
fib,c=cs()
for _ in range(5200): x,y,a,l=r.random()*W,r.random()*H,r.random()*6.28,r.uniform(6,46);c.set_source_rgba(0,0,0,r.uniform(.03,.13));c.set_line_width(r.uniform(.4,1.1));c.move_to(x,y);c.curve_to(x+l*.3*math.cos(a+.4),y+l*.3*math.sin(a+.4),x+l*.6*math.cos(a-.3),y+l*.6*math.sin(a-.3),x+l*math.cos(a),y+l*math.sin(a));c.stroke()
pap*=(1-.5*alpha(fib))[...,None]
st=np.clip((rnd(230)-.55)*6,0,1);pap*=1-.16*st[...,None]*np.array([1.4,1.,.7],'f4')
# 바다는 엷은 먹, 물가는 번진 먹
d=cv2.GaussianBlur(L,(0,0),16);sea=(1-L);tone=sea*(.26+.42*np.clip(d*1.9,0,1))*(.82+.36*rnd(60));pap*=1-tone[...,None]*np.array([.42,.60,.72],'f4')
ink,c=cs();c.set_line_join(ca.LINE_JOIN_ROUND);c.set_line_cap(ca.LINE_CAP_ROUND)
def brush(P,w,a=.9,j=1.1,taper=True):
    """굵기가 달라지는 붓질"""
    P=np.array(P,float);d=np.r_[0,np.cumsum(np.hypot(*np.diff(P,axis=0).T))];n=max(int(d[-1]/3),2);t=np.linspace(0,d[-1],n);x=np.interp(t,d,P[:,0]);y=np.interp(t,d,P[:,1]);k=np.interp(np.arange(n),np.linspace(0,n,max(n//9,2)),r.normal(size=max(n//9,2)));x+=j*k;y+=j*np.roll(k,5)
    for i in range(n-1): u=i/(n-1);c.set_line_width(w*(.75+.28*k[i])*(min(1,u*7+.35,(1-u)*5+.25) if taper else 1)if w*(.75+.28*k[i])>.3 else .3);c.set_source_rgba(0,0,0,a);c.move_to(x[i],y[i]);c.line_to(x[i+1],y[i+1]);c.stroke()
for p in rings:
    q=np.array([xy(*v) for v in p]);inb=(q[:,0]>-200)&(q[:,0]<W+200)&(q[:,1]>-200)&(q[:,1]<H+200);seg=[]
    for v,o in zip(q,inb):
        if o: seg.append(v)
        elif len(seg)>2: brush(seg,3.4,.85,.8,False);seg=[]
        else: seg=[]
    if len(seg)>2: brush(seg,3.4,.85,.8,False)
def smooth(P,n=14):
    P=np.array(P,float);o=[];Q=np.vstack([2*P[0]-P[1],P,2*P[-1]-P[-2]])
    for i in range(1,len(Q)-2):
        for t in np.linspace(0,1,n,endpoint=False): o.append(.5*(2*Q[i]+(Q[i+1]-Q[i-1])*t+(2*Q[i-1]-5*Q[i]+4*Q[i+1]-Q[i+2])*t*t+(3*Q[i]-Q[i-1]-3*Q[i+1]+Q[i+2])*t**3))
    return np.array(o+[P[-1]])
YALU=[(124.35,39.95),(124.42,40.12),(124.62,40.28),(124.95,40.48),(125.35,40.65),(125.75,40.88),(126.15,41.05),(126.45,41.35),(126.85,41.72),(127.2,41.55),(127.7,41.42),(128.1,41.58),(128.4,42.0)]
CHONG=[(125.2,39.62),(125.45,39.63),(125.65,39.72),(125.95,39.92),(126.25,40.15),(126.6,40.4)]
DAED=[(125.15,38.70),(125.4,38.72),(125.62,38.83),(125.75,39.02),(126.1,39.18),(126.35,39.45),(126.75,39.75),(126.95,40.05)]
YESE=[(126.4,37.80),(126.52,37.93),(126.72,38.0),(126.95,38.1),(127.05,38.4),(127.0,38.7)];IMJ=[(126.68,37.76),(126.8,37.9),(127.0,38.02),(127.05,38.35)];HAN=[(126.55,37.77),(126.8,37.62),(127.05,37.53),(127.3,37.56),(127.5,37.8)]
for R_,w in((YALU,7),(CHONG,4),(DAED,5),(YESE,3.4),(HAN,4)): P=smooth([xy(*q) for q in R_]);brush(P[::-1],w,.42,1.4)
# 산: 옛 지도처럼 이어진 봉우리
def peak(x,y,h,w,a):
    pts=[(x-w,y),(x-w*.55,y-h*.45),(x-w*.18,y-h*.9),(x,y-h),(x+w*.22,y-h*.82),(x+w*.6,y-h*.38),(x+w*1.02,y)];brush(smooth(pts,8),3.2,a,.9)
    for k in range(5): t=r.uniform(.05,.8);sx=x+w*t*.9;sy=y-h*(1-t)*.92;brush([(sx,sy),(sx+w*.10,sy+h*.22),(sx+w*.13,sy+h*.40)],2.,a*.55,.6)
RANGE=[[(127.0,41.0),(126.75,40.6),(126.6,40.2),(126.85,39.85),(127.0,39.5)],[(128.05,42.0),(127.9,41.3),(127.5,40.8),(127.1,40.6)],[(126.4,40.55),(126.0,40.45),(125.55,40.35),(125.15,40.2)],[(127.1,39.3),(126.9,38.9),(127.2,38.6),(127.7,38.3),(128.2,37.9),(128.55,37.4)],[(126.55,38.75),(126.2,38.55),(125.8,38.35),(125.4,38.25)],[(124.4,40.9),(124.9,41.0),(125.4,41.25),(125.9,41.5)],[(123.4,40.6),(123.8,40.75),(124.1,41.1)],[(128.75,37.3),(128.6,36.9),(128.2,36.8)],[(127.2,41.9),(126.6,41.95),(126.0,41.9)],[(128.9,41.6),(129.2,41.2),(128.8,40.9)]]
MT=[]
for R_ in RANGE:
    P=smooth([xy(*q) for q in R_],12);d=np.r_[0,np.cumsum(np.hypot(*np.diff(P,axis=0).T))]
    for t in np.arange(0,d[-1],41): MT.append((np.interp(t,d,P[:,0])+r.normal()*13,np.interp(t,d,P[:,1])+r.normal()*13))
SITE=dict(흥화진=(124.62,40.13),통주=(124.95,39.80),서경=(125.75,39.02),개경=(126.56,37.97))
sp=[xy(*q) for q in SITE.values()]
for x,y in sorted(MT,key=lambda q:q[1]):
    if min(math.hypot(x-a,y-b) for a,b in sp)<62: continue
    if 0<=int(y)<H and 0<=int(x)<W and L[int(y),int(x)]<.5: continue
    peak(x,y,r.uniform(27,46),r.uniform(21,31),r.uniform(.46,.72))
a=alpha(ink);wash=cv2.GaussianBlur(a,(0,0),5);pap*=1-np.clip(.90*a+.30*wash,0,1)[...,None]*np.array([.90,.93,.95],'f4')
# 접힌 자국과 해진 가장자리
for f in(.25,.5,.75): x=int(W*f);g=np.exp(-((np.arange(W)-x)/3.)**2)*.20-np.exp(-((np.arange(W)-x-5)/4.)**2)*.10;pap*=1-g[None,:,None]
y=int(H*.5);g=np.exp(-((np.arange(H)-y)/3.)**2)*.16-np.exp(-((np.arange(H)-y-5)/4.)**2)*.08;pap*=1-g[:,None,None]
yy,xx=np.mgrid[0:H,0:W].astype('f4');v=((xx/W-.5)*2)**2*.42+((yy/H-.5)*2)**2*.52;pap*=np.clip(1.08-v*.62,0,1.1)[...,None]
# 이음매 점: 진군로는 이 붓 자국을 잇달아 놓아 그린다
def dab():
    q=128;y,x=np.mgrid[0:q,0:q].astype('f4');x=(x-63.5)/44;y=(y-63.5)/44;a=np.arctan2(y,x);k=1+.10*np.sin(a*3+.6)+.06*np.sin(a*7+2)+.04*np.sin(a*13);d=np.hypot(x,y)/k;al=np.clip((1-d)*7,0,1)*(.80+.20*cv2.resize(r.random((20,20)).astype('f4'),(q,q),interpolation=cv2.INTER_CUBIC));o=np.full((q,q,4),255,'u1');o[...,3]=np.clip(al*255,0,255);cv2.imwrite('film/InkDab.png',o)
    x*=44/60;y*=44/60;d=np.hypot(x,y);o=np.full((q,q,4),255,'u1');o[...,3]=np.clip(np.clip(1-d,0,1)**1.6*255,0,255);cv2.imwrite('film/Flake.png',o)
import os;os.makedirs('film',exist_ok=True);dab();cv2.imwrite('film/Map_back.png',np.clip(pap*255,0,255).astype('u1'))
R1=[(123.6,40.75),(124.25,40.35),(124.62,40.13)];R2=[(124.62,40.13),(124.75,39.98),(124.95,39.80)];R3=[(124.95,39.80),(125.3,39.68),(125.55,39.4),(125.72,39.08)];R4=[(125.80,38.95),(126.0,38.6),(126.35,38.3),(126.56,38.02)]
os.makedirs('film',exist_ok=True);json.dump({k:[round(q,4) for v in smooth([xy(*q) for q in R_],8) for q in(v[0]/W,v[1]/H)] for k,R_ in(('A',R1),('B',R2),('C',R3),('D',R4))},open('film/routes.json','w'))
print({k:tuple(round(q,3) for q in np.array(xy(*v))/[W,H]) for k,v in SITE.items()},'압록강',np.round(np.array(xy(125.05,40.62))/[W,H],3),'강동',np.round(np.array(xy(125.0,40.0))/[W,H],3))
