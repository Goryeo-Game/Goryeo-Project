import sherpa_onnx as so,numpy as np,glob
D=glob.glob('/home/claude/snd/m/sherpa-onnx-supertonic*')[0]+'/'
def load():
    s=so.OfflineTtsSupertonicModelConfig(duration_predictor=D+'duration_predictor.int8.onnx',text_encoder=D+'text_encoder.int8.onnx',vector_estimator=D+'vector_estimator.int8.onnx',vocoder=D+'vocoder.int8.onnx',tts_json=D+'tts.json',unicode_indexer=D+'unicode_indexer.bin',voice_style=D+'voice.bin')
    m=so.OfflineTtsModelConfig();m.supertonic=s;m.num_threads=2;return so.OfflineTts(so.OfflineTtsConfig(model=m))
def say(t,text,sid,speed=1.,steps=16):
    g=so.GenerationConfig();g.sid=sid;g.speed=speed;g.num_steps=steps;g.extra={'lang':'ko'};a=t.generate(text,g);return np.array(a.samples,'f4'),a.sample_rate
def asr():
    W='/home/claude/snd/m/sherpa-onnx-whisper-small/small-';r=so.OfflineRecognizer.from_whisper(encoder=W+'encoder.int8.onnx',decoder=W+'decoder.int8.onnx',tokens=W+'tokens.txt',language='ko',num_threads=2)
    def f(x,sr):
        s=r.create_stream();s.accept_waveform(sr,x);r.decode_stream(s);return s.result.text
    return f
def f0(x,sr):
    n=int(sr*.04);o=[]
    for i in range(0,len(x)-2*n,n//2):
        w=x[i:i+2*n]*np.hanning(2*n)
        if np.sqrt((w**2).mean())<.015: continue
        c=np.fft.irfft(abs(np.fft.rfft(w,4*n))**2);lo,hi=int(sr/500),int(sr/60);k=lo+c[lo:hi].argmax()
        if c[k]>.45*c[0]: o.append(sr/k)
    return np.percentile(o,[10,50,90]).round() if o else None
def cent(x,sr): s=abs(np.fft.rfft(x))**2;f=np.fft.rfftfreq(len(x),1/sr);return round((s*f).sum()/s.sum())
