"""시작 영상의 장면 그림. python3 film.py <장면> [가로] [표본수]
장면마다 뒤(back)와 앞(front)을 따로 그려, 게임에서 서로 다른 빠르기로 움직이게 한다. 결과는 film/에 쌓인다."""
import os,sys,pickle,math,re
import numpy as np
from geo import Mesh,Scene,grid,box,beam,tube,lathe,A,Rx,Ry,Rz,basis,quat,fbm
import palace as P,crowd as C
G=np.array([1,-1,1.])*.01
class Set:
    """한 장면에 놓을 것들. front에 든 묶음은 앞 그림에 따로 그린다."""
    def __init__(s): s.S=Scene();s.S.sprites=[];s.S.sg=[];s.items=[];s.surf={};s.lights=[];s.people={}
    def take(s,D,keep=lambda n:True):
        s.surf.update(D['s']);s.items+=[(*m,0) for m in D['m'] if keep(m[0])]
    def person(s,name,p,yaw,sc=1.,front=0,lamp=True):
        parts,_,L=s.people.setdefault(name,None) or C.build(name);s.people[name]=(parts,None,L);R=Rz(yaw);s.items_p=getattr(s,'items_p',{});s.items_p.setdefault((name,front),[]).append([*p,*quat(R),sc,sc,sc])
        if L is not None and lamp: s.lights.append((A(*p)+R@L*sc,(1,.50,.19),(26. if 'Torch' in name else 9.)*lamp,6))
    def done(s):
        for (n,k),m in s.S.chunks.items():
            if m.v: s.items.append((k,n,*m.arrays(),[[0,0,0,0,0,0,1,1,1,1.]],int(k.startswith('F_'))))
        for n,(sf,m) in s.S.meshes.items():
            if s.S.inst[n]: s.items.append((n,sf,*m.arrays(),s.S.inst[n],int(n.startswith('F_'))))
        s.surf.update(s.S.surf)
        for (name,front),I in getattr(s,'items_p',{}).items():
            for k,V,N,U,f,M in s.people[name][0]:
                t,cc,ro,b,me,sk,e=C.info(k);s.surf['n_'+k]=dict(tex=t,tint=cc,rough=ro,snow=0,emit=e*.6,bump=b,metal=me,skin=sk);s.items.append(('p_'+name,'n_'+k,V,N,U,f,I,front))
