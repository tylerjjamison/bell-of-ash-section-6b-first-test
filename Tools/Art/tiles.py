# Weaves small patches of the pictures into materials that repeat without a seam. Usage: tiles.py <art folder> <out folder> [name ...]
# Each is stored around its own mean, so the game can give it any color
import cv2,os,sys,numpy as np
art,out=sys.argv[1:3]
def src(n):
    p=f'{art}/up/{n}.png'
    if os.path.exists(p):return cv2.imread(p)[:1512]
    a=cv2.imread(f'{art}/pics/{n}.png')[:756];return cv2.resize(a,None,fx=2,fy=2,interpolation=cv2.INTER_LANCZOS4)
def level(p,k=22):
    p=p.astype(np.float32)+2;lo=cv2.GaussianBlur(p,(0,0),k,borderType=cv2.BORDER_REFLECT);g=lo.mean(2,keepdims=True);return np.clip(p/g,.25,2.6)
def quilt(ps,N=512,b=64,o=22,seed=1):	# image quilting on a ring: each block is cut in along the path of least difference
    r=np.random.default_rng(seed);s=N//(b-o) ;st=N/s;O=np.zeros((N,N,3),np.float32);F=np.zeros((N,N),bool);B=int(np.ceil(st))+o
    ps=[p for p in ps if min(p.shape[:2])>B+2]
    for i in range(s):
        for j in range(s):
            y0,x0=int(i*st),int(j*st);iy=(y0+np.arange(B))%N;ix=(x0+np.arange(B))%N;g=np.ix_(iy,ix);cur,f=O[g],F[g];best=None
            for _ in range(70):
                p=ps[r.integers(len(ps))];y,x=r.integers(p.shape[0]-B),r.integers(p.shape[1]-B);c=p[y:y+B,x:x+B]
                if r.random()<.5:c=c[:,::-1]
                e=(((c-cur)**2).sum(2)*f).sum()/max(1,f.sum())
                if best is None or e<best[0]:best=(e,c)
            c=best[1];e=((c-cur)**2).sum(2);m=np.ones((B,B),np.float32)
            def cut(e):	# along rows, for a seam running down
                E=e.copy()
                for k in range(1,len(E)):E[k]+=np.minimum(np.minimum(np.roll(E[k-1],1),np.roll(E[k-1],-1)),E[k-1])
                q=[int(E[-1].argmin())]
                for k in range(len(E)-2,-1,-1):
                    a,z=max(0,q[-1]-1),min(E.shape[1],q[-1]+2);q.append(a+int(E[k,a:z].argmin()))
                return q[::-1]
            if f[B//2,:o].all():
                for k,q in enumerate(cut(e[:,:o])):m[k,:q]=0
            if f[B//2,-o:].all():
                for k,q in enumerate(cut(e[:,-o:])):m[k,B-o+q:]=0
            if f[:o,B//2].all():
                for k,q in enumerate(cut(e[:o].T)):m[:q,k]=0
            if f[-o:,B//2].all():
                for k,q in enumerate(cut(e[-o:].T)):m[B-o+q:,k]=0
            m=cv2.GaussianBlur(m,(0,0),1.1);m=np.where(f,m,1)[...,None];O[g]=cur*(1-m)+c*m;F[g]=True
    return O
def cell(N,rows,cols,seed,gap,round_):	# laid stones: distance to the joint, and a number for each stone
    r=np.random.default_rng(seed);Y,X=np.mgrid[:N,:N].astype(np.float32);w=lambda s,k:cv2.GaussianBlur(np.pad(np.random.default_rng(s).standard_normal((N,N)).astype(np.float32),64,'wrap'),(0,0),k)[64:-64,64:-64]*k*3
    X=(X+w(seed,14)*1.5)%N;Y=(Y+w(seed+1,14)*1.5)%N;edge=np.r_[0,np.cumsum(r.uniform(.8,1.25,rows))];edge=edge/edge[-1]*N;d=np.full((N,N),1e9,np.float32);n=np.zeros((N,N),np.float32);tx=np.zeros((N,N),np.float32)
    for i in range(rows):
        c=np.r_[0,np.cumsum(r.uniform(.65,1.5,cols))];c=c/c[-1]*N;o=r.uniform(0,N);inr=(Y>=edge[i])&(Y<edge[i+1]);x=(X-o)%N;k=np.clip(np.searchsorted(c,x.ravel(),side='right').reshape(N,N)-1,0,cols-1);q=np.minimum(np.minimum(x-c[k],c[k+1]-x),np.minimum(Y-edge[i],edge[i+1]-Y));d=np.where(inr,q,d);v=r.standard_normal(cols);t=r.standard_normal(cols);n=np.where(inr,v[k],n);tx=np.where(inr,t[k]*((x-c[k])/(c[k+1]-c[k])-.5),tx)
    return np.clip((d-gap)/round_,0,1),n,tx
def laid(stone,rows,cols,seed,gap,round_,chip=.5):
    N=len(stone);k,n,t=cell(N,rows,cols,seed,gap,round_);k=np.clip(k+(stone.mean(2)-1)*chip*(k<1),0,1);e=k*k*(3-2*k);f=(.16+.84*e)*(1+n*.13+t*.16)*(1+.22*np.exp(-((k-.75)/.18)**2)*(k<1));return stone*f[...,None]*np.stack([1-n*.02,np.ones_like(n),1+n*.02],-1)
def crop(n,*b):a=src(n);return [level(a[y0*2:y1*2,x0*2:x1*2]) for x0,y0,x1,y1 in b]
def cracks(o,seed,amt):
    N=len(o);r=np.random.default_rng(seed);w=lambda k:cv2.GaussianBlur(np.pad(r.standard_normal((N,N)).astype(np.float32),64,'wrap'),(0,0),k)[64:-64,64:-64]*k*3.5
    a=np.abs(w(16)+w(5)*.25);m=np.clip(1-a/.035,0,1)*(w(30)>.1);return o*(1-amt*cv2.GaussianBlur(m,(0,0),.7))[...,None]

def fog(seed,lo,p=1.6,sx=1,sy=1,N=512):	# noise that repeats, from waves: lo is the widest wave, p how fast the finer ones fade
    r=np.random.default_rng(seed);f=np.fft.fftfreq(N)*N;Y,X=np.meshgrid(f,f,indexing='ij');k=np.hypot(X*sx,Y*sy);k[0,0]=1;a=np.where(k<lo,0,k**-p);z=np.fft.ifft2(np.fft.fft2(r.standard_normal((N,N)))*a).real;return ((z-z.mean())/z.std()).astype(np.float32)
def relief(h,k=1.):return np.clip(1+k*((np.roll(h,1,0)-np.roll(h,-1,0))*.6+(np.roll(h,1,1)-np.roll(h,-1,1))*.35),.3,1.9)	# lit from above, as in the pictures
def tone(g,warm):return np.stack([g*(1-warm*.045),g,g*(1+warm*.045)],-1).astype(np.float32)
def stone():
    h=fog(1,2,1.35)*.5+np.minimum(fog(2,10,1.1),.6)*.5;pit=np.clip(fog(3,34,.7)-1.3,0,1);g=relief(h-pit*.8,.62)*(1+.10*fog(4,1,1.8))*(1-.5*pit);return cracks(tone(g,fog(5,1,2)*.7),4,.45)
def wood():
    N=512;Y,X=np.mgrid[:N,:N];n=8;w=N/n;e=X%w;i=(X//w).astype(int);r=np.random.default_rng(3);d=np.minimum(e,w-e);sh=r.integers(0,N,n);S=fog(6,5,1.15,.045,1);g=np.zeros((N,N),np.float32)
    for k in range(n):g+=np.roll(S,sh[k],0)*(i==k)
    j=np.abs((Y+sh[i])%N-N/2);k_=np.clip((np.minimum(d,j)-1.2)/3.5,0,1);v=(1+.2*g+.13*r.standard_normal(n)[i])*(.15+.85*k_)*(1+.1*fog(8,2,1.7));nail=(np.hypot(e-w/2,j-9)<2.4);v=np.where(nail,.3,v);return tone(np.clip(v,.08,2),fog(7,1,2)*.6)
def metal():
    r=np.random.default_rng(8);h=fog(9,3,1.7);v=1+.10*fog(10,1,1.7)+.05*fog(11,40,.4,1,.12);pit=np.clip(fog(12,24,.9)-1.1,0,1.3);o=tone(relief(h,.35)*v*(1-.55*pit),pit*2.6)
    m=np.zeros((512,512),np.float32)
    for _ in range(90):
        x,y=r.integers(0,512,2);a=r.uniform(0,3.14);l=r.uniform(12,80);cv2.line(m,(int(x),int(y)),(int(x+np.cos(a)*l),int(y+np.sin(a)*l)),float(r.uniform(.2,.8)),1,cv2.LINE_AA)
    return o*(1+.5*m-.4*np.roll(m,1,0))[...,None]
def cloth():
    Y,X=np.mgrid[:512,:512];t=np.sin(X*np.pi/2)*.5+np.sin(Y*np.pi/2+np.pi*(X//4%2))*.5;fold=fog(13,2,2.2,1,.35);v=relief(fold*3,.5)*(1+.13*t)*(1+.12*fog(14,2,1.5));worn=np.clip(fog(15,6,1.2)-1.2,0,1);return tone(v*(1-.45*worn),fog(16,1,2)*.5)
def leather():
    h=np.abs(fog(17,22,1.3));cr=np.clip(h*2.2,0,1);v=(.62+.38*cr)*relief(fog(18,3,1.8)*1.4,.6)*(1+.12*fog(19,1,1.8));return tone(v,fog(20,1,2)*.8)
def moss():
    h=fog(21,5,1.1);g=relief(h,.8)*(1+.15*fog(22,1,1.8));k=np.clip(fog(23,2,1.6)*.8+.3,0,1)[...,None];return stone()*(1-k)+np.stack([g*.55,g*1.15,g*.85],-1)*k
T={'stone':stone,
'slab':lambda:laid(T_('stone'),4,4,5,1.6,7,.9),
'block':lambda:laid(T_('stone'),7,4,9,1.2,5.5,.9),
'wood':wood,'moss':moss,'metal':metal,'cloth':cloth,'leather':leather,
'bone':lambda:quilt(crop('world3',(1205,330,1344,540),(100,390,190,545),(95,110,205,300)),b=120,o=36,seed=4),
'ash':lambda:quilt(crop('world1',(960,650,1270,750),(300,690,560,752)),b=90,o=30,seed=5),
'earth':lambda:cracks(quilt(crop('world6',(640,690,1000,752),(300,700,460,752)),b=80,o=28,seed=6),7,.7),
'fur':lambda:tone(relief(fog(24,14,1.0,1,.12)+.6*fog(25,4,1.6),.9),0)}
M={}
def T_(n):
    if n not in M:M[n]=T[n]()
    return M[n]
if __name__=='__main__':
    os.makedirs(out,exist_ok=True)
    for n in sys.argv[3:] or T:
        o=T_(n);o=o/(o.mean() if n=="moss" else o.mean((0,1),keepdims=True));o=np.clip(o*105,0,255).astype(np.uint8);cv2.imwrite(f'{out}/{n}.webp',o,[cv2.IMWRITE_WEBP_QUALITY,80]);print(n,os.path.getsize(f'{out}/{n}.webp')//1024,flush=True)
