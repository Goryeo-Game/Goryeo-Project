"""눈을 막대로 파낸 자국의 질감. 가로 줄(V) 가운데는 눌려 드러난 언 땅, 바깥은 밀려난 눈이다."""
src=open('textures.py').read().split('\n');exec('\n'.join(src[:[i for i,l in enumerate(src) if l.startswith('def strands')][0]]))
SMALL.add('snowcut');rng=np.random.default_rng(77)
n1,n2,n3=noise(1.5,3,60),noise(1.,16,200),noise(.4,80,512);v=(np.arange(N)+.5)[:,None]/N;d=np.abs(v-.5)+(n1-.5)*.07+(n2-.5)*.05
cut=1-ss(.075,.150,d);sh=1-ss(.13,.24,d);crumb=ss(.62,.72,n2*.6+n3*.4)
c=lerp(C(.66,.71,.78),C(.86,.89,.93),.4+.5*n2+.2*(n3-.5));c=c*(1-.34*sh)[...,None]*lerp(C(1,1,1),C(.94,.98,1.06),sh);soil=lerp(C(.105,.090,.078),C(.20,.175,.15),n2);soil=lerp(soil,C(.62,.67,.74),crumb*.55);c=lerp(c,soil,cut*.92)
save('snowcut',c,.45+.25*(n2-.5)+.18*(n3-.5)-.25*cut,.74+.16*n3,15)
