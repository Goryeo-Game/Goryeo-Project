import sys
from bl import *;from cast import *;import skin,paint
from geo import Mesh,rng
from hair import groom
skin.eye()
def head_hands(h,name,c,old,cut=None):
    """머리·목·가슴 위쪽과 손을 부드럽게 나눠 (표면 이름, V,N,UV,F) 목록으로"""
    out=[];zn=h.J['neck01'][2]
    for k in('head','hands'):
        if k=='head': kp=lambda c3,u: (u[:,0]>.615)&(u[:,1]>.12)&(u[:,1]<.86) | ((c3[:,2]>zn-4)&(np.abs(c3[:,1])<10)&(u[:,1]>.2)&(u[:,0]<.6))
        else: kp=lambda c3,u:(u[:,0]>.365)&(u[:,0]<.79)&(u[:,1]<.215)
        V,UV,f,ft=h.part(kp)
        if k=='head':   # 얼굴 섬과 목 아래(몸통 섬)를 나눈다
            fu=UV[ft].mean(1);isl=fu[:,0]>.615
        o=obj(name+k,V,f,(UV,ft));m=o.modifiers.new('s','SUBSURF');m.levels=m.render_levels=1
        VV,N,U,F=baked(o);bpy.data.objects.remove(o)
        U2=U.copy();U2[:,1]=1-U[:,1]
        if k=='head':
            fu=U2[F].mean(1);neck=fu[:,0]<.61;out.append(('skin_'+name+'_head',VV,N,skin.remap(U2,'head'),F[~neck]));out.append(('skin_'+name+'_hands',VV,N,U2*0+[.42,.55],F[neck]))
        else: out.append(('skin_'+name+'_hands',VV,N,skin.remap(U2,'hands'),F))
    R=[]
    for n,VV,N,U,F in out:
        if not len(F): continue
        i,inv=np.unique(F,return_inverse=True);u=U[i].copy();u[:,1]=1-u[:,1];R.append((n,VV[i],N[i],u,inv.reshape(-1,3)))
    for ce,r in h.eyes():
        m=Mesh();u=np.linspace(0,2*np.pi,33);w=np.linspace(0,np.pi,25);U,W=np.meshgrid(u,w,indexing='ij');from geo import grid
        look=np.array([1,(.03 if ce[1]>0 else -.03)*-1,-.02]);look/=np.linalg.norm(look);y=np.cross([0,0,1.],look);y/=np.linalg.norm(y);B=np.stack([np.cross(y,look)*-1,y,look],1)
        P=np.stack([np.cos(U)*np.sin(W),np.sin(U)*np.sin(W),np.cos(W)],-1)*r*.985;P=P@B.T+ce;uv=np.stack([.5+np.cos(U)*np.sin(W)*.5,.5+np.sin(U)*np.sin(W)*.5],-1);back=W>np.pi/2;uv[back]=[.5+.49,.5];grid(m,P,uv,closed_u=True,flip=True);R.append(('eye',)+m.arrays())
    return R
def bmat(n,tex,sss=0,tint=(1,1,1),emit=0):
    m=bpy.data.materials.new(n);m.use_nodes=True;t=m.node_tree;L=t.links.new;N=t.nodes.new;p=t.nodes['Principled BSDF']
    a=N('ShaderNodeTexImage');a.image=bpy.data.images.load(f'/home/claude/scene/tex/{tex}_A.png',check_existing=True);a.image.alpha_mode='CHANNEL_PACKED';b=N('ShaderNodeTexImage');b.image=bpy.data.images.load(f'/home/claude/scene/tex/{tex}_N.png',check_existing=True);b.image.alpha_mode='CHANNEL_PACKED';b.image.colorspace_settings.name='Non-Color'
    mu=N('ShaderNodeMix');mu.data_type='RGBA';mu.blend_type='MULTIPLY';mu.inputs[0].default_value=1;L(a.outputs[0],mu.inputs[6]);mu.inputs[7].default_value=(*tint,1);L(mu.outputs[2],p.inputs['Base Color'])
    s=N('ShaderNodeSeparateColor');L(b.outputs[0],s.inputs[0]);g=N('ShaderNodeMath');g.operation='SUBTRACT';g.inputs[0].default_value=1;L(s.outputs[1],g.inputs[1]);c=N('ShaderNodeCombineColor');L(s.outputs[0],c.inputs[0]);L(g.outputs[0],c.inputs[1]);L(s.outputs[2],c.inputs[2]);nm=N('ShaderNodeNormalMap');L(c.outputs[0],nm.inputs[1]);L(nm.outputs[0],p.inputs['Normal']);L(b.outputs[1],p.inputs['Roughness'])
    if sss: p.inputs['Subsurface Weight'].default_value=sss;p.inputs['Subsurface Radius'].default_value=(1,.35,.18);p.inputs['Subsurface Scale'].default_value=.006
    return m
