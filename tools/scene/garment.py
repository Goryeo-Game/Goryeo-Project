from bl import *;from geo import Mesh,lathe,tube,box,grid,Rz,Rx,Ry,basis
from mathutils.bvhtree import BVHTree
class Body:
    def __init__(s,h):
        s.h=h;G=base()[4];s.F=base()[2][G=='body'];s.V=h.V;arm=np.zeros(len(h.V))
        for n,l in WT.items():
            if any(k in n for k in('arm','wrist','finger','metacarpal','head','jaw','oris','levator','eye','orbicularis','temporalis','risorius','special','tongue')):
                for i,w in l: arm[int(i)]+=w
        i=np.unique(s.F);i=i[arm[i]<.35];s.t=h.V[i];hw=np.zeros(len(h.V))
        for n,l in WT.items():
            if any(k in n for k in('wrist','finger','metacarpal','head','jaw','neck02','neck03','oris','levator','eye','orbicularis','temporalis','risorius','special','tongue','foot','toe')):
                for q,w in l: hw[int(q)]+=w
        s.core=s.F[hw[s.F].max(1)<.5]
    def shell(s,off,zmax,zmin):
        import bmesh
        o=obj('core',s.V,s.core);bm=bmesh.new();bm.from_mesh(o.data);bmesh.ops.delete(bm,geom=[v for v in bm.verts if not v.link_faces],context='VERTS');bmesh.ops.holes_fill(bm,edges=[e for e in bm.edges if e.is_boundary],sides=0);bmesh.ops.recalc_face_normals(bm,faces=bm.faces)
        for v in bm.verts: v.co=v.co+v.normal*off*.01
        bm.to_mesh(o.data);bm.free();return o
    def slice(s,z,d=3.):
        p=s.t[abs(s.t[:,2]-z)<d]
        if len(p)<4: return None
        return (p[:,0].max()+p[:,0].min())/2,(p[:,0].max()-p[:,0].min())/2,(p[:,1].max()+p[:,1].min())/2,np.abs(p[:,1]-(p[:,1].max()+p[:,1].min())/2).max()
    def collider(s,off=.004):
        o=obj('body',s.V,s.F);m=o.modifiers.new('d','DISPLACE');m.strength=off;m.mid_level=0;o.modifiers.new('c','COLLISION');o.collision.thickness_outer=.004;o.collision.cloth_friction=12;return o
def closed_tube(P,R,seg=28,ell=None):
    m=Mesh();P=np.asarray(P,float);tube(m,P,R,seg);v,n,u,f=m.arrays();return v,f
NECK={}
def neckline(o,it=40,hem=False):
    """목둘레의 잘린 가장자리를 매끈하게 다듬고, 깃이 따라갈 선으로 남긴다."""
    import bmesh;bm=bmesh.new();bm.from_mesh(o.data);bm.normal_update();left={e for e in bm.edges if e.is_boundary};loops=[]
    while left:
        e=left.pop();L=[e.verts[0],e.verts[1]]
        while True:
            n=[q for q in L[-1].link_edges if q in left]
            if not n: break
            left.discard(n[0]);L.append(n[0].other_vert(L[-1]))
        if L[-1] is L[0] and len(L)>20: loops.append(L[:-1])
    if not loops: bm.free();return
    L=(min if hem else max)(loops,key=lambda l:np.mean([v.co.z for v in l]));P=np.array([v.co for v in L]);old=P.copy()
    for _ in range(it): P=P*.5+(np.roll(P,1,0)+np.roll(P,-1,0))*.25
    mv=dict(zip(L,P-old));seen=set(L);cur=list(L)
    for v,d in mv.items(): v.co=v.co+mathutils.Vector(d)
    for ring in range(5):                 # 가장자리 가까운 천도 함께 옮긴다
        nx={}
        for v in cur:
            for e in v.link_edges:
                w=e.other_vert(v)
                if w not in seen: nx.setdefault(w,[]).append(mv[v])
        for w,d in nx.items(): mv[w]=np.mean(d,0)*.78;w.co=w.co+mathutils.Vector(mv[w])
        seen|=set(nx);cur=list(nx)
    if hem: bm.to_mesh(o.data);bm.free();return
    bm.normal_update();S=np.array([1,-1,1]);NECK[o.name]=(np.array([v.co for v in L])*100*S,np.array([v.normal for v in L])*S);bm.to_mesh(o.data);bm.free()
