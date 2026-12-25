"""떠나는 밤, 돌이 앞의 눈 위에 쓰는 글자. 획을 짧은 토막으로 나누어 게임에서 차례대로 나타나게 한다.
이름은 prop_snow_<누가>_<글자>_<획>_<토막>이고, 게임 코드(Story/SnowLesson.cpp)가 이 이름으로 찾는다.
좌표: x는 글자의 위쪽, y는 보는 사람의 오른쪽, z는 위. 가운데가 원점이다."""
import numpy as np
from geo import Mesh,grid,A,Rz,fbm
SPOT=A(1628,68,0);TOP=1.7                                  # 글자를 쓰는 자리와 쌓인 눈의 높이
# 획의 점 (x는 오른쪽, y는 아래, 한 글자가 1). 쓰는 차례대로 적었다
LETTERS={'stone':[[(.08,.13),(.50,.11),(.92,.13)],[(.50,.13),(.38,.42),(.22,.66),(.03,.86)],[(.35,.55),(.35,.76),(.36,.97)],[(.35,.55),(.60,.54),(.86,.54),(.86,.55),(.86,.76),(.85,.97)],[(.36,.93),(.60,.93),(.85,.93)]],
 'home':[[(.49,.00),(.53,.09)],[(.11,.15),(.08,.30)],[(.11,.16),(.50,.15),(.92,.15),(.91,.18),(.84,.30)],[(.24,.34),(.50,.33),(.78,.33)],[(.50,.34),(.36,.46),(.16,.57)],[(.40,.44),(.56,.60),(.58,.82),(.50,.97),(.39,.91)],[(.48,.56),(.32,.68),(.10,.78)],[(.54,.70),(.36,.84),(.10,.96)],[(.82,.44),(.71,.54),(.59,.60)],[(.58,.58),(.74,.78),(.97,.93)]],
 'live':[[(.27,.05),(.20,.23),(.07,.40)],[(.22,.26),(.52,.25),(.86,.25)],[(.52,.02),(.52,.45),(.52,.92)],[(.19,.58),(.50,.57),(.83,.57)],[(.04,.94),(.50,.93),(.97,.94)]],
 'go':[[(.20,.20),(.50,.19),(.80,.20)],[(.50,.02),(.50,.22),(.50,.43)],[(.04,.45),(.50,.44),(.97,.45)],[(.46,.46),(.33,.67),(.18,.87),(.50,.85),(.77,.82)],[(.66,.65),(.76,.79),(.87,.95)]]}
