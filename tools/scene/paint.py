"""얼굴 질감 위에 머리카락 뿌리, 눈썹, 수염 자국, 추위에 붉어진 볼을 그린다."""
import numpy as np,cv2
from PIL import Image
from human import *
import skin
def ss(a,b,x): t=np.clip((x-a)/(b-a),0,1);return t*t*(3-2*t)
def posmap(h):
    """머리 질감의 점마다 기본 자세에서의 위치와 법선"""
    _,_,_,_,W,H=skin.RG['head'];V0,UV,F,FT,G=base();fu=UV[FT].mean(1);m=(G=='body')&(fu[:,0]>.615);f,ft=F[m],FT[m];P=np.zeros((H,W,3),'f4');M=np.zeros((H,W),bool);U=UV.copy();U[:,1]=1-U[:,1];U=skin.remap(np.c_[UV[:,0],UV[:,1]],'head') if 0 else U
    u0,v0,u1,v1,_,_=skin.RG['head'];X=(UV[:,0]-u0)/(u1-u0)*W;Y=((1-UV[:,1])-v0)/(v1-v0)*H;Q=np.stack([X,Y],1)
    for a,b in((0,(0,1,2)),(1,(0,2,3))):
        t=f[:,b];q=Q[ft[:,b]]
        for k in range(len(t)):
            p=q[k];x0,y0=np.floor(p.min(0)).astype(int)-1;x1,y1=np.ceil(p.max(0)).astype(int)+1;x0,y0=max(x0,0),max(y0,0);x1,y1=min(x1,W-1),min(y1,H-1)
            if x1<=x0 or y1<=y0: continue
            d=np.linalg.det(np.c_[p[1]-p[0],p[2]-p[0]])
            if abs(d)<1e-9: continue
            gx,gy=np.meshgrid(np.arange(x0,x1+1)+.5,np.arange(y0,y1+1)+.5);e=gx-p[0,0];g=gy-p[0,1];w1=(e*(p[2,1]-p[0,1])-g*(p[2,0]-p[0,0]))/d;w2=(g*(p[1,0]-p[0,0])-e*(p[1,1]-p[0,1]))/d;w0=1-w1-w2;ok=(w0>-.06)&(w1>-.06)&(w2>-.06)
            v=h.V0[t[k]];z=w0[...,None]*v[0]+w1[...,None]*v[1]+w2[...,None]*v[2];sl=(slice(y0,y1+1),slice(x0,x1+1));P[sl][ok]=z[ok];M[sl]|=ok
    return P,M
