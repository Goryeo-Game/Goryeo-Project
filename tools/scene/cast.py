from human import *
A=np.array
def arms(up,lo,ha,curl=22):
    """왼팔·오른팔의 방향. 값은 (바깥, 위, 앞)"""
    P={}
    for s,sg in(('L',1),('R',-1)):
        u,l,h=[A([v[0]*sg,v[1],v[2]],float) for v in(up[s],lo[s],ha[s])]
        P['upperarm01.'+s]=u;P['lowerarm01.'+s]=l;P['wrist.'+s]=h
        for f in range(2,6):
            for j in range(1,4): P[f'finger{f}-{j}.{s}']=(lambda d,M,sg=sg,j=j:axisrot(np.cross(d,M[:3,:3]@A([0,-1,0.])),curl*(1.15 if j==2 else .8)))
    return P
def lean(P,spine=0,neck=0,head=0,turn=0):
    X=A([1.,0,0]);
    for n in('spine03','spine02','spine01'): P[n]=axisrot(X,spine/3)
    for n in('neck01','neck02'): P[n]=axisrot(X,neck/2)
    P['head']=axisrot(A([0,1.,0]),turn)@axisrot(X,head);return P
def cast():
    C={}
    T=macro('male',{'young':.52,'old':.48},muscle='maxmuscle',height=.25);T.update({'nose/nose-scale-horiz-decr':.25,'chin/chin-width-incr':.45,'chin/chin-prominent-incr':.3,'cheek/~-cheek-bones-incr':.55,'cheek/~-cheek-volume-decr':.45,'head/head-rectangular':.35,'eyes/~-eye-height2-decr':.1,'expression/units/asian/eye-left-opened-up':.18,'expression/units/asian/eye-right-opened-up':.18,'forehead/forehead-temple-decr':.2,'expression/units/asian/eyebrows-left-down':.35,'expression/units/asian/eyebrows-right-down':.35})
    C['JiChaemun']=dict(T=T,pose=lean(arms({'L':(.30,-1,.02),'R':(.36,-1,-.06)},{'L':(.06,-.62,.78),'R':(.16,-1,.16)},{'L':(-.35,-.55,.75),'R':(.06,-1,.2)},26),2,2,-2,4),skin='middleage_asian_male',tint=(.86,.78,.70))
    T=macro('female',{'old':1.},height=-.35,weight='averageweight');T.update({'cheek/~-cheek-volume-decr':.6,'eyes/~-eye-height2-decr':.15,'expression/units/asian/eye-left-opened-up':.2,'expression/units/asian/eye-right-opened-up':.2,'eyes/~-eye-bag-incr':.6,'mouth/mouth-angles-down':.0,'chin/chin-jaw-drop-incr':.2,'head/head-age-incr':.55,'expression/units/asian/eyebrows-left-inner-up':.55,'expression/units/asian/eyebrows-right-inner-up':.55})
    C['OpenGateGrandmother']=dict(T=T,pose=lean(arms({'L':(.40,-1,.18),'R':(.40,-1,.18)},{'L':(-.70,-.05,1),'R':(-.70,-.10,1)},{'L':(-1,-.25,.45),'R':(-1,-.35,.35)},24),8,14,-10,0),skin='old_asian_female',tint=(.88,.80,.73))
    T=macro('male',{'young':.66,'old':.34},muscle='averagemuscle',weight='averageweight',height=-.15);T.update({'head/head-oval':.4,'nose/nose-scale-horiz-incr':.25,'cheek/~-cheek-volume-decr':.25,'expression/units/asian/eye-left-opened-up':.3,'expression/units/asian/eye-right-opened-up':.3,'eyes/~-eye-bag-incr':.35,'expression/units/asian/eyebrows-left-inner-up':.35,'expression/units/asian/eyebrows-right-inner-up':.35})
    C['GranaryKeeper']=dict(T=T,pose=lean(arms({'L':(.36,-1,.18),'R':(.42,-1,.05)},{'L':(-.12,-.05,1),'R':(.02,-.72,.65)},{'L':(-.1,.1,1),'R':(-.05,-.75,.6)},18),5,4,-3,-6),skin='middleage_asian_male',tint=(.80,.70,.60))
    T=macro('male',{'child':1.},height=.0);T.update({'cheek/~-cheek-volume-incr':.2,'eyes/~-eye-height2-decr':.25,'expression/units/asian/eyebrows-left-inner-up':.3,'expression/units/asian/eyebrows-right-inner-up':.3})
    C['ChildLearningLetters']=dict(T=T,pose=lean(arms({'L':(.40,-1,.18),'R':(.40,-1,.18)},{'L':(-.70,-.05,1),'R':(-.70,-.10,1)},{'L':(-1,-.1,.5),'R':(-1,-.2,.4)},24),0,-2,-12,0),skin='young_asian_male',tint=(.93,.86,.80))
    return C
