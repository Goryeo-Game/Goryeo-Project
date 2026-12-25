import os,bpy,pickle,sys,numpy as np,math,mathutils
FIRE=bool(os.environ.get('FIRE'));AFTER=bool(os.environ.get('AFTER'));MARCH=os.environ.get('MARCH');YEORI=os.environ.get('YEORI');D=pickle.load(open(f'yeori_{YEORI}.pkl' if YEORI else f'march_{MARCH}.pkl' if MARCH else 'after.pkl' if AFTER else 'fire.pkl' if FIRE else 'scene.pkl','rb')); args=sys.argv[1:]
views={'d1':((0.0, 0.0, 95.0),(900.0, 90.0, 70.0)),'d2':((430.0, 470.0, 92.0),(1010.0, -120.0, 20.0)),'yn1':((420.0, 1080.0, 160.0),(1300.0, 330.0, 90.0)),'yn2':((2500.0, 1300.0, 160.0),(3000.0, 4060.0, 190.0)),'n3':((-900.0, 2300.0, 900.0),(3300.0, 900.0, 0.0)),'n4':((2250.0, 480.0, 160.0),(3400.0, 100.0, 90.0)),'e1':((0.0, 0.0, 160.0),(900.0, 160.3, 150.0)),'e2':((3300.0, 169.2, 160.0),(3650.0, 532.3, 50.0)),'e3':((8700.0, -53.1, 160.0),(9720.0, 111.3, 190.0)),'n5':((2350,330,60),(2690,700,60)),'e5':((2300,55,60),(3400,-560,90)),'e6':((3450,180,150),(3650,532,40)),'e4':((9500.0, 59.9, 130.0),(9900.0, 91.3, 210.0)),'u1':((3500,70,165),(3900,330,235)),'u2':((4960,-110,160),(5250,-232,190)),'u3':((3420,20,165),(3640,330,250)),'u4':((700,-60,160),(640,260,230)),'u5':((1700,60,165),(2100,330,210)),'u6':((900,-20,160),(1090,-260,210)),'u7':((2860,-60,165),(2860,-600,280)),'u8':((4960,60,160),(5250,0,280)),'q3':((2505,62,160),(2665,75,140)),'q1':((3085,-215,168),(2970,-226,158)),'q2':((3420,140,190),(3120,248,175)),'w1':((2500,62,160),(3300,-190,140)),'w2':((2500,62,160),(2600,-140,140)),'w3':((2500,62,160),(2000,-90,130)),'m1':((-60,60,160),(900,-40,150)),'m2':((2500,60,160),(3600,-300,130)),'m3':((7600,60,160),(8600,-120,90)),'m4':((9350,60,160),(9750,190,40)),'m5':((14300,60,160),(15000,330,190)),'m6':((16300,60,160),(17200,-160,110)),'cb':((0,0,112),(190,-250,98)),'ck':((0,0,112),(-150,150,100)),'c1':((0,0,112),(320,-60,95)),'c2':((0,0,112),(150,300,95)),'proc':((4990,0,162),(5900,20,150)),'proc2':((5180,60,162),(5900,-250,140)),'far1':((60,0,160),(900,-120,250)),'far2':((2200,-40,160),(3000,-190,310)),'far3':((3600,-60,160),(4600,-230,350)),'far4':((4950,0,160),(6800,-60,190)),'n1':((1624,-22,96),(1628,72,2)),'n2':((1610,-90,155),(1636,120,60)),'z1':((1128,-309,32),(1181,-322,27)),'z2':((1120,-300,62),(1181,-322,26)),'z3':((1100,-290,140),(1178,-318,134)),'a1':((60,0,160),(900,-10,150)),'a2':((740,-70,160),(1090,-310,128)),'a3':((1066,-290,158),(1172,-296,112)),'a4':((1078,-312,84),(1180,-316,52)),'a5':((2640,-60,160),(2870,-520,95)),'a6':((2880,-215,150),(2852,-396,88)),'a7':((3300,-20,160),(4300,60,150)),'a8':((1600,30,165),(1080,-500,110)),'s1':((1052,-282,158),(1165,-318,120)),'s2':((2810,-640,250),(2600,-600,175)),'g1':((1066,-290,158),(1172,-296,126)),'g2':((1100,-290,132),(1174,-300,116)),'k1':((2520,-40,160),(2890,-420,130)),'k2':((2855,-520,255),(2590,-650,140)),'k3':((2720,-600,255),(2590,-640,140)),'k4':((2855,-330,165),(2855,-500,190)),'door':((1062,-170,150),(1166,-300,112)),'door2':((1000,-150,150),(1150,-310,110)),'grin':((2855,-440,235),(2855,-700,190)),'grout':((2820,-150,165),(2855,-640,190)),'paper1':((886,100,50),(930,129,2)),'paper1f':((640,30,164),(930,128,20)),'jar':((2760,40,160),(3060,-170,60)),'elder':((4120,40,160),(4460,-150,70)),'w3':((3300,-60,160),(3640,30,70)),'wreck':((1180,-60,160),(1560,40,70)),'look':((2150,-120,160),(1200,60,150)),'p1':((1085,-40,156),(1006,-168,118)),'p2':((3018,-130,160),(2972,-306,122)),'p3':((1625,20,145),(1640,140,98)),'p4':((650,20,166),(830,57,125)),'wall':((1250,40,164),(1500,-250,110)),'start':((60,0,164),(900,10,170)),'gate':((880,40,164),(1090,-600,120)),'child':((1330,20,164),(1720,170,130)),'cart':((1560,-60,164),(2100,110,95)),'gran':((2560,-90,164),(2900,-560,165)),
'end':((4250,30,164),(5250,10,190)),'back':((3300,40,164),(1900,60,150)),'yard':((1060,-430,164),(1080,-1000,150)),'top':((-700,-1500,1500),(1500,0,0)),'roof':((3500,-60,164),(3950,420,300)),'top2':((2000,-1900,1500),(3300,200,0))}
bpy.ops.wm.read_factory_settings(use_empty=True); sc=bpy.context.scene
HAZE=((.30,.325,.36),.016) if AFTER else ((.040,.0150,.0075),.032)                       # 불빛을 받은 연기의 빛깔과 짙기(1m마다)
if os.environ.get('HZ'): HAZE=(HAZE[0],float(os.environ['HZ']))      # 먼 궁궐을 볼 때 Unreal의 안개와 같게 맞춘다
if YEORI in('dawn','evening'): HAZE=((.30,.35,.42),.066) if YEORI=='dawn' else ((.052,.066,.092),.087)      # 게임의 안개와 같은 빛깔과 짙기
def haze(t,sh,add=False):
    N=t.nodes.new;L=t.links.new;cd=N('ShaderNodeCameraData');lp=N('ShaderNodeLightPath');e=N('ShaderNodeMath');e.operation='MULTIPLY_ADD';L(cd.outputs[2],e.inputs[0]);e.inputs[1].default_value=-HAZE[1];e.inputs[2].default_value=.12;x=N('ShaderNodeMath');x.operation='EXPONENT';L(e.outputs[0],x.inputs[0]);y=N('ShaderNodeMath');y.operation='SUBTRACT';y.inputs[0].default_value=1;y.use_clamp=True;L(x.outputs[0],y.inputs[1]);f=N('ShaderNodeMath');f.operation='MULTIPLY';L(y.outputs[0],f.inputs[0]);L(lp.outputs[0],f.inputs[1])
    em=N('ShaderNodeBsdfTransparent') if add else N('ShaderNodeEmission')
    if not add: em.inputs[0].default_value=(*HAZE[0],1)
    m=N('ShaderNodeMixShader');L(f.outputs[0],m.inputs[0]);L(sh,m.inputs[1]);L(em.outputs[0],m.inputs[2]);return m.outputs[0]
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
    p=N('ShaderNodeBsdfPrincipled');L(mx.outputs[2],p.inputs['Base Color']);L(b.outputs[1],p.inputs['Roughness']);L(nm.outputs[0],p.inputs['Normal']);p.inputs['Specular IOR Level'].default_value=.05 if n in('ink','charcoal') else .4
    p.inputs['Metallic'].default_value=q.get('metal',0)
    if q.get('skin'): p.inputs['Subsurface Weight'].default_value=.25;p.inputs['Subsurface Radius'].default_value=(1,.35,.18);p.inputs['Subsurface Scale'].default_value=.006
    if q['emit']>0: L(mul.outputs[2],p.inputs['Emission Color']);p.inputs['Emission Strength'].default_value=q['emit']
    o=N('ShaderNodeOutputMaterial');L(haze(t,p.outputs[0]) if FIRE else p.outputs[0],o.inputs[0]);return m
