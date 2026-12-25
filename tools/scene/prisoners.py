"""줄에 묶인 사람들. 1-1의 사람들과 같은 방법으로 얼굴, 머리, 옷을 만들되, 얼굴의 값과 옷 빛깔을 바꾸고 두 손을 앞으로 묶는다.
python3 prisoners.py makdong  →  npc_makdong.pkl(서서 걷는 모습), npc_makdongsit.pkl(통나무에 앉은 모습), tex/skin_makdong_*.png
다른 사람의 질감을 덮어쓰지 않도록 work/ 아래에 따로 베껴 놓은 도구로 만든다. 그 뒤 person.py makdong makdongsit 으로 장면 파일을 만든다."""
import os,sys,shutil,glob,re,subprocess
W=os.path.dirname(os.path.abspath(__file__));ID=sys.argv[1]
if len(sys.argv)<3:                                         # 도구를 베껴 놓고 그 안에서 다시 부른다
    D=f'{W}/work/{ID}';os.makedirs(D,exist_ok=True)
    for f in glob.glob(W+'/*.py'): s=open(f).read().replace('/home/claude/scene/',D+'/');open(D+'/'+os.path.basename(f),'w').write(s)
    if not os.path.exists(D+'/tex'): shutil.copytree(W+'/tex',D+'/tex')
    for x in('src','fonts'):
        if os.path.isdir(f'{W}/{x}') and not os.path.exists(f'{D}/{x}'): os.symlink(f'{W}/{x}',f'{D}/{x}')
    sys.exit(subprocess.call([sys.executable,'-W','ignore','prisoners.py',ID,'run'],cwd=D))