def garment(B,name,prof,sleeves=(),voxel=1.7,cut=(),pin=(),frames=45,wind=0,mass=.35,bend=.6,stiff=14,grav=1.,core=1.3,zcut=None,vn=None,thick=.35,uvtile=26.,extra=None,shrink=0):
    """prof: (z, 앞뒤 여유, 좌우 여유, 최소 앞뒤, 최소 좌우) 몸의 단면에 여유를 더한 몸통. sleeves: [(점들, 반지름들)]"""
    m=Mesh();rows=[];u=np.linspace(0,2*np.pi,65)
    for z,ea,eb,ma,mb in prof:
        q=B.slice(z) or (rows[-1][1],0,rows[-1][3],0);rows.append((z,q[0],max(q[1]+ea,ma),q[2],max(q[3]+eb,mb)))
    r=np.array(rows);zz=np.linspace(r[0,0],r[-1,0],int(abs(r[0,0]-r[-1,0])/2.5)+2);sg=np.sign(r[-1,0]-r[0,0]);I=lambda c:np.interp(zz*sg,r[:,0]*sg,r[:,c]);x0,a,y0,b=[I(c) for c in(1,2,3,4)]
    fold=lambda U,z:1+np.clip((r[:,0].max()-z)/r[:,0].max(),0,1)**1.4*(.045*np.sin(U*9+z*.01)+.03*np.sin(U*14+1.7))
    U,Z=np.meshgrid(u,zz,indexing='ij');f=fold(U,Z);P=np.stack([x0+np.cos(U)*a*f,y0+np.sin(U)*b*f,Z],-1);P=np.concatenate([np.broadcast_to(P[:,:1].mean(0,keepdims=True),(65,1,3)),P,np.broadcast_to(P[:,-1:].mean(0,keepdims=True),(65,1,3))],1)
    grid(m,P,P[...,:2]*0,closed_u=True);v,_,_,ff=m.arrays();os=[obj('t',v,ff)]
    for p,R in sleeves:
        p=np.asarray(p,float);t=np.linspace(0,1,24);tt=np.linspace(0,1,len(p));p=np.stack([np.interp(t,tt,p[:,k]) for k in range(3)],1);R=np.interp(t,tt,R);p=np.r_[p[:1]-(p[1]-p[0])*.2,p,p[-1:]+(p[-1]-p[-2])*.1];R=np.r_[.05,R,.05];mm=Mesh();tube(mm,p,R,22);v,_,_,ff=mm.arrays();os.append(obj('t',v,ff))
    import bmesh
    for q in os:                      # 겉과 안을 바로잡아야 하나로 합쳐진다
        bm=bmesh.new();bm.from_mesh(q.data);bmesh.ops.remove_doubles(bm,verts=bm.verts,dist=1e-5);bmesh.ops.holes_fill(bm,edges=[e for e in bm.edges if e.is_boundary],sides=0);bmesh.ops.recalc_face_normals(bm,faces=bm.faces)
        if bm.calc_volume(signed=True)<0: bmesh.ops.reverse_faces(bm,faces=bm.faces)
        bm.to_mesh(q.data);bm.free()
    if core: os.append(B.shell(core,0,0))
    ctx=bpy.context;bpy.ops.object.select_all(action='DESELECT');[o.select_set(True) for o in os];ctx.view_layer.objects.active=os[0];bpy.ops.object.join();o=os[0];o.name=name
    md=o.modifiers.new('r','REMESH');md.mode='VOXEL';md.voxel_size=voxel*.01;bpy.ops.object.modifier_apply(modifier='r');md=o.modifiers.new('s','SMOOTH');md.iterations=4;bpy.ops.object.modifier_apply(modifier='s')
    import bmesh;bm=bmesh.new();bm.from_mesh(o.data)          # 목, 소매 끝, 옷자락을 튼다
    kill=[];I2=lambda z,c:np.interp(z*sg,r[:,0]*sg,r[:,c])
    for vv in bm.verts:
        p=np.array(vv.co)*[100,-100,100]
        if (vn and p[0]>I2(p[2],1)+2 and p[2]>prof[0][0]-vn[1] and abs(p[1]-I2(p[2],3))<vn[0]*(1-(prof[0][0]-p[2])/vn[1])) or p[2]>prof[0][0]-.8 or p[2]<(prof[-1][0] if zcut is None else zcut)+.8 or any(0<(p-c)@n<3.4 and np.linalg.norm((p-c)-n*((p-c)@n))<rr*1.1 and (p[2]<r[:,0].min() or np.hypot((p[0]-I2(p[2],1))/I2(p[2],2),(p[1]-I2(p[2],3))/I2(p[2],4))>1.06) for c,n,rr in cut): kill.append(vv)
    bmesh.ops.delete(bm,geom=kill,context='VERTS')
    zb=(prof[-1][0] if zcut is None else zcut)+.8              # 잘린 끝을 반듯하게
    for vv in bm.verts:
        if not vv.is_boundary: continue
        p=np.array(vv.co)*[100,-100,100]
        if p[2]<zb+3: vv.co.z=zb*.01;continue
        for c,n,rr in cut:
            q=(p-c)@n
            if -3<q<3.4 and np.linalg.norm((p-c)-n*q)<rr*1.2: p=p-n*q;vv.co=p*[.01,-.01,.01]
    bm.to_mesh(o.data);bm.free()
    V=np.array([w.co for w in o.data.vertices])*[100,-100,100];uv=np.zeros((len(V),2));per=np.zeros(len(V));best=np.full(len(V),1e9)
    for p,R in sleeves:
        p=np.asarray(p,float);L=0;M=basis(p[1]-p[0])
        for i in range(len(p)-1):
            d=p[i+1]-p[i];l=np.linalg.norm(d);t=np.clip((V-p[i])@d/l/l,0,1);c=p[i]+t[:,None]*d;q=np.linalg.norm(V-c,axis=1);rr=R[i]*(1-t)+R[i+1]*t;ok=(q<rr*1.25)&(q<best)&((i>1)|((i==1)&(t>.12)));dn=d/l;x=M[:,0]-dn*(M[:,0]@dn);x/=np.linalg.norm(x);M=np.stack([x,np.cross(dn,x),dn],1);an=np.arctan2((V-c)@M[:,1],(V-c)@M[:,0]);w=round(2*np.pi*R[-1]/uvtile*2)/2 or .5;uv[ok]=np.c_[an/(2*np.pi)*w,(L+t*l)/uvtile][ok];per[ok]=w;best[ok]=q[ok];L+=l
    t=per==0;w=max(1,round(2*np.pi*b.max()/uvtile));an=np.arctan2(V[:,1]-np.interp(V[:,2]*sg,r[:,0]*sg,r[:,3]),V[:,0]-np.interp(V[:,2]*sg,r[:,0]*sg,r[:,1]));uv[t]=np.c_[an/(2*np.pi)*w,(np.hypot(V[:,0]-r[0,1],V[:,1]-r[0,3])-V[:,2])/uvtile][t];per[t]=w
    l=o.data.uv_layers.new(name='UVMap')
    for pl in o.data.polygons:
        vi=list(pl.vertices);q=uv[vi].copy();pp=per[vi].max()
        if len(set(per[vi]))==1: q[:,0]+=np.where(q[:,0]<q[:,0].max()-pp/2,pp,0)
        else: q=np.c_[(V[vi]@[.6,.8,0])/uvtile,-V[vi][:,2]/uvtile]
        for k,li in enumerate(pl.loop_indices): l.data[li].uv=q[k]
    g=o.vertex_groups.new(name='pin')
    for i,p in enumerate(V):
        for z0,z1,wt in pin:
            if z0<=p[2]<=z1 and per[i]==per[t].max() if t.any() else False: g.add([i],wt,'REPLACE')
    if extra: extra(o,V,g)
    if frames:
        c=o.modifiers.new('cloth','CLOTH');s=c.settings;s.quality=6;s.mass=mass;s.tension_stiffness=s.compression_stiffness=stiff;s.shear_stiffness=4;s.bending_stiffness=bend;s.air_damping=1.5;s.vertex_group_mass='pin';s.effector_weights.gravity=grav;s.shrink_min=shrink
        c.collision_settings.collision_quality=3;c.collision_settings.distance_min=.004;c.collision_settings.use_self_collision=False;c.point_cache.frame_start=1;c.point_cache.frame_end=frames
        sc=bpy.context.scene;sc.frame_start=1;sc.frame_end=frames
        for fr in range(1,frames+1): sc.frame_set(fr)
        bpy.context.view_layer.objects.active=o;o.select_set(True);bpy.ops.object.modifier_apply(modifier='cloth')
    neckline(o)
    if thick: q=o.modifiers.new('k','SOLIDIFY');q.thickness=thick*.01;q.offset=1
    q=o.modifiers.new('sm','SMOOTH');q.factor=.35;q.iterations=2;o.data.polygons.foreach_set('use_smooth',[True]*len(o.data.polygons));return o
