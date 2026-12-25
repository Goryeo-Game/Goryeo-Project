"""여리참의 소리: 화살, 뿔나팔, 함성, 말발굽, 줄 써는 소리, 안개 낀 들판, 먼 싸움터, 눈보라. 모두 계산해서 만든다."""
from effects import *
import music as M
rng=np.random.default_rng
def N(r,n): return r.normal(size=n)
def nz(x): return x/x.std()
def add(y,s,x,v=1.):
    i=int(s*SR);m=min(len(x),len(y)-i)
    if m>0: y[i:i+m]+=x[:m]*v
def whistle(seed):
    """떼로 날아오는 화살: 높은 데서 가늘게 시작해 낮아지며 커진다"""
    r=rng(seed);n=int(1.9*SR);y=np.zeros(n)
    for _ in range(26):
        m=int(r.uniform(.45,.95)*SR);u=np.arange(m)/m;f0=r.uniform(1500,3100);f=f0*(1.12-.42*u**1.8);ph=2*np.pi*np.cumsum(f*(1+.012*np.sin(2*np.pi*r.uniform(24,40)*u*m/SR)))/SR
        tone=np.sin(ph)*.22;b=bp(N(r,m),f0*.55,min(f0*1.35,9000),1);x=(tone+nz(b)*.42)*u**2.2*np.clip((1-u)/.035,0,1);add(y,r.uniform(.05,.90),x,r.uniform(.25,1))
    return y
def hit(seed):
    """언 눈과 땅, 수레 널에 박히는 화살"""
    r=rng(seed);n=int(1.7*SR);y=np.zeros(n)
    for k in range(24):
        m=int(.30*SR);u=np.arange(m)/SR;wood=r.random()<.28;s=abs(r.normal(0,.22))+.01
        x=lp(N(r,m),520,1)*np.exp(-u/.016)*4.2+bp(N(r,m),1200,5200,1)*np.exp(-u/.010)*.7
        if wood: f=r.uniform(210,340);x+=(np.sin(2*np.pi*f*u)*np.exp(-u/.030)+.5*np.sin(2*np.pi*f*2.7*u)*np.exp(-u/.016))*1.5;f=r.uniform(38,60);x+=np.sin(2*np.pi*r.uniform(420,640)*u)*np.exp(-u/.11)*np.abs(np.sin(2*np.pi*f/2*u))*.35      # 박힌 뒤 살대가 떤다
        else: x+=bp(N(r,m),700,3000,1)*np.clip(u/.01,0,1)*np.exp(-u/.05)*.45
        add(y,min(s,1.2),x,r.uniform(.25,1))
    return y
def horn():
    """안개 속에서 길게 부는 뿔나팔 두 소리"""
    r=rng(301);n=int(5.6*SR);y=np.zeros(n)
    for at,L,f0,v in((.05,1.5,196,.9),(1.75,3.0,262,1.)):
        m=int(L*SR);u=np.arange(m)/SR;f=f0*(1-.10*np.exp(-u/.10))*(1+.004*np.sin(2*np.pi*5.1*u)*np.clip(u-.5,0,1))*(1+.004*lp(N(r,m),9,1)*30);ph=2*np.pi*np.cumsum(f)/SR;e=np.clip(u/.11,0,1)*np.clip((L-u)/.32,0,1)*(.8+.2*np.clip(u/.8,0,1))
        x=sum(np.sin(k*ph+.3*k)*a for k,a in((1,1.),(2,.82),(3,.62),(4,.36),(5,.25),(6,.14),(7,.09)))*e+.05*nz(bp(N(r,m),500,2400,1))*e;add(y,at,x,v)
    ir=N(r,int(1.6*SR))*np.exp(-np.arange(int(1.6*SR))/SR/.42);ir=lp(ir,1500,1);w=M.fftconvolve(y,ir)[:n] if hasattr(M,'fftconvolve') else __import__('scipy.signal',fromlist=['x']).fftconvolve(y,ir)[:n]
    return lp(y,2100,1)*.8+w/abs(w).max()*abs(y).max()*.55
