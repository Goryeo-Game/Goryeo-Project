"""시작 화면의 배경을 다듬는다. menu_shots.sh가 menu/에 모은 그림을 1600x900 JPG로 바꾸고, 왼쪽을 어둡게 덮는 Shade.png를 만든다.
python3 menu_shots.py [mock]  mock을 주면 글자까지 얹은 확인용 그림을 그린다. 자리와 크기는 Story/StartMenuWidget.cpp와 같다"""
import cv2,glob,os,sys
import numpy as np
os.makedirs('Menu',exist_ok=True);W,H=1600,900
for f in glob.glob('menu/*.jpg'):
    im=cv2.resize(cv2.imread(f),(W,H),interpolation=cv2.INTER_LANCZOS4);cv2.imwrite('Menu/'+os.path.basename(f),im,[1,90])
t=cv2.imread('film/City_back.png');h,w=t.shape[:2];k=min(w/16,h/9);cw,ch=int(k*16),int(k*9);x0,y0=(w-cw)//2,(h-ch)//2;cv2.imwrite('Menu/Title.jpg',cv2.resize(t[y0:y0+ch,x0:x0+cw],(W,H),interpolation=cv2.INTER_AREA),[1,91])
X,Y=np.meshgrid(np.linspace(0,1,480),np.linspace(0,1,270));s=lambda a,b,x:(lambda q:q*q*(3-2*q))(np.clip((x-a)/(b-a),0,1))
a=.90*(1-s(.10,.74,X))+.10;a=1-(1-a)*(1-.84*s(.46,.96,Y));a=1-(1-a)*(1-.35*(1-s(0,.25,Y)));r=np.random.default_rng(1);A=np.clip(a*255+r.uniform(-.8,.8,a.shape),0,255).astype('u1');cv2.imwrite('Menu/Shade.png',np.dstack([np.zeros((270,480,3),'u1'),A]))
if 'mock' in sys.argv:
    from PIL import Image,ImageDraw,ImageFont
    w,h=1920,1080;pt=lambda n,s: ImageFont.truetype(glob.glob(f'fonts/*{n}*')[0],round(s*96/72));P,Q,M=[tuple(int(255*(12.92*c if c<.0031308 else 1.055*c**(1/2.4)-.055)) for c in q) for q in((.86,.81,.70),(.52,.48,.41),(.36,.33,.28))];RED=(190,58,40);x=.075*w
    def base(f): im=Image.open(f'Menu/{f}.jpg').convert('RGB').resize((w,h));sh=Image.open('Menu/Shade.png').resize((w,h));im.paste((0,0,0),(0,0),sh.split()[3]);return im,ImageDraw.Draw(im)
    lh=lambda f:sum(f.getmetrics())
    def column(d,items,cy=None,bottom=None,X=x):
        tot=sum(g+lh(f)+b for t,f,c,g,b,hi in items);y=cy*h-tot/2 if cy else bottom*h-tot
        for t,f,c,g,b,hi in items:
            y+=g;ox=24 if hi is not None else 0
            if hi: d.rectangle((X+4,y+lh(f)*.18,X+8,y+lh(f)*.82),fill=RED)
            d.text((X+ox,y),t,font=f,fill=P if hi else c);y+=lh(f)+b
    B=lambda s:pt('SongMyung',s);R=lambda s:pt('NanumBrush',s)
    im,d=base('Title');column(d,[('고려 기록자',R(132),P,0,0,None),('전쟁이 지나간 자리에서, 사람들의 이야기를 적습니다.',B(22),Q,4,64,None)]+[(t,B(32),Q,3+8*(i>0),3,i==0) for i,t in enumerate(('처음부터','장면 고르기','끝내기'))],cy=.44);column(d,[('전쟁의 큰 줄기는 사료를 따랐고, 사람들의 이야기는 지어냈습니다. 목소리는 모두 AI로 만들었습니다.',B(16),Q,0,8,None),('게임을 하다가 [M]을 꾹 누르면 이 화면으로 돌아옵니다.',B(16),Q,0,0,None)],bottom=.94);im.save('mock_title.jpg')
    import re;src=open(sys.argv[2],encoding='utf-8-sig').read();ep=dict(re.findall(r'const FText (\w+) = LOCTEXT\("\w+", "([^"]+)"\)',src));L=re.findall(r'EStoryScene::(\w+), (\w+), LOCTEXT\("\w+", "([^"]+)"\), LOCTEXT\("\w+", "([^"]+)"\)',src)
    for pick in sys.argv[3].split(','):
        if not os.path.exists(f'Menu/{pick}.jpg'): continue
        im,d=base(pick);it=[('장면 고르기',R(66),P,0,0,None)];last=''
        for n,e,t,q in L:
            if e!=last: it.append((ep[e],B(18),Q,24,6,None));last=e
            it.append((t,B(24),Q,3,3,n==pick))
        it.append(('돌아가기',B(24),Q,29,3,False));column(d,it,cy=.5);q=[z for z in L if z[0]==pick][0];column(d,[(q[2],R(72),P,0,0,None),(q[3],B(21),P,0,30,None),('앞의 이야기 (좌우 키로도 바꿀 수 있습니다)',B(16),Q,0,12,None),('많이 묻고, 모두 구했습니다',B(21),P,0,4,None)],bottom=.90,X=.42*w);d.text((.42*w+420,.90*h-4-lh(B(21))),'거의 묻지 않고, 이웃을 구하지 못했습니다',font=B(21),fill=M);im.save(f'mock_{pick}.jpg')