def render(name,s,cam,sky,sun,haze,exposure,layers=('back','front'),W=1920,spp=40,ambient=1.,look='None'):
    import bpy,mathutils
    s.done();bpy.ops.wm.read_factory_settings(use_empty=True);sc=bpy.context.scene;ns=dict(np=np,math=math,bpy=bpy,mathutils=mathutils,FIRE=True,AFTER=False,HAZE=haze,os=os);t=open('preview.py').read();a=t.index('def haze(');b=t.index("if os.environ.get('CROWD')");exec(t[a:b],ns);M={}
    obs=[[],[]]
    for n,sf,v,nn,uv,f,I,front in s.items:
        if sf not in M: M[sf]=ns['mat'](sf,s.surf[sf])
        nn=np.asarray(nn,float);nn=nn/np.maximum(np.linalg.norm(nn,axis=1,keepdims=True),1e-9);bad=np.linalg.norm(nn,axis=1)<.5;nn[bad]=[0,0,1];me=bpy.data.meshes.new(n);f=np.asarray(f);me.vertices.add(len(v));me.vertices.foreach_set('co',(np.asarray(v)*G).ravel().astype('f4'));me.loops.add(f.size);me.loops.foreach_set('vertex_index',f.ravel().astype('i4'));me.polygons.add(len(f));me.polygons.foreach_set('loop_start',np.arange(0,f.size,3).astype('i4'));me.polygons.foreach_set('loop_total',np.full(len(f),3,'i4'));me.update(calc_edges=True)
        ul=me.uv_layers.new();u2=np.asarray(uv)[f.ravel()].copy();u2[:,1]=1-u2[:,1];ul.data.foreach_set('uv',u2.ravel().astype('f4'));me.update();me.polygons.foreach_set('use_smooth',np.ones(len(f),bool));me.normals_split_custom_set_from_vertices((nn*[1,-1,1]).tolist());me.materials.append(M[sf])
        for r in I:
            ob=bpy.data.objects.new(n,me);x,y,z,w=r[3:7];ob.rotation_mode='QUATERNION';ob.rotation_quaternion=(w,-x,y,-z);ob.location=np.array(r[:3])*G;ob.scale=r[7:];sc.collection.objects.link(ob);obs[front].append(ob)
            if sf in('n_w_flame','n_w_paper','farlit','flame','ember') or n in('lamppaper','flameS','flameL'): ob.visible_shadow=False
    for p,c,cd,sz in s.lights: l=bpy.data.lights.new('l','POINT');l.color=c;l.energy=cd*4*math.pi;l.shadow_soft_size=sz*.01;ob=bpy.data.objects.new('l',l);ob.location=np.array(p)*G;sc.collection.objects.link(ob)
    e,c,d,ang=sun;l=bpy.data.lights.new('sun','SUN');l.energy=e;l.color=c;l.angle=ang;ob=bpy.data.objects.new('sun',l);ob.rotation_euler=mathutils.Vector(np.array(d)*[1,-1,1]).to_track_quat('-Z','Y').to_euler();sc.collection.objects.link(ob)
    w=bpy.data.worlds.new('w');sc.world=w;w.use_nodes=True;t=w.node_tree;t.nodes.clear();N=t.nodes.new;L=t.links.new;tc=N('ShaderNodeTexCoord');sp=N('ShaderNodeSeparateXYZ');L(tc.outputs[0],sp.inputs[0]);cr=N('ShaderNodeValToRGB');L(sp.outputs[2],cr.inputs[0])
    for i,(q,col) in enumerate(sky): el=cr.color_ramp.elements[i] if i<2 else cr.color_ramp.elements.new(q);el.position=q;el.color=(*col,1)
    lp=N('ShaderNodeLightPath');ma=N('ShaderNodeMath');ma.operation='MULTIPLY_ADD';L(lp.outputs[0],ma.inputs[0]);ma.inputs[1].default_value=1-ambient;ma.inputs[2].default_value=ambient;bg=N('ShaderNodeBackground');L(cr.outputs[0],bg.inputs[0]);L(ma.outputs[0],bg.inputs[1]);o=N('ShaderNodeOutputWorld');L(bg.outputs[0],o.inputs[0])
    sc.render.engine='CYCLES';y=sc.cycles;y.samples=spp;y.use_denoising=True;y.max_bounces=3;y.diffuse_bounces=2;y.glossy_bounces=1;y.transparent_max_bounces=24;y.sample_clamp_indirect=2;sc.render.use_persistent_data=True;sc.render.resolution_x=W;sc.render.resolution_y=W*9//16;sc.view_settings.view_transform='AgX';sc.view_settings.look=look;sc.view_settings.exposure=exposure
    ca=bpy.data.cameras.new('c');ca.angle=math.radians(cam[2]);ca.clip_end=2000;co=bpy.data.objects.new('c',ca);sc.collection.objects.link(co);sc.camera=co;a,b=np.array(cam[0],float)*G,np.array(cam[1],float)*G;co.location=a;co.rotation_euler=mathutils.Vector(b-a).to_track_quat('-Z','Y').to_euler();os.makedirs('film',exist_ok=True)
    for k,layer in enumerate(('back','front')):
        if layer not in layers or not obs[k]: continue
        for j in(0,1):
            for ob in obs[j]: ob.visible_camera=j==k
        sc.render.film_transparent=layer=='front';sc.render.image_settings.file_format='PNG';sc.render.image_settings.color_mode='RGBA' if layer=='front' else 'RGB';sc.render.filepath=f'/home/claude/scene/film/{name}_{layer}.png';bpy.ops.render.render(write_still=True);print('그림',name,layer,flush=True)