if os.environ.get('CROWD') and YEORI: import yeori_preview;yeori_preview.add(D,YEORI)
elif os.environ.get('CROWD') and MARCH: import march_preview;march_preview.add(D,float(os.environ['CROWD']),MARCH=='night')
elif os.environ.get('CROWD'): import procession;procession.add(D,float(os.environ['CROWD']))      # 행렬의 앞머리가 이만큼(cm) 걸어온 때
M={n:mat(n,q) for n,q in D['s'].items()}
D['m']=[m for m in D['m'] if not any(h and h in m[0] for h in os.environ.get('HIDE','').split(','))]
F=np.array([1,-1,1.])*.01
for n,sf,v,nn,uv,f,I in D['m']:
    me=bpy.data.meshes.new(n);vv=v*F;ff=f   # 거울 뒤집기로 앞면이 맞는다
    me.from_pydata([],[],[]);me.vertices.add(len(vv));me.vertices.foreach_set('co',vv.ravel().astype('f4'));me.loops.add(ff.size);me.loops.foreach_set('vertex_index',ff.ravel().astype('i4'));me.polygons.add(len(ff));me.polygons.foreach_set('loop_start',np.arange(0,ff.size,3,dtype='i4'))
    ul=me.uv_layers.new();u2=uv[ff.ravel()].copy();u2[:,1]=1-u2[:,1];ul.data.foreach_set('uv',u2.ravel().astype('f4'));me.update();me.normals_split_custom_set_from_vertices((nn*[1,-1,1]).tolist());me.materials.append(M[sf])
    for r in I:
        ob=bpy.data.objects.new(n,me);x,y,z,w=r[3:7];ob.rotation_mode='QUATERNION';ob.rotation_quaternion=(w,-x,y,-z);ob.location=r[:3]*F;ob.scale=r[7:];sc.collection.objects.link(ob)
        if sf in('n_w_flame','n_w_paper') or n in('lamppaper','flameS','flameL','litter','fringe','sheet'): ob.visible_shadow=False
