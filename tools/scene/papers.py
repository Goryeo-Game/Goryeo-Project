"""불타는 골목에서 주운 글을 펼친 그림. 게임 코드(GaegyeongRescue.cpp)에 적힌 문장을 그대로 쓴다.
python3 papers.py <GaegyeongRescue.cpp 경로>  →  portraits/Paper_1.png ~ Paper_4.png"""
import numpy as np,cv2,re,sys
from PIL import Image,ImageDraw,ImageFont
W,H=1200,860;S=2
def noise(h,w,s,seed,oc=5):
    r=np.random.default_rng(seed);o=np.zeros((h,w),'f4');a=1
    for k in range(oc): n=max(2,int(h/s*2**k)+2),max(2,int(w/s*2**k)+2);o+=a*cv2.resize(r.standard_normal(n).astype('f4'),(w,h),interpolation=cv2.INTER_CUBIC);a*=.55
    return o/o.std()
def ss(a,b,x): t=np.clip((x-a)/(b-a),0,1);return t*t*(3-2*t)
def sheet(seed,burn):
    """종이의 색과 투명도. burn: 탄 자리들 (x, y, 반지름) 0~1"""
    h,w=H*S,W*S;y,x=np.mgrid[0:h,0:w].astype('f4')/S;r=np.random.default_rng(seed);n1,n2,n3=noise(h,w,900,seed),noise(h,w,170,seed+1),noise(h,w,16,seed+2,3)
    c=np.zeros((h,w,3),'f4')+np.array([.80,.715,.555],'f4');c*=(1+.035*n1+.022*n2+.014*n3)[...,None];fib=np.zeros((h,w),'f4')
    for _ in range(2600): p=r.random(2)*[w,h];a=r.normal()*.9;L=r.uniform(18,90);b=r.normal()*.5;t=np.linspace(0,1,9);q=np.stack([p[0]+np.cos(a+b*t)*L*t,p[1]+np.sin(a+b*t)*L*t],1);cv2.polylines(fib,[np.round(q*8).astype(int)],False,float(r.choice([-1,1])*r.uniform(.3,1)),1,cv2.LINE_AA,3)
    c*=(1+.07*cv2.GaussianBlur(fib,(0,0),.8))[...,None];c*=(1+.010*np.sin(y*2*np.pi/3.1+n1*.6))[...,None]
    for f in(W*.34,W*.67): d=x-f-3*n1;c*=(1-.10*np.exp(-(d/2.2)**2)+.05*np.exp(-((d-5)/4)**2))[...,None]        # 접힌 자국
    d=y-H*.5-3*n1;c*=(1-.09*np.exp(-(d/2.2)**2)+.05*np.exp(-((d-5)/4)**2))[...,None]
    e=np.minimum(np.minimum(x-26,W-26-x),np.minimum(y-24,H-24-y))+5*n2+2.2*n3                                    # 해진 가장자리
    for bx,by,br in burn: e=np.minimum(e,np.hypot(x-bx*W,(y-by*H)*1.08)-br*W+16*n2+5*n3+20*n1)
    k=np.zeros((h,w),'f4')+1e3
    for bx,by,br in burn: k=np.minimum(k,np.hypot(x-bx*W,(y-by*H)*1.08)-br*W+16*n2+5*n3+20*n1)
    c*=1-(.62*np.exp(-np.clip(k,0,None)/46))[...,None]*np.array([.55,.85,1.05],'f4');c*=1-(.93*np.exp(-(np.clip(k,0,None)/11)**2))[...,None]
    c*=1-(.22*np.exp(-np.clip(e,0,None)/26))[...,None]*np.array([.7,1,1.2],'f4');glow=np.exp(-((k-2.5)/2.4)**2)*np.clip(noise(h,w,60,seed+7)*.8,0,1);c=c+glow[...,None]*np.array([.75,.16,.02],'f4')
    sx,sy=r.uniform(.2,.8)*W,r.uniform(.2,.8)*H;d=np.hypot(x-sx,y-sy)+14*n2;c*=1-(.10*np.exp(-((d-92)/5)**2)+.04*(d<92))[...,None]*np.array([.7,1,1.3],'f4')   # 물 자국
    return np.clip(c,0,1),ss(-.9,.9,e)
def ink(c,m,seed,dens=.93):
    m=cv2.GaussianBlur(m,(0,0),.9);n=noise(*m.shape,40,seed);fib=noise(*m.shape,5,seed+1,2);a=np.clip(m*(dens+.10*n)-.16*np.clip(fib,0,2)*m,0,1);return c*(1-a[...,None])+np.array([.055,.046,.040],'f4')*a[...,None]
def glyph(font,ch,size,rot,shear,sq,w=0):
    B=int(size*1.9);im=Image.new('L',(B,B));d=ImageDraw.Draw(im);d.text((B/2,B/2),ch,font=font,fill=255,anchor='mm',stroke_width=w);a=np.asarray(im).astype('f4')/255;c,s=np.cos(rot),np.sin(rot);M=np.array([[c,-s+shear],[s*sq,c*sq]]);t=np.array([B/2,B/2])-M@[B/2,B/2];return cv2.warpAffine(a,np.c_[M,t],(B,B),flags=cv2.INTER_CUBIC)
