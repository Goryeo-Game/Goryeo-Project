"""피란 행렬의 차례. 게임의 Story/ProcessionActor.cpp에 같은 표가 있다. 미리보기에서만 쓴다.
(모습, 앞머리에서 뒤로 떨어진 거리, 길 가운데에서 옆으로 비킨 거리)"""
import sys
import numpy as np
ROYAL=[('Walk_GuardTorch',0,-95),('Walk_GuardTorch',30,100),('Walk_Guard',120,-120),('Walk_Guard',140,85),('Walk_RiderTorch',270,-20),('Walk_Guard',400,130),('Walk_GuardTorch',470,-130),
('Walk_King',560,10),('Walk_Guard',610,125),('Walk_Rider',800,45),('Walk_OfficialLamp',940,-105),('Walk_Official',960,-20),
('Walk_Palanquin',1160,0),('Walk_Bearer',1035,-31),('Walk_Bearer',1035,31),('Walk_Bearer',1285,-31),('Walk_Bearer',1285,31),('Walk_GuardTorch',1150,-150),('Walk_Maid',1190,125),
('Walk_Palanquin2',1540,0),('Walk_Bearer',1415,-31),('Walk_Bearer',1415,31),('Walk_Bearer',1665,-31),('Walk_Bearer',1665,31),('Walk_Maid',1520,130),('Walk_Maid',1620,-120),
('Walk_Official',1790,40),('Walk_Jige',1850,-60),('Walk_Sack',1930,55),('Walk_Guard',2040,-90),('Walk_GuardTorch',2060,80)]
TOWN=[[('Walk_WomanLoad',0,-30),('Walk_Child',35,35)],[('Walk_TownLamp',0,40),('Walk_WomanBaby',70,-25)],[('Walk_Elder',0,20),('Walk_Grandma',45,-45)],[('Walk_Jige',0,-40)],[('Walk_Sack',0,30)]]
def road(d,P):
    """길을 따라 d만큼 간 자리와 향한 각도"""
    P=np.array(P,float)[:,:2]
    for a,b in zip(P,P[1:]):
        l=np.linalg.norm(b-a)
        if d<=l or b is P[-1]: break
        d-=l
    t=(b-a)/np.linalg.norm(b-a);return a+t*d,np.degrees(np.arctan2(t[1],t[0]))
def add(D,head):
    import crowd as C
    from geo import A,Rz,quat
    P=[p for n,p,y in D['k'] if n.startswith('Road_')];made={}
    for n,back,lat in ROYAL:
        d=head-back
        if not 0<d<2560: continue
        c,yaw=road(d,P);R=Rz(yaw);o=A(c[0],c[1],0)+R@A(0,lat,0)
        if n not in made: made[n]=(C.build(n),[])
        made[n][1].append([*o,*quat(R),1,1,1]);L=made[n][0][2]
        if L is not None: D['l'].append((o+R@L,(1,.50,.19),34. if 'Torch' in n else 9.,1100 if 'Torch' in n else 650,0,0,6))
    for n,((parts,_,_),I) in made.items():
        for j,(k,V,N,U,f,m) in enumerate(parts):
            t,cc,ro,b,me,s,e=C.info(k);D['s']['n_'+k]=dict(tex=t,tint=cc,rough=ro,snow=0,emit=e*.6,bump=b,metal=me,skin=s);D['m'].append((f'{n}{j}','n_'+k,V,N,U,f,I))