for p,c,cd,r,fl,sh,sz in D['l']:
    l=bpy.data.lights.new('l','POINT');l.color=c;l.energy=cd*4*math.pi;l.shadow_soft_size=sz*.01;ob=bpy.data.objects.new('l',l);ob.location=p*F;sc.collection.objects.link(ob)
s=bpy.data.lights.new('moon','SUN');s.energy=.05 if FIRE else .16;s.color=(.60,.74,1);s.angle=.02;ob=bpy.data.objects.new('moon',s);d=mathutils.Vector((.35,.62,-.70));ob.rotation_euler=d.to_track_quat('-Z','Y').to_euler();sc.collection.objects.link(ob)
w=bpy.data.worlds.new('w');sc.world=w;w.use_nodes=True;w.node_tree.nodes['Background'].inputs[0].default_value=(.20,.30,.52,1);w.node_tree.nodes['Background'].inputs[1].default_value=.045
if FIRE:
    w.node_tree.nodes['Background'].inputs[0].default_value=(.22,.25,.34,1);w.node_tree.nodes['Background'].inputs[1].default_value=.020
    t=w.node_tree;N=t.nodes.new;L=t.links.new;tc=N('ShaderNodeTexCoord');sz=N('ShaderNodeSeparateXYZ');L(tc.outputs[0],sz.inputs[0]);nz=N('ShaderNodeTexNoise');mp=N('ShaderNodeMapping');mp.inputs[3].default_value=(1.6,1.6,3.4);L(tc.outputs[0],mp.inputs[0]);L(mp.outputs[0],nz.inputs[0]);nz.inputs[2].default_value=1.7;nz.inputs[3].default_value=7;nz.inputs[8].default_value=.5
    ad=N('ShaderNodeMath');ad.operation='MULTIPLY_ADD';L(nz.outputs[0],ad.inputs[0]);ad.inputs[1].default_value=-.75;L(sz.outputs[2],ad.inputs[2]);a2=N('ShaderNodeMath');L(ad.outputs[0],a2.inputs[0]);a2.inputs[1].default_value=.42;cr=N('ShaderNodeValToRGB');cr.color_ramp.elements[0].color=(.075,.027,.012,1);cr.color_ramp.elements[1].color=(.0045,.0036,.0042,1);cr.color_ramp.elements[1].position=.62;L(a2.outputs[0],cr.inputs[0]);bg=N('ShaderNodeBackground');L(cr.outputs[0],bg.inputs[0]);lp=N('ShaderNodeLightPath');mx=N('ShaderNodeMixShader');L(lp.outputs[0],mx.inputs[0]);L(w.node_tree.nodes['Background'].outputs[0],mx.inputs[1]);L(bg.outputs[0],mx.inputs[2]);L(mx.outputs[0],t.nodes['World Output'].inputs[0])
    def smat(kind):
        m=bpy.data.materials.new(kind);m.use_nodes=True;t=m.node_tree;L=t.links.new;t.nodes.clear();N=t.nodes.new;a=N('ShaderNodeTexImage');a.image=bpy.data.images.load(f'/home/claude/scene/tex/{kind}_book.png');a.image.alpha_mode='CHANNEL_PACKED';e=N('ShaderNodeEmission');T=N('ShaderNodeBsdfTransparent')
        if kind=='fire': L(a.outputs[0],e.inputs[0]);e.inputs[1].default_value=2.0;q=N('ShaderNodeAddShader');L(e.outputs[0],q.inputs[0]);L(T.outputs[0],q.inputs[1]);out=haze(t,q.outputs[0],True)
        else:
            uv=N('ShaderNodeUVMap');uv.uv_map='h';sp=N('ShaderNodeSeparateXYZ');L(uv.outputs[0],sp.inputs[0]);cr=N('ShaderNodeValToRGB');cr.color_ramp.elements[0].color=(.30,.31,.33,1) if AFTER else (.17,.058,.021,1);cr.color_ramp.elements[1].color=(.40,.42,.45,1) if AFTER else (.017,.012,.0115,1);cr.color_ramp.elements[1].position=.75;L(sp.outputs[1],cr.inputs[0]);mu=N('ShaderNodeMix');mu.data_type='RGBA';mu.blend_type='MULTIPLY';mu.inputs[0].default_value=1;L(a.outputs[0],mu.inputs[6]);L(cr.outputs[0],mu.inputs[7]);L(mu.outputs[2],e.inputs[0]);e.inputs[1].default_value=1.
            q=N('ShaderNodeMixShader');al=N('ShaderNodeMath');al.operation='MULTIPLY';L(a.outputs[1],al.inputs[0]);al.inputs[1].default_value=.86;L(al.outputs[0],q.inputs[0]);L(T.outputs[0],q.inputs[1]);L(e.outputs[0],q.inputs[2]);out=haze(t,q.outputs[0],True)
        o=N('ShaderNodeOutputMaterial');L(out,o.inputs[0]);return m
    SM={k:smat(k) for k in('fire','smoke')};SP=[]
    for kind,p,wd,h,ph in D['sp']:
        k=int(ph*64);c,rr=k%8,k//8;me=bpy.data.meshes.new('sp');a,b=wd*.005,h*.01;me.from_pydata([(-a,0,0),(a,0,0),(a,0,b),(-a,0,b)],[],[(0,1,2,3)]);u=me.uv_layers.new(name='u');z=me.uv_layers.new(name='h')
        for i,(x,y) in enumerate(((0,0),(1,0),(1,1),(0,1))): u.data[i].uv=((c+x)/8,1-(rr+1-y)/8);z.data[i].uv=(x,y)
        me.uv_layers.active=u;u.active_render=True;me.materials.append(SM[kind]);ob=bpy.data.objects.new('sp',me);ob.location=np.array(p)*F;ob.visible_shadow=ob.visible_diffuse=ob.visible_glossy=False;sc.collection.objects.link(ob);SP.append(ob)
