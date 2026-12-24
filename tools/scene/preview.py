import bpy,pickle,sys,numpy as np,math,mathutils
D=pickle.load(open('scene.pkl','rb')); args=sys.argv[1:]
views={'p1':((1085,-40,156),(1006,-168,118)),'p2':((3018,-130,160),(2972,-306,122)),'p3':((1625,20,145),(1640,140,98)),'p4':((4865,45,166),(5030,72,125)),'wall':((1250,40,164),(1500,-250,110)),'start':((60,0,164),(900,10,170)),'gate':((880,40,164),(1090,-600,120)),'child':((1330,20,164),(1720,170,130)),'cart':((1560,-60,164),(2100,110,95)),'gran':((2560,-90,164),(2900,-560,165)),
'end':((4250,30,164),(5250,10,190)),'back':((3300,40,164),(1900,60,150)),'yard':((1060,-430,164),(1080,-1000,150)),'top':((-700,-1500,1500),(1500,0,0)),'roof':((3500,-60,164),(3950,420,300)),'top2':((2000,-1900,1500),(3300,200,0))}
bpy.ops.wm.read_factory_settings(use_empty=True); sc=bpy.context.scene
def mat(n,q):
    m=bpy.data.materials.new(n);m.use_nodes=True;t=m.node_tree;L=t.links.new;t.nodes.clear();N=t.nodes.new
    a=N('ShaderNodeTexImage');a.image=bpy.data.images.load(f"//tex/{q['tex']}_A.png" if 0 else f"/home/claude/scene/tex/{q['tex']}_A.png",check_existing=True);a.image.alpha_mode='CHANNEL_PACKED'
    b=N('ShaderNodeTexImage');b.image=bpy.data.images.load(f"/home/claude/scene/tex/{q['tex']}_N.png",check_existing=True);b.image.alpha_mode='CHANNEL_PACKED';b.image.colorspace_settings.name='Non-Color'
    a.image.colorspace_settings.name='sRGB'
    mul=N('ShaderNodeMix');mul.data_type='RGBA';mul.blend_type='MULTIPLY';mul.inputs[0].default_value=1;L(a.outputs[0],mul.inputs[6]);mul.inputs[7].default_value=(*q['tint'],1)
    inv=N('ShaderNodeSeparateColor');L(b.outputs[0],inv.inputs[0]);g=N('ShaderNodeMath');g.operation='SUBTRACT';g.inputs[0].default_value=1;L(inv.outputs[1],g.inputs[1]);cb=N('ShaderNodeCombineColor');L(inv.outputs[0],cb.inputs[0]);L(g.outputs[0],cb.inputs[1]);L(inv.outputs[2],cb.inputs[2])
    nm=N('ShaderNodeNormalMap');L(cb.outputs[0],nm.inputs[1])
    geo=N('ShaderNodeNewGeometry');sx=N('ShaderNodeSeparateXYZ');L(geo.outputs['Normal'],sx.inputs[0])
    # 눈: 위를 보는 면, 질감의 높낮이로 가장자리를 흩뜨린다
    ma=N('ShaderNodeMath');ma.operation='MULTIPLY_ADD';L(a.outputs[1],ma.inputs[0]);ma.inputs[1].default_value=.55;L(sx.outputs[2],ma.inputs[2])
    mr=N('ShaderNodeMapRange');mr.interpolation_type='SMOOTHSTEP';e=1.62-q['snow'];mr.inputs[1].default_value=e;mr.inputs[2].default_value=e+.22;L(ma.outputs[0],mr.inputs[0])
    mx=N('ShaderNodeMix');mx.data_type='RGBA';L(mr.outputs[0],mx.inputs[0]);L(mul.outputs[2],mx.inputs[6]);mx.inputs[7].default_value=(.62,.67,.74,1)
    if q['snow']<=0: mx.inputs[0].default_value=0;t.links.remove(mx.inputs[0].links[0])
    p=N('ShaderNodeBsdfPrincipled');L(mx.outputs[2],p.inputs['Base Color']);L(b.outputs[1],p.inputs['Roughness']);L(nm.outputs[0],p.inputs['Normal']);p.inputs['Specular IOR Level'].default_value=.4
    p.inputs['Metallic'].default_value=q.get('metal',0)
    if q.get('skin'): p.inputs['Subsurface Weight'].default_value=.25;p.inputs['Subsurface Radius'].default_value=(1,.35,.18);p.inputs['Subsurface Scale'].default_value=.006
    if q['emit']>0: L(mul.outputs[2],p.inputs['Emission Color']);p.inputs['Emission Strength'].default_value=q['emit']
    o=N('ShaderNodeOutputMaterial');L(p.outputs[0],o.inputs[0]);return m
