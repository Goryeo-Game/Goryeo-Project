"""시작 영상을 게임과 같은 움직임으로 이어 붙여 확인용 mp4를 만든다. 움직임과 글은 PrologueShots.cpp에서, 때는 snd/prologue_cues.json에서 읽는다.
python3 film_cut.py <PrologueShots.cpp> [초,초...]   초를 주면 그때의 화면만 그린다."""
import cv2,json,re,sys,numpy as np,subprocess,math
from PIL import Image,ImageDraw,ImageFont
W,H,FPS=1280,720,24;K=W/1920;src=open(sys.argv[1],encoding='utf-8-sig').read();Q=json.load(open('../snd/prologue_cues.json'));cues=Q['cues'];END=cues[-1]+6.2
loc=dict(re.findall(r'LOCTEXT\("(\w+)", "([^"]+)"\)',src));V=dict(re.findall(r'const FVector2D (\w+)\((.+?)\);',src));V={k:tuple(map(float,v.split(','))) for k,v in V.items()}
RT={k:[tuple(map(float,p)) for p in re.findall(r'\{ ([\d.]+), ([\d.]+) \}',v)] for k,v in re.findall(r'const TArray<FVector2D> (\w+) = \{(.+?)\};',src,re.S)}
S=[]
for b in re.split(r'FPrologueShot& \w+ = Shots',src)[1:]:
    mv=lambda n:(lambda m:None if not m else list(map(float,re.findall(r'-?\d+\.\d+',m[1]))))(re.search(rf'\.{n} = \{{(.+?)\}};',b));wt=re.search(r'EPrologueWeather::(\w+)',b);yr=re.search(r'YearLabel = LOCTEXT\("\w+", "([^"]+)"',b)
    st=[]
    for nm,rest in re.findall(r'\{ LOCTEXT\("Site_\w+", "([^"]+)"\), (.+?) \}',b):
        m=re.match(r'FVector2D\(([\d.]+), ([\d.]+)\), (.+)',rest);p,rest=((float(m[1]),float(m[2])),m[3]) if m else (V[rest.split(',')[0]],rest.split(', ',1)[1]);a=rest.split(', ');st.append((nm,p,float(a[0][:-1]),len(a)<2 or a[1]=='true',len(a)>2 and a[2]=='true'))
    S.append(dict(name=re.search(r'PictureName = TEXT\("(\w+)"',b)[1],back=mv('Back'),front=mv('Front'),weather=wt[1] if wt else 'Clear',year=yr[1] if yr else '',sites=st,routes=[(RT[n],float(a),float(d)) for n,a,d in re.findall(r'\{ (\w+), ([\d.]+)f, ([\d.]+)f \}',b) if n in RT],lines=re.findall(r'TEXT\("(Narrator_\w+)"\)',b)))
F=lambda f,s:ImageFont.truetype(f'fonts/{f}-Regular.ttf',max(int(s*K*1.333),8))
def text(t,f,s,col):
    ft=F(f,s);x0,y0,x1,y1=ft.getbbox(t);im=Image.new('L',(x1+12,y1+12),0);ImageDraw.Draw(im).text((6,4),t,font=ft,fill=255);a=np.asarray(im);return a,(np.array(col[::-1])**(1/2.2)*255)
def stamp(img,a,col,x,y,op):
    h,w=a.shape;x,y=int(x),int(y);X0,Y0,X1,Y1=max(x,0),max(y,0),min(x+w,W),min(y+h,H)
    if X1<=X0 or Y1<=Y0 or op<=0: return
    m=(a[Y0-y:Y1-y,X0-x:X1-x,None]/255.*op).astype('f4');r=img[Y0:Y1,X0:X1];r[:]=(r*(1-m)+np.array(col,'f4')*m).astype('u1')
SS=1.4;w2,h2=int(W*SS),int(H*SS);P={}
for s in S:
    if s['name'] in P: continue
    b=cv2.resize(cv2.imread(f"film/{s['name']}_back.png"),(w2,h2),interpolation=cv2.INTER_AREA);f=cv2.imread(f"film/{s['name']}_front.png",-1);P[s['name']]=(b,None if f is None else cv2.resize(f,(w2,h2),interpolation=cv2.INTER_AREA))
