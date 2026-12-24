"""배경음악과 밤소리. 소리를 하나하나 계산해서 만든 것이라 남의 녹음이 들어 있지 않다."""
import numpy as np,soundfile as sf
from scipy.signal import lfilter,butter,sosfilt,fftconvolve
SR=44100;R=np.random.default_rng(1010)
hz=lambda m:440*2**((m-69)/12)
def bp(x,a,b,o=2): return sosfilt(butter(o,[a,b],'band',fs=SR,output='sos'),x)
def lp(x,a,o=2): return sosfilt(butter(o,a,fs=SR,output='sos'),x)
def warp(x,cents): return np.interp(np.cumsum(2**(cents/1200)),np.arange(len(x)),x,right=0)
def pluck(m,v,dur=5.,orn=None):
    """가야금: 뜯은 줄. 떠는 음과 꺾는 음은 줄을 누르는 것처럼 높낮이를 굽힌다."""
    f=hz(m);n=int(dur*SR);N=SR/f;I=int(N-.5);fr=N-.5-I;L=int(N)+2;e=lp(R.normal(size=L),1200+3000*v,1);e-=np.roll(e,int(L*.17));e*=np.hanning(L)**.3;x=np.zeros(int(n*1.15));x[:L]=e;g=.9995**(1 if f<200 else 1.6)*10**(-3*N/SR/(9.5*(130/f)**.45));a=np.zeros(I+3);a[0]=1;c0,c1=1-fr,fr;s=.5
    a[I]-=g*s*c0;a[I+1]-=g*(s*c1+(1-s)*c0);a[I+2]-=g*(1-s)*c1;y=lfilter([1],a,x)
    b=y+1.3*bp(y,180,330,1)+.7*bp(y,420,640,1);nail=np.zeros(len(b));q=int(.012*SR);nail[:q]=bp(R.normal(size=q),900,3200,1)*np.exp(-np.arange(q)/(.0025*SR));b=b/abs(b).max()+.10*nail/abs(nail).max()
    t=np.arange(len(b))/SR;c=np.zeros(len(b))
    if orn=='떨': c=np.clip((t-.28)/.5,0,1)*(38*np.sin(2*np.pi*(4.6*t+.12*np.sin(t*2.1))))*np.exp(-t/3.5)
    if orn=='꺾': c=100*(1/(1+np.exp((t-.42)/.05)))*1.+np.clip((t-.7)/.4,0,1)*8*np.sin(2*np.pi*4.5*t);c-=0
    if orn=='밀': c=-200*(1/(1+np.exp((t-.30)/.06)))
    y=warp(b,c)[:n];y[-2000:]*=np.linspace(1,0,2000);return y*v
def flute(ms,durs,v):
    """대금: 한 숨에 이어 부는 가락"""
    d=sum(durs)+.5;n=int(d*SR);t=np.arange(n)/SR;p=np.zeros(n);amp=np.zeros(n);a=0
    for k,(m,q) in enumerate(zip(ms,durs)):
        i,j=int(a*SR),int((a+q)*SR);p[i:]=m;u=np.linspace(0,1,j-i);amp[i:j]=.55+.45*np.sin(np.pi*u**.8);a+=q
    k=np.hanning(int(.11*SR));k/=k.sum();p=np.convolve(np.r_[np.full(len(k),ms[0]-.9),p,np.full(len(k),p[-1])],k,'same')[len(k):-len(k)];amp[int((a)*SR):]=0;k=np.hanning(int(.22*SR));k/=k.sum();amp=np.convolve(amp,k,'same')
    a=0;vib=np.zeros(n)
    for q in durs: i,j=int(a*SR),min(n,int((a+q)*SR));u=np.arange(j-i)/SR;vib[i:j]=np.clip((u-.7)/1.1,0,1);a+=q
    k=np.hanning(int(.15*SR));k/=k.sum();vib=np.convolve(vib,k,'same');vp=2*np.pi*np.cumsum(4.4+.5*np.sin(t*.9))/SR;p=p+vib*.42*np.sin(vp)+.03*np.interp(t,np.linspace(0,d,int(d*5)),R.normal(size=int(d*5)));am=amp*(1+.16*vib*np.sin(vp+.5));ph=2*np.pi*np.cumsum(hz(p))/SR
    y=sum(h*am**(1+.35*i)*np.sin((i+1)*ph+.3*i) for i,h in enumerate((1,.50,.26,.15,.09,.05,.03)));buzz=np.tanh(5*y*am)*am**3;y=y+.045*bp(buzz,2200,5200);br=R.normal(size=n);y=y+.10*bp(br,500,3000,1)*am*(1+.4*np.sin(ph))+.02*bp(br,3000,8000,1)*am;return y*v