NIGHT=((0,(.013,.020,.037)),(.18,(.007,.012,.026)),(.6,(.003,.005,.012)));PALE=((0,(.52,.57,.63)),(.25,(.42,.47,.55)),(.8,(.30,.35,.44)))
def snowfield(s,x0,x1,y0,y1,step,amp=30,key='field',snow=.95,z=0,seed=3,f=None):
    x=np.arange(x0,x1+step,step);y=np.arange(y0,y1+step,step);X,Y=np.meshgrid(x,y,indexing='ij');Z=z+amp*fbm(X/900,Y/900,seed)+amp*.25*fbm(X/160,Y/160,seed+1)
    if f: Z=Z+f(X,Y)
    s.S.surface('snowfield','ground',(.75,.78,.84),snow=snow);grid(s.S.chunk('snowfield',key),np.stack([X,Y,Z],-1),np.stack([Y/520,-X/520],-1))
def city(W,spp):
    """개경의 밤. 지붕들 너머 산자락의 궁궐"""
    s=Set();D=pickle.load(open('scene.pkl','rb'));s.take(D,lambda n:not n.startswith(('sheet','litter','prop')));s.lights+=[(p,c,cd,sz) for p,c,cd,r,fl,sh,sz in D['l']]+[(A(26000,-6100,4400),(1,.5,.2),500,60),(A(29800,-6100,6200),(1,.5,.2),500,60)]
    render('City',s,((2350,250,760),(28500,-5200,3300),50),NIGHT,(.20,(.62,.75,1),(.35,-.62,-.70),.02),((.013,.020,.037),.0024),2.2,W=W,spp=spp,ambient=.9)
def coup(W,spp):
    """1009년. 횃불을 든 군사들이 궁궐 문 앞에 섰다"""
    s=Set();snowfield(s,-900,5200,-3600,3600,60,10,snow=.55);S=s.S
    S.surface('farroof','giwa',(.42,.44,.50),snow=.25);S.surface('farwood','wood',(.85,.42,.34));S.surface('farwall','mudwall',(.75,.70,.66));S.surface('farstone','rock',(.72,.70,.68),snow=.3);S.surface('farlit','hanji',(1.,.42,.13),emit=1.1)
    P.hall(S,(3300,0,0),1900,560,430,2,150,5,0,'gate',1,True);P.hall(S,(6400,0,250),3300,900,560,2,250,9,.8,'inner',3)
    for k in(-1,1): P.corridor(S,(3350,k*1080,0),(3350,k*4200,0),330,'gate',seed=5+k)
    r=np.random.default_rng(9)
    for i in range(7):
        for j in range(12):
            if abs(j-5.5)<1.: continue
            x=1500+i*170+r.normal()*14;y=(j-5.5)*135+r.normal()*14;t=(i+j)%4==0;s.person('Walk_GuardTorch' if t else 'Walk_Guard',(x,y,0),r.normal()*5,r.uniform(.96,1.04),lamp=.8 if t and i%2==0 else 0)
    s.person('Walk_Rider',(1050,-30,0),2,1.02);s.person('Walk_RiderTorch',(1250,150,0),-4);s.lights.append((A(3000,0,420),(1,.5,.2),160,40))
    for x,y,n in((300,-185,'Walk_Guard'),(330,205,'Walk_GuardTorch'),(480,-330,'Walk_GuardTorch'),(520,365,'Walk_Guard')): s.person(n,(x,y,0),r.normal()*4,1.02,1)
    render('Coup',s,((-60,10,215),(3000,0,300),50),NIGHT,(.13,(.62,.75,1),(.35,-.62,-.70),.02),((.026,.021,.027),.013),.75,W=W,spp=spp,ambient=.7)