def show(parts,mats):
    F=np.array([1,-1,1])*.01
    for n,V,N,U,f in parts:
        me=bpy.data.meshes.new(n);me.vertices.add(len(V));me.vertices.foreach_set('co',(V*F).ravel().astype('f4'));me.loops.add(f.size);me.loops.foreach_set('vertex_index',f.ravel().astype('i4'));me.polygons.add(len(f));me.polygons.foreach_set('loop_start',np.arange(0,f.size,3,dtype='i4'))
        u=U[f.ravel()].copy();u[:,1]=1-u[:,1];me.uv_layers.new().data.foreach_set('uv',u.ravel().astype('f4'));me.update();me.normals_split_custom_set_from_vertices((N*[1,-1,1]).tolist());me.materials.append(mats(n));bpy.context.scene.collection.objects.link(bpy.data.objects.new(n,me))
def studio(shots,samples=48,W=640,H=720,tag='f'):
    sc=bpy.context.scene;sc.render.engine='CYCLES';sc.cycles.samples=samples;sc.cycles.use_denoising=True;sc.render.resolution_x=W;sc.render.resolution_y=H;sc.view_settings.view_transform='AgX';sc.render.image_settings.file_format='JPEG'
    w=bpy.data.worlds.new('w');sc.world=w;w.use_nodes=True;w.node_tree.nodes['Background'].inputs[0].default_value=(.35,.45,.65,1);w.node_tree.nodes['Background'].inputs[1].default_value=.35
    for (x,y,z),e,s,c in(((1.6,1.3,2.5),60,.35,(1,.80,.60)),((1.5,-1.8,1.9),16,.8,(.7,.82,1)),((-1.6,.8,2.4),40,.3,(1,.85,.7))):
        l=bpy.data.lights.new('l','AREA');l.energy=e;l.size=s;l.color=c;o=bpy.data.objects.new('l',l);o.location=(x,y,z);o.rotation_euler=(mathutils.Vector((0,0,1.3))-o.location).to_track_quat('-Z','Y').to_euler();sc.collection.objects.link(o)
    cam=bpy.data.cameras.new('c');co=bpy.data.objects.new('c',cam);sc.collection.objects.link(co);sc.camera=co
    for n,a,b,ang in shots: cam.angle=math.radians(ang);a,b=[mathutils.Vector((q[0]*.01,-q[1]*.01,q[2]*.01)) for q in(a,b)];co.location=a;co.rotation_euler=(b-a).to_track_quat('-Z','Y').to_euler();sc.render.filepath=f'/home/claude/scene/{tag}_{n}.jpg';bpy.ops.render.render(write_still=True)
OLD={'JiChaemun':.3,'OpenGateGrandmother':1.,'GranaryKeeper':.25,'ChildLearningLetters':0.,'NeighborWoman':.1,'NeighborYouth':.15,'NeighborElder':1.}
SHORT={'JiChaemun':'general','OpenGateGrandmother':'grandmother','GranaryKeeper':'keeper','ChildLearningLetters':'child','NeighborWoman':'woman','NeighborYouth':'youth','NeighborElder':'elder'}
if __name__=='__main__':
    for n,c in cast().items():
        if len(sys.argv)>1 and SHORT[n] not in sys.argv[1:]: continue
        reset();h=Human(c['T'],c['pose'],c.get('head',1.));s=SHORT[n];skin.make(c['skin'],'skin_'+s+'_',c['tint'],OLD[n]);P=head_hands(h,s,c,0);O,H=groom(h,s);from hair import lashes;P.append(('hair',)+lashes(h,s));paint.paint(h,H,s,H.line,OLD[n]);P+=[(q,)+v for q,v in O.items() if q[0]!='_']
        M={};mt=lambda k:M.setdefault(k,bmat(k,'hair',0,(.95,.93,.90) if 'white' in k else (.040,.033,.030)) if k.startswith('hair') else bmat(k,'eye' if k=='eye' else k,0 if k=='eye' else .25));show(P,mt);z=h.eyes()[0][0][2]-3;x=h.eyes()[0][0][0];studio([(s,(x+58,-20,z+2),(x-8,0,z-2),30)],40,640,720);print(s,z,sum(len(p[4]) for p in P))