def under_v(B,top,depth,off=1.0):
    """깃 사이로 보이는 속저고리"""
    o=B.shell(off,0,0);import bmesh;c=B.slice(top-6);bm=bmesh.new();bm.from_mesh(o.data)
    for _ in range(2): bmesh.ops.subdivide_edges(bm,edges=[e for e in bm.edges if (e.verts[0].co.z*100>top-depth-9)],cuts=1,use_grid_fill=True)
    bmesh.ops.delete(bm,geom=[v for v in bm.verts if v.co.x*100<c[0]-1 or v.co.z*100<top-depth-5 or v.co.z*100>top-1.2 or abs(v.co.y*100)>10.5],context='VERTS');bm.to_mesh(o.data);bm.free()
    if o.data.uv_layers: o.data.uv_layers.remove(o.data.uv_layers[0])
    l=o.data.uv_layers.new(name='UVMap');[setattr(l.data[i],'uv',(o.data.vertices[q.vertex_index].co.y*3.8,o.data.vertices[q.vertex_index].co.z*3.8)) for i,q in enumerate(o.data.loops)]
    o.data.polygons.foreach_set('use_smooth',[True]*len(o.data.polygons));return o
def outside(o,skirt,c,z1,gap=1.0,reach=9.,rounds=3):
    """저고리 자락이 치마 속으로 파고든 곳을 치마 겉으로 밀어내고 고르게 편다."""
    import bmesh;S=Surf(skirt);bm=bmesh.new();bm.from_mesh(o.data);sc=np.array([100,-100,100.]);sel=[]
    for v in bm.verts:
        p=np.array(v.co)*sc
        if p[2]>z1: continue
        d=p[:2]-c;q=S.around(c,np.arctan2(d[1],d[0]),p[2])
        if q and np.linalg.norm(d)<np.linalg.norm(q[0][:2]-c)+reach: sel.append(v)
    for k in range(rounds):
        for _ in range(8 if k else 22):
            new={v:v.co*.4+sum((e.other_vert(v).co for e in v.link_edges),mathutils.Vector())/len(v.link_edges)*.6 for v in sel if not v.is_boundary}
            for v,co in new.items(): v.co=co
        for v in sel:
            p=np.array(v.co)*sc;d=p[:2]-c;l=np.linalg.norm(d);q=S.around(c,np.arctan2(d[1],d[0]),p[2])
            if q:
                m=np.linalg.norm(q[0][:2]-c)+gap
                if l<m: p[:2]=c+d/l*m;v.co=mathutils.Vector(p/sc)
    bm.to_mesh(o.data);bm.free()
