"""돌풍에 밀려와 화면을 덮는 연기 덩어리 세 장. smoke_puff.c의 계산 결과에 불빛의 빛깔을 입힌다."""
import numpy as np,cv2,sys,os,subprocess
out=sys.argv[1] if len(sys.argv)>1 else 'tex';os.makedirs(out,exist_ok=True)
for i,s in enumerate((3,8,14)):
    subprocess.run(['./smoke_puff',str(s),'/tmp/puff.f'],check=True);q=np.fromfile('/tmp/puff.f','f4').reshape(768,768,3)
    al=cv2.GaussianBlur(q[...,2],(0,0),1.1);w=np.maximum(q[...,2:],1e-4);f=cv2.GaussianBlur(q[...,:2]*w,(0,0),1.4)/cv2.GaussianBlur(w,(0,0),1.4)[...,None]
    f=np.where(al[...,None]>.004,f,np.median(f[al>.2],0))                              # 비어 있는 곳도 빛깔을 채워 테두리가 어둡게 번지지 않게 한다
    c=np.array([.0120,.0090,.0078])+f[...,:1]**1.15*np.array([.200,.083,.028])+f[...,1:]*np.array([.022,.016,.014])
    c=np.where(c<=.0031308,c*12.92,1.055*np.maximum(c,1e-6)**(1/2.4)-.055);r=np.random.default_rng(i)
    cv2.imwrite(f'{out}/SmokePuff_{i+1}.png',(np.clip(np.dstack([c[...,::-1],al]),0,1)*254+r.random((768,768,1))).astype('u1'));print(i+1,al.max().round(2),al.mean().round(3),f.mean((0,1)).round(3))
