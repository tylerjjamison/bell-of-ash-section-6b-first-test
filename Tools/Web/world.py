# Packs the materials, models and skies in Art for the page
import base64,glob,json,os,sys
a=sys.argv[1];e=lambda p:base64.b64encode(open(p,'rb').read()).decode();n=lambda p:os.path.basename(p).split('.')[0];g=lambda d:sorted(glob.glob(f'{a}/{d}/*.webp'))
o=dict(tiles={n(p):e(p) for p in g('Tiles')},skies={n(p):e(p) for p in g('Skies')},props={n(p):dict(j=json.load(open(p[:-5]+'.json')),t=e(p),**({'b':e(p[:-5]+'.bin')} if os.path.exists(p[:-5]+'.bin') else {})) for p in g('Props')})
json.dump(o,open(sys.argv[2],'w'));print(len(o['tiles']),'materials,',len(o['props']),'models,',len(o['skies']),'skies,',os.path.getsize(sys.argv[2])//1024,'KB')