def flag(S,p,h,L,c,key,seed,yaw=0):
    m=S.chunk('pole',key);beam(m,A(*p),A(*p)+A(0,0,h),4,4,1);u=np.linspace(0,1,15);v=np.linspace(0,1,9);U,V=np.meshgrid(u,v,indexing='ij');Q=np.stack([U*L,16*np.sin(U*7+seed+V*1.3)*U,h-10-V*L*.62*(1-.55*U)-U*U*18],-1)@Rz(yaw).T+A(*p);g=S.chunk(c,key);grid(g,Q,np.stack([U*2,V*1.4],-1));grid(g,Q,np.stack([U*2,V*1.4],-1),flip=True)
def river(W,spp):
    """1010년 겨울. 언 압록강을 건너는 거란의 군사"""
    s=Set();S=s.S;far=lambda X,Y:900*P.ss(16000,30000,X)*(1+.8*fbm(X/6000,Y/5000,8));snowfield(s,-800,3600,-3000,3000,60,8,'near',.80);snowfield(s,3600,34000,-22000,22000,500,18,'far',.95,-4,5,far);S.surface('pole','wood',(.4,.3,.24));S.surface('fl1','hemp',(.26,.07,.05));S.surface('fl2','hemp',(.09,.10,.13));r=np.random.default_rng(21)
    n=0
    for _ in range(5000):
        x=1100*(26**r.random());y=r.normal()*(.24*x+260)+.10*x
        if any((x-a)**2+(y-b)**2<(150+.035*x)**2 for a,b in getattr(s,'q',[])): continue
        s.q=getattr(s,'q',[])+[(x,y)];k=r.random();s.person('March_Rider' if k<.38 else 'March_Rider2' if k<.72 else 'March_Soldier',(x,y,0),180+r.normal()*7,r.uniform(.95,1.06));n+=1
        if r.random()<.20: flag(S,(x+30,y+20,0),r.uniform(360,470),r.uniform(110,170),'fl1' if r.random()<.5 else 'fl2','flags',r.random()*6,100+r.normal()*8)
        if n>230: break
    s.person('March_Rider',(560,-215,0),172,1.02,1);s.person('March_Rider2',(690,250,0),186,1.,1);flag(S,(700,-330,0),430,170,'fl1','F_flag',2.,100)
    render('River',s,((0,0,120),(2600,40,250),52),PALE,(1.1,(.9,.95,1),(-.45,.5,-.6),.5),((.47,.52,.59),.0125),-.1,W=W,spp=spp,ambient=.75)