def cry(seed=311,T=4.6,men=26):
    """멀리서 함께 지르는 소리. 사람 목소리의 울림(모음)만 흉내 낸 것으로 말은 없다"""
    r=rng(seed);n=int(T*SR);y=np.zeros(n)
    for _ in range(men):
        L=r.uniform(1.3,2.7);m=int(L*SR);u=np.arange(m)/SR;f0=r.uniform(135,250);f=f0*(1+.32*np.clip(u/.35,0,1)-.26*np.clip((u-L*.55)/(L*.45),0,1))*(1+.02*lp(N(r,m),14,1)*22);ph=np.cumsum(f)/SR;g=(ph%1)*-2+1;g=g+.35*N(r,m)
        a=r.uniform(.85,1.15);x=sum(w*nz(bp(g,c*a*.86,c*a*1.16,1)) for c,w in((730,1.),(1130,.75),(2550,.28),(3400,.12)));add(y,r.uniform(0,T-L-.05),x*np.clip(u/.16,0,1)*np.clip((L-u)/.6,0,1)**1.3,r.uniform(.3,1))
    return lp(y,2700,1)
def hoofs(seed,T,horses,near=True):
    r=rng(seed);n=int(T*SR);y=np.zeros(n);t=np.arange(n)/SR
    for h in range(horses):
        per=r.uniform(.43,.50);s=r.uniform(0,per);g=r.uniform(.5,1)
        while s<T-.4:
            for q,v in((0,.7),(.10,.85),(.20,1.)):
                m=int(.22*SR);u=np.arange(m)/SR;f=r.uniform(58,84);x=np.sin(2*np.pi*np.cumsum(f+50*np.exp(-u/.014))/SR)*np.exp(-u/.050)*1.15+lp(N(r,m),620,1)*np.exp(-u/.020)*2.4+bp(N(r,m),900,3600,1)*np.clip(u/.012,0,1)*np.exp(-u/.045)*.35;add(y,s+q+r.normal()*.008,x,g*v*r.uniform(.75,1.1))
            s+=per*r.uniform(.96,1.04)
    return y
def gallop():
    """땅울림이 먼저 오고, 말들이 옆을 지나 멀어진다"""
    T=11;y=hoofs(321,T,6);n=len(y);t=np.arange(n)/SR;c=5.6;far=lp(y,230,2);k=np.exp(-((t-c)/np.where(t<c,1.5,1.25))**2);e=np.clip(t/3.2,0,1)**1.4*np.clip((T-t)/3.2,0,1)**1.3;r=rng(322);z=far*e*.75+y*k*1.15
    for _ in range(26): m=int(.3*SR);u=np.arange(m)/SR;f=r.uniform(1900,4300);add(z,np.clip(r.normal(c,.8),0,T-1),sum(np.sin(2*np.pi*f*q*u)*np.exp(-u/(.05/q)) for q in(1,1.47,2.09)),r.uniform(.03,.10))
    for at in(4.7,6.0): m=int(.5*SR);u=np.arange(m)/SR;add(z,at,nz(bp(N(r,m),500,2300,1))*np.clip(u/.04,0,1)*np.exp(-u/.13)*np.abs(np.sin(2*np.pi*13*u))**.4,.30)      # 콧김
    return z
def knock():
    r=rng(331);n=int(1.6*SR);u=np.arange(n)/SR;y=np.sin(2*np.pi*np.cumsum(46+60*np.exp(-u/.03))/SR)*np.exp(-u/.15)*1.3+lp(N(r,n),520,1)*np.exp(-u/.05)*4.5;m=n-int(.16*SR);v=np.arange(m)/SR;y[-m:]+=bp(N(r,m),600,3600,1)*np.clip(v/.05,0,1)*np.exp(-v/.28)*1.0;return y
def saw(seed):
    """무딘 칼로 삼줄을 써는 소리"""
    r=rng(seed);n=int(.60*SR);y=np.zeros(n)
    for a,L in((0,.26),(.28,.28)):
        m=int(L*SR);u=np.arange(m)/m;rate=r.uniform(75,120)*(1+.5*np.sin(np.pi*u));g=np.clip(np.sin(2*np.pi*np.cumsum(rate)/SR),0,1)**3;add(y,a,bp(N(r,m),900,4600,1)*np.hanning(m)**.6*(.25+1.3*g)+lp(N(r,m),420,1)*np.hanning(m)*.7*g,r.uniform(.8,1))
    return y
