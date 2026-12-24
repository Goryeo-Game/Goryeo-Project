from human import *
A=np.array
def arms(up,lo,ha,curl=22):
    """왼팔·오른팔의 방향. 값은 (바깥, 위, 앞)"""
    P={}
    for s,sg in(('L',1),('R',-1)):
        u,l,h=[A([v[0]*sg,v[1],v[2]],float) for v in(up[s],lo[s],ha[s])]
        P['upperarm01.'+s]=u;P['lowerarm01.'+s]=l;P['wrist.'+s]=h
        for f in range(2,6):
            for j in range(1,4): P[f'finger{f}-{j}.{s}']=(lambda d,M,sg=sg,j=j:axisrot(np.cross(d,M[:3,:3]@A([0,-1,0.])),(curl+(f-2)*5.)*(1.0 if j==2 else .62 if j==1 else .7)))
    return P
def lean(P,spine=0,neck=0,head=0,turn=0):
    X=A([1.,0,0]);
    for n in('spine03','spine02','spine01'): P[n]=axisrot(X,spine/3)
    for n in('neck01','neck02'): P[n]=axisrot(X,neck/2)
    P['head']=axisrot(A([0,1.,0]),turn)@axisrot(X,head);return P
def asym(T,seed,k=.35):
    """사람의 얼굴은 좌우가 조금씩 다르다."""
    q=np.random.default_rng(seed)
    for n in('brown-1','brown-2','cheek-1','cheek-2','ear-1','ear-3','eye-1','eye-3','eye-5','jaw-1','jaw-2','mouth-1','mouth-2','nose-1','nose-3','temple-1'): T[f'asym/asym-{n}-'+q.choice(['l','r'])]=k*q.random()
    return T