def fort(W,spp):
    """흥화진. 성벽 위에서 내려다본 거란군의 진영"""
    s=Set();S=s.S;far=lambda X,Y:2600*P.ss(30000,52000,X)*(1+.8*fbm(X/7000,Y/6000,8));snowfield(s,300,60000,-40000,40000,650,40,'far',.93,-1100,5,far);S.surface('wallstone','rock',(.72,.70,.68),snow=.35);S.surface('camp','hanji',(1.,.34,.07),emit=16.);S.surface('tent','hemp',(.42,.38,.34),snow=.45);S.surface('pole','wood',(.4,.3,.24));S.surface('fl1','hemp',(.40,.09,.06));r=np.random.default_rng(31)
    t=Mesh();lathe(t,[(190,0),(170,120),(30,250),(.01,262)],10,200);S.proto('tent','tent',t);f=Mesh();lathe(f,[(26,0),(34,20),(20,60),(.01,95)],7,60);S.proto('campfire','camp',f)
    for _ in range(420):
        x=6200*(7.5**r.random());y=r.normal()*.42*x;z=-1100+40*fbm(np.array(x/900),np.array(y/900),5);k=r.random()
        S.put('campfire',(x,y,float(z)),Rz(0),r.uniform(.55,.95)*(1+x/30000))
        if k<.65: S.put('tent',(x+r.normal()*260+240,y+r.normal()*300,float(z)-10),Rz(r.random()*360),r.uniform(.8,1.2))
    for _ in range(26): x=6500*(4**r.random());y=r.normal()*.42*x;s.lights.append((A(x,y,-900),(1,.42,.14),210,30))
    m=S.chunk('wallstone','F_wall');box(m,A(120,0,-300),(150,2600,620),np.eye(3),4,300)
    for k in range(-5,6): box(m,A(165,k*235,62),(52,150,112),np.eye(3),5,200);box(m,A(165,k*235,122),(66,164,14),np.eye(3),3,200)
    for y,n in((-250,'Walk_Guard'),(-120,'Walk_GuardTorch'),(225,'Walk_Guard'),(345,'Walk_Guard'),(-420,'Walk_Guard')): s.person(n,(88,y,10),r.normal()*8,1.,1)
    flag(S,(96,120,10),400,190,'fl1','F_flag',1.,-62)
    render('Fort',s,((-330,30,215),(3000,-60,-160),58),((0,(.045,.040,.055)),(.10,(.018,.022,.042)),(.6,(.004,.006,.014))),(.14,(.62,.75,1),(.35,-.62,-.70),.02),((.045,.036,.045),.0035),1.9,W=W,spp=spp,ambient=.8)
def field(W,spp):
    """통주의 싸움이 끝난 눈밭. 사람은 그리지 않는다"""
    s=Set();S=s.S;far=lambda X,Y:1500*P.ss(9000,24000,X)*(1+.8*fbm(X/5000,Y/5000,8));snowfield(s,-300,2600,-1900,1900,30,14,'near',.86,seed=4);snowfield(s,2600,30000,-20000,20000,450,20,'far',.93,-4,5,far);S.surface('pole','wood',(.42,.32,.25),snow=.2);S.surface('iron','steel',(.36,.36,.38),metal=.85,snow=.35);S.surface('fl1','hemp',(.34,.08,.06),snow=.1);S.surface('shield','wood',(.34,.13,.10),snow=.40);S.surface('crow','leather',(.03,.03,.035));r=np.random.default_rng(41);H=lambda x,y:14*float(fbm(np.array(x/900),np.array(y/900),4))
    sp=Mesh();beam(sp,A(0,0,-20),A(0,0,205),3.4,3.4,.8);S.proto('spear_w','pole',sp);si=Mesh();lathe(si,[(2.2,200),(3.2,206),(4.6,214),(.01,242)],6,30);S.proto('spear_i','iron',si);ar=Mesh();beam(ar,A(0,0,-6),A(0,0,62),.9,.9,.2);[beam(ar,A(0,0,46),A(0,0,62),3.2 if k else .3,.3 if k else 3.2,.1) for k in(0,1)];S.proto('arrow','pole',ar);sh=Mesh();lathe(sh,[(.01,7),(20,5.5),(42,1),(43,-2),(.01,-1)],24,60);S.proto('shield','shield',sh);bo=Mesh();lathe(bo,[(.01,13),(6,11),(9,6)],12,30);S.proto('boss','iron',bo)
    def spear(x,y,pre=''): R=Rz(r.random()*360)@Rx(r.normal()*16);p=(x,y,H(x,y));S.put('spear_w',p,R,1);S.put('spear_i',p,R,1)
    for _ in range(105): x=640*(16**r.random());y=r.normal()*.45*x+20;spear(x,y)
    for _ in range(170): x=330*(9**r.random());y=r.normal()*.5*x;S.put('arrow',(x,y,H(x,y)),Rz(r.random()*360)@Rx(18+r.normal()*12),1)
    for _ in range(46): x=380*(14**r.random());y=r.normal()*.45*x;R=Rz(r.random()*360)@Rx(r.normal()*22);p=(x,y,H(x,y)+5);S.put('shield',p,R,1);S.put('boss',p,R,1)
    for k in range(11): x=700*(9**r.random());y=r.normal()*.40*x;m=S.chunk('pole','fl');p=A(x,y,H(x,y));flag(S,p,r.uniform(230,360),r.uniform(90,150),'fl1','fl',r.random()*6,110+r.normal()*20)
    # 부서진 수레(검차)
    m=S.chunk('pole','cart');c=A(1250,-330,30);[beam(m,c+Rz(25)@A(-120,k*38,20+k*12),c+Rz(25)@A(130,k*38,52+k*12),9,9,2) for k in(-1,0,1)];[beam(m,c+Rz(25)@A(130,k*38,52+k*12),c+Rz(25)@A(185,k*40,70+k*12),3,4,.6) for k in(-1,0,1)]
    for a,q in((A(-10,-70,25),Rx(78)),(A(-60,110,2),Rx(8))):
        o=c+a;tube(m,[o+q@A(np.cos(t)*62,np.sin(t)*62,0) for t in np.linspace(0,2*np.pi,25)],[5]*25,7,60);[beam(m,o,o+q@A(np.cos(t)*60,np.sin(t)*60,0),4.5,4.5,1) for t in np.arange(8)*np.pi/4]
    # 앞: 눈에 박힌 창 둘과 투구
    f=S.chunk('pole','F_near');i=S.chunk('iron','F_near')
    for x,y,t,y2 in((235,-118,(.22,-.10,1),0),(300,-160,(-.12,.16,1),0)): d=A(*t);d/=np.linalg.norm(d);p=A(x,y,-10);beam(f,p,p+d*225,3.6,3.6,.8);lathe(i,[(2.2,0),(3.4,6),(5,15),(.01,46)],6,30,c=p+d*222,R=basis(d))
    lathe(i,[(16.5,0),(17,3),(15.4,5),(15,12),(11.5,20),(5,25),(1.8,27),(1.5,36),(.01,40)],28,40,c=A(215,92,-2),R=Rz(30)@Rx(24)@Ry(-14));g=S.chunk('fl1','F_near');flag(S,(330,-215,0),265,150,'fl1','F_near',3.,-20)
    render('Field',s,((0,0,92),(1500,-10,60),54),((0,(.42,.44,.48)),(.25,(.30,.33,.39)),(.8,(.20,.24,.31))),(1.5,(1,.95,.9),(-.35,.75,-.38),.25),((.36,.385,.43),.011),.35,W=W,spp=spp,ambient=.75)
