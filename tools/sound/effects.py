"""한 번 나는 소리: 기침, 들보 미는 소리, 물, 종이. 모두 계산해서 만든다."""
from music import *
def env(n,a,d): t=np.arange(n)/SR;return np.clip(t/a,0,1)*np.exp(-t/d)
def cough(seed,f0):
    r=np.random.default_rng(seed);y=np.zeros(int(1.5*SR));at=.03
    for k in range(r.integers(2,4)):
        n=int(.34*SR);t=np.arange(n)/SR;v=1-.18*k;burst=r.normal(size=n)*env(n,.004,.045)*1.1;ph=np.cumsum(f0*(1+.25*np.exp(-t/.05)-.25*t/.3)*(1+.03*lp(r.normal(size=n),60,1)*30))/SR;gl=lp(np.sign(np.sin(2*np.pi*ph))*.5+np.sin(2*np.pi*ph),2200,1)*env(n,.02,.085)*.55;x=burst+gl+r.normal(size=n)*env(n,.03,.11)*.30
        z=sum(g*bp(x,c*.82,c*1.2,1) for c,g in((620,1.),(1180,.75),(2500,.45),(3600,.22)));i=int(at*SR);m=min(n,len(y)-i);y[i:i+m]+=z[:m]*v;at+=r.uniform(.30,.40)
    return y
def beam(seed,big):
    r=np.random.default_rng(seed);n=int(1.7*SR);t=np.arange(n)/SR;x=lp(r.normal(size=n),900,1);rub=x/x.std()*np.clip(np.sin(np.pi*np.clip(t/1.0,0,1)),0,1)**.7*(.6+.4*np.abs(lp(r.normal(size=n),14,1))*30)*.10
    y=rub
    for q in range(5): i=int(r.uniform(.05,.95)*SR);m=int(.12*SR);f=r.uniform(180,520);y[i:i+m]+=bp(r.normal(size=m),f*.8,f*1.7,1)*np.exp(-np.arange(m)/(.018*SR))*r.uniform(.4,.9)
    i=int(.86*SR);m=n-i;u=np.arange(m)/SR;y[i:]+=(np.sin(2*np.pi*np.cumsum(58+40*np.exp(-u/.03))/SR)*np.exp(-u/.13)*.8+lp(r.normal(size=m),700,1)*np.exp(-u/.06)*3.)*(.6+.4*big);return y
def bubbles(n,r,dens,f0,f1,dur):
    y=np.zeros(n)
    for _ in range(int(dens*n/SR)): i=r.integers(0,n-4000);L=int(r.uniform(.01,.05)*SR);u=np.arange(L)/SR;f=r.uniform(f0,f1);y[i:i+L]+=np.sin(2*np.pi*np.cumsum(f*(1+u*9))/SR)*np.exp(-u/(L/SR/4))*r.uniform(.1,1)
    return y
def fill(): r=np.random.default_rng(5);n=int(1.5*SR);t=np.arange(n)/SR;e=np.clip(t/.08,0,1)*np.clip((1.35-t)/.4,0,1);h=bp(r.normal(size=n),400,2600,1);return bubbles(n,r,150,350,1500,1)*e*.35+h/h.std()*.05*e*(1+.5*np.sin(t*23))
def pour():
    r=np.random.default_rng(6);n=int(2.8*SR);t=np.arange(n)/SR;s=bp(r.normal(size=n),500,6500,1);s/=s.std();hiss=sosfilt(butter(2,2600,'high',fs=SR,output='sos'),r.normal(size=n));hiss/=hiss.std();return s*env(n,.02,.22)*.35+bubbles(n,r,60,300,1200,1)*np.exp(-t/.5)*.25+hiss*np.clip((t-.10)/.12,0,1)*np.exp(-t/.75)*.16*(1+.4*lp(r.normal(size=n),20,1)*20)