class Surf:
    """만들어진 천 위에 깃, 띠, 갑옷을 얹기 위한 투영"""
    def __init__(s,o): V,N,U,F=baked(o);s.V=V;s.b=BVHTree.FromPolygons(V.tolist(),F.tolist())
    def ray(s,p,d):
        q=s.b.ray_cast(mathutils.Vector(p),mathutils.Vector(d));
        if q[0] is None: return None
        n=np.array(q[1]);d=np.asarray(d,float);return np.array(q[0]),(-n if n@d>0 else n)
    def inner(s,c,az,z): d=np.array([np.cos(az),np.sin(az),0]);q=s.ray(np.array([c[0],c[1],z]),d);return None if q is None else (q[0],-q[1] if q[1]@d<0 else q[1])
    def front(s,x,y,z): q=s.ray([x,y,z],[1,0,0]);return None if q is None else (q[0],-q[1] if q[1][0]<0 else q[1])
    def around(s,c,az,z,far=90): d=np.array([np.cos(az),np.sin(az),0]);return s.ray(np.array([c[0],c[1],z])+d*far,-d)
def ribbon(m,P,N,w,th=.5,off=.35,tile=26.):
    """점과 바깥 방향을 따라가는 납작한 띠"""
    P=np.asarray(P,float);N=np.asarray(N,float);
    for _ in range(2): N[1:-1]=(N[:-2]+2*N[1:-1]+N[2:])/4;P[1:-1]=(P[:-2]+2*P[1:-1]+P[2:])/4
    N/=np.linalg.norm(N,axis=1,keepdims=True);d=np.gradient(P,axis=0);d/=np.linalg.norm(d,axis=1,keepdims=True);s=np.cross(N,d);s/=np.linalg.norm(s,axis=1,keepdims=True);w=np.broadcast_to(w,len(P))[:,None]/2;L=np.r_[0,np.cumsum(np.linalg.norm(np.diff(P,axis=0),axis=1))]
    prof=[(-1,0),(-1.0,.7),(-.9,1),(0,1.12),(.9,1),(1.0,.7),(1,0),(0,-.2),(-1,0)];Q=np.stack([P+s*w*a+N*(off+th*(b-.0)) for a,b in prof],0);U=np.stack([np.stack([np.full(len(P),a*.12),L/tile],-1) for a,b in prof],0);grid(m,Q,U,closed_u=True)
    v,n,u,f=m.v[-1],m.n[-1],m.uv[-1],m.f[-1]
    c=np.repeat((P+N*(off+th*.5))[None],len(prof),0).reshape(-1,3);bad=np.einsum('ij,ij->i',n,v-c)<0
    if bad.mean()>.5: m.n[-1]=-n;m.f[-1]=f[:,[0,2,1]]
