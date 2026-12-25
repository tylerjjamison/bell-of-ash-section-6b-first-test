# Packs the recordings named in DT_BoaSounds for the browser version. They are not in this repository, so the page works without them.
# Usage: bank.py <Data folder> <folder with both unpacked audio packs> <work folder> <out.json>
import base64,csv,hashlib,json,os,subprocess,sys
from concurrent.futures import ThreadPoolExecutor
data,src,work,out=sys.argv[1:]
have={}; every=[os.path.join(d,f) for d,_,fs in os.walk(src,followlinks=True) for f in fs]
for p in every:
	if p.split('/')[-3]=='Audio': have['/'.join(p.split('/')[-2:]).rsplit('.',1)[0]]=p
	if p.split('/')[-3]=='Bell_of_Ash_Elemental_Patch' and p.endswith('.wav'): have['ElementalPatch/'+os.path.basename(p)[:-4]]=p
for m in [p for p in every if os.path.basename(p)=='Audio_Manifest.json']:
	for r in json.load(open(m)):
		p=os.path.join(os.path.dirname(m),r['path'])
		if hashlib.sha256(open(p,'rb').read()).hexdigest()!=r['sha256']: sys.exit('This recording is damaged: '+p)
rows=list(csv.DictReader(open(data+'/DT_BoaSounds.csv',encoding='utf-8-sig')))
want=sorted({f for r in rows for f in(r['Files']+' '+r['Next']).split()}); gone=[f for f in want if f not in have]
if gone: sys.exit('Recordings missing: '+', '.join(gone))
os.makedirs(work,exist_ok=True)
def pack(f):
	to=os.path.join(work,f.replace('/','_')+'.mp3'); song=f.startswith(('Music/','Ambience/'))
	if not os.path.exists(to): subprocess.run(['ffmpeg','-v','error','-y','-i',have[f],'-c:a','libmp3lame','-b:a','112k' if song else '80k',to],check=True)
	n=float(subprocess.check_output(['ffprobe','-v','error','-show_entries','stream=duration','-of','csv=p=0',have[f]]))
	return f,[round(n,4),base64.b64encode(open(to,'rb').read()).decode()]
with ThreadPoolExecutor(8) as ex: bank=dict(ex.map(pack,want))
json.dump(bank,open(out,'w')); print(len(bank),'recordings,',os.path.getsize(out)//1024,'KB')