def path(st,size,r,wob):
    q=np.array(st,float);q=q+r.normal(size=q.shape)*wob;d=np.r_[0,np.cumsum(np.linalg.norm(np.diff(q,axis=0),axis=1))];n=max(int(d[-1]*size/.55),8);t=np.linspace(0,d[-1],n);c=np.stack([np.interp(t,d,q[:,k]) for k in(0,1)],1);w=5;f=np.hanning(w+2)[1:-1];f/=f.sum();p=np.pad(c,((w//2,w//2),(0,0)),'edge');c=np.stack([np.convolve(p[:,k],f,'valid') for k in(0,1)],1)
    c=(c-.5)*size;P=np.stack([-c[:,1],c[:,0]],1);s=np.r_[0,np.cumsum(np.linalg.norm(np.diff(P,axis=0),axis=1))];return P,s
def groove(P,s,r,w,off,seed):
    """눈을 파고 지나간 자국. 가운데는 눌려 어둡고 양옆으로 눈이 밀려 올라온다. 토막들을 차례대로 돌려준다."""
    d=np.gradient(P,axis=0);d/=np.maximum(np.linalg.norm(d,axis=1,keepdims=True),1e-9);nrm=np.stack([-d[:,1],d[:,0]],1);L=s[-1]
    a=np.array([-1.,-.80,-.58,-.40,-.27,-.12,.12,.27,.40,.58,.80,1.]);h=np.array([-.25,.28,.92,.80,.30,.10,.10,.30,.80,.92,.28,-.25]);v=np.array([0,.10,.21,.30,.365,.44,.56,.635,.70,.79,.90,1.])
    e=np.clip(np.minimum(s,L-s)/(w*.85),0,1);e=np.sqrt(1-(1-e)**2)                          # 양 끝은 둥글게 닫힌다
    k=np.arange(len(s))*.55;R=np.zeros((len(s),len(a),3))
    for j,(aa,hh) in enumerate(zip(a,h)):
        lump=1+.42*fbm(k*.62+j*3.1,j*.9,seed)*.8 if hh>.2 else 1.;wd=w*(1+.13*fbm(k*.45,aa*2,seed+1));q=P+nrm*(aa*wd*(.35+.65*e))[:,None];R[:,j,:2]=q;R[:,j,2]=hh*1.05*np.clip(lump,.45,1.7)*(.25+.75*e if hh>0 else 1)
    U=np.stack([np.repeat((s/16+off)[:,None],len(a),1),np.repeat(v[None],len(s),0)],-1);n=max(int(round(L/6.5)),1);cut=np.round(np.linspace(0,len(s)-1,n+1)).astype(int);full=Mesh();grid(full,R,U);V,N,_,_=full.arrays();N=N.reshape(R.shape);sg=np.sign(N[...,2].mean());o=[]
    ii=np.arange(len(a)-1)
    for c0,c1 in zip(cut[:-1],cut[1:]):
        m=Mesh();q=R[c0:c1+1];b=len(a);I,J=np.meshgrid(np.arange(c1-c0),ii,indexing='ij');kk=(I*b+J).ravel();F=np.concatenate([np.stack([kk,kk+b,kk+b+1],1),np.stack([kk,kk+b+1,kk+1],1)]);m.add(q.reshape(-1,3),N[c0:c1+1].reshape(-1,3)*sg,U[c0:c1+1].reshape(-1,2),F);o.append(m)
    return o
def build(S):
    S.surface('snowcut','snowcut',(1,1,1))
    # 바람에 쓸려 고르게 쌓인 눈. 바닥과 같은 질감을 쓰고, 가장자리로 갈수록 법선을 눕혀 눈이 드문드문 벗겨지게 한다
    S.surface('groundsnow','ground',snow=.70);n,k=72,26;t=np.linspace(0,2*np.pi,n+1);u=np.linspace(0,1,k);T,Q=np.meshgrid(t,u,indexing='ij');rr=128*(1+.22*fbm(np.cos(T)*1.2,np.sin(T)*1.2,77)*.7);X,Y=SPOT[0]+np.cos(T)*rr*Q*1.15,SPOT[1]+6+np.sin(T)*rr*Q*.80
    G=2.6*fbm(X/170,Y/130,5)*.6-1.2;f=np.clip((Q-.56)/.44,0,1);f=f*f*(3-2*f);Z=TOP*(1-f)+(G+.35)*f;m=Mesh();grid(m,np.stack([X,Y,Z],-1)[:,::-1],np.stack([Y/520+.5,-X/520],-1)[:,::-1]);assert m.n[0][:,2].mean()>.9
    z=1-.55*np.clip(f+.22*f*(1-f)*4*fbm(X/14,Y/14,79),0,1);d=np.stack([np.cos(T),np.sin(T)],-1)*np.sqrt(1-z*z)[...,None];m.n[0]=np.concatenate([d,z[...,None]],-1)[:,::-1].reshape(-1,3);S.proto('snowbed','groundsnow',m);S.put('snowbed',A(0,0,0));S.nosh.add('snowbed');c=0
    for who,x0,size,w,wob in(('mine',22.,35.,2.1,.006),('child',-23.,28.,1.85,.034)):
        for name,ST in LETTERS.items():
            r=np.random.default_rng(sum(map(ord,who+name)));row=22. if name=='stone' else -21.;tilt=Rz(r.normal()*(2 if who=='mine' else 7))[:2,:2]
            for i,st in enumerate(ST):
                P,s=path(st,size,r,wob);P=P@tilt.T+[row,x0]
                for j,g in enumerate(groove(P,s,r,w,r.random(),200+i*7+len(name))): p=f'prop_snow_{who}_{name}_{i}_{j}';S.proto(p,'snowcut',g);S.nosh.add(p);S.put(p,SPOT+A(0,0,TOP+.02+.012*i),Rz(90));c+=1
    S.mark('SnowLetters',SPOT+A(0,0,TOP),90);print('눈 위의 글자 토막',c)
