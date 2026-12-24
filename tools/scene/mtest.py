"""눈감김, 입, 고개 회전이 맞는지 그려 본다. 엔진의 재질이 하는 계산과 같다."""
import sys,pickle
from faces import *;from dress import TINT
def pose(V,M,piv,blink,mouth,yaw,pitch):
    d=M[:,:3]*blink+M[:,3:6]*mouth;R=V+d-piv;y,p=np.radians(yaw),np.radians(pitch);x,yy,z=R.T;x2=x*np.cos(p)-z*np.sin(p);z2=x*np.sin(p)+z*np.cos(p);x3=x2*np.cos(y)-yy*np.sin(y);y3=x2*np.sin(y)+yy*np.cos(y);return V+d+M[:,6:]*(np.stack([x3,y3,z2],1)-R)
def walk(V,piv,ph,am=1.):
    """엔진 재질의 걷기 계산과 같다."""
    ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1));R=V-piv;H=R[:,2]+piv[2];hip=piv[2]*.585;side=ss(-5,5,R[:,1])*2-1;sw=np.sin(ph)*side*am;dn=np.clip(1-H/hip,0,1);M=V.copy();M[:,0]+=dn*hip*.36*sw;M[:,2]+=dn*np.maximum(np.cos(ph)*side,0)*9*am+abs(np.cos(ph))*1.6*am;arm=ss(14,21,abs(R[:,1]))*np.clip(-(R[:,2]+14)/45,0,1)*np.clip(1-dn*2.5,0,1);M[:,0]-=arm*11*sw;return M
if __name__=='__main__' and sys.argv[1]=='walk':
    for k in sys.argv[2:]:
        P=pickle.load(open(f'npc_{k}.pkl','rb'));Q=pickle.load(open(f'motion_{k}.pkl','rb'))
        for i,ph in enumerate((0,1.57,4.71)):
            reset();M={};mt=lambda n:M.setdefault(n,bmat(n,TINT[n][0],0,TINT[n][1]) if n in TINT else bmat(n,n,0 if n=='eye' else .25));show([(p[0],walk(p[1],Q['pivot'],ph,float(i>0)))+tuple(p[2:]) for p in P],mt);studio([(f'{k}_w{i}',(250,-190,110),(0,0,88),42)],20,420,560)
elif __name__=='__main__':
    for k in sys.argv[1:]:
        P=pickle.load(open(f'npc_{k}.pkl','rb'));Q=pickle.load(open(f'motion_{k}.pkl','rb'))
        for tag,a in(('r',(0,0,0,0)),('b',(1,0,0,0)),('m',(.0,.55,28,-6))):
            reset();M={}
            def mt(n):
                if n not in M:
                    M[n]=bmat(n,TINT[n][0],0,TINT[n][1]) if n in TINT else bmat(n,n,0 if n=='eye' else .25)
                    if 'armor' in n or n=='brass': M[n].node_tree.nodes['Principled BSDF'].inputs['Metallic'].default_value=.85
                return M[n]
            show([(p[0],pose(p[1],m,Q['pivot'],*a))+tuple(p[2:]) for p,m in zip(P,Q['M'])],mt);e=[p[1].mean(0) for p in P if p[0]=='eye'][0];studio([(k+'_'+tag,(e[0]+78,-24,e[2]-1),(e[0]-9,0,e[2]-6),29)],24,480,560)
