"""불타는 골목에 쓰는 질감과 불길·연기 플립북을 만든다. 불길은 ../fire/flame.c의 계산 결과를 쓴다."""
import re
src=open('textures.py').read().split('\n')
a=[i for i,l in enumerate(src) if l.startswith("save('snow'")][0];b=[i for i,l in enumerate(src) if l.startswith("save('ground'")][0]
exec('\n'.join(src[:47]));
g='\n'.join(src[a+1:b]);exec(g)
# 눈이 녹아 젖고 재가 앉은 땅
ash=ss(.50,.74,noise(1.5,2,46)*.66+.30*mid+.06*fine);wet2=1-ss(.34,.60,hh);bit=ss(.74,.80,noise(.6,60,300));c=lerp(C(.060,.046,.036),C(.150,.116,.088),mid*.7+fine*.3)*(1-.35*wet2)[...,None];c=lerp(c,lerp(C(.20,.19,.18),C(.40,.385,.37),hh),ash*.62);c=lerp(c,C(.02,.018,.017),bit*.8)
save('groundash',c,hh+.05*bit,.90-.55*wet2*(1-ash)-.04*fine,15)
# 숯: 갈라진 틈에서 불씨가 비친다
d1,d2,i=voronoi(2600,1.,.42);e=d2-d1;cr=1-ss(0,6,e);tone=rng.random(2600)[i];hot=ss(.56,.80,noise(1.5,2,20));c=lerp(C(.012,.011,.011),C(.05,.047,.045),tone*.5+.5*fine);c=lerp(c,C(.17,.165,.16),ss(.62,.85,noise(1.,6,90))*.55*(1-hot))
gl=cr*hot;soft=nd.gaussian_filter(gl,5,mode='wrap');hv=np.clip(.75*gl+.9*soft,0,1);c=c*(1-.6*hv)[...,None]+C(.80,.115,.008)*(hv**1.6)[...,None];c=c+C(.2,.24,.03)*ss(.70,1.,hv)[...,None]
save('coal',c,.6-.5*cr+.12*fine,.92+0*cr,20)
c=lerp(C(.014,.013,.012),C(.060,.056,.053),noise(1.0,3,400,sx=1,sy=14));c*=(1-.6*cr)[...,None];save('char',c,.55-.45*cr+.2*(noise(.6,30,512,sx=1,sy=26)-.5),.80+.12*fine,18)
# 플립북 8x8. 끝과 처음을 겹쳐 끊기지 않게 돈다.
from PIL import Image
def seq(d,w,h,n=64,x=16):
    f=[np.fromfile(f'../fire/{d}/{k:03d}.f','f4').reshape(h,w,4) for k in range(n+x)];o=f[:n]
    for k in range(x): t=k/x;t=t*t*(3-2*t);o[k]=f[n+k]*(1-t)+f[k]*t
    return o
def edge(w,h,l,t,b): X,Y=np.meshgrid((np.arange(w)+.5)/w,(np.arange(h)+.5)/h);return ss(0,l,np.minimum(X,1-X))*ss(0,t,Y)*ss(0,b,1-Y)
def book(n,F,w,h):
    A=np.zeros((8*h,8*w,4),'f4')
    for k,q in enumerate(F): A[k//8*h:(k//8+1)*h,k%8*w:(k%8+1)*w]=q
    c=np.clip(A[...,:3],0,1);A[...,:3]=np.where(c<=.0031308,c*12.92,1.055*np.maximum(c,1e-6)**(1/2.4)-.055);Image.fromarray((np.clip(A,0,1)*255+.5).astype('u1'),'RGBA').save(f'tex/{n}.png');print(n,A.shape)
X,Y=np.meshgrid((np.arange(160)+.5)/80-1,1-(np.arange(224)+.5)/224);E=(edge(160,224,.12,.10,.03)*ss(.0,.17,Y-.02-.30*np.abs(X)**1.6+.03*np.sin(X*19)+.02*np.sin(X*37+1)))[...,None];TF=C(1.,.74,.34)
book('fire_book',[np.concatenate([(1-np.exp(-q[...,:3]*.95))*TF*E,q[...,3:]*E],-1) for q in seq('fire',160,224)],160,224)
out=[];Hc=134                                      # 연기는 천장에 막혀 퍼지는 윗부분을 버린다
X,Y=np.meshgrid((np.arange(120)+.5)/60-1,1-(np.arange(Hc)+.5)/Hc);E=(edge(120,Hc,.22,.34,.02)*ss(0,.42,Y-.22*np.abs(X))*(1-ss(.10+.75*ss(0,.5,Y),.30+.75*ss(0,.5,Y),np.abs(X))))[...,None]
for q in seq('smoke',120,168): q=q[168-Hc:];al=q[...,3:];s=q[...,:1]/np.maximum(al,1e-3);out.append(np.concatenate([np.repeat(np.clip(s,0,1),3,-1),np.clip(al-.02,0,1)*E],-1))
book('smoke_book',out,120,Hc)
