# ---------- 불타는 골목에만 있는 것
lantern0(A(985+190/2-2-0,-250+52,179),8,900)              # 할머니 집 대문의 등불만 아직 켜져 있다
wreck(1,1500,5,78,7,430,2);wreck(2,2440,-20,97,7,440,3);wreck(3,3640,20,82,7,430,2)
for x,h in((2700,150),(2840,190),(3010,140),(3190,210),(3400,170)): fire(A(x,250,196),h,46 if h==190 or h==210 else 0,0,1.25)   # 초가 담장
P0=A(1985,74,60);fire(P0+A(-30,0,20),230,75,420,1.1,1);fire(P0+A(60,10,10),160);cinders((1985,74,0),110,40)                         # 짐수레
for x,y,z,h,c in((2690,-650,420,460,0),(2900,-600,430,540,330),(3080,-660,410,430,0)): fire(A(x,y,z),h,c,1200 if c else 0,1.1,int(c>0),2600)   # 나라의 창고
for x,h in((2760,150),(2990,190)): fire(A(x,-505,268),h,0,0)
for x,y,z,h in((5250,-90,330,330),(5250,60,350,420)): fire(A(x,y,z),h,180 if h>400 else 0,900,1,0,2200)                         # 큰길로 나가는 문
for x,y,h in((4080,-190,120),(4700,150,140),(3300,170,100),(660,150,80),(2050,-180,110)): fire(A(x,y,4),h,26,130);cinders((x,y,0),70,26)
for x,y,h in((1330,430,520),(4760,470,460)): fire(A(x+20,y,420),h*.6,0,0,.7)                                                       # 불붙은 나무
for _ in range(150): cinders((rng.uniform(100,5100),rng.normal()*110,0),40,3,(.03,.12))
for x,y,h,w in((900,900,1500,1.3),(1700,-1500,1800,1.5),(3600,1300,1900,1.5),(4700,-900,1700,1.4),(-900,200,1500,1.4),(6200,400,2000,1.6),(6400,-700,1900,1.6),(2500,1500,1900,1.5)): smoke(A(x,y,260),h,w)
for x,y,q in((1700,60,330),(2600,-60,330),(3350,70,260),(4300,-20,360)): smoke(A(x,y,-20),420,1.7);S.zones.append((x,y,110,q))
for x,y,s,a in((1250,120,1.05,33),(1330,60,.9,140),(760,-120,1.,80),(2950,40,1.,200),(1180,150,.8,300)): put0('bundle',A(x,y,-1),Rz(a)@Rx(rng.normal()*12),s)

