"""대문에 남기는 글과 손바닥 자국. 먹이 묻은 자리를 얇은 면으로 만들어 문 널빤지 위에 띄운다."""
import numpy as np,cv2,mapbox_earcut as ec
from PIL import Image,ImageDraw,ImageFont
from papers import noise,ss
from geo import Mesh
LIFT=-2.57                                                 # 문 널빤지의 겉면(-2.5) 바로 위. 띄우면 그림자와 어긋나 글자가 겹쳐 보인다
PX=40                                                      # 1cm를 몇 점으로 그리는지
FONT='fonts/NanumBrushScript-Regular.ttf'
# 이름은 게임 코드(GateStoryComponent.cpp)에서 찾는 이름과 같다. 숫자는 문의 몇 번째 널빤지에 쓰는지
LINES={'son':(0,'바우야',''),'child':(0,'통주로 간','아들아'),'south':(1,'어미는','남쪽으로 간다'),'open':(2,'문은','잠그지 않았다'),'lamp':(3,'등불은','켜 두고 간다')}   # 위 칸과 아래 칸에 나누어 쓴다. 사이에는 문의 쇠못이 있다
def flat(mask,eps=.7,least=26):
    """그림의 진한 자리를 평평한 면으로 바꾼다. 가운데가 원점이고 단위는 cm"""
    m=Mesh();b=(mask>.5).astype('u1');H,W=b.shape;cs,h=cv2.findContours(b,cv2.RETR_CCOMP,cv2.CHAIN_APPROX_NONE)
    if h is None: return m
    for i,c in enumerate(cs):
        if h[0][i][3]>=0 or cv2.contourArea(c)<least: continue
        R=[c];j=h[0][i][2]
        while j>=0:
            if cv2.contourArea(cs[j])>least: R.append(cs[j])
            j=h[0][j][0]
        R=[cv2.approxPolyDP(r,eps,True)[:,0].astype('f4') for r in R];R=[r for r in R if len(r)>2]
        if not R: continue
        P=np.concatenate(R);T=ec.triangulate_float32(P,np.cumsum([len(r) for r in R]).astype('u4')).reshape(-1,3)
        if len(T): V=np.c_[-(P[:,0]-W/2)/PX,P[:,0]*0,-(P[:,1]-H/2)/PX];m.add(V,np.tile([0,-1.,0],(len(V),1)),P/PX/12,T)
    return m