dab=cv2.imread('film/InkDab.png',-1)[...,3];rg=np.random.default_rng(1);yr={s['year']:text(s['year'],'SongMyung',26,(.86,.81,.70)) for s in S if s['year']};sub={k:text(loc[k],'SongMyung',30,(.86,.81,.70)) for s in S for k in s['lines']}
ttl=[text(*q) for q in(('에피소드 1-1','SongMyung',21,(.5,.46,.39)),('임금이 떠난 골목','NanumBrushScript',92,(.86,.81,.7)),('전쟁의 큰 줄기는 사료를 따랐고, 골목의 사람들과 이야기는 지어냈다.','SongMyung',17,(.5,.46,.39)),('해설은 AI로 만든 목소리입니다.','SongMyung',17,(.5,.46,.39)))]
def mapped(s,t):
    b=P['Map'][0].copy();kx=w2/1920
    for pts,a,d in s['routes']:
        q=np.array(pts)*[w2,h2];L=np.r_[0,np.cumsum(np.hypot(*np.diff(q,axis=0).T))];n=int(L[-1]/(4*kx))
        for i in range(n):
            o=np.clip((t-a-d*i/n)/.7,0,1)
            if o<=0: break
            x=np.interp(i/n*L[-1],L,q[:,0]);y=np.interp(i/n*L[-1],L,q[:,1]);z=int(17*kx*(.86+.22*((i*7919)%97)/97));m=(cv2.resize(dab,(z,z))[...,None]/255.*o);r=b[int(y-z/2):int(y-z/2)+z,int(x-z/2):int(x-z/2)+z];r[:]=r*(1-m)+np.array([34,48,162])*m
    for nm,(x,y),a,town,big in s['sites']:
        o=np.clip((t-a)/.7,0,1)
        if o<=0: continue
        x*=w2;y*=h2
        if town: z=int(26*kx);m=cv2.resize(dab,(z,z))[...,None]/255.*o;r=b[int(y-z/2):int(y-z/2)+z,int(x-z/2):int(x-z/2)+z];r[:]=r*(1-m)+np.array([32,40,48])*m
        ft=ImageFont.truetype('fonts/NanumBrushScript-Regular.ttf',int((52 if big else 36)*1.333*kx));bb=ft.getbbox(nm);im=Image.new('L',(bb[2]+4,bb[3]+4),0);ImageDraw.Draw(im).text((0,0),nm,font=ft,fill=255);g=np.asarray(im)[...,None]/255.*o;X=int(x+24*kx if town else x-g.shape[1]/2);Y=int(y-g.shape[0]/2-4*kx);r=b[Y:Y+g.shape[0],X:X+g.shape[1]];r[:]=r*(1-g)+np.array([32,40,48])*g
    return b
def warp(im,mv,u): s=mv[0]+(mv[1]-mv[0])*u;tx=mv[2]+(mv[4]-mv[2])*u;ty=mv[3]+(mv[5]-mv[3])*u;k=s/SS;M=np.float32([[k,0,W/2+tx*K-k*w2/2],[0,k,H/2+ty*K-k*h2/2]]);return cv2.warpAffine(im,M,(W,H),flags=cv2.INTER_LINEAR)
noise=np.convolve(rg.normal(size=4000),np.hanning(9)/4,'same')
def shot(i,t):
    s=S[i];u=np.clip(t/(cues[i+1]-cues[i]+1.3),0,1);b=warp(mapped(s,t) if s['name']=='Map' else P[s['name']][0],s['back'],u);f=P[s['name']][1]
    if f is not None: g=warp(f,s['front'],u);a=cv2.merge([g[...,3]]*3);b=cv2.add(cv2.multiply(b,cv2.bitwise_not(a),scale=1/255),cv2.multiply(g[...,:3],a,scale=1/255))
    if s['weather']=='Embers': b=cv2.convertScaleAbs(b,alpha=float(.91+.09*np.clip(np.interp(t*8,np.arange(4000),noise),-1,1)))
    return b
fl=[(rg.random()*1920,rg.random()*1080,rg.random()**2.4,rg.random()*6.28) for _ in range(90)];flk=cv2.imread('film/Flake.png',-1)[...,3];FK={}
puff=[cv2.resize(cv2.imread(f'tex/SmokePuff_{k+1}.png',-1),(int(1300*K),int(760*K)))[...,3] for k in range(3)];pf=[(1920*i/5,1080*rg.uniform(.7,.95),rg.random()) for i in range(5)]
def weather(img,kind,amt,t):
    if kind=='Clear' or amt<=0: return
    B,E=kind=='Blizzard',kind=='Embers';vx,vy=(-620,210) if B else (46,-150) if E else (-34,96)
    if B:
        for i,(x,y,d) in enumerate(pf): X=(x*3420/1920-(90+120*d)*t)%3420-750;a=puff[i%3];stamp(img,a,(205,196,186),(X)*K-a.shape[1]/2,y*K-a.shape[0]/2,.34*amt)
    for i,(x,y,d,ph) in enumerate(fl):
        if E and i%3: continue
        n=.45+1.1*d;X=(x+vx*n*t+16*math.sin(t*.9+ph))%2040-60;Y=(y+vy*n*t)%1200-60;z=max(int((6+24*d)*K*(.42 if E else 1)),2);o=amt*((.55+.45*math.sin(t*5+ph*3)) if E else 1)*(.7 if B else .55)*(1-.45*d);a=FK.setdefault(z,cv2.resize(flk,(z,z),interpolation=cv2.INTER_AREA));stamp(img,a,(62,148,255) if E else (246,237,230),X*K,Y*K,o)
