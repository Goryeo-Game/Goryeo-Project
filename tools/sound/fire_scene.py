"""불타는 골목의 소리: 집이 타는 소리와 뜨거운 바람. music.py의 도구로 계산해 만든다."""
from music import *
def house():
    T=17;F=2*SR;n=T*SR+F;t=np.arange(n)/SR;g=lambda f: (lambda q:q/q.std())(lp(R.normal(size=n),f,1))
    a=np.clip(1+.38*g(2.2),.25,2.4);x=lp(R.normal(size=n),150,2);x=x/x.std()*.075*a;m=bp(R.normal(size=n),150,650,1);x+=m/m.std()*.040*np.clip(1+.5*g(6),.2,2.6);h=bp(R.normal(size=n),900,3800,1);x+=h/h.std()*.0085*np.clip(1+.6*g(11),.1,3)**1.6
    for _ in range(int(T*16)):                          # 튀는 소리
        i=R.integers(0,n-3000);L=int(R.uniform(.0015,.012)*SR);q=np.arange(2400);f=R.uniform(700,4600);x[i:i+2400]+=bp(R.normal(size=2400),f*.6,min(f*1.5,15000),1)*np.exp(-q/L)*R.gamma(1.1,.13)
    for _ in range(7):                                  # 들보가 갈라지는 소리
        i=R.integers(0,n-SR);q=np.arange(int(.5*SR));f=R.uniform(150,420);k=bp(R.normal(size=len(q)),f*.7,f*2.4,1);x[i:i+len(q)]+=k*(np.exp(-q/(.030*SR))+.35*np.exp(-q/(.11*SR)))*R.uniform(.35,.8)
    return np.tanh(loop(x,F)*1.5)/1.5
def wind():
    T=40;F=4*SR;n=T*SR+F;t=np.arange(n)/SR;o=np.zeros((n,2));k=np.hanning(3*SR);gust=np.convolve(np.interp(t,np.linspace(0,t[-1],20),np.clip(R.normal(.6,.28,20),.15,1.1)),k/k.sum(),'same')
    for c in(0,1):
        z=lp(R.normal(size=n),95,2);r=bp(R.normal(size=n),95,420,1);h=bp(R.normal(size=n),420,1500,1);o[:,c]=z/z.std()*.050*(.5+gust)+r/r.std()*.028*gust+h/h.std()*.006*gust**2
    y=loop(o,F);N=len(y);b=np.zeros((N,2))              # 멀리서 지붕이 내려앉는 소리
    for at,p,v in((9,-.6,.10),(23.5,.5,.08),(33,-.2,.06)):
        m=int(4*SR);q=np.arange(m)/SR;d=lp(R.normal(size=m),130,2);x=d/d.std()*np.exp(-q/.7)*np.clip(q/.05,0,1);w=bp(R.normal(size=m),200,900,1);x+=.35*w/w.std()*np.exp(-q/1.3)*np.clip(q/.25,0,1);x[-SR:]*=np.linspace(1,0,SR);put(b,x*v,at,p)
    return y+b+.6*wet(b,3,600)
out('House_Fire',house(),0,rms=-20);out('Burning_Wind',wind(),0,rms=-25)