def paper(): r=np.random.default_rng(7);n=int(.9*SR);y=np.zeros(n);[y.__setitem__(slice(i,i+900),y[i:i+900]+bp(r.normal(size=900),1800,8000,1)*np.exp(-np.arange(900)/r.uniform(60,300))*r.uniform(.2,1)) for i in r.integers(0,n-1000,60)];return y*np.hanning(n)**.5
def palm():
    """먹 묻은 손바닥으로 나무 문을 꾹 누르는 소리"""
    r=np.random.default_rng(31);n=int(.9*SR);u=np.arange(n)/SR;k=np.sin(2*np.pi*np.cumsum(92+70*np.exp(-u/.018))/SR)*np.exp(-u/.055)+lp(r.normal(size=n),900,1)*env(n,.002,.022)*5+.35*np.sin(2*np.pi*214*u)*np.exp(-u/.035);c=np.zeros(n);i=int(.42*SR);m=n-i;c[i:]=bp(r.normal(size=m),700,2600,1)*env(m,.05,.07)*.5;return k+c
def brush(seed):
    """마른 나무 위를 스치는 붓"""
    r=np.random.default_rng(seed);n=int(.42*SR);y=np.zeros(n)
    for a,l in((.0,.20),(.20,.18)): i=int(a*SR);m=int(l*SR*r.uniform(.8,1.1));m=min(m,n-i);y[i:i+m]+=bp(r.normal(size=m),r.uniform(900,1300),r.uniform(3600,5200),1)*np.hanning(m)**.8*(.6+.5*np.abs(lp(r.normal(size=m),70,1))*8)*r.uniform(.6,1)
    return y
def charcoal():
    """숯 조각으로 나무에 또박또박 긋는 소리"""
    r=np.random.default_rng(41);n=int(2.9*SR);y=np.zeros(n);at=.15
    for k in range(9): m=int(r.uniform(.13,.26)*SR);i=int(at*SR);m=min(m,n-i);g=bp(r.normal(size=m),1500,5200,1)*np.hanning(m)**.5*(np.abs(lp(r.normal(size=m),120,1))*9+.25);t=np.zeros(m);q=min(m,int(.03*SR));t[:q]=bp(r.normal(size=q),300,900,1)*np.exp(-np.arange(q)/(.006*SR))*1.6;y[i:i+m]+=(g+t)*r.uniform(.6,1);at+=m/SR+r.uniform(.05,.16)*(2. if k==4 else 1.)
    return y
def fall():
    """불붙은 들보가 마루로 떨어지는 소리"""
    r=np.random.default_rng(51);n=int(2.6*SR);u=np.arange(n)/SR;y=bp(r.normal(size=n),180,900,1)*np.clip(u/.30,0,1)**3*(u<.34)*.5
    for a,g,f in((.33,1.,46),(.42,.7,61),(.58,.45,74),(.83,.25,88)): i=int(a*SR);m=n-i;v=np.arange(m)/SR;y[i:]+=g*(np.sin(2*np.pi*np.cumsum(f+55*np.exp(-v/.03))/SR)*np.exp(-v/.19)+lp(r.normal(size=m),1300,1)*np.exp(-v/.05)*3.4+bp(r.normal(size=m),900,4200,1)*np.exp(-v/.035)*.7)
    for _ in range(46): i=int(r.uniform(.45,2.3)*SR);m=int(.03*SR);y[i:i+m]+=bp(r.normal(size=m),1200,6500,1)*np.exp(-np.arange(m)/(.004*SR))*r.uniform(.05,.4)*np.exp(-(i/SR-.45)/.9)
    return y