def dry(a,seed,k=1.):
    """나뭇결을 따라 먹이 덜 묻은 자리"""
    h,w=a.shape;g=cv2.resize(noise(h//24+4,w,5,seed,3),(w,h),interpolation=cv2.INTER_CUBIC);n=noise(h,w,14,seed+1,3);return a*(1-.42*k*np.clip(g*.75+n*.5-.75,0,1.3))
def glyph(ch,size,seed):
    r=np.random.default_rng(seed);B=int(size*PX*1.7);f=ImageFont.truetype(FONT,int(size*PX*1.5));im=Image.new('L',(B,B));ImageDraw.Draw(im).text((B/2,B/2),ch,font=f,fill=255,anchor='mm',stroke_width=int(PX*.13));a=np.asarray(im).astype('f4')/255
    y,x=np.mgrid[0:B,0:B].astype('f4');a=cv2.remap(a,x+1.6*noise(B,B,26,seed+3,2)+r.normal()*3,y+1.6*noise(B,B,26,seed+4,2),cv2.INTER_LINEAR);return dry(cv2.GaussianBlur(a,(0,0),1.2),seed)
def hand(seed=5):
    """먹을 묻힌 오른손을 문에 댄 자국. 손금과 마디, 손바닥 가운데는 먹이 묻지 않는다."""
    W,H=int(17*PX),int(20*PX);y,x=np.mgrid[0:H,0:W].astype('f4')/PX;x-=8.5;y=17.6-y          # 손목이 0, 손끝이 위
    def pad(cx,cy,rx,ry,a=0.): c,s=np.cos(np.radians(a)),np.sin(np.radians(a));u=(x-cx)*c+(y-cy)*s;v=-(x-cx)*s+(y-cy)*c;return 1-np.hypot(u/rx,v/ry)
    def seg(ax,ay,bx,by,ra,rb): d=np.array([bx-ax,by-ay]);t=np.clip(((x-ax)*d[0]+(y-ay)*d[1])/(d@d),0,1);return (ra+(rb-ra)*t)-np.hypot(x-ax-d[0]*t,y-ay-d[1]*t),t*np.hypot(*d)     # 굵기가 달라지는 막대까지의 거리(cm)
    F=np.full((H,W),-9.,'f4');wob=.10*noise(H,W,60,seed+40,3)
    for bx,by,an,L,w in((-2.75,8.1,9,6.1,.80),(-.85,8.7,2,6.9,.84),(1.05,8.4,-4,6.3,.80),(2.8,7.3,-13,4.9,.68)):          # 손가락 넷. 마디가 접히는 자리에는 먹이 묻지 않는다
        g=np.radians(an);q,t=seg(bx,by,bx-np.sin(g)*(L-w),by+np.cos(g)*(L-w),w*1.02,w*.90);u=(x-bx)*np.cos(g)+(y-by)*np.sin(g)
        for at,dp in((.02,.9),(.36,.62),(.67,.55)): q=q-dp*np.exp(-((t-at*L-.13*np.sin(u*2.2+bx)+wob)/(.13+.05*abs(u)))**2)
        q=q-.42*np.exp(-((t-.19*L)/(.055*L))**2-(u/.33)**2);F=np.maximum(F,q)
    g=np.radians(50);q,t=seg(-3.35,3.3,-3.35-np.sin(g)*4.6,3.3+np.cos(g)*4.6,1.15,.88);F=np.maximum(F,q-.75*np.exp(-((t-2.35+wob)/.17)**2))                                               # 엄지
    P=np.maximum.reduce([seg(-2.3,1.9,-2.2,5.2,1.75,1.55)[0],seg(2.1,1.7,2.6,5.6,1.55,1.45)[0],seg(-2.75,6.9,2.95,6.35,1.20,1.10)[0],seg(-.6,1.5,1.2,1.2,.9,.9)[0]]);F=np.maximum(F,P)
    F-=.95*np.exp(-(((x-.35)/1.15)**2+((y-4.4)/1.25)**2))                                                             # 오목한 손바닥 가운데
    def crease(p,w): q=np.array(p,'f4');t=np.linspace(0,1,120);c=[np.polyval(np.polyfit(np.linspace(0,1,len(q)),q[:,k],2),t) for k in(0,1)];im=np.zeros((H,W),'u1');cv2.polylines(im,[np.round(np.stack([(c[0]+8.5)*PX,(17.6-c[1])*PX],1)).astype(int)],False,255,1);return np.exp(-(cv2.distanceTransform(255-im,cv2.DIST_L2,5)/PX/w)**2)
    for p,w in(([(-3.9,6.2),(-.9,5.3),(-.35,.6)],.075),([(-3.9,6.4),(0,5.4),(3.4,3.6)],.07),([(-1.4,7.7),(1.2,6.5),(4.2,6.3)],.07)): F-=1.5*crease(p,w)                             # 손금 셋
    r=np.random.default_rng(seed)
    for _ in range(20): c=r.uniform([-3.6,1.],[3.6,7.4]);an=r.normal()*.5+(1.2 if r.random()<.5 else -.6);l=r.uniform(.6,1.7);v=np.array([np.cos(an),np.sin(an)])*l/2;k=np.array([-v[1],v[0]])*r.uniform(-.35,.35);F-=r.uniform(.35,.8)*crease([c-v,c+k,c+v],.028)        # 늙은 손의 잔주름
    a=ss(-.07,.09,F+.085*noise(H,W,34,seed,4)+.05*noise(H,W,9,seed+9,2)-.05)
    # 눌렀다 떼면서 아래로 조금 밀린 자국과 흐른 먹
    for cx,cy,l in((1.9,.5,1.9),(-1.9,.6,1.0)): a=np.maximum(a,ss(.0,.35,1-abs(x-cx-.03*np.sin(y*4))/(.045+.03*(y<cy-l+.25)))*(y<cy)*(y>cy-l))
    return dry(a,seed+20,1.25)
# 돌이가 숯으로 쓴 글자. 획을 하나하나 점으로 적었다 (x는 오른쪽, y는 아래, 한 글자가 1). 두 번째 글자는 배운 획 가운데 하나를 빠뜨렸다
CHILD={'stone':[[(.10,.13),(.52,.10),(.93,.15)],[(.50,.14),(.40,.42),(.22,.68),(.03,.86)],[(.36,.55),(.35,.78),(.38,.97)],[(.36,.56),(.62,.51),(.88,.54),(.87,.75),(.83,.95)],[(.39,.91),(.62,.93),(.86,.89)]],            # 石
 'home':[[(.50,.00),(.54,.10)],[(.12,.17),(.09,.31)],[(.13,.19),(.50,.15),(.91,.19),(.84,.31)],[(.25,.36),(.52,.33),(.78,.35)],[(.50,.36),(.36,.48),(.16,.58)],[(.41,.46),(.56,.60),(.58,.82),(.47,.98),(.38,.90)],[(.47,.56),(.30,.70),(.10,.79)],[(.80,.46),(.70,.55),(.58,.60)],[(.60,.60),(.74,.80),(.97,.93)]],     # 家에서 삐침 하나가 빠졌다
 'live':[[(.27,.06),(.20,.24),(.08,.40)],[(.22,.26),(.52,.23),(.84,.27)],[(.52,.02),(.50,.45),(.53,.93)],[(.05,.95),(.50,.91),(.96,.96)]],                                                    # 生에서 가운데 가로획이 빠졌다
 'go':[[(.22,.20),(.50,.17),(.80,.21)],[(.51,.02),(.49,.22),(.51,.43)],[(.04,.46),(.50,.42),(.97,.47)],[(.46,.47),(.33,.68),(.19,.88),(.50,.85),(.77,.80)]]}                                   # 去에서 마지막 점이 빠졌다
def childish(strokes,size,seed):
    '''어린 손이 숯으로 그은 글자. 획마다 한 번씩만 긋고, 굵기와 짙기가 고르지 않다.'''
    r=np.random.default_rng(seed);W=int(size*1.3*PX);m=np.zeros((W,W),'f4')
    for st in strokes:
        q=np.array(st,float)+r.normal(size=(len(st),2))*.016;t=np.linspace(0,1,90);k=np.linspace(0,1,len(q));c=np.stack([np.interp(t,k,q[:,0]),np.interp(t,k,q[:,1])],1);c=np.pad(c,((6,6),(0,0)),'edge');f=np.hanning(13);f/=f.sum();c=np.stack([np.convolve(c[:,j],f,'valid') for j in(0,1)],1)
        p=(c*size+size*.15)*PX;w=np.interp(np.linspace(0,1,len(p)),np.linspace(0,1,6),r.uniform(.46,.68,6))*PX;w[:4]*=.8;w[-8:]*=np.linspace(1,.55,8)
        for a,b,ww in zip(p[:-1],p[1:],w): cv2.line(m,tuple(np.round(a*8).astype(int)),tuple(np.round(b*8).astype(int)),1.,max(1,int(ww)),cv2.LINE_AA,3)
    n=noise(W,W,6,seed+5,3);g=noise(W,W,40,seed+6,2);return dry(m*(1-.62*np.clip(n*.7+g*.25-.62,0,1)),seed+8,.8)
def child_letters(S,Q,pw):
    '''손바닥 자국 아래. 石을 먼저 쓰고, 왼쪽 널빤지에 하나를 더 썼다. 어느 글자를 배웠는지에 따라 게임에서 하나만 보인다.'''
    for name,x,z,size,tilt in(('stone',pw*4.47,29.,11.4,-5),('home',pw*5.47,27.5,10.8,4),('live',pw*5.47,27.5,10.8,4),('go',pw*5.47,27.5,10.8,4)): n=f'prop_letter_{name}';S.proto(n,'charcoal',flat(childish(CHILD[name],size,sum(map(ord,name))),.6,14));S.nosh.add(n);S.put(n,Q.p(x,LIFT-.01,z),Q.R@Ry_(tilt))
def build(S,Q,pw,rows=((160.,109.),(99.,50.)),size=7.7):
    """Q는 문짝의 틀, pw는 널빤지 하나의 너비. 글자마다 따로 만들어 쓰는 차례대로 나타나게 한다."""
    R=Q.R;n=0;tall=lambda w:sum(1. if c!=' ' else .42 for c in w)
    for name,(k,*half) in LINES.items():
        rr=np.random.default_rng(len(half[0])*7+k);i=0
        for (z0,z1),text in zip(rows,half):
            sz=min(size,(z0-z1)/max(tall(text),1));z=z0-(3. if z0>120 and len(text)<4 else 0)
            for c in text:
                if c==' ': z-=sz*.42;continue
                p=f'prop_gate_{name}_{i}';m=flat(glyph(c,sz,100*k+i*3+len(text)));S.proto(p,'ink',m);S.nosh.add(p);S.put(p,Q.p(pw*(k+.5)+rr.normal()*.4,LIFT,z-sz/2),R);z-=sz;i+=1;n+=sum(len(f) for f in m.f)
    m=flat(hand(),.6);S.proto('prop_gate_hand','ink',m);S.nosh.add('prop_gate_hand');S.put('prop_gate_hand',Q.p(pw*4.92,LIFT-.01,136),R@Ry_(4));n+=sum(len(f) for f in m.f);print('대문 글씨 삼각형',n)
def Ry_(d): c,s=np.cos(np.radians(d)),np.sin(np.radians(d));return np.array([[c,0,s],[0,1,0],[-s,0,c]])
if __name__=='__main__':
    a=hand();cv2.imwrite('hand.png',255-(np.clip(a,0,1)*225).astype('u1'));g=np.hstack([glyph(c,5,i*3) for i,c in enumerate('바우야등불')]);cv2.imwrite('glyph.png',255-(np.clip(g,0,1)*225).astype('u1'))
