"""잿더미 앞에 앉은 창고지기. 선 자세로 옷을 입힌 뒤, 엉덩이 아래를 허벅지와 정강이를 따라 굽힌다. 두 손에는 타다 만 장부의 끈을 쥐었다.
python3 seated.py  →  npc_keeperafter.pkl, motion_keeperafter.pkl, People/GranaryKeeperAfter.scene (person.py keeperafter)"""
import pickle,time,sys
from dress import *
from cast import cast,arms,lean
from faces import *
A=lambda *v:np.array(v,float)
def smooth(a,b,x): t=np.clip((x-a)/(b-a),0,1);return t*t*(3-2*t)
class Sit:
    def __init__(s,h):
        J=h.J;s.hip=(J['upperleg01.L']+J['upperleg01.R'])/2;s.knee=(J['lowerleg01.L']+J['lowerleg01.R'])/2;s.foot=(J['foot.L']+J['foot.R'])/2;s.r1,s.r2=15.,11.;s.Lt=s.hip[2]-s.knee[2]
        s.a0=-9.;s.a1=s.a0+s.r1*np.pi/2;s.b0=s.Lt-9.;s.b1=s.b0+s.r2*np.pi/2;s.top=s.hip[2]-s.a0;s.drop=0.
    def axis(s,z): return np.interp(z,[0,s.foot[2],s.knee[2],s.hip[2],s.hip[2]+20],[s.foot[0],s.foot[0],s.knee[0],s.hip[0],s.hip[0]])
    def path(s,t):
        """엉덩이에서 t(cm)만큼 내려온 곳의 자리(x,z)와 앞쪽 방향"""
        x0,z0=s.hip[0],s.top;t=np.asarray(t,float);X=np.full_like(t,x0);Z=z0-(t-s.a0);A=np.zeros_like(t)
        m=(t>s.a0)&(t<=s.a1);a=(t-s.a0)/s.r1;X=np.where(m,x0+s.r1*(1-np.cos(a)),X);Z=np.where(m,z0-s.r1*np.sin(a),Z);A=np.where(m,a,A)
        xe,ze=x0+s.r1,z0-s.r1;m=(t>s.a1)&(t<=s.b0);X=np.where(m,xe+t-s.a1,X);Z=np.where(m,ze,Z);A=np.where(m,np.pi/2,A);xk=xe+s.b0-s.a1
        m=(t>s.b0)&(t<=s.b1);b=(t-s.b0)/s.r2;X=np.where(m,xk+s.r2*np.sin(b),X);Z=np.where(m,ze-s.r2*(1-np.cos(b)),Z);A=np.where(m,np.pi/2-b,A)
        m=t>s.b1;X=np.where(m,xk+s.r2,X);Z=np.where(m,ze-s.r2-(t-s.b1),Z);A=np.where(m,0,A);return X,Z,A
    def __call__(s,V):
        V=np.asarray(V,float);t=s.hip[2]-V[:,2];d=V[:,0]-s.axis(V[:,2])
        w=smooth(s.a0-7,s.a0+3,t)*(1-smooth(s.a1-2,s.a1+12,t));lim=s.r1*.80;soft=np.where(d>lim*.5,lim*.5+(lim*.5)*np.tanh((d-lim*.5)/(lim*.5)),d);d=d*(1-w)+soft*w       # 접히는 안쪽은 천이 겹치지 않게 눌러 준다
        w=smooth(s.b0-10,s.b0+2,t)*(1-smooth(s.b1-2,s.b1+12,t));lim=s.r2*.82;soft=np.where(d<-lim*.5,-lim*.5-(lim*.5)*np.tanh((-d-lim*.5)/(lim*.5)),d);d=d*(1-w)+soft*w
        X,Z,A=s.path(t);o=V.copy();m=t>s.a0;o[m,0]=(X+d*np.cos(A))[m];o[m,2]=(Z+d*np.sin(A))[m];o[:,2]-=s.drop;return o
    def normals(s,V,N,e=.05):
        U=np.where(abs(N[:,2:])<.9,[[0,0,1.]],[[1.,0,0]]);a=np.cross(N,U);a/=np.linalg.norm(a,axis=1,keepdims=True)+1e-9;b=np.cross(N,a);p=s(V);n=np.cross(s(V+a*e)-p,s(V+b*e)-p);l=np.linalg.norm(n,axis=1,keepdims=True);n=n/np.maximum(l,1e-9);return np.where(l>1e-7,n,N)
