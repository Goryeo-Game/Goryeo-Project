"""기록책을 펼친 그림. 글자는 게임에서 얹는다. 좌표는 1920x1080 그림의 픽셀과 같다."""
import numpy as np,bpy,math,mathutils,cv2,sys
from bl import reset
from bmat_tex import *
W,H=1920,1080;CX=960;PW=690;Y0,Y1=48,928                     # 쪽 너비, 위아래
FR=(1030,1610);FL=(310,890);FT,FB=172,874;COL=58              # 글이 놓이는 틀
R=np.random.default_rng(1010)
def noise(h,w,s,seed,oc=5):
    r=np.random.default_rng(seed);o=np.zeros((h,w),'f4');a=1
    for k in range(oc):
        n=max(2,int(h/s*2**k)+2),max(2,int(w/s*2**k)+2);o+=a*cv2.resize(r.standard_normal(n).astype('f4'),(w,h),interpolation=cv2.INTER_CUBIC);a*=.55
    return o/o.std()
S=2;PH=Y1-Y0
def page(side,seed):
    """side=+1 오른쪽 쪽, -1 왼쪽 쪽. 색과 거칠기 높낮이를 돌려준다."""
    h,w=PH*S,PW*S;x=np.arange(w)/S;y=np.arange(h)/S;X,Y=np.meshgrid(x,y);c=np.zeros((h,w,3),'f4')+np.array([.60,.465,.285],'f4')
    n1,n2,n3=noise(h,w,900,seed),noise(h,w,160,seed+1),noise(h,w,14,seed+2,3);c*=(1+.07*n1+.035*n2+.02*n3)[...,None]
    fib=np.zeros((h,w),'f4')                                    # 닥나무 섬유
    r=np.random.default_rng(seed+3)
    for _ in range(2600):
        p=r.random(2)*[w,h];a=r.normal()*.9;L=r.uniform(18,90);b=r.normal()*.5;t=np.linspace(0,1,9);q=np.stack([p[0]+np.cos(a+b*t)*L*t,p[1]+np.sin(a+b*t)*L*t],1);cv2.polylines(fib,[np.round(q*8).astype(int)],False,float(r.choice([-1,1])*r.uniform(.3,1)),1,cv2.LINE_AA,3)
    fib=cv2.GaussianBlur(fib,(0,0),.8);c*=(1+.10*fib)[...,None]
    lay=np.sin(Y*2*np.pi/3.1+noise(h,w,300,seed+4)*.6);c*=(1+.012*lay)[...,None]   # 발 무늬
    out=X if side<0 else PW-X                                   # 바깥 가장자리까지의 거리
    e=np.minimum(np.minimum(out,Y),PH-Y)+7*n2;ed=np.exp(-np.clip(e,0,None)/34);c*=1-ed[...,None]*np.array([.30,.40,.52],'f4')
    cr=np.hypot(out,PH-Y)+22*n2;th=np.exp(-(cr/150)**2);c*=1-th[...,None]*np.array([.30,.36,.42],'f4')  # 손때
    def stain(cx,cy,rr,sd,k):
        d=np.hypot(X-cx,(Y-cy)*1.1)+rr*.16*noise(h,w,230,sd)+3*n2;i=np.clip((rr-d)/22,0,1);ring=np.exp(-((d-rr)/4.5)**2);return 1-k*(.35*i+.75*ring)[...,None]*np.array([.18,.26,.36],'f4')
    if side>0: c*=stain(PW+10,30,210,seed+9,1.)*stain(PW-60,-30,150,seed+10,.7)
    else: c*=stain(20,PH+20,190,seed+9,1.)*stain(300,PH+60,120,seed+11,.6)
    for _ in range(150):                                         # 묵은 얼룩
        p=r.random(2)*[PW,PH];s=r.gamma(1.4,1.5)+.6;x0,x1=[int(np.clip((p[0]+q*s*4)*S,0,w)) for q in(-1,1)];y0,y1=[int(np.clip((p[1]+q*s*4)*S,0,h)) for q in(-1,1)]
        if x1>x0 and y1>y0: d=np.hypot(X[y0:y1,x0:x1]-p[0],Y[y0:y1,x0:x1]-p[1])/s;c[y0:y1,x0:x1]*=1-(r.uniform(.1,.4)*np.exp(-d**2))[...,None]*np.array([.6,.85,1.],'f4')
    ink=np.zeros((h,w),'f4');ox=CX if side>0 else CX-PW;f=FR if side>0 else FL     # 줄
    def ln(x0,y0,x1,y1,t,v=1.):
        m=np.zeros((h,w),'f4');cv2.line(m,(int((x0-ox)*S*8),int((y0-Y0)*S*8)),(int((x1-ox)*S*8),int((y1-Y0)*S*8)),v,t,cv2.LINE_AA,3);np.maximum(ink,m,out=ink)
    for k in range(1,10): ln(f[0]+k*COL,FT,f[0]+k*COL,FB,2,.62)
    a,b=f;g=7
    for d,t,v in((0,2,.75),(g,7,.95)):                          # 가는 안줄과 굵은 바깥줄
        inner=a if side>0 else b;oe=b if side>0 else a
        ln(a-d,FT-d,b+d,FT-d,t,v);ln(a-d,FB+d,b+d,FB+d,t,v);ln(inner-side*d,FT-d,inner-side*d,FB+d,t,v)
        if d==0: ln(oe,FT,oe,FB,2,.8)
    q=b if side>0 else a;edge=(CX+PW) if side>0 else (CX-PW)     # 접힌 바깥 가장자리의 판심: 반쪽 물고기 꼬리
    for yy,sg in((FT+120,1),(FB-150,-1)):
        P=np.array([[q,yy],[edge,yy],[edge,yy+sg*15],[q+(edge-q)*.55,yy+sg*30],[q,yy+sg*40]]);cv2.fillPoly(ink,[np.round((P-[ox,Y0])*S*8).astype(int)],.95,cv2.LINE_AA,3);ln(q,yy-sg*9,edge,yy-sg*9,2,.7)
    for d,t,v in((0,2,.75),(g,7,.95)): ln(q,FT-d,edge,FT-d,t,v);ln(q,FB+d,edge,FB+d,t,v)
    wear=np.clip(.80+.20*noise(h,w,40,seed+20)+.16*n3,.12,1);dx=noise(h,w,120,seed+21)*.9;mp=np.meshgrid(np.arange(w,dtype='f4'),np.arange(h,dtype='f4'));ink=cv2.remap(ink,mp[0]+dx,mp[1]+dx*.6,cv2.INTER_LINEAR);ink=cv2.GaussianBlur(ink,(0,0),.7)*wear
    gh=np.zeros((h,w),'f4')                                     # 뒷장에서 비치는 먹
    for k in range(10):
        yy=FT-Y0+14;n=0 if r.random()<.18 else r.integers(9,18)
        for _ in range(n):
            cx=f[0]-ox+(k+.5)*COL
            for _ in range(r.integers(4,7)):
                p=np.array([cx,yy+18])+r.uniform(-13,13,2);dd=r.choice([0,1])*np.array([0,1])*r.uniform(8,18) if r.random()<.45 else np.array([r.uniform(8,20),r.normal()*2]);cv2.line(gh,tuple(int(v) for v in p*S),tuple(int(v) for v in (p+dd)*S),1.,5,cv2.LINE_AA)
            yy+=39
    gh=cv2.GaussianBlur(gh,(0,0),4.2);c*=1-.095*gh[...,None]
    col=np.array([.030,.024,.020],'f4');A=(ink*.86)[...,None];c=c*(1-A)+col*A
    rough=np.clip(.86+.03*n2,.6,1);hgt=.35*n3*.5+fib*.5+1.8*n2*.35
    al=np.ones((h,w),'f4');we=1.6*noise(h,w,60,seed+30)+1.*noise(h,w,16,seed+31);m=np.minimum(np.minimum(out,Y),PH-Y)-2.4+we*.9
    rc=26;ix=np.clip(rc-out,0,None);iy=np.clip(rc-np.minimum(Y,PH-Y),0,None);m=np.where((ix>0)&(iy>0),np.minimum(m,rc-np.hypot(ix,iy)+we),m);al=np.clip(m*S+.5,0,1)
    for _ in range(3 if side>0 else 5):                          # 벌레 먹은 자리
        p=np.array([r.uniform(.1,.9)*PW,r.choice([r.uniform(15,100),r.uniform(PH-48,PH-12)])]);a=r.random()*6.28
        for _ in range(r.integers(5,16)): d=np.hypot(X-p[0],Y-p[1])-r.uniform(1.2,2.7);al=np.minimum(al,np.clip(d*S+.5,0,1));a+=r.normal()*.6;p=p+[np.cos(a)*2.6,np.sin(a)*2.6]
    return np.clip(c,0,1),al,hgt
