# Cuts a reel: picture to voice, words as they are spoken, and a score made in code. edit.py <reel.json> <work folder> <opening 0-2> [frame.jpg second]
import json,os,re,subprocess,sys,csv
import numpy as np,soundfile as sf
from PIL import Image,ImageDraw,ImageFont,ImageFilter
from concurrent.futures import ThreadPoolExecutor
HERE=os.path.dirname(os.path.abspath(__file__));R=json.load(open(sys.argv[1]));WK=sys.argv[2];OP=int(sys.argv[3]);NAME=R['name'];FPS=30;W,H=1080,1920;SR=48000
ft=lambda n,s:ImageFont.truetype(f'{WK}/fonts/{n}.ttf',s);SC,IT='IMFeENsc28P','IMFeENit28P'
INK,EMBER=(250,242,228),(255,168,84)
# --- voice, and where each word falls in it
def load(id):
    a,sr=sf.read(f'{WK}/say/{NAME}_{id}.wav');n=int(len(a)*SR/sr);a=np.interp(np.arange(n)*sr/SR,np.arange(len(a)),a)
    on=np.flatnonzero(abs(a)>.02);return a[max(0,on[0]-900):on[-1]+2400]*(.8/abs(a).max())
S=R['shots'];cuts=[];t=0.
for i,s in enumerate(S):
    say=R['openings'][OP] if i==0 else R['end'] if s.get('title') else s.get('say','');v=load(f'open{OP}' if i==0 else 'end' if s.get('title') else s['id']) if say else None
    d=s['n']/FPS;lead=.12 if i==0 else .7 if s.get('title') else .1
    if v is not None and not s.get('tick'): d=max(d*(.8 if not s.get('title') else 1),lead+len(v)/SR+.28)	# the picture waits for the voice
    d=round(d*FPS)/FPS;w=[]
    if say:
        q=say.split();L=[len(re.sub(r'\W','',x))+1.5+(4 if x.rstrip('*')[-1:] in'.?!' else 0) for x in q];c=np.cumsum([0]+L)/sum(L)*len(v)/SR;w=[(x,t+lead+c[j]) for j,x in enumerate(q)]
    cuts.append(dict(s=s,at=t,d=d,v=v,va=t+lead,w=w));t+=d
D=t
# --- picture
yy=np.linspace(0,1,H)[:,None,None];SHADE=1-.42*np.clip((yy-.5)/.2,0,1)*np.clip((1.02-yy)/.2,0,1)-.12*np.clip((.12-yy)/.12,0,1)
def layer(c,k):
    """what is written on screen once k words of this shot have been said"""
    L=Image.new('RGBA',(W,H));d=ImageDraw.Draw(L);s=c['s']
    if s.get('title'): d.text((W/2,1110),'Bell of Ash',font=ft(SC,178),fill=INK,anchor='mm')
    if s.get('name'):
        g=ft(SC,86)
        while g.getlength(s['name'])>940:g=ft(SC,g.size-4)
        d.text((W/2,1390),s['name'],font=g,fill=INK,anchor='mm')
    elif k:
        g=ft(IT,96);sp=g.getlength(' ');q=[(i,x,g.getlength(x.replace('*',''))) for i,(x,_) in enumerate(c['w'])]
        def rows(most):
            out=[[]];x=0
            for r in q:
                if out[-1] and x+r[2]>most: out.append([]);x=0
                out[-1].append(r);x+=r[2]+sp
            return out
        lines=rows(900);most=900
        while most>300 and len(rows(most-20))==len(lines): most-=20	# lines of about the same length, no word left alone
        lines=rows(max(most,max(r[2] for r in q)+1))
        y=1290 if s.get('title') else 1400-112*(len(lines)-1)
        for r in lines:
            x=(W-sum(n for *_,n in r)-sp*(len(r)-1))/2
            for i,word,n in r:
                if i<k:
                    hot='*' in word;d.text((x,y),word.replace('*',''),font=g,fill=EMBER if hot else INK if i==k-1 else (222,212,196),anchor='lm')
                x+=n+sp
            y+=112
    a=L.split()[3]
    if a.getbbox():
        b=np.asarray(a.filter(ImageFilter.GaussianBlur(16)),float)*2.4;b2=np.asarray(a.filter(ImageFilter.GaussianBlur(4)),float)*1.3
        Z=Image.new('RGBA',(W,H),(4,2,6,255));Z.putalpha(Image.fromarray(np.clip(np.maximum(b*.8,b2),0,255).astype('uint8')));Z.alpha_composite(L);L=Z
    return np.asarray(L).copy()
