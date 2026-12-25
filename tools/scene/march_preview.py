"""미리보기에서만 쓴다. 들판에 줄지어 걷는 사람들과, 밤에 앉은 사람들을 세워 본다. 자리는 Story/MarchLineup.cpp와 같다."""
import pickle,numpy as np
from geo import A,Rz,quat
import procession as Q
NEAR=[('makdong',45,-112),('bau',165,-112),('March_Handol',165,0),('gopdan',-130,-112),('soli',-122,-14),('March_Kkeutsoe',330,150)]
FAR=[('March_Man',290,-112),('March_Woman',292,4),('March_Youth',415,-110),('March_Old',420,2),('March_Woman',545,-112),('March_Man',548,3),('March_Old',672,-108),('March_Youth',668,2),('March_Man',-255,-110),('March_Old',-250,2),('March_Youth',-380,-112),('March_Woman',-376,0),('March_Soldier',470,-300),('March_Soldier2',-190,-310),('March_Rider',620,170),('March_Rider2',-640,190)]
NIGHT=[('makdongsit',0),('gopdansit',1),('solisit',2),('kkeutsit',4),('bausit',3)];GUARD=['March_Soldier','March_Soldier2','March_Soldier2','March_Soldier']
def add(D,head,night=False):
    import crowd as C,person_info as I;mk={n:(p,y) for n,p,y in D['k']};made={}
    def put(k,o,yaw): made.setdefault(k,[]).append([*o,*quat(Rz(yaw)),1,1,1])
    if night:
        for k,i in NIGHT: p,y=mk['Seat_%d'%i];put(k,p,y)
        for i,g in enumerate(GUARD): p,y=mk['Guard_%d'%i];put(g,p,y)
    else:
        P=[p for n,p,y in D['k'] if n.startswith('Road_')]
        for k,a,s in NEAR+FAR: c,yaw=Q.road(head+a,P);put(k,A(c[0],c[1],0)+Rz(yaw)@A(0,s,0),yaw)
    for k,L in made.items():
        if k.startswith('March'):
            for j,(n,V,N,U,f,m) in enumerate(C.build(k)[0]): t,cc,ro,b,me,s,e=C.info(n);D['s']['n_'+n]=dict(tex=t,tint=cc,rough=ro,snow=0,emit=e,bump=b,metal=me,skin=s);D['m'].append((f'{k}{j}','n_'+n,V,N,U,f,L))
        else:
            for j,(n,V,N,U,f) in enumerate(pickle.load(open(f'npc_{k}.pkl','rb'))): t,cc,ro,b,me,s=I.surf(n);D['s']['n_'+n]=dict(tex=t,tint=cc,rough=ro,snow=0,emit=0,bump=b,metal=me,skin=s);D['m'].append((f'{k}{j}','n_'+n,V,N,U,f,L))