def bow(m,dur,v):
    n=int(dur*SR);t=np.arange(n)/SR;p=m+.10*np.sin(2*np.pi*4.1*t)*np.clip((t-1.5)/2,0,1);ph=np.cumsum(hz(p))/SR;y=sum(np.sin(2*np.pi*k*ph)/k**1.15 for k in range(1,15));y=lp(y*(1+.08*lp(R.normal(size=n),18,1)*20),620,2);e=np.sin(np.pi*np.clip(t/dur,0,1))**1.3;return y*e*v
def buk(v,f=62):
    n=int(1.6*SR);t=np.arange(n)/SR;y=np.sin(2*np.pi*np.cumsum(f*(1+.55*np.exp(-t/.035)))/SR)*np.exp(-t/.30)+.4*np.sin(2*np.pi*f*1.59*t)*np.exp(-t/.14);h=lp(R.normal(size=n),700,1)*np.exp(-t/.018);return (y+.5*h/abs(h).max())*v
def ir(T,seed,pre=.02,hi=4200):
    r=np.random.default_rng(seed);n=int(T*1.3*SR);t=np.arange(n)/SR;h=r.normal(size=n)*np.exp(-6.9*t/T);h=lp(h,hi,1);h[:int(pre*SR)]=0;return h/np.sqrt((h**2).sum())
def put(buf,x,at,pan):
    N=buf.shape[0];i=(int(at*SR)+np.arange(len(x)))%N;a=(pan+1)*np.pi/4;np.add.at(buf[:,0],i,x*np.cos(a));np.add.at(buf[:,1],i,x*np.sin(a))
def wet(buf,T,hi):
    N=len(buf);o=np.zeros_like(buf)
    for c in(0,1):
        y=fftconvolve(buf[:,c],ir(T,11+c,hi=hi))
        for s in range(0,len(y),N): k=y[s:s+N];o[:len(k),c]+=k
    return o
def music():
    B=1.5;N=int(64*B*SR);g,d,w=[np.zeros((N,2)) for _ in range(3)];A2,D3,E3,A3,C4,D4,E4,A4=45,50,52,57,59,62,64,69   # C4 자리는 꺾어 B로 내려앉는다
    G=[(0,E3,.8,'떨'),(1.5,A3,.6,0),(2.5,C4,.7,'꺾'),(3.5,A3,.45,0),(4.5,E3,.7,'떨'),(6,A2,.75,0),
       (8,A3,.6,0),(8.75,D4,.55,0),(9.25,E4,.8,'떨'),(11,D4,.5,0),(11.5,C4,.7,'꺾'),(12.5,A3,.55,0),(13.5,E3,.65,'떨'),(14.5,A2,.6,0),
       (17,A2,.55,0),(19.5,E3,.5,'떨'),(22,A3,.5,0),(22.75,E3,.4,0),(25,A2,.55,0),(27,D3,.45,0),(28,E3,.55,'떨'),(30,A2,.6,0),
       (32,E4,.75,'떨'),(33.5,D4,.5,0),(34,C4,.7,'꺾'),(35,A3,.5,0),(35.5,E3,.45,0),(36,A3,.65,'밀'),(38,E3,.7,'떨'),(39.5,A2,.6,0),
       (41,A2,.5,0),(43,A3,.45,0),(44,E3,.5,'떨'),(46.5,A2,.5,0),(49,D3,.45,0),(50,E3,.5,'떨'),(52,A2,.55,0),
       (55,E3,.6,'떨'),(56.5,A3,.5,0),(57.5,C4,.6,'꺾'),(58.5,A3,.4,0),(59.5,E3,.5,'떨'),(61,A2,.65,0)]
    for b,m,v,o in G: put(g,pluck(m,v,6 if m<53 else 4.5,o or None),b*B+R.normal()*.018,-.28+.012*(m-52))
    put(d,flute([E4,D4,C4-.0,A3],[3.6,.8,1.6,4.6],.30),16*B,.30);put(d,flute([A3,D4,E4],[1.4,.9,5.4],.28),24.5*B,.30);put(d,flute([A4-0,E4,D4,C4,A3],[3.0,1.9,.7,1.5,4.8],.30),40.5*B,.30);put(d,flute([E4-12+12,D4,A3],[2.4,1.1,5.2],.25),50.5*B,.30)
    for b,m,L,v in((0,33,14,.16),(8,28,13,.13),(16,33,15,.15),(24.5,38,12,.12),(32,33,14,.16),(40,28,15,.14),(48.5,33,13,.15),(56,28,13,.13)): put(w,bow(m+12,L,v),b*B,.05)
    for b,v in((0,.34),(6.05,.20),(16,.28),(24,.18),(30,.24),(32,.32),(40,.24),(46.5,.18),(54,.30),(61,.22)): put(w,buk(v),b*B,0)
    g*=.80;d*=.30;w*=.8;y=g+.55*wet(g,2.6,4200)+d+.85*wet(d,3.4,3600)+w+.35*wet(w,2.4,1500);y=np.stack([y[:,0],y[:,1]],1);return y