def gust():
    """불길 쪽에서 밀려와 문짝을 흔들고 지나가는 바람"""
    r=np.random.default_rng(71);n=int(6.2*SR);t=np.arange(n)/SR;w=r.normal(size=n);sw=lp(r.normal(size=n),1.6,1);sw/=abs(sw).max();e=np.clip(t/.9,0,1)**1.6*(.42+.58*np.exp(-np.clip(t-1.1,0,9)/1.3))*np.clip((6.1-t)/2.0,0,1)
    y=bp(w,70,260,1)*1.5*(1+.5*sw)+bp(w,260,900,1)*np.clip(e*1.2+.35*sw,0,2)*.75+bp(w,900,2600,1)*np.clip(e-.35+.2*sw,0,1)*.35;y*=e
    for at in(1.05,1.32,1.78,2.7): i=int(at*SR);m=int(.12*SR);u=np.arange(m)/SR;y[i:i+m]+=(np.sin(2*np.pi*118*u)*np.exp(-u/.03)*.5+lp(r.normal(size=m),700,1)*np.exp(-u/.012)*.9)*r.uniform(.25,.5)*abs(y).max()
    return y
def snow(seed):
    """언 눈 위를 막대로 긋는 소리. 얼음 알갱이가 부스러진다"""
    r=np.random.default_rng(seed);n=int(.62*SR);u=np.arange(n)/SR;L=r.uniform(.30,.44);e=np.clip(u/.04,0,1)*np.clip((L-u)/.10,0,1);y=bp(r.normal(size=n),700,3400,1)*e*(.5+.7*np.abs(lp(r.normal(size=n),45,1))*9)*.6+lp(r.normal(size=n),480,1)*e*1.3
    for _ in range(46): i=int(r.uniform(.01,L)*SR);m=int(r.uniform(.004,.014)*SR);y[i:i+m]+=bp(r.normal(size=m),1600,7200,1)*np.exp(-np.arange(m)/(m*.28))*r.uniform(.2,1.3)
    return y
def procession():
    """언 길을 밟고 지나가는 행렬: 발소리, 말발굽, 갑옷과 가마의 삐걱임. 다가왔다가 멀어진다"""
    r=np.random.default_rng(91);T=46;n=T*SR;y=np.zeros(n);t=np.arange(n)/SR;e=np.clip((t-1)/11,0,1)**1.3*np.clip((T-t)/13,0,1)**1.2
    def at(s,x,v): i=int(s*SR);m=min(len(x),n-i);y[i:i+m]+=x[:m]*v if m>0 else 0
    def step(f,L): m=int(.16*SR);u=np.arange(m)/SR;return lp(r.normal(size=m),f,1)*np.exp(-u/.018)*2.2+bp(r.normal(size=m),1100,4200,1)*np.exp(-u/L)*.55*np.clip(u/.006,0,1)
    def hoof(): m=int(.12*SR);u=np.arange(m)/SR;f=r.uniform(330,430);return (np.sin(2*np.pi*f*u)*np.exp(-u/.013)+.6*np.sin(2*np.pi*f*2.3*u)*np.exp(-u/.007))*1.4+lp(r.normal(size=m),900,1)*np.exp(-u/.012)*1.6
    for _ in range(24):
        s=r.uniform(0,.58);g=r.uniform(.12,.5);f=r.uniform(260,520);L=r.uniform(.02,.045);d=.571*r.uniform(.96,1.04)
        while s<T-.3: at(s+r.normal()*.012,step(f,L),g*r.uniform(.7,1.1));s+=d
    for h,(a,b) in enumerate(((3,24),(7,30),(9,34))):
        s=a+r.random()
        while s<b: [at(s+k*.285+r.normal()*.008,hoof(),.42*r.uniform(.7,1.1)*np.sin(np.pi*(s-a)/(b-a))**.7) for k in range(4)];s+=1.14
    for _ in range(80):                                 # 쇠붙이
        m=int(.35*SR);u=np.arange(m)/SR;f=r.uniform(2100,4600);at(r.uniform(2,T-4),sum(np.sin(2*np.pi*f*k*u)*np.exp(-u/(.06/k)) for k in(1,1.47,2.09)),r.uniform(.02,.07))
    for _ in range(26):                                 # 가마채
        m=int(r.uniform(.25,.5)*SR);u=np.arange(m)/m;f=r.uniform(240,420)*(1+.25*u);x=np.sign(np.sin(2*np.pi*np.cumsum(f)/SR))*np.hanning(m);at(r.uniform(12,36),bp(x,500,1700,1),r.uniform(.05,.16))
    w=lp(y,3800,1);return w*e
