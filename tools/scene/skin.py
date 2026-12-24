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
    N=512;y,x=np.mgrid[0:N,0:N].astype('f4');r=np.hypot(x-N/2,y-N/2)/(N/2);t=np.arctan2(y-N/2,x-N/2);fib=nz(8,N*4,2,5)[4];fi=np.interp((t+np.pi)/(2*np.pi)*N*4,np.arange(N*4),fib);ir=.50
    a=np.ones((N,N,3),'f4')*[.74,.68,.63];v=nz(N,N,5,6);a-=np.clip(r-.72,0,1)[...,None]*[.25,.55,.55];a-=(np.clip(v-1.2,0,1)*.10*(r>.6))[...,None]*[.2,1,1]
    iris=np.array([.085,.040,.020])*(1+.35*fi[...,None]*(r[...,None]/ir))+np.clip(1-abs(r-.30)/.12,0,1)[...,None]*[.05,.022,.008];m=np.clip((ir-r)/.035,0,1)[...,None];a=a*(1-m)+iris*m;a*=(1-.75*np.exp(-((r-ir)/.035)**2))[...,None];a*=np.clip((r-.20)/.03,.02,1)[...,None]
    Image.fromarray((np.dstack([np.clip(a,0,1)**(1/2.2),np.full((N,N),.5)])*255).astype('u1'),'RGBA').save('tex/eye_A.png');Image.fromarray((np.dstack([np.full((N,N),.5),np.full((N,N),.5),np.ones((N,N)),np.full((N,N),.07)])*255).astype('u1'),'RGBA').save('tex/eye_N.png')