if FIRE:                                            # 날리는 불티
    rg=np.random.default_rng(4);ve=[];fa=[]
    for kind,p,wd,h,ph in D['sp']:
        if kind!='fire' or h<100: continue
        for _ in range(int(h/14)):
            c=(p+rg.normal(size=3)*[wd*.7,wd*.7,0]+[0,0,h*rg.uniform(.3,2.4)])*F;d=rg.normal(size=3)*[1,1,.6]+[0,0,.9];d/=np.linalg.norm(d);l=rg.uniform(.015,.075);k=rg.uniform(.0022,.0055);sd=np.cross(d,rg.normal(size=3));sd/=np.linalg.norm(sd);n=len(ve);ve+=[tuple(c-d*l),tuple(c+sd*k),tuple(c+d*l),tuple(c-sd*k)];fa.append((n,n+1,n+2,n+3))
    me=bpy.data.meshes.new('em');me.from_pydata(ve,[],fa);m=bpy.data.materials.new('em');m.use_nodes=True;b=m.node_tree.nodes['Principled BSDF'];b.inputs['Base Color'].default_value=(0,0,0,1);b.inputs['Emission Color'].default_value=(1,.26,.03,1);b.inputs['Emission Strength'].default_value=9;me.materials.append(m);ob=bpy.data.objects.new('em',me);ob.visible_diffuse=ob.visible_shadow=False;sc.collection.objects.link(ob)
