"""대사를 목소리로 만든다. 게임 코드에 적힌 문장을 그대로 읽는다."""
import re,sys,difflib,soundfile as sf
from scipy.signal import resample_poly,butter,sosfilt,fftconvolve
from tts import *
SR=32000
# 화자 번호, 빠르기, 높낮이(1보다 크면 높고 어리게), 떨림, 크기(dB)
CAST={'JiChaemun':(6,.93,.97,0,-20),'OpenGateGrandmother':(4,.88,.95,.011,-21),'GranaryKeeper':(9,1.0,1.04,0,-22.5),'ChildLearningLetters':(1,.95,1.13,0,-21),
      'NeighborWoman':(3,1.03,1.02,0,-19),'NeighborYouth':(8,1.02,1.07,0,-19),'NeighborElder':(7,.90,.91,.012,-19.5)}
CAST.update({k+'After':v for k,v in list(CAST.items()) if k in('GranaryKeeper','NeighborWoman','NeighborYouth','NeighborElder')})   # 불이 꺼진 뒤에 다시 만난 사람은 같은 목소리다
CAST['GranaryKeeperAfter']=(9,.93,1.02,0,-22)                    # 지친 창고지기는 조금 느리고 낮게 말한다
def lines(f):
    """목소리 파일 이름은 대사의 키와 같다: 인물_묶음_번호"""
    s=open(f,encoding='utf-8-sig').read();return re.findall(r'LOCTEXT\("((\w+?)_(\w+?)_(\d))",\s*"([^"]+)"\)',s)
def room(x):
    r=np.random.default_rng(3);n=int(SR*.35);t=np.arange(n)/SR;h=r.normal(size=n)*np.exp(-t/.075);h[:int(.012*SR)]=0;h/=np.sqrt((h**2).sum());y=fftconvolve(np.r_[x,np.zeros(n)],h)[:len(x)+n];return np.r_[x,np.zeros(n)]+.10*y
def treat(x,sr,p,trem,db):
    x=resample_poly(x,SR,sr);i=np.where(abs(x)>.01)[0];x=x[max(0,i[0]-int(.03*SR)):i[-1]+int(.12*SR)]
    n=int(len(x)/p);t=np.arange(n)*p
    if trem: r=np.random.default_rng(1);w=np.cumsum(5.2+.8*np.interp(np.arange(n),np.linspace(0,n,12),r.normal(size=12)))/SR*2*np.pi;t=t+trem/(5.2*2*np.pi)*SR*np.sin(w)
    x=np.interp(t,np.arange(len(x)),x)
    if trem: x=x*(1+.10*np.sin(w+.6))
    x=sosfilt(butter(2,75,'high',fs=SR,output='sos'),x);f=int(.02*SR);x[:f]*=np.linspace(0,1,f);x[-f:]*=np.linspace(1,0,f);x=room(x)
    a=abs(x)>.02;x=x*10**(db/20)/np.sqrt((x[a]**2).mean());return np.tanh(x*1.1)/1.1
for _k,_v in dict(Makdong=(7,.88,.94,.010,-20),Gopdan=(2,.95,1.0,0,-20.5),Soli=(0,.95,1.27,0,-21),Handol=(5,.94,.96,0,-20.5),Kkeutsoe=(6,.92,1.10,0,-22),Bau=(8,.92,.93,0,-20.5)).items():
    CAST.update({_k+d:_v for d in('','1','2','3','4')})          # 에피소드 1-2의 사람들. 이름 뒤의 번호는 며칠째인지를 나타낸다
for _k,_v in dict(Soldier=(5,1.02,1.03,0,-19.5),Woman=(3,.97,.96,0,-20.5),Youth=(8,.96,1.13,0,-21),Old=(7,.88,.89,.014,-20.5),Man=(9,.96,.98,0,-20.5),Deokgeum=(2,.86,.87,.013,-20.5)).items(): CAST[_k]=_v      # 여리참에서 만나는 사람들
SHOUT='^(Handol_Fog_2|Bau_Arrow_2|Handol_Horse_1|Soldier_Dawn_1|Soldier_Noon_1|Bau_Lost_1|Deokgeum_Call_1)$'      # 외치는 말
CAST['Narrator']=(7,.86,.965,0,-19.5)                             # 시작 장면의 해설
SPOKEN={'993년':'구백구십삼 년','1009년':'천구 년','1010년':'천십 년','40만':'사십만','3만 명':'삼만 명'}      # 화면에는 숫자로 적고 읽을 때는 풀어 읽는다
def spoken(text):
    for a,b in SPOKEN.items(): text=text.replace(a,b)
    return text
