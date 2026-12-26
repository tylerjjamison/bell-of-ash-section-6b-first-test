# The narrator. Runs on this computer: no account, no credits. voice.py <reel.json> <work folder>   (VOICE=bm_george SPEED=.9)
import json,os,re,sys
import soundfile as sf
from kokoro_onnx import Kokoro
R=json.load(open(sys.argv[1]));W=sys.argv[2];V=os.environ.get('VOICE','bm_george');S=float(os.environ.get('SPEED','.9'))
k=Kokoro(W+'/kokoro.onnx',W+'/voices.bin');os.makedirs(W+'/say',exist_ok=True)
for id,t in[(f'open{i}',t) for i,t in enumerate(R['openings'])]+[(s['id'],s['say']) for s in R['shots'] if s.get('say')]+[('end',R['end'])]:
    a,sr=k.create(re.sub(r'\*','',t),voice=V,speed=S,lang='en-gb' if V[0]=='b' else 'en-us');sf.write(f'{W}/say/{R["name"]}_{id}.wav',a,sr);print(id,round(len(a)/sr,2),'s',t)