# ---------- 미션에 쓰는 것
for n,p,y,k in(('NeighborWoman',(1860,-128,0),170,'woman'),('NeighborYouth',(2660,120,0),190,'youth'),('NeighborElder',(4440,-170,0),110,'elder')): S.mark(n,p,y)
GROUP[0]=10                                                # 노인을 가둔 불. 물을 한 번 부을 때마다 한 묶음씩 꺼진다
for x,y,h in((4335,-120,150),(4400,-62,170),(4350,-190,130)): fire(A(x,y,4),h,40 if h==170 else 0,150 if h==150 else 0,1.1)
GROUP[0]=11
for x,y,h in((4480,-60,165),(4550,-110,150),(4560,-185,130)): fire(A(x,y,4),h,40 if h==165 else 0,0,1.1)
S.solid(A(4445,-140,90),(300,220,180),0);GROUP[0]=0
for x,y in((4400,-62),(4480,-60),(4335,-120),(4550,-110)): cinders((x,y,0),45,16)
put0('jarL',A(3050,-172,0),Rz(30),1.);put0('jarL',A(3135,-185,0),Rz(80),.9);put0('lid',A(3010,-120,8),Rz(20)@Rx(66),.9);S.solid(A(3090,-178,45),(150,70,90),0);S.mark('Water',(3055,-120,0),-90)
S.surface('water','silk',(.05,.07,.09),rough=.12)
m=Mesh();lathe(m,[(.01,0),(10.5,0),(11,2),(13,21),(12.2,21.5),(11.6,20),(10,3),(.01,2.6)],22,40);[tube(m,[(np.cos(a)*r,np.sin(a)*r,z) for a in np.linspace(0,6.283,25)],.7,5,20) for r,z in((11.6,5),(12.9,17))];tube(m,[(np.cos(a)*12.6,0,20+np.sin(a)*15) for a in np.linspace(0,np.pi,13)],.6,6,20);S.proto('prop_bucket_body','wood',m)
m=Mesh();lathe(m,[(11.4,17.0),(6,17.1),(.01,17.1)],20,30);S.proto('prop_bucket_water','water',m)
for n in('prop_bucket_body','prop_bucket_water'): put0(n,A(2985,-150,0),Rz(25))
S.surface('cordred','hemp',(.80,.07,.05))
for i,(x0,y0,a) in enumerate(((930,128,20),(2130,-196,70),(3190,150,-35),(4830,-150,15))):
    # 찾아야 할 글: 붉은 끈으로 묶은 종이 묶음. 글씨가 보이고 한쪽 귀퉁이가 탔다
    pm,im,cm,bm=Mesh(),Mesh(),Mesh(),Mesh();u,v=np.linspace(-1,1,15),np.linspace(-1,1,11);U,VV=np.meshgrid(u,v,indexing='ij');Rk=Rz(a)
    top=lambda x,y,q=4: 1.2+q*1.05+1.5*np.abs(x/19)**2.4+.5*np.sin(x*.16+y*.21+i)
    for q in range(5):
        w=Rz(rng.normal()*5 if q<4 else 0);t=rng.normal(size=2)*(1.2 if q<4 else 0);X=U*19;Y=VV*14;Z=top(X,Y,q);Pq=np.stack([X,Y,Z*0],-1)@w.T;Pq[...,0]+=t[0];Pq[...,1]+=t[1];Pq[...,2]=Z;grid(pm,Pq,np.stack([U*.36+q*.1,VV*.27],-1))
    for c in range(8):                                     # 세로로 내려 쓴 글씨
        x=14.5-c*4.1;y=-11.
        while y<10.5-(4*(c==7)):
            h=rng.uniform(1.0,1.7)
            for _ in range(rng.integers(3,5)): d=rng.uniform(-1,1,2)*[1.05,h*.5];e=rng.uniform(-1,1,2)*[1.05,h*.5];A0=A(x+d[0],y+h/2+d[1],0);B0=A(x+e[0],y+h/2+e[1],0);A0[2]=top(A0[0],A0[1])+.16;B0[2]=top(B0[0],B0[1])+.16;beam(im,A0,B0+A(.05,.05,0),.34,.10,0)
            y+=h+.75
    for p0,p1 in((A(-20,1.5,0),A(20,-.5,0)),(A(1.5,-15.2,0),A(-.5,15.2,0))): L=[p0+(p1-p0)*t for t in np.linspace(0,1,25)];tube(cm,[A(p[0],p[1],top(p[0],p[1])+.45) for p in L],.42,7,12)
    for sg in(-1,1): tube(cm,[A(.5+sg*5.5*np.sin(t*np.pi),1+2.2*np.sin(t*2*np.pi)*sg,top(0,0)+.8+1.6*np.sin(t*np.pi)) for t in np.linspace(0,1,15)],.36,7,12);tube(cm,[A(.5,.5,top(0,0)+.8),A(.5+sg*4,-4,top(4,-4)+.5),A(.5+sg*6,-8,top(6,-8)+.45)],[.36,.34,.3],7,12)
    g=np.linspace(0,1,9);W1,W2=np.meshgrid(g,g,indexing='ij');ed=1+.18*np.sin(W1*17)*W2;Xb=19.3-W1*8.5*(1-W2)*ed;Yb=14.3-W2*8*(1-W1)*ed;grid(bm,np.stack([Xb,Yb,top(Xb,Yb)+.24],-1),np.stack([W1*.2,W2*.2],-1),flip=True)
    for sfx,sf,q in(('','paper',pm),('_ink','dark',im),('_cord','cordred',cm),('_burn','coal',bm)): S.proto(f'prop_paper{i+1}{sfx}',sf,q);put0(f'prop_paper{i+1}{sfx}',A(x0,y0,.1),Rk)
    S.mark(f'Paper_{i+1}',(x0,y0,0),0);GROUP[0]=21+i;S.light(A(x0,y0,52),(1,.70,.40),7.,300,.10,0,5);GROUP[0]=0
S.mark('Exit',(5130,0,0),0)