if __name__=='__main__':
    t0=time.time();C=cast();c=C['GranaryKeeper']
    c['pose']=lean(arms({'L':(.24,-1,.30),'R':(.24,-1,.30)},{'L':(-.46,-.16,1),'R':(-.50,-.20,1)},{'L':(-.62,-.20,.72),'R':(-.62,-.24,.72)},46),13,13,14,0)
    h,P=dressed('GranaryKeeper',C);Q=pickle.load(open('motion_keeper.pkl','rb'));B=Sit(h)
    lo=min(p[1][:,2].min() for p in P);B.drop=0;B.drop=float(min(B(p[1])[:,2].min() for p in P))
    out=[(n,B(V),B.normals(V,N),U,f) for n,V,N,U,f in P];mo=list(Q['M'])
    # 두 손 사이의 끈과, 끈에 매달린 탄 종이
    J=h.J;hd=[J['wrist.'+s]+(h.Jt['wrist.'+s]-J['wrist.'+s])*1.25 for s in 'LR'];a,b=[B(q[None])[0] for q in hd];m=Mesh();pm=Mesh();am=Mesh();up=A(0,0,1.);print('손',a.round(1),b.round(1),'무릎',B(B.knee[None])[0].round(1),'엉덩이',B(B.hip[None])[0].round(1))
    t=np.linspace(0,1,26)[:,None];L=a+(b-a)*t+up*(-5.5*4*t*(1-t))+A(3.2,0,.4);tube(m,L,.27,8,9)
    for e,sg in((a,-1),(b,1)):                                        # 손에서 늘어진 끝
        s=np.linspace(0,1,16)[:,None];tube(m,e+A(3.2,0,.4)+A(1.5,sg*.5,0)*np.sin(s*1.6)*s**.5-up*(8.5+1.6*sg)*s**1.1,[.27]*13+[.24,.19,.10],8,9)
    c0=L[13]+A(.3,0,-.2);u=np.linspace(-1,1,13);v=np.linspace(0,1,11);UU,VV=np.meshgrid(u,v,indexing='ij');rr=np.random.default_rng(4)
    for k in range(4):                                                # 끈에 꿰인 채 남은 장부의 등
        W=4.6-.35*k;H=6.2-1.1*k+rr.random();ed=1+.20*np.sin(UU*7+k*2)+.12*np.sin(UU*17+k);X=c0[0]+.35*k+.8*np.sin(VV*2+k)*VV;Y=c0[1]+UU*W;Z=c0[2]+.6-VV*H*ed;g=np.stack([X,Y,Z],-1);grid(pm,g[:,:8],np.stack([UU*.12,VV*.16],-1)[:,:8]);grid(am,g[:,7:]+A(.03,0,0),np.stack([UU*.3,VV*.3],-1)[:,7:])
        grid(pm,g[:,:8]-A(.05,0,0),np.stack([UU*.12,VV*.16],-1)[:,:8],flip=True);grid(am,g[:,7:]-A(.05,0,0),np.stack([UU*.3,VV*.3],-1)[:,7:],flip=True)
    for n,q in(('cord_red',m),('paper_old',pm),('paper_burnt',am)): z=q.arrays();out.append((n,)+z);mo.append(np.zeros((len(z[0]),7),'f4'))
    pivot=B(Q['pivot'][None])[0];pickle.dump(out,open('npc_keeperafter.pkl','wb'));pickle.dump(dict(M=mo,pivot=pivot),open('motion_keeperafter.pkl','wb'));print('목',pivot.round(1),'앉은 높이',(B(B.hip[None])[0][2]-10).round(1),'초',round(time.time()-t0))
    reset();M={}
    def mt(k):
        if k not in M:
            if k in TINT: M[k]=bmat(k,TINT[k][0],0,TINT[k][1])
            else: M[k]=bmat(k,k,0 if k=='eye' else .25)
        return M[k]
    show(out,mt);z=pivot[2]+12;studio([('sit_b',(230,-130,95),(18,0,58),40),('sit_c',(120,150,120),(20,0,70),40),('sit_f',(150,-20,92),(22,0,72),34)],28,560,640)
