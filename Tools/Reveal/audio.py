# The game's own sounds at their real moments, over a score made in code
import numpy as np,json
SR=48000;T=json.load(open('timeline.json'));D=T['dur']+1.2;N=int(D*SR);at={s['n']:s['at'] for s in T['shots']};rng=np.random.default_rng(4)
dry=np.zeros((N,2));wet=np.zeros((N,2));duck=np.ones(N)
def put(x,t,g=1,pan=0,send=.3):
    i=int(t*SR)
    if i<0:x=x[-i:];i=0
    x=x[:max(0,N-i)];L,R=np.cos((pan+1)*np.pi/4),np.sin((pan+1)*np.pi/4);y=np.stack([x*L,x*R],1)*g*1.2;dry[i:i+len(x)]+=y;wet[i:i+len(x)]+=y*send
tt=lambda d:np.arange(int(d*SR))/SR
def fade(x,a=.005,r=.05):
    n,m=max(1,int(a*SR)),max(1,int(r*SR));x=x.copy();x[:n]*=np.linspace(0,1,n);x[-m:]*=np.linspace(1,0,m);return x
def lowpass(x,fc):
    X=np.fft.rfft(x);f=np.fft.rfftfreq(len(x),1/SR);return np.fft.irfft(X/(1+(f/fc)**4),len(x))
def band(x,lo,hi):
    X=np.fft.rfft(x);f=np.fft.rfftfreq(len(x),1/SR);return np.fft.irfft(X*(1/(1+(f/hi)**6))*(1-1/(1+(f/lo)**6)),len(x))
# the game's own three sounds
def game(k,p):
    d=[.18,.5,2.2][k];t=tt(d);q=lambda h,c:np.sin(2*np.pi*h*p*t)*np.exp(-c*t)
    x=[lambda:q(95,22)*.8+rng.uniform(-1,1,len(t))*np.exp(-55*t)*.6,lambda:q(1320,12)*.35+q(2110,16)*.25+q(3370,24)*.2,lambda:q(110,1.6)*.4+q(220,2)*.3+q(262,2.6)*.2+q(440,4)*.12][k]()
    return x*np.minimum(1,(d-t)*40)
def boom(f=48,d=1.3,n=.35):
    t=tt(d);ph=2*np.pi*np.cumsum(f+f*1.7*np.exp(-t*24))/SR;return fade(np.sin(ph)*np.exp(-t*4.2)+lowpass(rng.normal(size=len(t)),900)*np.exp(-t*30)*n*4,.001)
def drum(f=78):
    t=tt(.5);ph=2*np.pi*np.cumsum(f+f*.9*np.exp(-t*38))/SR;return fade(np.sin(ph)*np.exp(-t*10)+lowpass(rng.normal(size=len(t)),2200)*np.exp(-t*60)*.8,.001)
def tick(): t=tt(.09);return band(rng.normal(size=len(t)),3000,9000)*np.exp(-t*60)
def bell(f=73.4,d=6,b=1):
    t=tt(d);x=sum(a*np.sin(2*np.pi*f*r*t+i)*np.exp(-c*t) for i,(r,a,c) in enumerate([(.5,.5,.5),(1,.8,.7),(1.19,.5,1.1),(1.5,.28,1.4),(2,.55,1.6),(2.52,.24*b,2.6),(3.01,.2*b,3.2),(4.1,.14*b,5),(5.4,.1*b,8)]));return fade(x,.002,.4)*.5
def pad(f,d,a=.6,r=.8,cut=900,form=False):
    t=tt(d);x=np.zeros(len(t))
    for v in(-.004,.0015,.005):
        ph=2*np.pi*f*(1+v)*t+rng.uniform(0,6)+.03*np.sin(2*np.pi*4.7*t+v*900)
        for h in range(1,22):
            fr=f*h
            if fr>7000:break
            w=(1/h)/(1+(fr/cut)**2)
            if form:w=1/h**.6*(np.exp(-((fr-620)/170)**2)+.7*np.exp(-((fr-1080)/160)**2)+.12*np.exp(-((fr-2500)/300)**2)+.03)
            x+=w*np.sin(h*ph)
    return fade(x,a,r)*.33
def pluck(f,d=.24,b=1800):
    t=tt(d);return fade(sum((1/h)/(1+(f*h/b)**2)*np.sin(2*np.pi*f*h*t*(1+.0004*h)+h)*np.exp(-t*(9+h*1.3)) for h in range(1,16)),.004,.04)*.7
