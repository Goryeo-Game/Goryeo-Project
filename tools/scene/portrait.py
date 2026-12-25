"""기록책에 나올 인물 사진. 배경은 비우고 아래쪽은 어둠 속으로 흐려지게 한다."""
import sys,pickle,os
from faces import *;from dress import TINT
from PIL import Image
ID={'general':'JiChaemun','grandmother':'OpenGateGrandmother','keeper':'GranaryKeeper','child':'ChildLearningLetters','woman':'NeighborWoman','youth':'NeighborYouth','elder':'NeighborElder'}
FRAME={'general':(76,204),'grandmother':(38,141),'keeper':(52,167),'child':(38,138),'woman':(46,162),'youth':(56,176),'elder':(50,168)}      # 담을 높이 (cm)
W,H=720,960
os.makedirs('portraits',exist_ok=True)
for k in sys.argv[1:] or ID:
    reset();P=pickle.load(open(f'npc_{k}.pkl','rb'));M={}
    def mt(n):
        if n not in M:
            M[n]=bmat(n,TINT[n][0],0,TINT[n][1]) if n in TINT else bmat(n,n,0 if n=='eye' else .25)
            if 'armor' in n or n=='brass': M[n].node_tree.nodes['Principled BSDF'].inputs['Metallic'].default_value=.85
        return M[n]
    show(P,mt);sc=bpy.context.scene;sc.render.engine='CYCLES';sc.cycles.samples=72;sc.cycles.use_denoising=True;sc.render.film_transparent=True;sc.render.resolution_x=W;sc.render.resolution_y=H;sc.view_settings.view_transform='AgX';sc.view_settings.exposure=.15;sc.render.image_settings.file_format='PNG';sc.render.image_settings.color_mode='RGBA'
    w=bpy.data.worlds.new('w');sc.world=w;w.use_nodes=True;b=w.node_tree.nodes['Background'];b.inputs[0].default_value=(.35,.42,.55,1);b.inputs[1].default_value=.22
    z0,z1=FRAME[k];zc=(z0+z1)/200;ey=np.mean([p[1].mean(0) for p in P if p[0]=='eye'],0)*.01
    for (x,y,z),e,s,c in(((1.7,1.1,.55),58,.5,(1,.76,.52)),((1.9,-1.3,.1),13,1.0,(.78,.86,1)),((-1.3,-1.1,.7),46,.4,(.62,.76,1)),((-1.2,1.2,.5),22,.4,(1,.8,.6))):   # 등불, 되비친 빛, 달빛, 뒤쪽 불빛
        l=bpy.data.lights.new('l','AREA');l.energy=e;l.size=s;l.color=c;o=bpy.data.objects.new('l',l);o.location=(x,y,ey[2]+z);o.rotation_euler=(mathutils.Vector((ey[0]*.5,0,ey[2]-.12))-o.location).to_track_quat('-Z','Y').to_euler();sc.collection.objects.link(o)
    cam=bpy.data.cameras.new('c');co=bpy.data.objects.new('c',cam);sc.collection.objects.link(co);sc.camera=co
    a=mathutils.Vector((4.6,.75,zc+.05));t=mathutils.Vector((.04,0,zc));cam.sensor_fit='VERTICAL';cam.angle=2*math.atan((z1-z0)/200/(a-t).length);co.location=a;co.rotation_euler=(t-a).to_track_quat('-Z','Y').to_euler()
    f=f'/home/claude/scene/portraits/{ID[k]}.png';sc.render.filepath=f;bpy.ops.render.render(write_still=True)
    q=np.array(Image.open(f).convert('RGBA'));r=np.clip((H-np.arange(H))/(H*.24),0,1);r=r*r*(3-2*r);q[...,3]=(q[...,3]*r[:,None]).round();Image.fromarray(q).save(f);print(k,'담음',flush=True)
