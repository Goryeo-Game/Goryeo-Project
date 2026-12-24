import numpy as np,cv2
from PIL import Image
S='/home/claude/mh/npm/x_makehuman-data-0.0.2.tgz/package/public/data/skins/'
RG={'head':(.62,.17,1.,.86,1024,2048),'hands':(.35,.78,.78,1.,1024,512)}   # u0,v0,u1,v1(위에서부터)
def nz(h,w,s,seed): r=np.random.default_rng(seed).standard_normal((h,w)).astype('f4');a=cv2.GaussianBlur(r,(0,0),s);return a/a.std()
def make(skin,out,tint,old=0.,stubble=0.):
    import glob
    im=np.asarray(Image.open(glob.glob(S+skin+'/textures/*.png')[0]).convert('RGB')).astype('f4')/255;H=im.shape[0]
    for k,(u0,v0,u1,v1,W,Hh) in RG.items():
        y0,y1,x0,x1=[int(round(q*H)) for q in(v0,v1,u0,u1)];c=im[y0:y1,x0:x1];
        a=cv2.resize(c,(W,Hh),interpolation=cv2.INTER_CUBIC);soft=cv2.GaussianBlur(a,(0,0),2.2);wide=cv2.GaussianBlur(a,(0,0),22);det=(soft-wide)
        a=wide+det*(1.12+.45*old);sk=np.clip((a[...,0]-a[...,2])*4,0,1)
        # 살결: 모공, 옅은 반점, 혈색
        p=nz(Hh,W,1.5,1);p2=nz(Hh,W,3.2,2);q=nz(Hh,W,26,3);f=nz(Hh,W,7,4);pore=np.clip(-(p*.7+p2*.5)-.35,0,2)
        a*=(1-.022*pore+.007*p2)[...,None];a*=1+q[...,None]*np.array([.020,.008,.004]);spot=np.clip(f-2.0+(.35*old),0,1)*(.05+.09*old);a*=(1-spot[...,None]*np.array([.7,1,1.15]))
        a=np.clip(a,0,1)**1.08*np.array(tint);lum=cv2.GaussianBlur(det.mean(-1),(0,0),1.2)
        h=.5+lum*(1.7+1.9*old)-.013*pore+.004*p+.003*p2; gx=cv2.Sobel(h.astype('f4'),cv2.CV_32F,1,0)/8*11;gy=cv2.Sobel(h.astype('f4'),cv2.CV_32F,0,1)/8*11;l=np.sqrt(gx*gx+gy*gy+1);n=np.dstack([-gx/l,-gy/l,1/l])*.5+.5
        r=np.clip(.56+.05*q+.04*pore-.0*sk,.34,.75)
        Image.fromarray((np.dstack([np.clip(a,0,1),np.clip(h,0,1)])*255).astype('u1'),'RGBA').save(f'tex/{out}{k}_A.png');Image.fromarray((np.dstack([n,r])*255).astype('u1'),'RGBA').save(f'tex/{out}{k}_N.png')
def remap(uv,k): u0,v0,u1,v1,_,_=RG[k];o=uv.copy();o[:,0]=(uv[:,0]-u0)/(u1-u0);o[:,1]=(uv[:,1]-(1-v1))/(v1-v0);return o
def eye():
    N=1024;y,x=np.mgrid[0:N,0:N].astype('f4');X=(x-N/2)/(N/2);Y=(y-N/2)/(N/2);r=np.hypot(X,Y);t=np.arctan2(Y,X);u=(t+np.pi)/(2*np.pi);ir=.47;sm=lambda a,b,q:(lambda w:w*w*(3-2*w))(np.clip((q-a)/(b-a),0,1))
    def ring(n,sd,s): q=nz(8,n,s,sd)[4];return np.interp(u*n,np.arange(n),q)
    a=np.ones((N,N,3),'f4')*[.60,.545,.50];v=nz(N,N,60,6);a*=1+.03*v[...,None];a*=1-sm(.55,1.,r)[...,None]*[.22,.42,.44]          # 흰자는 희지 않다
    w=np.abs(nz(N,N,9,8));ve=np.clip(1-w*9,0,1)*sm(.52,.80,r)*np.clip(.3+.6*nz(N,N,40,9),0,1);a*=1-ve[...,None]*[.10,.55,.52]
    f=ring(4096,5,2.2);g=ring(2048,15,6);rr=r/ir;iris=np.array([.050,.023,.011])*(1+.42*f*sm(.25,.6,rr)+.25*g)[...,None]*(1.15-.55*sm(.55,1.,rr))[...,None]+np.exp(-((rr-.47)/.10)**2)[...,None]*[.028,.012,.004]
    m=1-sm(ir-.035,ir+.022,r+.004*g);a=a*(1-m[...,None])+np.clip(iris,.004,1)*m[...,None];a*=1-(.72*np.exp(-((r-ir)/.045)**2))[...,None];a*=np.clip((r-.185)/.022,.012,1)[...,None]
    sh=sm(.02,.46,X)*.72+sm(.22,.62,-X)*.30+sm(.45,.95,np.abs(Y))*.45;a*=1-np.clip(sh,0,.88)[...,None]*[.93,1,1]                      # 위 눈꺼풀 그늘. 그림의 오른쪽이 얼굴의 위다
    Image.fromarray((np.dstack([np.clip(a,0,1)**(1/2.2),np.full((N,N),.5)])*255).astype('u1'),'RGBA').save('tex/eye_A.png');Image.fromarray((np.dstack([np.full((N,N),.5),np.full((N,N),.5),np.ones((N,N)),np.full((N,N),.05)])*255).astype('u1'),'RGBA').save('tex/eye_N.png')