M={n:mat(n,q) for n,q in D['s'].items()}
F=np.array([1,-1,1.])*.01
for n,sf,v,nn,uv,f,I in D['m']:
    me=bpy.data.meshes.new(n);vv=v*F;ff=f   # 거울 뒤집기로 앞면이 맞는다
    me.from_pydata([],[],[]);me.vertices.add(len(vv));me.vertices.foreach_set('co',vv.ravel().astype('f4'));me.loops.add(ff.size);me.loops.foreach_set('vertex_index',ff.ravel().astype('i4'));me.polygons.add(len(ff));me.polygons.foreach_set('loop_start',np.arange(0,ff.size,3,dtype='i4'))
    ul=me.uv_layers.new();u2=uv[ff.ravel()].copy();u2[:,1]=1-u2[:,1];ul.data.foreach_set('uv',u2.ravel().astype('f4'));me.update();me.normals_split_custom_set_from_vertices((nn*[1,-1,1]).tolist());me.materials.append(M[sf])
    for r in I:
        ob=bpy.data.objects.new(n,me);x,y,z,w=r[3:7];ob.rotation_mode='QUATERNION';ob.rotation_quaternion=(w,-x,y,-z);ob.location=r[:3]*F;ob.scale=r[7:];sc.collection.objects.link(ob)
        if n in('lamppaper','flameS','flameL','litter','fringe','sheet'): ob.visible_shadow=False
for p,c,cd,r,fl,sh,sz in D['l']:
    l=bpy.data.lights.new('l','POINT');l.color=c;l.energy=cd*4*math.pi;l.shadow_soft_size=sz*.01;ob=bpy.data.objects.new('l',l);ob.location=p*F;sc.collection.objects.link(ob)
s=bpy.data.lights.new('moon','SUN');s.energy=.16;s.color=(.60,.74,1);s.angle=.02;ob=bpy.data.objects.new('moon',s);d=mathutils.Vector((.35,.62,-.70));ob.rotation_euler=d.to_track_quat('-Z','Y').to_euler();sc.collection.objects.link(ob)
w=bpy.data.worlds.new('w');sc.world=w;w.use_nodes=True;w.node_tree.nodes['Background'].inputs[0].default_value=(.20,.30,.52,1);w.node_tree.nodes['Background'].inputs[1].default_value=.045
sc.render.engine='CYCLES';sc.cycles.samples=int(args[1]) if len(args)>1 else 40;sc.cycles.use_denoising=True;sc.cycles.max_bounces=3;sc.cycles.diffuse_bounces=2;sc.cycles.glossy_bounces=1;sc.cycles.sample_clamp_indirect=2;sc.render.threads_mode='AUTO';sc.render.use_persistent_data=True
W=int(args[2]) if len(args)>2 else 960;sc.render.resolution_x=W;sc.render.resolution_y=W*9//16;sc.view_settings.view_transform='AgX';sc.view_settings.exposure=float(args[3]) if len(args)>3 else 1.6;sc.render.image_settings.file_format='JPEG'
cam=bpy.data.cameras.new('c');cam.angle=math.radians(84);co=bpy.data.objects.new('c',cam);sc.collection.objects.link(co);sc.camera=co;cam.clip_end=500
for v in args[0].split(','):
    a,b=[np.array(q,float)*F for q in views[v]];co.location=a;co.rotation_euler=mathutils.Vector(b-a).to_track_quat('-Z','Y').to_euler();sc.render.filepath=f'/home/claude/scene/pv_{v}.jpg';bpy.ops.render.render(write_still=True);print('done',v,flush=True)