LAY={(i,k):layer(c,k) for i,c in enumerate(cuts) for k in range(len(c['w'])+1)}
def frame(f):
    tt=f/FPS;i=max(j for j,c in enumerate(cuts) if c['at']<=tt+1e-6);c=cuts[i];s=c['s'];u=min(.9999,(tt-c['at'])/c['d'])*(s['n']-1);a=int(u);m=u-a if not s.get('tick') else 0
    g=lambda n:np.asarray(Image.open(f"{WK}/v/{s['id']}_{min(n,s['n']-1):03d}.jpg").convert('RGB').resize((W,H),Image.LANCZOS),np.float32)
    x=g(a) if m<.08 else g(a+1) if m>.92 else g(a)*(1-m)+g(a+1)*m
    x=x*SHADE;age=tt-c['at'];left=D-tt
    if (s.get('tick') or s.get('thud') or s.get('hit')) and age<.13 and i: x=x*(1+.22*(1-age/.13))+5*(1-age/.13)	# a cut you can feel
    k=sum(1 for _,at in c['w'] if at<=tt+.03)
    z=LAY[i,k];al=z[...,3:]/np.float32(255);x=x*(1-al)+z[...,:3]*al
    if s.get('title'): x*=min(1,left/.5)
    return np.clip(x,0,255).astype('uint8').tobytes()
if len(sys.argv)>4: print(round(D,1),[(c["s"]["id"],round(c["at"],1)) for c in cuts]);Image.frombytes('RGB',(W,H),frame(int(float(sys.argv[5])*FPS))).save(sys.argv[4],quality=90);sys.exit()
# --- sound. The instruments are the ones of the game's trailer
json.dump({'dur':D-1.2,'shots':[{'n':c['s']['id'],'at':c['at']} for c in cuts],'snd':[]},open(f'{WK}/timeline.json','w'))
os.chdir(WK);exec(open(HERE+'/../Reveal/audio.py').read().split('\nS=at;')[0]);S=[c['s'] for c in cuts]
put(wind(D-.2),0,.13,-.2);put(pad(n(26),D-3,1.4,.6,280),0,.4)
tune=[62,65,64,57,62,69,65,64];roots=[38,38,41,36]
for i in range(int((D-4)/1.45)): put(pad(n(tune[i%8]),1.7,.35,.7,1300),.5+i*1.45,.1,(-1)**i*.25,.8)
j=0
for i,c in enumerate(cuts):
    s,at,d=c['s'],c['at'],c['d']
    for f,e in json.load(open(f"v/{s['id']}.json")):	# the game's own sounds, on their frames
        k,v,pitch=e
        if k<7: put(game(0 if k==0 else 1,pitch),at+f/s['n']*d,(.6 if k==0 else .22)*v,0,.3)
        if k==0 and v>=.8: put(boom(52,.7),at+f/s['n']*d,.35*v,0,.2)
    if s.get('hit'):
        if i: put(riser(min(1.6,at)),at-min(1.6,at),.3)
        put(boom(40,2.4),at,.9,0,.6);put(bell(n(38 if i%2 else 37),5),at+.02,.75,0,.8)
    if s.get('thud'): put(boom(48,1.1),at,.65,0,.4);put(pluck(n(38)),at,.4)
    if s.get('tick'): put(drum(64+j*2),at,.5);put(tick(),at+d/2,.3,(-1)**j*.4);put(pluck(n([38,41,45,43][j%4]+(12 if j>7 else 0))),at,.3,(-1)**j*.3);j+=1
    if s.get('drums'):
        for k in range(int(d/.4667)): put(drum(70 if k%2==0 else 92),at+k*.4667,.5);put(pluck(n(roots[k%4])),at+k*.4667+.233,.28,.2)
L=int(2.4*SR);q=np.arange(L)/SR;music=dry.copy()
for c in(0,1):
    ir=lowpass(rng.normal(size=L),3500)*np.exp(-q*2.6)*.03;m=1<<(N+L).bit_length();music[:,c]+=np.fft.irfft(np.fft.rfft(wet[:,c],m)*np.fft.rfft(ir,m),m)[:N]
music=np.tanh(music/np.percentile(abs(music),99.7)*.8)*.62
say=np.zeros(N)
for c in cuts:
    if c['v'] is not None: a=int(c['va']*SR);b=c['v'][:N-a];say[a:a+len(b)]+=b
k=int(.12*SR);env=np.convolve(abs(say)>.03,np.ones(k)/k,'same');under=1-.55*np.clip(env*1.6,0,1);mix=music*under[:,None]+(say*1.05)[:,None]
mix=mix[:int(D*SR)];f=int(.4*SR);mix[-f:]*=np.linspace(1,0,f)[:,None];mix*=.94/max(.94,abs(mix).max());sf.write(f'{NAME}{OP}.wav',mix,SR)
out=f"{NAME}-{'abc'[OP]}.mp4"
p=subprocess.Popen(['ffmpeg','-y','-loglevel','error','-f','rawvideo','-pix_fmt','rgb24','-s',f'{W}x{H}','-r',str(FPS),'-i','-','-i',f'{NAME}{OP}.wav','-af','loudnorm=I=-15:TP=-1.5','-c:v','libx264','-preset','medium','-crf','18','-maxrate','14M','-bufsize','28M','-pix_fmt','yuv420p','-c:a','aac','-b:a','192k','-ar','48000','-shortest','-movflags','+faststart',out],stdin=subprocess.PIPE)
WK='.'
with ThreadPoolExecutor(4) as X:
    T=round(D*FPS)
    for i in range(0,T,32):
        for b in X.map(frame,range(i,min(T,i+32))): p.stdin.write(b)
p.stdin.close();assert p.wait()==0;print(out,round(D,1),'seconds')