def leaving(W,spp):
    """섣달 스무여드레 밤, 개경을 떠나는 임금의 행렬"""
    import procession as Q
    s=Set();D=pickle.load(open('scene.pkl','rb'));s.take(D,lambda n:not re.match(r'(main|m-?1)_|sheet|litter',n));s.lights+=[(p,c,cd,sz) for p,c,cd,r,fl,sh,sz in D['l'] if p[0]<5150 or p[0]>5400]
    R=[p for n,p,y in D['k'] if n.startswith('Road_')]
    for n,back,lat in Q.ROYAL:
        d=1730-back
        if not 0<d<2560: continue
        c,yaw=Q.road(d,R);q=Rz(yaw);s.person(n,A(c[0],c[1],0)+q@A(0,lat,0),yaw,1.,int(lat>75),.8)
    render('Leaving',s,((5185,215,150),(5985,-335,262),62),NIGHT,(.16,(.60,.74,1),(.35,-.62,-.70),.02),((.020,.030,.055),.0030),1.9,W=W,spp=spp,ambient=.9)
SHOTS=dict(City=city,Coup=coup,River=river,Fort=fort,Field=field,Leaving=leaving)
if __name__=='__main__':
    SHOTS[sys.argv[1]](int(sys.argv[2]) if len(sys.argv)>2 else 1920,int(sys.argv[3]) if len(sys.argv)>3 else 40)