# ---------- 이야기에 쓰는 것
# 할머니 집 대문의 오른쪽 문짝에 남기는 글과 손바닥. 처음에는 보이지 않고, 쓰는 대로 한 글자씩 나타난다
import gate_ink
S.surface('ink','wood',(.022,.019,.017),rough=1.2)
_G=Frame((1080,-250,0),180);_Q=Frame(_G.p(-(190/2-11),4,0),180+104);_pw=(190/2-13)/6;gate_ink.build(S,_Q,_pw)
for n,p in(('Gate_Door',_Q.p(_pw*3,-4,134)),('Gate_View',(1066,-290,0)),('Gate_Near',(1022,-215,0)),('Gate_Turn',(1036,-356,0)),('Gate_Hand',(1127,-328,0)),('Gate_Aside',(1086,-374,0)),('Gate_ChildNear',(1104,-190,0)),('Gate_Child',(1134,-272,0)),('Gate_Wait',(1130,-384,0))): S.mark(n,p,0)
# 창고: 안쪽에 불이 붙고, 장부가 놓인 낮은 상 하나. 4번 묶음은 창고지기가 들어간 뒤 문을 막는 들보다
FL=98.
box(S.chunk('wood','grandesk'),A(2588,-640,FL+36),(56,88,5),np.eye(3),1,120)
for x in(-22,22):
    for y in(-37,37): box(S.chunk('wood','grandesk'),A(2588+x,-640+y,FL+17),(6,6,34),np.eye(3),.8,120)
S.solid(A(2588,-640,FL+22),(60,92,44),0)
pm,em,im=Mesh(),Mesh(),Mesh();u,v=np.linspace(-1,1,31),np.linspace(-1,1,13);U,V=np.meshgrid(u,v,indexing='ij')           # 펼쳐진 장부
zz=lambda x,y=0: 1.0+3.4*np.abs(np.sin(np.clip(np.abs(x)/21,0,1)*np.pi*.62+.12))*(1-.45*np.clip(np.abs(x)/21,0,1))
for q in range(6): X=U*(20.5+.12*q);Y=V*(14.5+.1*np.sin(q*2.));grid(pm,np.stack([X,Y,zz(X)-q*.42],-1),np.stack([U*.4+q*.07,V*.28],-1))
g=np.linspace(0,1,17);W1,W2=np.meshgrid(g,np.linspace(0,1,11),indexing='ij')
for sg,x1,y1,rx,ry in((1,20.9,14.9,17,13),(-1,20.9,-14.9,12,11),(1,20.9,-14.9,8,9)):                                      # 귀퉁이부터 타 들어간다
    ed=1+.22*np.sin(W2*11+x1+ry);X=sg*(x1-W1*rx*(1-W2**1.6*.8)*ed);Y=np.sign(y1)*(abs(y1)-W2*ry*(1-W1**1.6*.8)*ed);grid(em,np.stack([X,Y,zz(X)+.28],-1),np.stack([W1*.3,W2*.3],-1),flip=(sg*np.sign(y1)>0))
for sg in(-1,1):
    for c in range(8):
        x=sg*(2.6+c*2.15);y=-12.
        while y<9.5: h=rng.uniform(.9,1.5);[beam(im,A(x+a,y+b,zz(x)+.14),A(x+a2,y+b2+.03,zz(x)+.14),.26,.08,0) for a,b,a2,b2 in(rng.uniform(-1,1,4)*[.75,.6,.75,.6]+[0,h/2,0,h/2] for _ in range(4))];y+=h+.55+(2.2 if y<-8 else 0)
for sf,q in(('paper',pm),('coal',em),('dark',im)): S.proto(f'ledger_{sf}',sf,q);put0(f'ledger_{sf}',A(2590,-640,FL+38.6),Rz(82))
for x,y,h in((2603,-622,34),(2577,-655,27),(2598,-660,20)): fire(A(x,y,FL+40),h,4 if h==34 else 0,0,1.,0,420)
for x,y,h,c in((2585,-790,190,0),(2700,-800,150,0),(3075,-785,230,70),(2880,-803,130,0),(3120,-600,120,0)): fire(A(x,y,FL-2),h,c,0,1.05,0,1150)
fire(A(2640,-560,FL+170),90,16,0,1.3,0,700)
for x,y,h in((2760,-690,190),(2925,-640,200),(3040,-700,220),(2650,-740,180)): smoke(A(x,y,FL-6),h,1.35)
S.zones.append((2855,-690,120,285));cinders((2700,-610,FL),90,20,(.03,.09));cinders((2990,-640,FL),110,24,(.03,.09))
GROUP[0]=4
for k,(a,b,t,gl) in enumerate((((2768,-464,104),(2944,-470,232),15,1),((2952,-458,106),(2764,-466,196),17,0),((2756,-450,118),(2956,-452,150),16,1))): loosebeam(f'prop_wreck4_{k}',a,b,t,gl)
fire(A(2820,-452,102),105,24,0,1.1);fire(A(2902,-456,102),85,0,0,1.1);S.solid(A(2855,-468,190),(196,34,184),0)
GROUP[0]=0
for n,p in(('Granary_Steps',(2855,-335,0)),('Granary_Inside',(2855,-570,0)),('Granary_Keeper',(2652,-556,0)),('Granary_Ledger',(2590,-640,FL+42))): S.mark(n,p,0)
