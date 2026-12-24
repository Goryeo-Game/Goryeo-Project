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
def save(k,x,db):
    f=int(.01*SR);x[:f]*=np.linspace(0,1,f);x[-f*4:]*=np.linspace(1,0,f*4);a=abs(x)>abs(x).max()*.05;x=np.tanh(x*10**(db/20)/np.sqrt((x[a]**2).mean()));sf.write(f'out/Effects/{k}.wav',x.astype('f4'),SR,subtype='PCM_16');print(k,round(len(x)/SR,2),round(abs(x).max(),2))
if __name__=='__main__':
    for i,(s,f) in enumerate(((11,150),(12,142),(13,158))): save(f'Cough_{i+1}',cough(s,f),-15)
    for i in range(3): save(f'Beam_{i+1}',beam(20+i,i/2),-16)
    save('Water_Fill',fill(),-20);save('Water_Pour',pour(),-16);save('Paper',paper(),-24)