sc.cycles.transparent_max_bounces=48
if AFTER:                                           # 흐린 겨울 아침
    w.node_tree.nodes.clear();N=w.node_tree.nodes.new;L=w.node_tree.links.new;b=N('ShaderNodeBackground');b.inputs[0].default_value=(.52,.57,.64,1);b.inputs[1].default_value=.62;o=N('ShaderNodeOutputWorld');L(b.outputs[0],o.inputs[0]);s.energy=.9;s.color=(.92,.96,1.);s.angle=.6
if YEORI in('dawn','evening'): q=.38 if YEORI=='dawn' else .085;b.inputs[0].default_value=(*HAZE[0],1);b.inputs[1].default_value=1;s.energy=2.6*q
sc.render.engine='CYCLES';sc.cycles.samples=int(args[1]) if len(args)>1 else 40;sc.cycles.use_denoising=True;sc.cycles.max_bounces=3;sc.cycles.diffuse_bounces=2;sc.cycles.glossy_bounces=1;sc.cycles.sample_clamp_indirect=2;sc.render.threads_mode='AUTO';sc.render.use_persistent_data=True
W=int(args[2]) if len(args)>2 else 960;sc.render.resolution_x=W;sc.render.resolution_y=W*9//16;sc.view_settings.view_transform='Filmic' if FIRE else 'AgX';sc.view_settings.look='Medium High Contrast' if FIRE else 'None';sc.view_settings.exposure=float(args[3]) if len(args)>3 else 1.6;sc.render.image_settings.file_format='JPEG'
cam=bpy.data.cameras.new('c');cam.angle=math.radians(84);co=bpy.data.objects.new('c',cam);sc.collection.objects.link(co);sc.camera=co;
cam.clip_end=1500
for v in args[0].split(','):
    a,b=[np.array(q,float)*F for q in views[v]];co.location=a;co.rotation_euler=mathutils.Vector(b-a).to_track_quat('-Z','Y').to_euler()
    if FIRE:
        for ob in SP: ob.hide_render=(ob.location-co.location).length<2.6;d=ob.location-co.location;ob.rotation_euler=(0,0,math.atan2(d.y,d.x)-math.pi/2)
    sc.render.filepath=f"/home/claude/scene/{'yv' if YEORI else 'mv' if MARCH else 'av' if AFTER else 'fv' if FIRE else 'pv'}_{v}.jpg";bpy.ops.render.render(write_still=True);print('done',v,flush=True)