def save(n,c,al,hgt):
    s=np.where(c<=.0031308,c*12.92,1.055*np.clip(c,1e-6,1)**(1/2.4)-.055);cv2.imwrite(f'/tmp/{n}_A.png',(np.dstack([s[...,::-1],al])*255+.5).astype('u1'));g=(hgt-hgt.min())/(hgt.max()-hgt.min());cv2.imwrite(f'/tmp/{n}_H.png',(g*65535).astype('u2'))
save('pgR',*page(1,50));save('pgL',*page(-1,90))
reset();sc=bpy.context.scene;U=.001
def P2(x,y,z): return ((x-CX)*U,(H/2-y)*U,z*U)
def prof(d,top): return top*(1-math.exp(-max(d,0)/26))+7*math.exp(-((d-120)/110)**2)-5*(d/PW)**2     # 책등 쪽으로 꺼지는 곡면
def sheet(n,side,top,x1,y0,y1,mat,dz=0,nx=90,ny=24,wv=0):
    V=[];F=[];T=[];r=np.random.default_rng(abs(hash(n))%999)
    for i in range(nx+1):
        d=x1*(i/nx)**1.5
        for j in range(ny+1): y=y0+(y1-y0)*j/ny;cor=max(0,d/x1-.8)*5*(max(0,j/ny-.8)*5);V.append(P2(CX+side*d,y,prof(d,top)+dz+wv*(1.6*math.sin(d*.013+j*.33)+1.1*math.sin(j*.6+d*.007))*min(1,d/80)+wv*5.5*cor**2));T.append((d/PW if side>0 else 1-d/PW,1-(y-Y0)/PH))
    for i in range(nx):
        for j in range(ny): q=[i*(ny+1)+j,i*(ny+1)+j+1,(i+1)*(ny+1)+j+1,(i+1)*(ny+1)+j];F.append(q if side>0 else q[::-1])
    me=bpy.data.meshes.new(n);me.from_pydata(V,[],F);u=me.uv_layers.new()
    for l in me.loops: u.data[l.index].uv=T[l.vertex_index]
    me.polygons.foreach_set('use_smooth',[True]*len(F));me.materials.append(mat);o=bpy.data.objects.new(n,me);sc.collection.objects.link(o);return o
