# ---------- 불이 꺼진 뒤의 골목에만 있는 것
import gate_ink
S.surface('ink','wood',(.022,.019,.017),rough=1.2);S.surface('charcoal','wood',(.020,.019,.018),rough=1.2);S.surface('blaze','hanji',(1,.34,.05),emit=7.)
_G=Frame((1080,-250,0),180);_Q=Frame(_G.p(-(190/2-11),4,0),180+104);_pw=(190/2-13)/6;gate_ink.build(S,_Q,_pw);gate_ink.child_letters(S,_Q,_pw)
GROUP[0]=5;lantern0(A(985+190/2-2-0,-250+52,179),2.2,520);GROUP[0]=0                       # 할머니가 켜 두고 간 등불. 아침 빛 속에 희미하다
m=Mesh();tube(m,[(-5,0,0),(-1.5,.5,.2),(2,.1,0),(5.2,-.4,.1)],[.9,1.15,1.05,.5],8,30);S.proto('coalstick','char',m);put0('coalstick',_Q.p(_pw*4.4,-24,1.3),Rz(35));put0('coalstick',_Q.p(_pw*5.0,-31,1.1),Rz(-60),(.35,.8,.8))      # 돌이가 쓰고 놓아둔 숯
for n,p in(('Gate_Door',_Q.p(_pw*3,-4,134)),('Gate_Letters',_Q.p(_pw*4.95,-4,28)),('Gate_Palm',_Q.p(_pw*4.92,-4,136))): S.mark(n,p,0)
# 들보를 밀어 둔 자리
for x0 in(1500,2440,3640):
    for k in range(5): sg=1 if k%2 else -1;l=rng.uniform(190,360);a=np.radians(rng.normal()*5);c=A(x0+rng.normal()*45,sg*(176-9*(k//2)),11+12*(k//2));d=A(np.cos(a),np.sin(a),rng.normal()*.03)*l/2;charbeam(c-d,c+d,rng.uniform(12,18),.35 if k%2 else 0)
    cinders((x0,0,0),190,50,(.04,.13))
# 창고지기가 앉은 주춧돌
put0('rock2',A(2853,-398,18),Rz(24),(.66,.56,.52))
for x,y,k in((2790,-372,'rock1'),(2935,-405,'rock3')): put0(k,A(x,y,7),R3(),(.34,.30,.2))
P0=A(1985,74,60);cinders((1985,74,0),120,50)
for _ in range(210): cinders((rng.uniform(100,5100),rng.normal()*120,0),40,3,(.03,.12))
for x,y in((660,150),(2050,-180),(3300,170),(4080,-190),(4700,150)): cinders((x,y,0),75,26,(.04,.15))
for x,y,h,w in((2700,60,260,.4),(3990,330,420,.42),(1980,120,300,.36),(4420,-150,260,.4)): wisp(A(x,y,6),h,w)
for x,y,h,w in((900,1500,1500,.8),(3600,-1900,1700,.8),(6300,900,1900,.9)): smoke(A(x,y,120),h,w)
S.mark('Exit',(5130,0,0),0)