import pickle,time,numpy as np
import cast as CA
from cast import *
import faces,faces_names
A=lambda *v:np.array(v,float)
E='expression/units/asian/'
eyes=lambda v:{E+'eye-left-opened-up':v,E+'eye-right-opened-up':v}
brow=lambda v:{E+'eyebrows-left-inner-up':v,E+'eyebrows-right-inner-up':v}
bound=lambda dz=0:arms({'L':(.26,-1,.20),'R':(.26,-1,.20)},{'L':(-.50,-.50+dz,1),'R':(-.52,-.46+dz,1)},{'L':(-.66,-.30,.72),'R':(-.62,-.34,.76)},40)
# 이름: (본뜬 사람, 몸과 얼굴, 자세, 살갗, 빛깔, 나이, 머리 크기, 옷 빛깔 바꾸기)
def people():
    P={}
    T=macro('male',{'old':.88,'young':.12},muscle='averagemuscle',weight='averageweight',height=-.12);T.update({'head/head-rectangular':.3,'nose/nose-scale-horiz-incr':.55,'nose/nose-scale-vert-incr':.2,'cheek/~-cheek-volume-decr':.45,'chin/chin-width-incr':.3,'eyes/~-eye-bag-incr':.65,'head/head-age-incr':.3,'mouth/mouth-scale-horiz-incr':.25,**eyes(.28),**brow(.15)})
    P['makdong']=('NeighborElder',T,(15,10,-13,4),'old_asian_male',(.70,.76,.74),1.,1.03,{'robe_grey':'robe_clay','robe_white':'robe_worn'})
    T=macro('female',{'young':.62,'old':.38},height=-.18,weight='averageweight');T.update({'head/head-oval':.25,'cheek/~-cheek-bones-incr':.35,'cheek/~-cheek-volume-decr':.45,'nose/nose-scale-horiz-incr':.12,'eyes/~-eye-bag-incr':.5,'chin/chin-prominent-incr':.12,'mouth/mouth-scale-horiz-incr':.15,**eyes(.38),**brow(.35)})
    P['gopdan']=('NeighborWoman',T,(8,5,-4,-3),'middleage_asian_female',(.80,.71,.63),.35,1.03,{'robe_indigo':'robe_moss','robe_madder':'robe_soot','robe_white':'robe_worn'})
    T=macro('female',{'child':1.},height=-.05);T.update({'cheek/~-cheek-volume-incr':.12,'eyes/~-eye-height2-decr':.5,'nose/nose-scale-horiz-decr':.5,'mouth/mouth-scale-horiz-decr':.4,'nose/nose-scale-vert-decr':.25,'chin/chin-width-decr':.3,'eyes/~-eye-epicanthus-in':.3,**brow(.45)})
    P['soli']=('ChildLearningLetters',T,(3,2,-4,-2),'young_asian_female',(.88,.80,.73),0.,1.11,{'robe_green':'robe_rust','robe_white':'robe_worn'})
    T=macro('male',{'young':.96,'old':.04},muscle='maxmuscle',height=.18);T.update({'head/head-oval':.35,'cheek/~-cheek-volume-decr':.5,'nose/nose-scale-vert-incr':.2,'nose/nose-hump-incr':.25,'chin/chin-height-incr':.2,'eyes/~-eye-bag-incr':.3,**eyes(.35),**brow(.25)})
    P['handol']=('NeighborYouth',T,(9,4,-4,-3),'young_asian_male',(.78,.68,.58),.1,1.01,{'robe_ash':'robe_dusk','robe_white':'robe_worn'})
    T=macro('male',{'young':.45,'old':.55},muscle='averagemuscle',weight='averageweight',height=-.05);T.update({'head/head-rectangular':.15,'cheek/~-cheek-bones-incr':.5,'cheek/~-cheek-volume-decr':.6,'nose/nose-scale-horiz-decr':.15,'mouth/mouth-scale-horiz-decr':.15,'eyes/~-eye-bag-incr':.7,'chin/chin-width-decr':.25,**eyes(.25),E+'eyebrows-left-down':.25,E+'eyebrows-right-down':.25})
    P['kkeut']=('NeighborYouth',T,(11,8,-6,6),'middleage_asian_male',(.76,.67,.57),.45,1.02,{'robe_ash':'robe_soot','robe_white':'robe_worn'})
    T=macro('male',{'young':.80,'old':.20},muscle='maxmuscle',weight='averageweight',height=.10);T.update({'head/head-rectangular':.25,'chin/chin-width-incr':.4,'nose/nose-scale-horiz-incr':.3,'nose/nose-scale-vert-decr':.15,'cheek/~-cheek-volume-decr':.15,'mouth/mouth-scale-horiz-incr':.2,'eyes/~-eye-height2-decr':.15,'eyes/~-eye-bag-incr':.3,**eyes(.45),**brow(.4)})
    P['bau']=('NeighborYouth',T,(6,4,-3,2),'middleage_asian_male',(.84,.74,.64),.2,1.02,{'robe_ash':'robe_reed','robe_white':'robe_worn'})
    T=macro('female',{'old':.92,'young':.08},height=-.42,weight='averageweight');T.update({'head/head-round':.3,'cheek/~-cheek-bones-incr':.4,'cheek/~-cheek-volume-decr':.5,'chin/chin-width-incr':.2,'nose/nose-scale-horiz-incr':.4,'nose/nose-scale-vert-decr':.15,'eyes/~-eye-bag-incr':.6,'head/head-age-incr':.35,'mouth/mouth-scale-horiz-incr':.2,**eyes(.30),**brow(.4)})
    P['deok']=('OpenGateGrandmother',T,(14,9,-10,-4),'old_asian_female',(.76,.70,.64),1.,1.04,{'robe_ochre':'robe_clay','robe_white':'robe_worn','robe_skirt':'robe_dusk','robe_undyed':'robe_worn','robe_madder':'robe_soot','robe_indigo':'robe_dusk'})
    return P
base_name,T,sp,skn,tint,old,hs,RE=people()[ID];kind=faces_names.SHORT[base_name];seed=70+list(people()).index(ID);asym(T,seed,.45)
FREE=ID in('kkeut','deok')                                    # 길을 알려 준 사내는 묶이지 않았다. 덕금은 줄이 끊긴 뒤에 만난다
rest=arms({'L':(.34,-1,.04),'R':(.34,-1,.02)},{'L':(.14,-1,.30),'R':(.14,-1,.26)},{'L':(.0,-1,.28),'R':(.0,-1,.24)},20)
BODY=T;C={base_name:dict(T=T,pose=lean(dict(rest if FREE else bound()),*sp),skin=skn,tint=tint,head=hs)}
import hair;H0=hair.Head
hair.Head=lambda h,s: H0(h,s+seed) if s<20 else H0(h,s)      # 머리카락의 결도 사람마다 다르게
import skin,paint;from faces import *;from dress import *;from seated import Sit
A=lambda *v:np.array(v,float)
t0=time.time()
if not os.path.exists(f'{skn}.ok'):
    reset();h=Human(BODY,C[base_name]['pose'],hs);skin.make(skn,'skin_'+kind+'_',tint,old);O,H=groom(h,kind);paint.paint(h,H,kind,H.line,old)
