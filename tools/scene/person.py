"""사람 하나를 SceneData/People/<이름>.scene으로 담는다. 장면 파일과 같은 형식(4판)에 얼굴과 고개의 움직임이 더해진다."""
import struct,pickle,sys,os,re,ast,zlib
import numpy as np
from faces_names import SHORT
SHORT=dict(SHORT,GranaryKeeperAfter='keeperafter')      # 불이 꺼진 뒤 잿더미 앞에 앉은 창고지기 (seated.py)
def fstr(s): b=s.encode()+b'\0';return struct.pack('<i',len(b))+b
def arr(a,t='<f4',w=1): a=np.ascontiguousarray(a,t);return struct.pack('<i',a.size//w)+a.tobytes()
q=lambda a,k: np.round(np.asarray(a,float)*k)/k            # 뜻 없는 끝자리를 버려 작게 눌리게 한다
exec(open('export.py').read().split('def tangents')[1].join(['def tangents','']).split('meshes=[]')[0])
TINT={n:(t,ast.literal_eval(c),float(r or 1)) for n,t,c,r in re.findall(r"T\('(\w+)','(\w+)',(\([^)]*\))(?:,([\d.]+))?",open('dress.py').read())}
def surf(n):
    if n in TINT: t,c,r=TINT[n];return t,c,r,.6 if t=='hemp' else 1.,.85 if n.startswith('armor') or n=='brass' else 0,0
    return n,(1,1,1),1.,1.,0.,int(n.startswith('skin_'))
PRISON=dict(Makdong='makdong',Gopdan='gopdan',Soli='soli',Handol='handol',Kkeutsoe='kkeut',Bau='bau',Deokgeum='deok')      # 포로들 (prisoners.py). 앉은 모습은 이름 뒤에 Sit이 붙는다
SHORT.update({k+t:v+t.lower() for k,v in PRISON.items() for t in('','Sit') if os.path.exists(f'npc_{v}{t.lower()}.pkl')})
os.makedirs('People',exist_ok=True)
for ID,s in SHORT.items():
    if len(sys.argv)>1 and s not in sys.argv[1:]: continue
    P=pickle.load(open(f'npc_{s}.pkl','rb'));Q=pickle.load(open(f'motion_{s}.pkl','rb'));piv=Q['pivot'];G={}
    for (n,V,N,U,f),M in zip(P,Q['M']): assert len(V)==len(M),(n,len(V),len(M));G.setdefault(n,[]).append((V,N,U,f,M))
    names=list(G);o=[struct.pack('<ii',0x4E435347,4),struct.pack('<i',len(names))];tri=0
    for n in names: t,c,r,b,me,sk=surf(n);o+=[fstr('n_'+n),fstr(t),struct.pack('<8fi',*c,r,0.,0.,b,me,sk)]
    o.append(struct.pack('<i',len(names)))
    for i,n in enumerate(names):
        k=0;L=[[],[],[],[],[]]
        for V,N,U,f,M in G[n]: L[0].append(V);L[1].append(N);L[2].append(U);L[3].append(f+k);L[4].append(M);k+=len(V)
        V,N,U,f,M=[np.concatenate(x) for x in L];a=V[f];f=f[np.linalg.norm(np.cross(a[:,1]-a[:,0],a[:,2]-a[:,0]),axis=1)>1e-6];N=N/np.maximum(np.linalg.norm(N,axis=1,keepdims=True),1e-9);N[np.linalg.norm(N,axis=1)<.5]=[1,0,0];T,sg=tangents(V,N,U,f)
        assert np.isfinite(V).all() and np.isfinite(T).all() and np.isfinite(M).all(),n
        R=np.c_[q(M[:,:6],1024),q(M[:,6],256),q(V-piv,256)]
        o+=[fstr('person_'+n),struct.pack('<iii',i,0,int(n not in('teeth','eye'))),arr(q(V,512),w=3),arr(q(N,1024),w=3),arr(np.c_[q(T,1024),sg],w=4),arr(q(U,4096),w=2),arr(f,'<u4'),arr([[0,0,0,0,0,0,1,1,1,1.]]),arr(R)];tri+=len(f)
    o+=[arr(np.zeros((0,10))),struct.pack('<i',0),struct.pack('<i',1),fstr('Neck'),struct.pack('<4f',*piv,0),struct.pack('<ii',0,0)]
    b=b''.join(o);z=zlib.compress(b,9);open(f'People/{ID}.scene','wb').write(struct.pack('<ii',0x5A435347,len(b))+z);print(ID,'MB',round(len(z)/1e6,1),'원래',round(len(b)/1e6,1),'삼각형',tri,'면 종류',names)