def days():
    """사흘 장면의 음악. 아쟁이 낮게 깔리고, 가야금이 드문드문 뜯고, 하루가 바뀔 즈음마다 대금이 높아진다."""
    T=60;N=T*SR;g,d,w=[np.zeros((N,2)) for _ in range(3)];E2,A2,D3,E3,G3,A3,C4,D4,E4,G4,A4=40,45,50,52,55,57,59,62,64,67,69    # C4 자리는 꺾어 내려앉는다
    G=[(.6,A2,.62,0),(2.1,E3,.70,'떨'),(4.3,A3,.60,0),(5.5,C4,.72,'꺾'),(7.2,A3,.50,0),(8.5,E3,.62,'떨'),
       (10.4,A2,.60,0),(12.6,D3,.50,0),(13.4,E3,.62,'떨'),(15.6,A3,.55,0),(16.5,D4,.58,0),(17.3,E4,.72,'떨'),
       (19.6,A2,.70,0),(19.95,E3,.60,0),(20.3,A3,.66,0),(22.2,E4,.70,'떨'),(23.9,D4,.55,0),(24.6,C4,.72,'꺾'),(26.2,A3,.55,0),(27.6,E3,.62,'떨'),
       (30.0,A2,.60,0),(32.4,E3,.55,'떨'),(34.8,A3,.50,0),(36.0,C4,.60,'꺾'),(37.8,A3,.45,0),(39.4,E3,.55,'떨'),
       (42.0,A2,.55,0),(44.6,D3,.45,0),(45.6,E3,.55,'떨'),(48.4,A3,.48,0),(49.6,C4,.58,'꺾'),(51.6,A3,.42,0),(53.4,E3,.50,'떨'),(56.4,A2,.50,0)]
    for at,m,v,o in G: put(g,pluck(m,v,6 if m<53 else 5,o or None),at+R.normal()*.015,-.25+.012*(m-52))
    put(d,flute([E4,D4,C4,A3],[3.4,.8,1.5,3.6],.28),9.8,.28);put(d,flute([A4,G4,E4,D4,C4,A3],[3.3,.8,1.9,.9,1.4,4.6],.33),19.9,.28);put(d,flute([A3,D4,E4],[1.5,1.0,5.2],.24),34.2,.28);put(d,flute([E4,D4,C4,A3],[2.8,.9,1.6,5.0],.24),46.0,.28)
    for at,m,L,v in((0,A2,11.5,.17),(9.4,A2-5,11,.15),(18.8,A2,12.5,.20),(19.2,E3,11,.11),(30,A2-5,12,.15),(40.6,A2,12,.16),(51,A2-5,10.5,.14)): put(w,bow(m,L,v),at,.05)
    for at,v in((.5,.22),(9.6,.22),(18.4,.16),(19.6,.34),(29.6,.20),(41.8,.20),(52.0,.16)): put(w,buk(v),at,0)
    g*=.80;d*=.30;w*=.85;return g+.60*wet(g,3.0,4000)+d+.95*wet(d,3.8,3400)+w+.40*wet(w,2.8,1400)