HC={'general':(.040,.030,.026),'grandmother':(.42,.40,.38),'keeper':(.045,.034,.028),'child':(.030,.022,.019),'woman':(.036,.027,.022),'youth':(.034,.026,.022),'elder':(.46,.44,.42)}
def paint(h,H,kind,line,old):
    P,M=posmap(h);p=f'tex/skin_{kind}_head';A=np.asarray(Image.open(p+'_A.png')).astype('f4')/255;N=np.asarray(Image.open(p+'_N.png')).astype('f4')/255;a=A[...,:3].copy();hh,ww=M.shape;nz=skin.nz
    d=P-H.c;az=np.abs(np.arctan2(d[...,1],d[...,0]));el=np.arctan2(d[...,2],np.hypot(d[...,0],d[...,1]));col=np.array(HC[kind])**(1/2.2);k=H.k
    fine=nz(hh,ww,1.1,21);st=nz(hh,ww,5,22);roots=np.clip(.5+.5*fine+.25*st,0,1)
    if line is not None:                          # 머리카락 뿌리: 이마에서 서서히 짙어진다
        e=el-line(az);s=ss(-.10,.09,e+.022*st);s=np.clip(s*1.5*(.35+.65*roots)*(s<.9)+(s>=.9),0,1)*M;a=a*(1-.93*s[...,None])+col*(.93*s)[...,None];N[...,3]=N[...,3]*(1-s)+.62*s
    dn={'grandmother':.42,'child':1.15,'woman':.8,'elder':.5}.get(kind,1.)          # 눈썹 바탕
    for sg,e in zip((-1,1),H.eye):
        t=(sg*P[...,1]-(abs(e[1])-1.9))/(4.5*k);tc=np.clip(t,0,1);zc=e[2]+(1.55+.75*np.sin(tc*2.4)-.75*tc*tc)*k;w=(.30-.16*tc)*k;b=np.exp(-((P[...,2]-zc)/w)**2)*ss(-.06,.10,t)*(1-ss(.86,1.05,t))*(P[...,0]>e[0]-2)*M;b=np.clip(b*(.45+.6*roots),0,1)*.62*dn;a=a*(1-b[...,None])+(col*.9+.02)*b[...,None]
    mz=H.mouth[2];Hh=mz-H.chin;zr=(P[...,2]-H.chin)/Hh;front=P[...,0]>H.c[0]-1
    if kind in('general','keeper','youth','elder'):               # 깎인 수염 자국
        s=np.maximum(np.exp(-((zr-1.42)/.20)**2)*(np.abs(P[...,1])<3.4*k),ss(1.0,.55,zr)*ss(-.9,.0,zr))*(P[...,2]<mz+Hh*.75);s=np.maximum(s,ss(1.5,2.2,az*1.3)*ss(2.6,1.2,zr)*(zr>-.5)*.6);lip=np.exp(-((zr-1.02)/.2)**2)*(np.abs(P[...,1])<2.9*k);s=np.clip(s*(1-lip),0,1)*front*M*(.45+.7*roots);s=cv2.GaussianBlur(s.astype('f4'),(0,0),1.)*(.44 if kind=='general' else .34);a=a*(1-s[...,None])+np.array([.20,.19,.19])*s[...,None]
    # 추위에 붉어진 코끝, 볼, 귀, 입술
    nose=H.v[np.argmax(H.v[:,0]*(abs(H.v[:,1])<1)*(H.v[:,2]>mz))];red=.9*np.exp(-(((P-nose)/[1.6,1.5,1.4])**2).sum(-1))
    for sg in(-1,1): c=np.array([nose[0]-2.6*k,sg*4.3*k,(mz+H.eye[0][2])/2+.2]);red+=(.72 if kind=='child' else .62)*np.exp(-(((P-c)/[3.2*k,2.3*k,1.9*k])**2).sum(-1))
    ear=(np.abs(P[...,1])>H.w*.93)&(P[...,0]<H.c[0]+3);red+=.75*cv2.GaussianBlur(ear.astype('f4'),(0,0),8)
    red=np.clip(red*(1+.18*st),0,1.2)*M;a*=1-red[...,None]*np.array([.015,.135,.125])
    lip=np.exp(-((zr-1.0)/.16)**4)*(np.abs(P[...,1])<2.5*k)*front*M;a*=1-lip[...,None]*np.array([.03,.10,.075])
    if old>.2:                                    # 눈 밑과 볼의 그늘
        for sg,e in zip((-1,1),H.eye): q=np.exp(-(((P-(e+[1.5,0,-1.5*k]))/[2.5,1.7*k,.75*k])**2).sum(-1))*.5*min(old+.35,1);a*=1-q[...,None]*np.array([.13,.18,.12])
    # 살결의 자잘한 요철과 번들거림: 이마, 코, 광대는 매끈하고 볼은 거칠다
    y,x=np.gradient(cv2.GaussianBlur(np.random.default_rng(7).standard_normal((hh,ww)).astype('f4'),(0,0),.9));q=(.15+.16*old)*M;N[...,0]=np.clip(N[...,0]-x*q*1.1,0,1);N[...,1]=np.clip(N[...,1]-y*q*1.1,0,1)
    zone=np.exp(-((np.abs(P[...,1])/(2.6*k))**2))*(P[...,2]>mz)*front;N[...,3]=np.clip(N[...,3]-.10*zone*M-.09*lip+.03*fine*M,.30,.85)
    A[...,:3]=np.clip(a,0,1);Image.fromarray((A*255+.5).astype('u1'),'RGBA').save(p+'_A.png');Image.fromarray((N*255+.5).astype('u1'),'RGBA').save(p+'_N.png')