def cast():
    C={}
    T=macro('male',{'young':.52,'old':.48},muscle='maxmuscle',height=.25);T.update({'nose/nose-scale-horiz-decr':.25,'chin/chin-width-incr':.45,'chin/chin-prominent-incr':.3,'cheek/~-cheek-bones-incr':.55,'cheek/~-cheek-volume-decr':.45,'head/head-rectangular':.35,'eyes/~-eye-height2-decr':.1,'expression/units/asian/eye-left-opened-up':.42,'expression/units/asian/eye-right-opened-up':.42,'forehead/forehead-temple-decr':.2,'expression/units/asian/eyebrows-left-down':.35,'expression/units/asian/eyebrows-right-down':.35})
    C['JiChaemun']=dict(T=T,pose=lean(arms({'L':(.30,-1,.02),'R':(.36,-1,-.06)},{'L':(.06,-.62,.78),'R':(.16,-1,.16)},{'L':(-.35,-.55,.75),'R':(.06,-1,.2)},26),2,2,-2,4),skin='middleage_asian_male',tint=(.86,.78,.70))
    T=macro('female',{'old':1.},height=-.35,weight='averageweight');T.update({'cheek/~-cheek-volume-decr':.35,'eyes/~-eye-height2-decr':.1,'chin/chin-width-decr':.55,'chin/chin-prominent-decr':.45,'head/head-oval':.55,'nose/nose-scale-horiz-decr':.35,'nose/nose-scale-vert-decr':.3,'nose/nose-hump-decr':.5,'forehead/forehead-trans-backward':.3,'mouth/mouth-scale-horiz-decr':.25,'neck/neck-scale-horiz-decr':.4,'expression/units/asian/eye-left-opened-up':.2,'expression/units/asian/eye-right-opened-up':.2,'eyes/~-eye-bag-incr':.6,'mouth/mouth-angles-down':.0,'chin/chin-jaw-drop-incr':.2,'head/head-age-incr':.55,'expression/units/asian/eyebrows-left-inner-up':.55,'expression/units/asian/eyebrows-right-inner-up':.55})
    C['OpenGateGrandmother']=dict(T=T,pose=lean(arms({'L':(.32,-1,.08),'R':(.32,-1,.12)},{'L':(-.62,-.22,1),'R':(-.62,-.30,1)},{'L':(-1,-.35,.55),'R':(-1,-.50,.40)},24),8,14,-10,0),skin='old_asian_female',tint=(.88,.80,.73))
    T=macro('male',{'young':.66,'old':.34},muscle='averagemuscle',weight='averageweight',height=-.15);T.update({'head/head-oval':.4,'nose/nose-scale-horiz-incr':.25,'cheek/~-cheek-volume-decr':.25,'expression/units/asian/eye-left-opened-up':.5,'expression/units/asian/eye-right-opened-up':.5,'eyes/~-eye-bag-incr':.35,'expression/units/asian/eyebrows-left-inner-up':.2,'expression/units/asian/eyebrows-right-inner-up':.2})
    C['GranaryKeeper']=dict(T=T,pose=lean(arms({'L':(.32,-1,.06),'R':(.34,-1,-.02)},{'L':(-.35,-.10,1),'R':(.05,-1,.24)},{'L':(-.45,.05,1),'R':(.0,-1,.22)},18),5,4,-3,-6),skin='middleage_asian_male',tint=(.80,.70,.60))
    T=macro('male',{'child':1.},height=.0);T.update({'cheek/~-cheek-volume-incr':.25,'eyes/~-eye-height2-decr':.62,'nose/nose-scale-horiz-decr':.45,'mouth/mouth-scale-horiz-decr':.35,'nose/nose-scale-vert-decr':.2,'mouth/mouth-lowerlip-volume-decr':.3,'eyes/~-eye-epicanthus-in':.3,'expression/units/asian/mouth-compression':.12,'chin/chin-height-incr':.15})
    C['ChildLearningLetters']=dict(T=T,pose=lean(arms({'L':(.40,-1,.02),'R':(.36,-1,.12)},{'L':(.20,-1,.30),'R':(-.45,-.35,1)},{'L':(.0,-1,.2),'R':(-.75,-.2,.8)},24),0,-1,-6,0),skin='young_asian_male',tint=(.93,.86,.80))
    rest=arms({'L':(.34,-1,.04),'R':(.34,-1,.02)},{'L':(.14,-1,.30),'R':(.14,-1,.26)},{'L':(.0,-1,.28),'R':(.0,-1,.24)},20)
    T=macro('female',{'young':.82,'old':.18},height=-.1,weight='averageweight');T.update({'eyes/~-eye-height2-decr':.2,'nose/nose-scale-horiz-decr':.3,'chin/chin-width-decr':.35,'cheek/~-cheek-volume-decr':.2,'eyes/~-eye-bag-incr':.25,'expression/units/asian/eyebrows-left-inner-up':.7,'expression/units/asian/eyebrows-right-inner-up':.7,'expression/units/asian/eye-left-opened-up':.4,'expression/units/asian/eye-right-opened-up':.4})
    C['NeighborWoman']=dict(T=T,pose=lean(dict(rest),6,4,-2,0),skin='young_asian_female',tint=(.88,.80,.73))
    T=macro('male',{'young':.92,'old':.08},muscle='averagemuscle',height=.05);T.update({'head/head-rectangular':.3,'chin/chin-width-incr':.25,'cheek/~-cheek-bones-incr':.35,'cheek/~-cheek-volume-decr':.35,'nose/nose-scale-horiz-incr':.15,'expression/units/asian/eye-left-opened-up':.45,'expression/units/asian/eye-right-opened-up':.45,'expression/units/asian/eyebrows-left-inner-up':.45,'expression/units/asian/eyebrows-right-inner-up':.45})
    C['NeighborYouth']=dict(T=T,pose=lean(dict(rest),7,3,-3,3),skin='young_asian_male',tint=(.82,.72,.62))
    T=macro('male',{'old':1.},muscle='averagemuscle',height=-.25);T.update({'cheek/~-cheek-volume-decr':.7,'cheek/~-cheek-bones-incr':.4,'head/head-oval':.4,'head/head-age-incr':.4,'eyes/~-eye-bag-incr':.5,'expression/units/asian/eye-left-opened-up':.35,'expression/units/asian/eye-right-opened-up':.35,'expression/units/asian/eyebrows-left-inner-up':.4,'expression/units/asian/eyebrows-right-inner-up':.4})
    C['NeighborElder']=dict(T=T,pose=lean(dict(rest),12,12,-12,-3),skin='old_asian_male',tint=(.74,.88,.92))
    for i,(n,hs) in enumerate((('JiChaemun',1.02),('OpenGateGrandmother',1.05),('GranaryKeeper',1.02),('ChildLearningLetters',1.12),('NeighborWoman',1.04),('NeighborYouth',1.02),('NeighborElder',1.03))): asym(C[n]['T'],40+i);C[n]['head']=hs
    return C