def stamp(m,g,x,y): h,w=g.shape;x,y=int(x-w/2),int(y-h/2);x0,y0=max(x,0),max(y,0);x1,y1=min(x+w,m.shape[1]),min(y+h,m.shape[0]);m[y0:y1,x0:x1]=np.maximum(m[y0:y1,x0:x1],g[y0-y:y1-y,x0-x:x1-x])
def columns(text,n):
    """문장마다 새 줄로 시작한다. 긴 문장은 어절에서 고르게 나누어 한두 글자만 남는 줄이 없게 한다."""
    from itertools import combinations
    size=lambda w:len(''.join(w))+(len(w)-1)*.4;o=[]
    for q in re.findall(r'[^.]+\.?',text):
        w=q.split()
        for k in range(1,len(w)+1):
            best=min(([w[a:b] for a,b in zip((0,)+c,c+(len(w),))] for c in combinations(range(1,len(w)),k-1)),key=lambda L:max(map(size,L)))
            if max(map(size,best))<=n or k==len(w): o+=[' '.join(l) for l in best];break
    return o
def write(text,seed,fn,size,n,lead,jit,slant=0.,w=0,x0=.875,y0=.135):
    m=np.zeros((H*S,W*S),'f4');r=np.random.default_rng(seed);f=ImageFont.truetype(fn,int(size*S));L=columns(text,n);x0=.505+(len(L)-1)*lead/2/W
    for i,l in enumerate(L):
        x=W*x0-i*lead+r.normal()*3;y=H*y0+r.normal()*6+size/2
        for ch in l:
            if ch==' ': y+=size*.36;continue
            if ch in '.,': stamp(m,glyph(f,ch,size*S,0,0,1,w),(x+size*.30)*S,(y-size*.62)*S);y+=size*.12;continue
            stamp(m,glyph(f,ch,size*S,r.normal()*.045*jit+slant,r.normal()*.03*jit,1+r.normal()*.04*jit,w),(x+r.normal()*1.9*jit)*S,y*S);y+=size*(.93+r.normal()*.03*jit)
    return m,len(L)
def practice(seed):
    m=np.zeros((H*S,W*S),'f4');r=np.random.default_rng(seed);f=ImageFont.truetype('/usr/share/fonts/opentype/noto/NotoSerifCJK-Bold.ttc',int(122*S),index=1);k=0
    for i in range(5):
        for j in range(4): q=(1-k/19)**1.2;stamp(m,glyph(f,'安',122*S,r.normal()*.15*q,r.normal()*.16*q,1+r.normal()*.13*q,int(r.integers(0,3)*q)),(W*.855-i*196+r.normal()*15*q)*S,(H*.165+j*188+r.normal()*13*q)*S);k+=1
    # 붓이 떨린 자국: 앞의 글자일수록 많이 흔들린다
    y,x=np.mgrid[0:H*S,0:W*S].astype('f4');am=np.clip((x/(W*S)-.12)/.8,0,1)*5.5*S;return cv2.remap(m,x+am*noise(H*S,W*S,46,seed+1,3),y+am*noise(H*S,W*S,46,seed+2,3),cv2.INTER_LINEAR)
B='fonts/NanumBrushScript-Regular.ttf';G='fonts/GowunBatang-Regular.ttf'
SPEC={1:([(.02,.98,.17),(.62,1.05,.13)],dict(fn=B,size=78,n=9.5,lead=136,jit=1.2,w=1)),2:([(-.02,.66,.115),(.10,-.07,.125)],dict(fn=B,size=74,n=10.5,lead=142,jit=.8,slant=-.03)),3:([(.04,.02,.16),(-.03,.9,.17)],dict(fn=B,size=74,n=10,lead=136,jit=1.0,w=2))}
if __name__=='__main__':
    src=open(sys.argv[1],encoding='utf-8-sig').read()
    for i in range(1,5):
        c,a=sheet(300+i*17,SPEC[i][0] if i<4 else [(.02,.99,.235),(.42,1.07,.10)])
        if i<4: t=re.search(rf'LOCTEXT\("Paper_{i}_Body",\s*"([^"]+)"',src).group(1);m,n=write(t,i,**SPEC[i][1]);print(i,n,'줄',t)
        else: m=practice(4)
        c=ink(c,m,i);c=np.dstack([np.clip(c,0,1),a]);c[...,:3]=c[...,:3]*(a>0)[...,None]+.3*(a<=0)[...,None];o=cv2.resize(c,(W,H),interpolation=cv2.INTER_AREA);Image.fromarray((np.clip(o,0,1)*255+.5).astype('u1'),'RGBA').save(f'portraits/Paper_{i}.png')
