"""들판과 숲에 놓는 것: 소나무, 마른 풀, 쓰러진 나무. march_layout.py와 yeori_layout.py가 함께 쓴다.
쓰기 전에 bark, needle, straw, woodpale 면을 정해 두어야 한다."""
from build import *
import palace as P
# 소나무 세 가지
def pine(k,h,far=''):
    q=np.random.default_rng(200+k);tr,lf=Mesh(),Mesh();b=A(q.normal()*30,q.normal()*30,0);pts=[b*(t/8)**1.6+A(q.normal()*7*(t>0),q.normal()*7*(t>0),h*t/8) for t in range(9)];tube(tr,pts,np.linspace(17,4,9),9,90)
    for t in np.linspace(.42,1.,9):
        i=t*8;c=np.array([np.interp(i,range(9),[p[j] for p in pts]) for j in range(3)]);n=5 if t<.9 else 3
        for a in np.arange(n)*2*np.pi/n+q.random()*6:
            L=(1.12-t)*h*q.uniform(.30,.46)+26;e=c+A(np.cos(a)*L,np.sin(a)*L,-L*.12+q.normal()*8);tube(tr,[c,(c+e)/2+A(0,0,L*.07),e],[5.2*(1.25-t),3.2*(1.25-t),1.4],5,60);w=L*.52
            for f in((.8,) if far else (.58,1.)):                          # 잎은 짧은 바늘 다발. 가운데의 뭉치가 눈을 받는다
                p=c+(e-c)*f+A(q.normal()*w*.25,q.normal()*w*.25,7+q.normal()*4);rr=w*q.uniform(.58,.80)*(1.25 if far else 1);lf.merge(P.lump(p-A(0,0,3),(rr*.36,rr*.36,rr*.13),int(q.integers(9999)),6));m=64 if far else 190;az=q.random(m)*6.28;el=q.uniform(-.35,1.05,m);d=np.stack([np.cos(az)*np.cos(el),np.sin(az)*np.cos(el),np.sin(el)],-1);o=p+d*[rr*.62,rr*.62,rr*.2]*q.uniform(.5,1.,(m,1));l=q.uniform(15,33,m)[:,None]*(1.3 if far else 1);wd=2.9 if far else 1.35;sd=np.cross(d,q.normal(size=(m,3)));sd/=np.linalg.norm(sd,axis=1,keepdims=True);V3=np.stack([o-sd*wd,o+sd*wd,o+d*l],1).reshape(-1,3);N3=np.repeat(d*.6+[0,0,.55],3,0);N3/=np.linalg.norm(N3,axis=1,keepdims=True);F3=np.arange(m*3).reshape(-1,3);U3=np.tile([[0,0],[.05,0],[.02,.3]],(m,1));lf.add(V3,N3,U3,F3)
    S.proto(f'pine{k}t'+far,'bark',tr);S.proto(f'pine{k}l'+far,'needle',lf)