def loop(x,F):
    n=len(x)-F;u=np.sin(np.linspace(0,np.pi/2,F));y=x[:n].copy();s=(slice(None),)+(None,)*(x.ndim-1);y[:F]=x[:F]*u[s]+x[n:]*u[::-1][s];return y
def night():
    T=56;F=4*SR;n=T*SR+F;t=np.arange(n)/SR;o=np.zeros((n,2));gust=np.interp(t,np.linspace(0,t[-1],22),np.clip(R.normal(.45,.30,22),.08,1.));k=np.hanning(3*SR);gust=np.convolve(gust,k/k.sum(),'same')
    for c in(0,1):
        z=np.cumsum(R.normal(size=n));z=z-lp(z,20,1);base=lp(R.normal(size=n),260,2);mid=bp(R.normal(size=n),260,900,1);wh=np.zeros(n)
        for f0_,a in((420,.9),(640,.6),(910,.35)):       # 처마를 스치는 바람
            q=R.normal(size=n);f=f0_*(1+.18*np.interp(t,np.linspace(0,t[-1],30),R.normal(size=30)));ph=2*np.pi*np.cumsum(f)/SR;e=lp(q,28,2);e/=e.std();e2=lp(R.normal(size=n),28,2);e2/=e2.std();wh+=a*(e*np.cos(ph)+e2*np.sin(ph))
        o[:,c]=base/base.std()*.030*(.45+gust)+mid/mid.std()*.018*gust**1.4+wh/wh.std()*.0075*gust**2.2
        sn=sosfilt(butter(2,5200,'high',fs=SR,output='sos'),R.normal(size=n));o[:,c]+=sn/sn.std()*.0011*(.6+gust)   # 눈 내리는 기척
    y=loop(o,F);N=len(y);b=np.zeros((N,2))                                     # 먼 절의 종
    m=int(15*SR);q=np.arange(m)/SR;f=88.;x=sum(a*np.exp(-q/d)*(np.sin(2*np.pi*f*r*q)+.8*np.sin(2*np.pi*(f*r+bt)*q)) for r,a,d,bt in((1,1,6.5,.42),(2.03,.55,4.2,.7),(2.95,.30,2.2,1.1),(4.2,.16,1.1,1.3),(5.6,.09,.6,2)))*np.clip(q/.012,0,1);x[-SR:]*=np.linspace(1,0,SR);put(b,lp(x,520,1)*.020,19,-.5);return y+b+.9*wet(b,5,700)
def fire():
    T=11;F=SR;n=T*SR+F;t=np.arange(n)/SR;fl=lp(R.normal(size=n),9,1);fl=1+.5*fl/fl.std();x=lp(R.normal(size=n),380,1);x=x/x.std()*.035*np.clip(fl,.2,2.4);h=bp(R.normal(size=n),700,2600,1);x+=h/h.std()*.006*np.clip(fl,.1,3)**2
    for _ in range(int(T*9)):
        i=R.integers(0,n-3000);L=int(R.uniform(.0015,.011)*SR);q=np.arange(2400);f=R.uniform(900,5200);e=np.exp(-q/L);x[i:i+2400]+=bp(R.normal(size=2400),f*.6,min(f*1.5,15000),1)*e*R.gamma(1.1,.10)
    return np.tanh(loop(x,F)*1.4)/1.4
def out(n,x,peak,sr=SR,rms=None):
    x=x/abs(x).max()*peak if rms is None else np.tanh(x*10**(rms/20)/np.sqrt((x**2).mean()));sf.write(f'out/Places/{n}.wav',x.astype('f4'),SR,subtype='PCM_16');m=x if x.ndim==1 else x.mean(1);print(n,round(len(x)/SR,1),'초 최대',round(abs(x).max(),2),'평균dB',round(20*np.log10(np.sqrt((x**2).mean())),1),'이음매',abs(x[0]-x[-1]).max().round(4),flush=True)
if __name__=='__main__':
    import sys
    if 'days' in sys.argv: out('PassingDays_Music',days(),.70)     # 사흘 장면의 음악만 만든다
    else: out('GaegyeongNight_Music',music(),.70);out('Night_Wind',night(),0,rms=-27);out('Torch_Fire',fire(),0,rms=-24)