MR,ML=paper('R','/tmp/pgR'),paper('L','/tmp/pgL')
for side,m,top in((1,MR,30),(-1,ML,38)):
    for k in range(9):                                           # 아래에 겹친 책장들
        e=plain(f'u{side}{k}',tuple(np.array([.40,.28,.155])*R.uniform(.55,1.05)),.9);sheet(f'u{side}{k}',side,top,PW+R.uniform(-4,9),Y0+R.uniform(-3,5),Y1+R.uniform(-4,5),e,-3.0*(9-k),40,6)
    sheet(f'p{side}',side,top,PW,Y0,Y1,m,1.2,wv=1)
    cv=cover(f'c{side}');sheet(f'c{side}',side,3,PW+17,Y0-11,Y1+12,cv,0,40,6)
bpy.ops.mesh.primitive_plane_add(size=4,location=(0,0,-.004));bpy.context.object.data.materials.append(table())
props(P2,H)
w=bpy.data.worlds.new('w');sc.world=w;w.use_nodes=True;b=w.node_tree.nodes['Background'];b.inputs[0].default_value=(.42,.52,.72,1);b.inputs[1].default_value=.10
def lamp(x,y,z,e,s,c):
    l=bpy.data.lights.new('l','AREA');l.energy=e;l.size=s;l.color=c;l.shape='DISK';o=bpy.data.objects.new('l',l);o.location=(x,y,z);o.rotation_euler=(mathutils.Vector((.0,0,0))-o.location).to_track_quat('-Z','Y').to_euler();sc.collection.objects.link(o)
lamp(-1.05,.80,.72,27,.12,(1,.70,.42));lamp(.9,-.3,1.6,7,1.2,(1,.82,.62))
cam=bpy.data.cameras.new('c');cam.type='ORTHO';cam.ortho_scale=1.92;co=bpy.data.objects.new('c',cam);co.location=(0,0,3);sc.collection.objects.link(co);sc.camera=co
sc.render.engine='CYCLES';sc.cycles.samples=int(sys.argv[1]) if len(sys.argv)>1 else 24;sc.cycles.use_denoising=False;sc.cycles.transparent_max_bounces=24;sc.render.resolution_x=W;sc.render.resolution_y=H;sc.render.resolution_percentage=int(sys.argv[2]) if len(sys.argv)>2 else 50;sc.view_settings.view_transform='AgX';sc.view_settings.exposure=.2;sc.cycles.use_denoising=True;sc.render.image_settings.file_format='PNG';sc.render.filepath='/tmp/book.png';bpy.ops.render.render(write_still=True)
im=cv2.imread('/tmp/book.png')[:,:,:3];h,w=im.shape[:2];x,y=np.meshgrid((np.arange(w)+.5)/w,(np.arange(h)+.5)/h);f=lambda t,a:np.clip(np.minimum(t,1-t)/a,0,1);a=f(x,.10)*f(y,.045);a=a*a*(3-2*a);cv2.imwrite('/home/claude/scene/portraits/RecordBook.png',np.dstack([im,(a*255+.5).astype('u1')]))
