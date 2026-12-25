# Packs the bodies in Art/Bodies for the page
import base64,glob,json,os,sys
o={}
for f in sorted(glob.glob(sys.argv[1]+'/*.json')):
	b=f[:-5];e=lambda x:base64.b64encode(open(b+x,'rb').read()).decode();o[os.path.basename(b)]=dict(j=json.load(open(f)),t=e('.webp'),b=e('.bin'))
json.dump(o,open(sys.argv[2],'w'));print(len(o),'bodies,',os.path.getsize(sys.argv[2])//1024,'KB')
