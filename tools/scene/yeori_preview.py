"""미리보기에서만 쓴다. 여리참의 새벽, 낮, 저녁에 사람들을 세워 본다. 자리는 Yeori/Yeori*Actor.cpp와 같다."""
import pickle,numpy as np
from geo import A,Rz,quat
DROP={'handol':58,'bau':58,'gopdan':55,'soli':44}      # 무릎을 꿇은 사람은 이만큼 눈 속으로 낮아진다
DAWN=[('handol',165,-6,0,1),('bau',150,-128,0,1),('gopdan',-128,-118,0,1),('soli',-112,-16,0,1),('March_Man',285,-120,0,1),('March_Woman',300,6,0,1),('March_Old',-240,4,0,1),('March_Youth',-262,-112,0,1),('March_Soldier',330,190,60,0),('March_Soldier2',-210,-300,100,0),('March_Soldier2',840,60,40,0)]+[('Walk_Rider',x,y,200,0) for x,y in((1750,950),(1960,1130),(2230,1010),(2480,1240),(1560,1220))]
NOON=[('handol',680,1245,-70,1),('bau',500,1280,-60,1),('gopdan',370,1210,-50,1),('March_Woman',1180,330,60,1),('March_Man',1290,410,85,1),('March_Youth',2560,640,80,1),('March_Old',2690,700,110,1),('March_Youth',4180,470,95,1),('March_Man',5600,1020,170,1),('kkeut',2960,3820,-95,0),('March_Rider',3400,-60,180,0),('March_Rider2',3650,70,180,0),('March_Rider',3900,-110,180,0)]+[(('Walk_Rider','March_Rider','Walk_Rider','March_Rider2')[k%4],2400+q*1450+300*np.cos(k*1.7+q),-3300-(q%2)*400+300*np.sin(k*1.7+q),k*97,0) for q in range(3) for k in range(5)]
def add(D,kind):
    import crowd as C,person_info as I;made={}
    def put(k,x,y,yaw,low=0,z=None): z=float(z or 0)-(DROP.get(k,57) if low else 0);made.setdefault(k,[]).append([x,y,z,*quat(Rz(yaw)),1,1,1])
    if kind=='dawn': [put(*q[:4],q[4]) for q in DAWN]
    elif kind=='noon': [put(*q[:4],q[4],{0:203,1:218,2:160}[min(2,max(0,int((q[1]-1900)//1450)))] if q[2]<-2500 else 0) for q in NOON]
    else:
        import procession as Q;P=[p for n,p,y in D['k'] if n.startswith('Road_')];mk={n:(p,y) for n,p,y in D['k']}
        for k,a in(('kkeut',820),('kkeut',3650),('March_Man',520),('bau',8990),('gopdan',8880),('handol',8760),('March_Man',8640)): c,yw=Q.road(a,P);put(k,c[0],c[1],yw)
        for k,x,y in(('March_SoldierTorch',3300,-600),('March_Soldier',3470,-490),('March_SoldierTorch',3640,-600),('March_Soldier',3810,-490)): put(k,x,y,180);k=='March_SoldierTorch' and D['l'].append((A(x,y,205),(1,.50,.19),20.,1300,0,0,6))
        p,y=mk['Lost'];put('deoksit',p[0],p[1],y,0,-16)
        for i,k in enumerate(('bau','gopdan','handol','March_Man','March_Woman','kkeut')): p,y=mk['Rock_%d'%i];put(k,p[0],p[1],y,k!='kkeut')
        put('Walk_GuardTorch',9390,21,0);D['l'].append((A(9390,21,205),(1,.50,.19),20.,1300,0,0,6))
    for k,L in made.items():
        if '_' in k:
            for j,(n,V,N,U,f,m) in enumerate(C.build(k)[0]): t,cc,ro,b,me,s,e=C.info(n);D['s']['n_'+n]=dict(tex=t,tint=cc,rough=ro,snow=0,emit=e,bump=b,metal=me,skin=s);D['m'].append((f'{k}{j}','n_'+n,V,N,U,f,L))
        else:
            for j,(n,V,N,U,f) in enumerate(pickle.load(open(f'npc_{k}.pkl','rb'))): t,cc,ro,b,me,s=I.surf(n);D['s']['n_'+n]=dict(tex=t,tint=cc,rough=ro,snow=0,emit=0,bump=b,metal=me,skin=s);D['m'].append((f'{k}{j}','n_'+n,V,N,U,f,L))