def snap():
    r=rng(351);n=int(.75*SR);y=np.zeros(n)
    for at,v in((.02,.35),(.07,.30),(.12,.5),(.19,1.)): m=int(.10*SR);u=np.arange(m)/SR;add(y,at,bp(N(r,m),700,5600,1)*np.exp(-u/.007)*2+np.sin(2*np.pi*190*u)*np.exp(-u/.022)*.8,v)
    m=int(.4*SR);u=np.arange(m)/SR;add(y,.24,bp(N(r,m),500,2400,1)*np.clip(u/.03,0,1)*np.exp(-u/.09)*.6);return y
def stone():
    """비탈을 구르다 나무에 부딪혀 멎는 돌"""
    r=rng(361);n=int(3.4*SR);y=np.zeros(n);s=.05;v=1.
    while s<2.5: m=int(.16*SR);u=np.arange(m)/SR;f=r.uniform(260,520);add(y,s,(np.sin(2*np.pi*f*u)*np.exp(-u/.016)*1.2+lp(N(r,m),900,1)*np.exp(-u/.016)*2.4+bp(N(r,m),900,3600,1)*np.exp(-u/.04)*.5),v*r.uniform(.6,1));s+=r.uniform(.13,.36);v*=.90
    m=int(.5*SR);u=np.arange(m)/SR;add(y,2.62,np.sin(2*np.pi*165*u)*np.exp(-u/.07)*1.4+np.sin(2*np.pi*402*u)*np.exp(-u/.035)*.8+lp(N(r,m),900,1)*np.exp(-u/.02)*3.,.9);return y
# 이어 트는 배경 소리
def bed(T,F,seed,layers):
    r=rng(seed);n=(T+F)*SR;t=np.arange(n)/SR;o=np.zeros((n,2))
    for c in(0,1):
        for lo,hi,v,g,depth in layers:
            z=nz(lp(N(r,n),hi,2) if lo==0 else bp(N(r,n),lo,hi,1));k=np.hanning(int(g*SR));m=np.interp(t,np.linspace(0,t[-1],int((T+F)/g*1.6)+2),np.clip(r.normal(1,depth,int((T+F)/g*1.6)+2),.08,2.4));o[:,c]+=z*v*np.convolve(m[::100],k[::100]/k[::100].sum(),'same').repeat(100)[:n]
    return M.loop(o,F*SR)