def riser(d,lo=300,hi=5000):
    t=tt(d);k=t/d;x=rng.normal(size=len(t));return (band(x,lo,hi)*k**2.6+np.sin(2*np.pi*np.cumsum(70+420*k**2.5)/SR)*k**3*.35)*np.minimum(1,(d-t)*120)
def wind(d):
    t=tt(d);x=band(rng.normal(size=len(t)),250,900);return fade(x*(.55+.45*np.sin(2*np.pi*.31*t+1)*np.sin(2*np.pi*.13*t)),.8,.8)
n=lambda m:440*2**((m-69)/12)
S=at;end=T['dur']
# --- game sounds, on their real frames
for t,k,v,p,s in T['snd']:
    g=v*(.62 if s in('01','05','06','09','22') else .5);put(game(k,p),t,g,rng.uniform(-.25,.25),.35 if k else .22)
    if k==0 and v>=.9:put(boom(52,.7),t,.3*v,0,.2)
    i=int(t*SR);q=np.arange(min(int(.28*SR),N-i))/SR;duck[i:i+len(q)]=np.minimum(duck[i:i+len(q)],1-.5*min(1,v)*np.exp(-q*11))
sfx=dry.copy();dry[:]=0
# --- 1. cold open, hush
put(riser(2.05),0.02,.3);put(pad(n(26),3,.1,.8,300),0,.5);put(boom(40,2.4),2.36,.95,0,.6);put(bell(n(38)),2.38,.85,0,.7)
a=S['02'];b=S['05']
put(pad(n(26),b-a+.4,1.2,.6,260),a-.3,.55);put(pad(n(38),b-a,2,.6,420),a,.2);put(wind(b-a),a,.18,-.3)
for i,m in enumerate([62,65,64,57]):put(pad(n(m),1.5,.35,.7,1300),a+.5+i*.85,.14,.2,.8)
put(bell(n(38)),S['03']+.18,.95,0,.8);put(boom(40,2),S['03']+.18,.5,0,.5)
put(boom(40,2),S['04'],.7,0,.5);put(bell(n(37),5),S['04'],.7,0,.7)
for m in(38,45,50,53):put(pad(n(m),S['05']-S['04'],.15,.25,800,True),S['04'],.3,(m-45)/20,.5)
put(riser(1.5),S['05']-1.5,.24)
# --- battle engine: beat .35 s, a cut every four in the spell run
B=.35
def fight(t0,t1,roots,inten=1,mel=None):
    k=0
    while t0+k*B<t1-.02:
        t=t0+k*B;bar=k//8;r=roots[bar%len(roots)]
        if k%8 in(0,3,6):put(drum(72),t,.62*inten,-.15,.25)
        if k%8 in(2,5,7) :put(drum(104),t,.3*inten,.25,.25)
        if k%8==0:put(boom(42,1),t,.42*inten,0,.2)
        for j in range(2):
            m=r+[12,19,24,19,15,19,24,27][(k*2+j)%8];put(pluck(n(m)),t+j*B/2,.27*inten,.35 if j else -.35,.25);put(tick(),t+j*B/2,.045*inten,.4 if j else -.4,.1)
        if k%8==0:
            L=min(8*B,t1-t)
            for q in(0,12,19):put(pad(n(r+q),L+.1,.05,.2,700),t,.3*inten,0,.3)
            if mel:put(pad(n(mel[bar%len(mel)]),L+.1,.12,.25,1500,True),t,.32*inten,.1,.55)
        k+=1
fight(S['05'],S['06']-.05,[26,26,29,25],.85,[62,65,65,64])
# --- the fall: the drums leave, a heart stays
a=S['06'];d=[t for t,k,v,p,s in T['snd'] if s=='06' and k==2];die=max(d) if d else a+2.4
put(pad(n(26),die-a,.05,.05,350),a,.6);put(pad(n(74),die-a,.6,.03,2500),a,.11,.3,.6);put(pad(n(75),die-a,1,.03,2500),a,.1,-.3,.6)
t=a
while t<die-.2:put(boom(46,.4,.1),t,.6);put(boom(42,.4,.1),t+.2,.4);t+=.62
put(boom(36,2.6),die,1,0,.7);put(bell(n(26),7),die,.95,0,.9)
# --- the pirate
a=S['07'];b=S['09'];put(wind(b-a+.8),a-.4,.55,.2,.5);put(pad(n(26),b-a,1,.4,260),a,.4)
for i,(m,q) in enumerate([(69,0),(72,.55),(71,1.1),(67,1.65),(69,2.5),(74,3.1),(76,3.55)]):put(pluck(n(m),1.1,2600),a+.35+q,.5,.15,.9);put(pluck(n(m-12),1.1),a+.35+q,.25,-.2,.9)
put(riser(1.4),b-1.4,.26)
fight(S['09'],S['10']-.02,[26,29,24,25],.95,[69,72,74,73])
# --- eight powers: one chord a cut
cuts=['10','11','12','13','14','15','16','17'];R=[26,29,24,31,22,26,28,25];M=[62,65,67,70,70,74,76,73]
for i,c in enumerate(cuts):
    e=S[cuts[i+1]] if i<7 else T['shots'][[s['n'] for s in T['shots']].index('17')]['at']+T['shots'][[s['n'] for s in T['shots']].index('17')]['dur']
    t=S[c];put(boom(40,1.2),t,.62,0,.3);fight(t,e,[R[i]],.8,[M[i]])
    put(pad(n(M[i]+12),e-t,.05,.15,2200),t,.05+.015*i,.2,.5)
