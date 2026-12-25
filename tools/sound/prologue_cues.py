"""시작 장면의 해설 길이에서 장면이 바뀌는 때를 셈해 prologue_cues.json을 쓴다. python3 prologue_cues.py <PrologueShots.cpp 경로>
셈하는 방법은 Story/PrologueActor.cpp의 MeasureShots와 같다."""
import re,sys,json
import soundfile as sf
LEAD,GAP,TAIL=1.5,.55,1.5
src=open(sys.argv[1],encoding='utf-8-sig').read();shots={}
for k in re.findall(r'LOCTEXT\("(Narrator_\w+_\d)"',src): shots.setdefault(k.split('_')[1],[]).append(k)
cues=[0.];lines={}
for keys in shots.values():
    c=LEAD
    for k in keys: L=sf.info(f'out/Voices/{k}.wav').duration;lines[k]=[cues[-1]+c,L];c+=L+GAP
    cues.append(cues[-1]+c-GAP+TAIL)
json.dump(dict(cues=cues,T=cues[-1]+9.,lines=lines),open('prologue_cues.json','w'));print([round(c,1) for c in cues])