def fogdawn():
    """안개 낀 새벽: 바람은 거의 없고 갈대가 가끔 스친다. 얼음장이 멀리서 운다"""
    y=bed(36,4,401,((0,90,.030,5,.25),(90,340,.010,4,.45),(1800,5200,.0032,2.2,.9)));r=rng(402)
    for at,p in((6.5,-.6),(19.,.5),(28.5,.1)):      # 얼음이 우는 소리
        m=int(2.6*SR);u=np.arange(m)/SR;f=r.uniform(150,230)*np.exp(-u*.9)+62;x=np.sin(2*np.pi*np.cumsum(f)/SR)*np.exp(-u/.5)*np.clip(u/.004,0,1);x[-SR//2:]*=np.linspace(1,0,SR//2);b=np.zeros_like(y);M.put(b,x*.022,at,p);y=y+b+.8*M.wet(b,3,900)
    for at,p in((11.,.7),(24.,-.7),(32.,.4)):       # 말이 낮게 푸르르 떠는 소리
        m=int(.9*SR);u=np.arange(m)/SR;x=nz(bp(N(r,m),260,1500,1))*(.4+.6*np.abs(np.sin(2*np.pi*11.5*u)))*np.clip(u/.08,0,1)*np.exp(-np.clip(u-.35,0,1)/.18);b=np.zeros_like(y);M.put(b,x*.0075,at,p);y=y+b+.9*M.wet(b,2,800)
    return y
def farbattle():
    """언덕 너머의 싸움: 북, 함성, 쇠 부딪는 소리, 말 달리는 소리"""
    T=48;y=bed(T,4,411,((0,110,.026,5,.35),(110,420,.012,3.5,.5),(420,1500,.0025,2.5,.8)));r=rng(412);b=np.zeros_like(y)
    def drum(f,v): m=int(1.7*SR);u=np.arange(m)/SR;x=np.sin(2*np.pi*np.cumsum(f+34*np.exp(-u/.035))/SR)*np.exp(-u/.36)+lp(N(r,m),420,1)*np.exp(-u/.03)*2.;x[-SR//4:]*=np.linspace(1,0,SR//4);return x*v
    for s0,reps in((2.,7),(20.,9),(36.,5)):
        for k in range(reps):
            for q,v in((0,1.),(.62,.55),(.93,.7)): M.put(b,drum(r.uniform(64,70),.085*v),s0+k*1.52+q,-.15)
    for at,p,v in((8.,.5,.020),(17.5,-.5,.024),(30.,.2,.026),(41.,-.6,.018)): M.put(b,nz(cry(420+int(at),4.4,20))*v,at,p)
    for _ in range(120):
        m=int(.55*SR);u=np.arange(m)/SR;f=r.uniform(1500,3400);M.put(b,sum(np.sin(2*np.pi*f*k*u)*np.exp(-u/(.10/k)) for k in(1,1.47,2.09,2.8))*r.uniform(.0012,.0055),(lambda s:s if s<T-1.2 else 4.)(np.clip(r.choice([9,19,31,42])+r.normal()*3.5,0,T-1.2)),r.uniform(-.7,.7))
    for at,p in((5.,-.5),(25.,.5),(38.,0.)): h=hoofs(430+int(at),6,5);e=np.sin(np.pi*np.arange(len(h))/len(h));M.put(b,lp(nz(h),380,1)*e*.030,at,p)
    return y+b*.75+.85*M.wet(b,3,900)
def snowstorm():
    """눈보라: 숲을 훑는 큰바람과 가지 사이의 휘파람 소리"""
    T=44;y=bed(T,4,441,((0,130,.052,4,.45),(130,480,.034,2.6,.55),(480,1600,.011,1.8,.75),(2600,7000,.0045,1.5,.8)));r=rng(442);n=len(y);t=np.arange(n)/SR;b=np.zeros_like(y)
    for at,L,f0,p in((3,7,410,-.6),(12,6,520,.5),(20,8,360,.1),(30,6,470,-.4),(36,6.5,430,.6)):
        m=int(L*SR);u=np.arange(m)/m;w=lp(N(r,m),1.4,1);w=w/abs(w).max();f=f0*(1+.28*np.sin(np.pi*u)+.10*w);z=N(r,m);ph=2*np.pi*np.cumsum(f)/SR;q=lp(z,16,1);x=np.sin(ph)*nz(q)*.6*np.sin(np.pi*u)**1.5;M.put(b,x*.017,at,p)
    for at,p in((9.,.4),(17.5,-.6),(28.,.7),(40.,-.2)):      # 나무가 삐걱인다
        m=int(1.1*SR);u=np.arange(m)/m;f=r.uniform(90,150)*(1+.5*np.sin(np.pi*u));x=bp(np.sign(np.sin(2*np.pi*np.cumsum(f)/SR))*(r.random(m)<.6),260,1500,1)*np.hanning(m);M.put(b,nz(x)*.010,at,p)
    return y+b+.6*M.wet(b,2.5,1500)
if __name__=='__main__':
    for i in range(3): save(f'Arrow_Whistle_{i+1}',whistle(201+i),-20);save(f'Arrow_Hit_{i+1}',hit(211+i),-15)
    save('War_Horn',horn(),-19);save('Battle_Cry',cry(),-19);save('Gallop',gallop(),-18);save('Knock',knock(),-14)
    for i in range(2): save(f'Rope_Saw_{i+1}',saw(341+i),-23)
    save('Rope_Snap',snap(),-20);save('Stone_Throw',stone(),-20)
    M.out('Fog_Dawn',fogdawn(),0,rms=-31);M.out('Far_Battle',farbattle(),0,rms=-25);M.out('Snowstorm',snowstorm(),0,rms=-23)