for k,h in enumerate((620,760,540)): pine(k,h);pine(k,h,'f')      # f는 멀리 서는 것
def pine_near(k,h,g='n',clump='snowclump'):
    """바로 곁을 지나가며 보는 소나무. 가지마다 잔가지가 갈라지고, 잔가지 끝에 가는 바늘잎이 다발로 난다.
    g가 n이면 곁에 서는 것, m이면 몇 걸음 떨어진 것, z면 멀리 서는 것"""
    count,wide,long,sides=dict(n=(54,.40,1.,5),m=(13,.90,1.15,3),z=(5,1.9,1.5,0))[g]
    q=np.random.default_rng(260+k);tr,lf,sn=Mesh(),Mesh(),Mesh();b=A(q.normal()*34,q.normal()*34,0);pts=[b*(t/12)**1.6+A(q.normal()*6*(t>0),q.normal()*6*(t>0),h*t/12) for t in range(13)];tube(tr,pts,np.interp(np.arange(13),[0,1,12],[21,16.5,4]),14,90)
    def needles(o,d,m,L):
        """o에서 d쪽으로 난 잔가지 둘레의 바늘잎"""
        t=q.uniform(.30,1.02,m)[:,None];v=q.normal(size=(m,3));v-=(v@d)[:,None]*d;v/=np.linalg.norm(v,axis=1,keepdims=True);w=d*q.uniform(.55,1.15,(m,1))+v*q.uniform(.45,1.,(m,1))+[0,0,.12];w/=np.linalg.norm(w,axis=1,keepdims=True);p=o+d*L*t;l=q.uniform(8.5,14.5,(m,1))*long;sd=np.cross(w,q.normal(size=(m,3)));sd/=np.linalg.norm(sd,axis=1,keepdims=True)
        N3=np.repeat(v*.7+[0,0,.55],3,0);N3/=np.linalg.norm(N3,axis=1,keepdims=True);lf.add(np.stack([p-sd*wide,p+sd*wide,p+w*l],1).reshape(-1,3),N3,np.tile([[0,0],[.05,0],[.02,.3]],(m,1)),np.arange(m*3).reshape(-1,3))
    for t in np.linspace(.40,1.,9):
        i=t*12;c=np.array([np.interp(i,range(13),[p[j] for p in pts]) for j in range(3)]);n=5 if t<.9 else 3
        for a in np.arange(n)*2*np.pi/n+q.random()*6:
            L=(1.12-t)*h*q.uniform(.30,.46)+26;ax=A(np.cos(a),np.sin(a),0);sy=A(-ax[1],ax[0],0);P5=[c+ax*L*u+sy*L*.05*np.sin(u*5+a)+A(0,0,L*(.10*np.sin(u*2.6)-.13*u)+q.normal()*2*(u>0)) for u in np.linspace(0,1,7)];tube(tr,P5 if g!='z' else P5[::3],np.linspace(5.6,1.2,7 if g!='z' else 3)*(1.28-t),7 if g=='n' else 4,60)
            for f in(.42,.60,.76,.90,1.):
                p0=np.array([np.interp(f*6,range(7),[p[j] for p in P5]) for j in range(3)]);k2=3 if f<1 else 4
                for z in range(k2):
                    w0=(z-(k2-1)/2)*(1.05 if f==1 else 1.5)+q.normal()*.18;d=ax*np.cos(w0)+sy*np.sin(w0)+A(0,0,q.uniform(.05,.38));d/=np.linalg.norm(d);l=L*q.uniform(.17,.26)+9;sides and tube(tr,[p0,p0+d*l*.55+A(0,0,-l*.03),p0+d*l],[1.15,.8,.45],sides,50);needles(p0,d,count,l)
                if q.random()<.62 and g!='z': r2=L*q.uniform(.07,.12)+5;[sn.merge(P.lump(p0+ax*r2*o1+sy*r2*o2+A(0,0,2.6),(r2*w1,r2*w1*.8,r2*w1*.26),int(q.integers(9999)),9 if g=='n' else 6)) for o1,o2,w1 in((.3,0,1.),(1.1,q.normal()*.5,.62),(-.5,q.normal()*.6,.55))[:3 if g=='n' else 1]]      # 잔가지 위에 얹힌 눈
    for z in(.16,.27,.34):                                      # 부러지고 남은 마른 가지
        c=np.array([np.interp(z*12,range(13),[p[j] for p in pts]) for j in range(3)]);a=q.random()*6.28;L=q.uniform(24,58);tube(tr,[c,c+A(np.cos(a)*L*.6,np.sin(a)*L*.6,L*.05),c+A(np.cos(a)*L,np.sin(a)*L,-L*.10)],[2.6,1.7,.5],6,60)
    S.proto(f'pine{k}t'+g,'bark',tr);S.proto(f'pine{k}l'+g,'needle',lf);g!='z' and S.proto(f'pine{k}s'+g,clump,sn)
m=Mesh();q=np.random.default_rng(8)                          # 눈 위로 솟은 마른 풀
for _ in range(26): a=q.random()*6.28;L=q.uniform(24,62);b=A(q.normal()*11,q.normal()*11,-6);tube(m,[b,b+A(np.cos(a)*L*.12,np.sin(a)*L*.12,L*.6),b+A(np.cos(a)*L*.42,np.sin(a)*L*.42,L)],[.55,.45,.12],3,30)
S.proto('reed','straw',m)
def trunk(c,yaw,L=150,r=25,key='trunk'):
    """걸터앉을 만한 쓰러진 나무"""
    R=Rz(yaw)@Ry(90);c=A(*c);z=np.linspace(-L/2,L/2,13);k=np.random.default_rng(int(abs(c[0])+abs(c[1])));m=Mesh();lathe(m,[(.01,-L/2-1)]+[(r*(1+.05*np.sin(i*1.9)+.03*k.normal()),a) for i,a in enumerate(z)]+[(.01,L/2+1)],16,80,c=c+A(0,0,r-3),R=R,wob=.05);S.chunk('bark',key).merge(m)
    for s in(-1,1): lathe(S.chunk('woodpale',key),[(.01,0),(r*.86,0),(r*.9,-1)],16,40,c=c+Rz(yaw)@A(s*(L/2+1.6),0,0)+A(0,0,r-3),R=Rz(yaw)@Ry(90*s))
