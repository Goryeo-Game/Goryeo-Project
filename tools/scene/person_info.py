"""person.py에서 면과 파일 형식에 관한 부분만 떼어 놓은 것. crowd.py가 쓴다."""
import struct,pickle,sys,os,re,ast,zlib
import numpy as np
from faces_names import SHORT
SHORT=dict(SHORT,GranaryKeeperAfter='keeperafter')      # 불이 꺼진 뒤 잿더미 앞에 앉은 창고지기 (seated.py)
def fstr(s): b=s.encode()+b'\0';return struct.pack('<i',len(b))+b
def arr(a,t='<f4',w=1): a=np.ascontiguousarray(a,t);return struct.pack('<i',a.size//w)+a.tobytes()
q=lambda a,k: np.round(np.asarray(a,float)*k)/k            # 뜻 없는 끝자리를 버려 작게 눌리게 한다
exec(open('export.py').read().split('def tangents')[1].join(['def tangents','']).split('meshes=[]')[0])
TINT={n:(t,ast.literal_eval(c),float(r or 1)) for n,t,c,r in re.findall(r"T\('(\w+)','(\w+)',(\([^)]*\))(?:,([\d.]+))?",open('dress.py').read())}
def surf(n):
    if n in TINT: t,c,r=TINT[n];return t,c,r,.6 if t=='hemp' else 1.,.85 if n.startswith('armor') or n=='brass' else 0,0
    return n,(1,1,1),1.,1.,0.,int(n.startswith('skin_'))
