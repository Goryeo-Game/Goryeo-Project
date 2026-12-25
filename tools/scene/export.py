import struct,pickle,sys,os
MARCH=os.environ.get('MARCH')                             # 에피소드 1-2의 들판. day는 FIRE=1 AFTER=1과 함께 준다
YEORI=os.environ.get('YEORI')                             # 여리참의 하루. dawn, noon, evening을 FIRE=1 AFTER=1과 함께 준다
if YEORI: from yeori_layout import *
elif MARCH: from march_layout import *
else: from layout import *
def fstr(s): b=s.encode()+b'\0';return struct.pack('<i',len(b))+b
def arr(a,t='<f4',w=1): a=np.ascontiguousarray(a,t);return struct.pack('<i',a.size//w)+a.tobytes()
def tangents(v,n,uv,f):
    e1,e2=v[f[:,1]]-v[f[:,0]],v[f[:,2]]-v[f[:,0]];d1,d2=uv[f[:,1]]-uv[f[:,0]],uv[f[:,2]]-uv[f[:,0]];r=d1[:,0]*d2[:,1]-d2[:,0]*d1[:,1];r=np.where(abs(r)<1e-9,1e-9,r)[:,None]
    tu=(e1*d2[:,1:]-e2*d1[:,1:])/r;tv=(e2*d1[:,:1]-e1*d2[:,:1])/r;T=np.zeros_like(v);B=np.zeros_like(v)
    ar=np.linalg.norm(np.cross(e1,e2),axis=1,keepdims=True)
    for k in range(3): np.add.at(T,f[:,k],tu/(np.linalg.norm(tu,axis=1,keepdims=True)+1e-9)*ar);np.add.at(B,f[:,k],tv/(np.linalg.norm(tv,axis=1,keepdims=True)+1e-9)*ar)
    T-=n*(T*n).sum(1,keepdims=True);l=np.linalg.norm(T,axis=1,keepdims=True);alt=np.cross(n,np.where(abs(n[:,2:])<.9,[[0,0,1.]],[[1.,0,0]]));alt/=np.linalg.norm(alt,axis=1,keepdims=True);T=np.where(l>1e-6,T/np.maximum(l,1e-9),alt)
    return T,np.where((np.cross(n,T)*B).sum(1)<0,-1.,1.)
meshes=[]
for (sf,k),m in S.chunks.items():
    if m.v: meshes.append((f'{k}_{sf}',sf,m,None))
for n,(sf,m) in S.meshes.items():
    if S.inst[n]: meshes.append((n,sf,m,np.array(S.inst[n])))
sn=list(S.surf);o=[struct.pack('<ii',0x4E435347,5 if FIRE else 2),struct.pack('<i',len(sn))];tri=vt=ti=0
for n in sn: q=S.surf[n];o+=[fstr(n),fstr(q['tex']),struct.pack('<8fi',*q['tint'],q['rough'],q['snow'],q['emit'],q['bump'],q['metal'],int(q['skin']))]
o.append(struct.pack('<i',len(meshes)));out=[]
for n,sf,m,I in meshes:
    v,nn,uv,f=m.arrays();nn=nn.copy();bad=np.linalg.norm(nn,axis=1)<.5;fn=np.zeros_like(v);g=np.cross(v[f[:,2]]-v[f[:,0]],v[f[:,1]]-v[f[:,0]]);[np.add.at(fn,f[:,k],g) for k in range(3)];nn[bad]=fn[bad]+[0,0,1e-6];nn=nn/np.maximum(np.linalg.norm(nn,axis=1,keepdims=True),1e-9);a=v[f];ok=np.linalg.norm(np.cross(a[:,1]-a[:,0],a[:,2]-a[:,0]),axis=1)>1e-4;f=f[ok];T,sg=tangents(v,nn,uv,f)
    assert np.isfinite(v).all() and np.isfinite(T).all(),n
    I=np.array([[0,0,0,0,0,0,1,1,1,1.]]) if I is None else I;tri+=len(f);ti+=len(f)*len(I);vt+=len(v)
    o+=[fstr(n),struct.pack('<iii',sn.index(sf),int(n in S.flick),int(n not in S.nosh)),arr(v,w=3),arr(nn,w=3),arr(np.c_[T,sg],w=4),arr(uv,w=2),arr(f,'<u4'),arr(I)]+([arr([])] if FIRE else []);out.append((n,sf,v,nn,uv,f,I))
o+=[arr(np.array(S.col))];o.append(struct.pack('<i',len(S.lights)))
for p,c,cd,r,fl,sh,sz in S.lights: o.append(struct.pack('<10fi',*p,*c,cd,r,fl,sz,int(sh)))
o.append(struct.pack('<i',len(S.marks)))
for n,p,y in S.marks: o+=[fstr(n),struct.pack('<4f',*p,y)]
if FIRE:                                    # 3판부터: 분위기 번호와 움직이는 불길·연기 그림
    o.append(struct.pack('<ii',{'dawn':3,'evening':4}.get(YEORI,2 if AFTER else 1),len(S.sprites)))
    for k,p,w,h,ph in S.sprites: o+=[struct.pack('<i6f',int(k=='smoke'),*p,w,h,ph)]
    assert len(S.sg)==len(S.sprites);o+=[arr([S.lg[i] for i in range(len(S.lights))],'<i4'),arr(S.sg,'<i4'),arr([S.cg[i] for i in range(len(S.col))],'<i4'),arr(S.zones)]   # 5판: 묶음 번호와 연기가 짙은 자리(x,y,z,반지름)
OUT='Yeori'+YEORI.capitalize() if YEORI else {'day':'MarchDay','night':'MarchNight'}[MARCH] if MARCH else 'GaegyeongAfter' if AFTER else 'GaegyeongFire' if FIRE else 'GaegyeongNight'
b=b''.join(o);import zlib;z=zlib.compress(b,9);print('압축 MB',len(z)/1e6)
if not os.environ.get('PEOPLE'): open(OUT+'.scene','wb').write(struct.pack('<ii',0x5A435347,len(b))+z)
pickle.dump(dict(m=out,s=S.surf,l=S.lights,k=S.marks,c=S.col,sp=S.sprites if FIRE else [],cg=[S.cg[i] for i in range(len(S.col))] if FIRE else None),open(f'yeori_{YEORI}.pkl' if YEORI else f'march_{MARCH}.pkl' if MARCH else 'after.pkl' if AFTER else 'fire.pkl' if FIRE else 'scene.pkl','wb'))
print('MB',len(b)/1e6,'meshes',len(meshes),'unique tris',tri,'verts',vt,'drawn tris',ti,'instances',sum(len(x[6]) for x in out),'lights',len(S.lights),'shadowed',sum(l[5] for l in S.lights))
