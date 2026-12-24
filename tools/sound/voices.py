"""대사를 목소리로 만든다. 게임 코드에 적힌 문장을 그대로 읽는다."""
import re,sys,difflib,soundfile as sf
from scipy.signal import resample_poly,butter,sosfilt,fftconvolve
from tts import *
SR=32000
# 화자 번호, 빠르기, 높낮이(1보다 크면 높고 어리게), 떨림, 크기(dB)
CAST={'JiChaemun':(6,.93,.97,0,-20),'OpenGateGrandmother':(4,.88,.95,.011,-21),'GranaryKeeper':(9,1.0,1.04,0,-22.5),'ChildLearningLetters':(1,.95,1.13,0,-21)}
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
if __name__=='__main__':
    t=load();r=asr();cl=lambda s:re.sub(r'[^가-힣]','',s)
    for key,who,_,_,text in lines(sys.argv[1]):
        sid,sp,p,tr,db=CAST[who];best=None
        for take in range(4):
            x,sr=say(t,text,sid,sp/p);h=r(x,sr);q=difflib.SequenceMatcher(None,cl(text),cl(h)).ratio()
            if best is None or q>best[0]: best=(q,x,h)
            if q>=.999: break
        y=treat(best[1],sr,p,tr,db);sf.write(f'out/Voices/{key}.wav',y.astype('f4'),SR,subtype='PCM_16');print(key,round(best[0],2),round(len(y)/SR,1),'초 F0',f0(y,SR),'최대',round(abs(y).max(),2),'' if best[0]>.999 else text+' → '+best[2],flush=True)