ease=lambda x:(lambda q:q*q*(3-2*q))(np.clip(x,0,1));band=int(H*.105)
def frame(t):
    i=max(k for k in range(len(cues)) if cues[k]<=t);im=np.zeros((H,W,3),'u1')
    if i<len(S):
        u=t-cues[i];im=shot(i,u)
        if u<1.3: e=float(ease(u/1.3));p=shot(i-1,t-cues[i-1]) if i else np.zeros_like(im);im=cv2.addWeighted(im,e,p,1-e,0)
        kinds=S[i]['weather'];prev=S[i-1]['weather'] if i else 'Clear'
        if kinds!=prev and u<.72: weather(im,prev,1-u*1.4,t)
        else: weather(im,kinds,min(1,(u-(.72 if kinds!=prev and i else 0))*1.4) if kinds!=prev else 1,t)
    else:
        u=t-cues[-1];im=cv2.convertScaleAbs(shot(len(S)-1,t-cues[-2]),alpha=float(1-ease(u/1.08)));y=H*.48-120*K*1.3
        for k,(a,c) in enumerate(ttl): stamp(im,a,c,W/2-a.shape[1]/2,y,float(ease((u-.9)/.9)));y+=a.shape[0]+(2,30,2,0)[k]*K
    im[:band]=0;im[-band:]=0
    if i<len(S):
        u=t-cues[i];y=S[i]['year']
        if y: a,c=yr[y];stamp(im,a,c,W*.035,band/2-a.shape[0]/2,min(1,u*2.2-.6))
        for j,k in enumerate(S[i]['lines']):
            t0,d=Q['lines'][k];t1=Q['lines'][S[i]['lines'][j+1]][0] if j+1<len(S[i]['lines']) else t0+d+.6;o=min((t-t0)*2.2-(.9 if j else 0),1,(t1-t)*2.2+1)
            if t0<=t<t1+.45 and o>0: a,c=sub[k];stamp(im,a,c,W/2-a.shape[1]/2,H-band*.52-a.shape[0]/2,o)
    return im
if len(sys.argv)>2:
    for q in sys.argv[2].split(','): cv2.imwrite(f'film/cut_{q}.jpg',frame(float(q)))
    sys.exit()
import soundfile as sf
from scipy.signal import resample_poly
m,sr=sf.read('../snd/out/Places/Prologue_Music.wav');n=int(END*sr);m=m[:n];g=np.full(n,.55);vo=np.zeros(n)
for k,(t0,d) in Q['lines'].items():
    x,r=sf.read(f'../snd/out/Voices/{k}.wav');x=resample_poly(x,441,320);i=int(t0*sr);x=x[:n-i];vo[i:i+len(x)]+=x*1.35;g[i:i+len(x)+int(.55*sr)]=.20
from scipy.ndimage import uniform_filter1d
g=uniform_filter1d(uniform_filter1d(g,int(.8*sr)),int(.8*sr));o=np.zeros((n,2));o[:len(m)]=m*g[:len(m),None];o+=vo[:,None];o[-int(1.5*sr):]*=np.linspace(1,0,int(1.5*sr))[:,None];sf.write('/tmp/film.wav',np.clip(o*1.5,-1,1),sr)
p=subprocess.Popen(['ffmpeg','-y','-loglevel','error','-f','rawvideo','-pix_fmt','bgr24','-s',f'{W}x{H}','-r',str(FPS),'-i','-','-i','/tmp/film.wav','-c:v','libx264','-crf','20','-preset','medium','-pix_fmt','yuv420p','-c:a','aac','-b:a','160k','-movflags','+faststart','-shortest','film/Prologue_Preview.mp4'],stdin=subprocess.PIPE)
for k in range(int(END*FPS)): p.stdin.write(frame(k/FPS).tobytes())
p.stdin.close();p.wait();print('끝',END)