h,P=dressed(base_name,C);Q=pickle.load(open(f'motion_{kind}.pkl','rb'));MO=list(Q['M']);J=h.J
REN=lambda n:(n.replace(f'skin_{kind}_',f'skin_{ID}_') if n.startswith('skin_') else RE.get(n,n));P=[(REN(n),)+tuple(r) for n,*r in P]
def extra(sit=None):
    """손목을 묶은 줄, 다친 어깨에 감은 천"""
    X=[]
    if not FREE:                                            # 두 손목을 따로 감고, 그 사이를 짧은 줄로 잇는다
        m=Mesh();ends=[]
        for s in 'LR':
            e,w,t=J['lowerarm01.'+s],J['wrist.'+s],h.Jt['wrist.'+s]
            if sit: e,w,t=[sit(q[None])[0] for q in(e,w,t)]
            d=(w-e)/np.linalg.norm(w-e);M=basis(d);c=w+d*1.6
            for k in range(4): a=np.linspace(0,2*np.pi,29);tube(m,np.array([c+d*((k-1.5)*1.25+.3*np.sin(q+k))+M@A(np.cos(q)*3.9,np.sin(q)*3.9,0) for q in a]),[.68]*29,7,9)
            ends.append(c)
        a,b=ends;t=np.linspace(0,1,22)[:,None]
        for k in(-1,1): tube(m,a+(b-a)*t+A(3.4,0,0)*np.sin(np.pi*t)+A(0,0,-1)*(4.2+k*.8)*np.sin(np.pi*t)**.7+A(0,0,k*.7),[.66]*22,7,9)
        c=(a+b)/2+A(3.4,0,-4.4);lathe(m,[(.01,-1.8),(1.7,-1),(1.9,0),(1.6,1.1),(.01,1.7)],12,9,c=c);t=np.linspace(0,1,14);tube(m,np.array([c+A(1.2*np.sin(q*3),.8*q,-q*17) for q in t]),[.66]*11+[.55,.45,.3],7,9);X.append(('rope',m))
    if ID=='handol':
        m=Mesh();a,e=J['upperarm01.R'],J['lowerarm01.R'];d=(e-a)/np.linalg.norm(e-a);M=basis(d)
        for k in range(5): q=np.linspace(0,2*np.pi,29);c=a+d*(1+k*3.3);ribbon(m,[c+M@A(np.cos(w),np.sin(w),0)*(8.6-.25*k)+d*.5*np.sin(w+k) for w in q],[M@A(np.cos(w),np.sin(w),0) for w in q],4.2,.4,.3,20)
        X.append(('bandage',m))
    return X
def save(suffix,P,M,pivot,X):
    P=list(P);M=list(M)
    for n,m in X:
        z=m.arrays()
        if n=='bandage' and suffix: z=(B(z[0]),B.normals(z[0],z[1]))+tuple(z[2:])
        P.append((n,)+z);M.append(np.zeros((len(z[0]),7),'f4'))
    pickle.dump(P,open(f'npc_{ID}{suffix}.pkl','wb'));pickle.dump(dict(M=M,pivot=pivot),open(f'motion_{ID}{suffix}.pkl','wb'));return P
S1=save('',P,MO,Q['pivot'],extra())
B=Sit(h);B.drop=0;B.drop=float(min(B(np.asarray(p[1]))[:,2].min() for p in P));S2=save('sit',[(n,B(V),B.normals(V,N),U,f) for n,V,N,U,f in P],MO,B(Q['pivot'][None])[0],extra(B));print(ID,'목',Q['pivot'].round(),'앉은 엉덩이 높이',(B(B.hip[None])[0]).round(),'초',round(time.time()-t0),flush=True)
for f in glob.glob(f'tex/skin_{kind}_*'): shutil.copy(f,f.replace(f'skin_{kind}_',f'skin_{ID}_'))
for tag,PP in(('',S1),('s',S2)):
    reset();M={}
    def mt(k):
        if k not in M: M[k]=bmat(k,TINT[k][0],0,TINT[k][1]) if k in TINT else bmat(k,k,0 if k=='eye' else .25)
        return M[k]
    show(PP,mt);z=(Q['pivot'] if not tag else B(Q['pivot'][None])[0]);H_=z[2]+22;studio([(ID+tag+'_b',(290,-110,H_*.62),(6,0,H_*.52),36)]+([(ID+'_c',(z[0]+98,-34,z[2]+13),(z[0]-2,0,z[2]+3),32)] if not tag else []),24,480,640)
R=W.split('/work/')[0]
for f in glob.glob(f'npc_{ID}*.pkl')+glob.glob(f'motion_{ID}*.pkl')+glob.glob(f'f_{ID}*.jpg'): shutil.copy(f,R)
for f in glob.glob(f'tex/skin_{ID}_*'): shutil.copy(f,R+'/tex/')