def march():
    """줄지어 눈길을 걷는 발소리. 앞뒤로 1초씩 잦아들어 7초마다 이어 틀 수 있다"""
    r=np.random.default_rng(97);T=8;n=T*SR;y=np.zeros(n);t=np.arange(n)/SR
    def at(s,x,v): i=int(s*SR);m=min(len(x),n-i);y[i:i+m]+=x[:m]*v if m>0 else 0
    def step(L): m=int(.30*SR);u=np.arange(m)/SR;c=np.zeros(m);[c.__setitem__(slice(i,i+260),c[i:i+260]+bp(r.normal(size=260),1500,5200,1)*np.exp(-np.arange(260)/60)*r.uniform(.2,.9)) for i in r.integers(0,int(.17*SR),16)];return lp(r.normal(size=m),420,1)*np.exp(-u/.03)*1.6+bp(r.normal(size=m),900,3400,1)*np.clip(u/.02,0,1)*np.exp(-u/L)*.5+c*.5
    for k in range(13):
        s=r.uniform(0,.7);g=(.62 if k==0 else r.uniform(.10,.36));d=.71*r.uniform(.96,1.05);L=r.uniform(.035,.07)
        while s<T-.35: at(s+r.normal()*.02,step(L),g*r.uniform(.65,1.1));s+=d
    s=.4
    while s<T-.6:                                       # 옆에서 천천히 걷는 말
        for q in range(4): m=int(.14*SR);u=np.arange(m)/SR;at(s+q*.31+r.normal()*.012,lp(r.normal(size=m),700,1)*np.exp(-u/.02)*2.,.20*r.uniform(.7,1.1))
        s+=1.24
    for _ in range(3):                                  # 당겨지는 삼줄
        m=int(r.uniform(.3,.6)*SR);u=np.arange(m)/m;x=np.sign(np.sin(2*np.pi*np.cumsum(r.uniform(150,260)*(1+.4*u))/SR))*(r.random(m)<.5);at(r.uniform(1,6.4),bp(x*np.hanning(m),600,2100,1),.10)
    return lp(y,5200,1)*np.sqrt(np.clip(t,0,1))*np.sqrt(np.clip(T-t,0,1))
def save(k,x,db):
    f=int(.01*SR);x[:f]*=np.linspace(0,1,f);x[-f*4:]*=np.linspace(1,0,f*4);a=abs(x)>abs(x).max()*.05;x=np.tanh(x*10**(db/20)/np.sqrt((x[a]**2).mean()));sf.write(f'out/Effects/{k}.wav',x.astype('f4'),SR,subtype='PCM_16');print(k,round(len(x)/SR,2),round(abs(x).max(),2))
if __name__=='__main__':
    for i,(s,f) in enumerate(((11,150),(12,142),(13,158))): save(f'Cough_{i+1}',cough(s,f),-15)
    for i in range(3): save(f'Beam_{i+1}',beam(20+i,i/2),-16)
    save('Water_Fill',fill(),-20);save('Water_Pour',pour(),-16);save('Paper',paper(),-24)
    save('Palm',palm(),-15);save('Charcoal',charcoal(),-23);save('Beam_Fall',fall(),-12)
    for i in range(3): save(f'Brush_{i+1}',brush(60+i),-27)
    save('Gust',gust(),-19);save('Procession',procession(),-21)
    for i in range(3): save(f'Snow_{i+1}',snow(80+i),-25);save('March_Steps',march(),-24)