put(riser(1.5),S['17']+.05,.3)
# --- fused
for i,(c,r,m) in enumerate(zip(['18','19','20','21'],[26,22,31,33],[74,74,70,73])):
    t=S[c];put(boom(36,2),t,1,0,.5);put(bell(n(r+12),3),t,.5,0,.5)
    for q in(0,7,12,19,24):put(pad(n(r+q),1.75,.02,.3,900),t,.3,(q-12)/30,.4)
    for q in(0,-5,-12):put(pad(n(m+q),1.75,.05,.3,1500,True),t,.33,q/20,.6)
    for k in range(5):put(drum(72 if k%2==0 else 100),t+k*B*.97,.5,.2*(-1)**k,.3)
put(riser(1.2),S['22']-1.2,.3)
# --- last fight, then silence and the bell
won=max(t for t,k,v,p,s in T['snd'] if s=='22' and k==2)
fight(S['22'],won-.25,[26,29,31,25],1.12,[74,77,79,76]);put(riser(1.1),won-1.1,.34)
put(boom(34,3),won,1.1,0,.8);put(bell(n(38),7),won,1,0,.9)
for m,g in((38,.4),(45,.3),(50,.3),(54,.26),(57,.24),(62,.2)):put(pad(n(m),S['23']-won+1.2,.5,1.4,900,m>50),won+.1,g,(m-50)/30,.7)
a=S['23'];put(boom(36,3),a+.75,.8,0,.7);put(bell(n(38),7),a+.75,1,0,.9);put(pad(n(26),end-a+.9,.8,1.6,260),a,.5);put(wind(end-a+.8),a,.2)
for m in(50,57,62,65):put(pad(n(m),end-a+.6,1.2,1.8,900,True),a+.4,.2,(m-57)/20,.8)
# --- room
ir=tt(2.8);L=len(ir);F=N+L;out=np.zeros((N,2))
for c in(0,1):
    h=lowpass(rng.normal(size=L),4200)*np.exp(-ir*2.3)*np.minimum(1,ir*90);h/=np.sqrt((h**2).sum());out[:,c]=dry[:,c]+.55*np.fft.irfft(np.fft.rfft(wet[:,c],F)*np.fft.rfft(h,F),F)[:N]

def eq(x,g):
    X=np.fft.rfft(x,axis=0);f=np.fft.rfftfreq(len(x),1/SR);return np.fft.irfft(X*(10**(np.interp(np.log10(np.maximum(f,1)),np.log10([1,24,32,60,110,180,400,1500,3500,9000,24000]),g)/20))[:,None],len(x),axis=0)
music=eq(out*duck[:,None],[-60,-30,-15,-9,-5,0,2,6,8,8,4]);hits=eq(sfx,[-60,-20,-6,-1,2,2,1,2,3,2,0])
out=music/np.sqrt((music**2).mean())*.17+hits/np.sqrt((hits[np.abs(hits).max(1)>.02]**2).mean())*.24;out/=np.percentile(np.abs(out),99.7);out=np.tanh(out*.95);n1=int(T['dur']*SR);out=out[:n1];out[-SR:]*=np.linspace(1,0,SR)[:,None]
import wave;w=wave.open('score.wav','wb');w.setnchannels(2);w.setsampwidth(2);w.setframerate(SR);w.writeframes((out*30000).astype('<i2').tobytes());w.close()
r=[float(np.sqrt((out[int(i*SR*2):int((i+1)*SR*2)]**2).mean())) for i in range(int(D/2))];print('win at %.2f, death at %.2f'%(won,die));print(' '.join('%d:%.2f'%(2*i,x) for i,x in enumerate(r)),'peak',np.abs(out).max())