COUGH={'NeighborWoman':(31,235),'NeighborYouth':(12,150),'NeighborElder':(33,112),'GranaryKeeper':(26,138)}
def loud(x):
    """멀리 대고 외치는 목소리: 가슴소리를 줄이고 또렷한 높은 소리를 키운다."""
    lo=sosfilt(butter(1,260,'high',fs=SR,output='sos'),x);hi=sosfilt(butter(2,[1300,4200],'band',fs=SR,output='sos'),x);y=lo+.75*hi;return np.tanh(y*1.6)/1.6
def pieces(text):
    """말을 숨 쉬는 자리에서 나눈다. '콜록'은 기침 소리로 바꾼다."""
    for q in re.findall(r'[^.!?…]+[.!?…]*',text):
        q=q.strip()
        if q: yield q
def perform(t,r,key,who,text):
    """급한 말은 한 번에 읽지 않고, 마디마다 여러 번 읽어 가장 또렷하고 억양이 살아 있는 것을 고른다."""
    from effects import cough
    from scipy.signal import resample_poly
    sid,sp,p,tr,db=CAST[who];call='_Call_' in key or '_Run_' in key;cl=lambda s:re.sub(r'[^가-힣]','',s);out=[];worst=1.;heard=[]
    for q in pieces(text):
        if cl(q).replace('콜록','')=='':
            c=resample_poly(cough(*COUGH[who]),SR,44100);i=np.where(abs(c)>abs(c).max()*.04)[0];c=c[i[0]:i[-1]];out+=[c*10**((db-2)/20)/np.sqrt((c**2).mean()),np.zeros(int(.16*SR))];continue
        best=None
        for take in range(7):
            x,sr=say(t,q,sid,sp*(1.05 if call else .98)/p*(1+.03*(take%3-1)));h=r(x,sr);a=difflib.SequenceMatcher(None,cl(q),cl(h)).ratio();f=f0(x,sr);wide=0 if f is None else min(np.log2(f[2]/f[0]),.9);s=a*2+wide*(.5 if call else .25)
            if best is None or s>best[0]: best=(s,x,h,a)
        y=treat(best[1],sr,p*(1.05 if call else 1),tr,db)
        if call: y=loud(y);y=y*10**((db+1.5)/20)/np.sqrt((y[abs(y)>.02]**2).mean());y=np.tanh(y)
        y=y[:len(y)-int(.22*SR)] if len(y)>SR*.6 else y;f=int(.05*SR);y[-f:]*=np.linspace(1,0,f)
        out+=[y,np.zeros(int((.10 if q[-1] in '!?' else .20)*SR))];worst=min(worst,best[3]);heard.append(best[2])
    return np.concatenate(out),worst,' / '.join(heard)
if __name__=='__main__':
    t=load();r=asr();cl=lambda s:re.sub(r'[^가-힣]','',s)
    for key,who,_,_,text in lines(sys.argv[1]):
        text=spoken(text)
        if who not in CAST or (len(sys.argv)>2 and not re.search(sys.argv[2],key)): continue      # 두 번째 값을 주면 그 이름에 맞는 대사만 만든다
        if who in COUGH and not (who=='GranaryKeeper' and not re.search('Call|Run|Refuse|Safe',key)):
            y,q,h=perform(t,r,key,who,text);y=np.r_[np.zeros(int(.04*SR)),y,np.zeros(int(.12*SR))];sf.write(f'out/Voices/{key}.wav',y.astype('f4'),SR,subtype='PCM_16');print(key,round(q,2),round(len(y)/SR,1),'초 최대',round(abs(y).max(),2),'|',h,flush=True);continue
        sid,sp,p,tr,db=CAST[who];best=None
        for take in range(4):
            x,sr=say(t,text,sid,sp/p);h=r(x,sr);q=difflib.SequenceMatcher(None,cl(text),cl(h)).ratio()
            if best is None or q>best[0]: best=(q,x,h)
            if q>=.999: break
        y=treat(best[1],sr,p,tr,db)
        if re.search(SHOUT,key): y=loud(y);y=np.tanh(y*10**((db+1.5)/20)/np.sqrt((y[abs(y)>.02]**2).mean()))
        sf.write(f'out/Voices/{key}.wav',y.astype('f4'),SR,subtype='PCM_16');print(key,round(best[0],2),round(len(y)/SR,1),'초 F0',f0(y,SR),'최대',round(abs(y).max(),2),'' if best[0]>.999 else text+' → '+best[2],flush=True)
