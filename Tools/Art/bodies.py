# Builds each fighter's body out of their picture: cut out, repaired where a weapon hid them, given depth, and hung on the game's skeleton.
# Usage: bodies.py <art folder> <out folder> [number ...]. The art folder holds up/ (pictures at twice the size), out/ (cut-outs and depth) and models/lama.pt
import cv2,gzip,json,sys,numpy as np,torch
art,out=sys.argv[1:3]
NAMES='Unbroken Zenks Shrimp Curseborn Squalaef Ranger Deprived Keeper Villain Ape Oracle Lamplighter Saint Sovereign King'.split()
# Everything in pixels of the cut-out. c middle, g ground, n neck, t where the shoulders start, hr half a head, hip; R and L are the fighter's own right and left arms: shoulder, elbow, hand, two widths.
# r and l the legs: hip, knee, ankle, width, and where the leg shows below the cloth. w the weapon: lines with half widths, grip, tip. x cut away. f the face, painted over on the back of the head
J={
'Unbroken':dict(c=190,g=657,n=(198,205),t=172,hr=48,hip=425,R=[(108,215),(66,302),(75,395),42,33],L=[(262,212),(285,300),(296,398),34,28],r=[(150,430),(125,505),(106,625),44,462],l=[(240,430),(243,505),(245,618),42,470],w=[[[(18,355),(100,408),(200,482),(344,598)],15],[[(126,376),(78,455)],9]],grip=(82,395),tip=(344,598),x=[(0,425,84,600)],f=(206,170,34,36)),
'Zenks':dict(c=140,g=655,n=(142,226),t=205,hr=44,hip=400,R=[(80,238),(52,312),(45,400),34,24],L=[(195,240),(210,315),(228,410),28,22],r=[(108,420),(92,505),(68,622),30,492],l=[(172,420),(170,500),(175,612),32,450],w=[[[(58,420),(120,455),(175,488),(222,510)],15],[[(18,392),(30,425),(66,430),(70,398)],8]],grip=(45,405),tip=(222,510),f=(150,195,26,42)),
'Shrimp':dict(c=185,g=652,n=(180,218),t=212,hr=90,hip=410,R=[(85,238),(78,310),(35,318),40,36],L=[(236,240),(252,325),(274,435),32,30],r=[(148,440),(126,530),(110,625),30,505],l=[(212,440),(210,530),(214,615),30,505],w=[[[(36,300),(44,400),(66,652)],10]],grip=(36,318),tip=(30,40),f=None),
'Curseborn':dict(c=140,g=650,n=(137,228),t=205,hr=44,hip=405,R=[(88,248),(62,322),(120,285),32,24],L=[(198,250),(218,318),(120,318),32,24],r=[(110,430),(103,505),(108,615),32,472],l=[(172,430),(185,505),(203,622),34,472],w=[[[(130,335),(122,380),(92,440),(45,490),(3,527)],9],[[(50,320),(53,375),(74,410),(86,360)],7],[[(160,360),(200,385),(242,435)],8]],grip=(118,285),tip=(3,527),f=(137,190,24,32),twin=3),
'Squalaef':dict(c=140,g=652,n=(140,222),t=205,hr=46,hip=410,R=[(72,238),(45,322),(68,300),34,30],L=[(192,238),(212,320),(230,405),30,24],r=[(106,430),(82,505),(60,625),32,466],l=[(174,430),(186,505),(192,618),32,466],w=[[[(20,127),(85,360),(130,530)],10],[[(130,528),(150,600),(167,665)],20]],grip=(68,302),tip=(167,665),f=(144,205,22,16)),
'Ranger':dict(c=188,g=642,n=(190,228),t=215,hr=55,hip=410,R=[(124,258),(100,330),(90,415),34,25],L=[(234,258),(256,330),(268,418),30,24],r=[(156,430),(143,500),(119,615),32,445],l=[(218,430),(220,505),(214,602),32,445],w=[[[(78,440),(5,608)],8],[[(68,408),(80,430),(100,452)],9]],grip=(88,415),tip=(5,608),one=1,f=(188,208,38,27)),
'Deprived':dict(c=185,g=637,n=(187,236),t=226,hr=30,hip=400,R=[(136,256),(116,345),(106,415),26,20],L=[(230,262),(250,340),(263,430),28,22],r=[(152,420),(142,505),(140,610),26,430],l=[(222,420),(230,505),(243,612),28,450],w=[[[(100,440),(16,583)],11],[[(86,424),(114,460)],7],[[(108,415),(124,398)],7]],grip=(107,415),tip=(16,583),f=(187,205,20,24),x=[(212,0,380,226),(277,0,380,675)]),
'Keeper':dict(c=205,g=646,n=(210,218),t=192,hr=44,hip=402,R=[(145,240),(122,322),(75,297),38,32],L=[(275,242),(310,322),(306,420),36,30],r=[(168,440),(154,500),(152,615),40,468],l=[(245,440),(265,500),(284,620),40,468],w=[[[(75,180),(82,300),(108,642)],10],[[(62,38),(62,120),(66,170)],64]],grip=(77,297),tip=(62,38),f=(210,198,28,18),twin=2),
'Villain':dict(c=190,g=640,n=(195,226),t=205,hr=30,hip=405,R=[(124,250),(98,330),(103,405),36,25],L=[(253,250),(273,330),(282,418),28,22],r=[(152,430),(142,520),(134,615),30,520],l=[(222,430),(226,505),(228,605),32,445],w=[[[(62,382),(118,420),(328,590)],13],[[(137,393),(104,457)],7]],grip=(103,408),tip=(328,590),f=(196,196,32,32)),
'Ape':dict(c=165,g=618,n=(180,262),t=222,hr=48,hip=420,R=[(100,255),(35,285),(38,185),44,34],L=[(228,272),(255,360),(272,455),36,32],r=[(112,440),(92,520),(84,605),40,442],l=[(205,440),(208,520),(214,590),36,442],w=[[[(0,222),(75,132)],12],[[(72,85),(120,130)],52]],grip=(38,185),tip=(95,80),f=(180,235,30,32),x=[(240,492,320,675),(292,400,320,560),(0,535,48,600),(0,0,110,225),(0,0,70,320)],twin=2),
'Oracle':dict(c=180,g=642,n=(180,244),t=226,hr=34,hip=425,R=[(88,258),(64,340),(62,412),42,28],L=[(254,254),(270,340),(290,422),36,26],r=[(130,450),(118,520),(108,625),32,498],l=[(228,450),(236,520),(244,612),32,498],w=[[[(72,425),(75,525)],9],[[(52,568),(98,568)],52],[[(30,400),(28,500)],9]],grip=(68,420),tip=(75,618),f=(182,212,30,44),x=[(0,395,45,512)],mir=((0,496,177,675),177)),
'Lamplighter':dict(c=142,g=637,n=(142,246),t=222,hr=60,hip=410,R=[(88,265),(58,335),(60,412),32,24],L=[(178,284),(196,340),(228,310),26,22],r=[(116,430),(104,500),(84,620),28,445],l=[(168,430),(166,500),(170,605),28,445],w=[[[(222,325),(216,640)],10],[[(228,295),(230,110)],10],[[(95,410),(32,498)],7],[[(75,425),(76,470)],9]],grip=(60,412),tip=(32,498),f=(142,228,22,20),x=[(207,0,300,288),(212,340,300,675),(0,440,78,605)],twin=1),
'Saint':dict(c=197,g=632,n=(200,228),t=198,hr=50,hip=410,R=[(132,252),(106,320),(90,390),42,24],L=[(268,252),(286,310),(330,262),40,22],r=[(162,440),(150,530),(130,615),28,608],l=[(235,440),(245,530),(262,612),28,608],w=[[[(38,360),(108,408),(170,450),(250,478),(313,468)],17],[[(92,442),(130,374)],8]],grip=(92,392),tip=(313,468),f=(197,185,26,34),x=[(0,0,66,345),(0,480,80,675),(302,300,400,675),(284,560,400,675),(286,470,400,675)],twin=1),
'Sovereign':dict(c=177,g=632,n=(178,238),t=222,hr=36,hip=400,R=[(116,252),(98,335),(90,405),32,24],L=[(238,252),(250,335),(260,415),32,24],r=[(146,430),(142,520),(126,618),28,600],l=[(210,430),(215,520),(226,612),28,600],w=[[[(84,424),(36,515)],7],[[(33,515),(-10,605)],15],[[(-8,600),(-33,660)],9],[[(45,490),(60,600)],14],[[(320,400),(230,520),(135,655)],22]],grip=(90,408),tip=(-34,662),f=(180,195,22,34),x=[(0,0,66,330),(268,360,330,675),(255,470,330,675),(0,440,84,675)],mir=((178,470,330,675),177)),
'King':dict(c=152,g=640,n=(155,238),t=222,hr=30,hip=405,R=[(102,252),(80,330),(60,398),32,24],L=[(222,250),(250,335),(250,418),34,26],r=[(118,440),(114,510),(108,615),32,475],l=[(202,440),(210,515),(220,622),34,475],w=[[[(56,410),(-121,655)],19],[[(26,392),(74,452)],9]],grip=(58,402),tip=(-121,655),poly=[(-122,657),(-103,611),(-77,580),(-50,546),(-30,514),(-3,477),(2,463),(12,457),(14,446),(23,444),(28,433),(38,417),(36,406),(25,392),(31,389),(40,403),(52,399),(62,394),(73,406),(73,414),(66,430),(74,447),(71,454),(67,453),(56,438),(50,439),(25,474),(-6,514),(-34,555),(-59,586),(-81,611),(-100,633)],x=[(240,455,330,675)],f=(156,205,20,26)),
}
# The cloth worn behind: the piece of the picture it is woven from, and how high above the ground it ends (cm)
BACK={'Unbroken':((183,385,213,500),26),'Zenks':((62,440,86,520),28),'Shrimp':((97,420,126,515),24),'Curseborn':((100,400,170,480),24),'Squalaef':((100,372,172,438),44),'Ranger':((115,372,146,440),32),'Deprived':((150,392,200,450),56),'Keeper':((178,384,238,440),46),'Villain':((97,470,124,540),24),'Ape':((97,432,130,500),66),'Oracle':((112,412,150,478),42),'Lamplighter':((76,430,104,530),20),'Saint':((112,510,148,585),14),'Sovereign':((112,430,150,570),12),'King':((226,440,250,540),20)}
def weave(im,q,w,h,seed):	# one stretch of cloth, evened out, repeated and given folds
    x0,y0,x1,y1=[v*2 for v in q];c=im[y0:y1,x0:x1].astype(np.float32)+1;mean=np.median(c.reshape(-1,3),0);lo=cv2.GaussianBlur(c,(0,0),9);c=np.clip(c/lo,.45,1.9)*mean
    a=np.pad(c,((0,max(0,h+60-c.shape[0])),(0,max(0,w+60-c.shape[1])),(0,0)),'symmetric');r=np.random.default_rng(seed);n=lambda k:cv2.GaussianBlur(r.standard_normal((h,w)).astype(np.float32),(0,0),k)*k*3.5
    X,Y=np.meshgrid(np.arange(w,dtype=np.float32),np.arange(h,dtype=np.float32));o=cv2.remap(a,X+20+n(24)*3,Y+20+n(14)*3,cv2.INTER_LINEAR,borderMode=cv2.BORDER_REFLECT)
    f=.82+.2*np.sin(X/w*6.283*4.5+Y/h*1.3+n(20)*.8)*np.clip(Y/h*2,.25,1)+n(30)*.05;f*=np.interp(Y/h,[0,.05,.7,1],[.72,1,.95,.5]);return np.clip(o*f[...,None],0,255).astype(np.uint8)
CX={1:[178,432,692,937,1192],2:[186,428,632,928,1190],3:[178,428,678,934,1200]};HW={1:[185,130,165,140,145],2:[185,190,170,190,165],3:[170,150,200,165,175]}
lama=torch.jit.load(art+'/models/lama.pt',map_location='cpu').eval()
def heal(im,m):
    h,w=m.shape;H,Wd=(h+7)//8*8,(w+7)//8*8;a=cv2.copyMakeBorder(im,0,H-h,0,Wd-w,cv2.BORDER_REFLECT)[:,:,::-1]/255.;b=cv2.copyMakeBorder((m>0).astype(np.uint8),0,H-h,0,Wd-w,cv2.BORDER_REFLECT)
    with torch.inference_mode():r=lama(torch.tensor(a.transpose(2,0,1).copy())[None].float(),torch.tensor(b)[None,None].float())[0].permute(1,2,0).numpy()
    return np.clip(r[:h,:w,::-1]*255,0,255).astype(np.uint8)
def strip(shape,lines,k=1,grow=0):
    m=np.zeros(shape,np.uint8)
    for p,hw in lines:cv2.polylines(m,[np.round(np.array(p)*k).astype(np.int32)],False,255,int(2*(hw+grow)*k))
    return m>0
def seg(P,a,b):
    a,b=np.array(a,float),np.array(b,float);d=b-a;t=((P-a)@d)/(d@d+1e-9);q=np.clip(t,0,1);return np.hypot(*np.moveaxis(P-(a+q[...,None]*d),-1,0)),t
def around(m,k):return cv2.morphologyEx(m.astype(np.uint8),cv2.MORPH_CLOSE,cv2.getStructuringElement(cv2.MORPH_ELLIPSE,(2*k+1,2*k+1)),borderType=cv2.BORDER_CONSTANT,borderValue=0)>0
def big(m,least=250):
    n,l,s,_=cv2.connectedComponentsWithStats(m.astype(np.uint8));o=np.zeros_like(m)
    for i in range(1,n):
        if s[i,4]>=least:o|=l==i
    return o
def spread(im,m):	# colors run on past the edge, so nothing behind the figure bleeds in
    _,l=cv2.distanceTransformWithLabels((~m).astype(np.uint8),cv2.DIST_L2,5,labelType=cv2.DIST_LABEL_PIXEL);v=np.zeros((l.max()+1,3),im.dtype);v[l[m]]=im[m];return v[l]
G=5
class Mesh:
    def __init__(s):s.p,s.uv,s.b,s.w,s.t,s.n=[],[],[],[],[],0
    def add(s,m,R,flat,relief,front,back,bones,pos,off=0,share=True,x0=0,g=G):
        # A grid laid over the figure. Points just outside are pulled onto the outline, and front and back meet there
        H,Wd=m.shape;pad=12;M=np.pad(m,pad).astype(np.uint8);sd=cv2.GaussianBlur(cv2.distanceTransform(M,cv2.DIST_L2,5)-cv2.distanceTransform(1-M,cv2.DIST_L2,5),(0,0),1.2)
        gy,gx=np.gradient(sd);ys,xs=np.arange(0,H+2*pad,g),np.arange(0,Wd+2*pad,g);X,Y=np.meshgrid(xs,ys);S=sd[Y,X];use=np.zeros(S.shape,bool);cell=np.zeros(S.shape,bool)
        c=(S>0);c4=c[:-1,:-1].astype(int)+c[1:,:-1]+c[:-1,1:]+c[1:,1:];near=S>-g*1.45;n4=near[:-1,:-1]&near[1:,:-1]&near[:-1,1:]&near[1:,1:];cell[:-1,:-1]=(c4>=2)&n4
        use[:-1,:-1]|=cell[:-1,:-1];use[1:,:-1]|=cell[:-1,:-1];use[:-1,1:]|=cell[:-1,:-1];use[1:,1:]|=cell[:-1,:-1]
        px,py=X[use].astype(float),Y[use].astype(float)
        for _ in range(4):
            i=(np.clip(py.round().astype(int),0,H+2*pad-1),np.clip(px.round().astype(int),0,Wd+2*pad-1));s0=sd[i];o=s0<.4;L=np.hypot(gx[i],gy[i])+1e-3;px[o]-=(s0*gx[i]/L)[o];py[o]-=(s0*gy[i]/L)[o]
        i=(np.clip(py.round().astype(int),0,H+2*pad-1),np.clip(px.round().astype(int),0,Wd+2*pad-1));d=np.maximum(sd[i],0);rr=(R(px-pad,py-pad) if callable(R) else R);q=np.minimum(d,rr);t=flat*np.sqrt(np.maximum(q*(2*rr-q),0))
        ring=np.zeros(S.shape,int);k=cell[:-1,:-1].astype(int);ring[:-1,:-1]+=k;ring[1:,:-1]+=k;ring[:-1,1:]+=k;ring[1:,1:]+=k	# a point with a free side is on the rim, and the rim is always sewn shut
        edge=(d<.9)|(ring[use]<4);x,y=px-pad,py-pad;rl=relief[np.clip(y.round().astype(int),0,H-1),np.clip(x.round().astype(int),0,Wd-1)]*np.clip(d/7,0,1);idx=-np.ones(S.shape,int);idx[use]=np.arange(len(px));N=len(px)
        t=np.where(edge,0,np.maximum(t,.8));rl=np.where(edge,0,rl);F=pos(x+x0,y,off+t+rl);B=pos(x+x0,y,off-t*.92-rl*.5);bi,bw=bones(x+x0,y);one=edge&share;bidx=np.where(one,np.arange(N),N+np.cumsum(~one)-1)
        s.p+=[F,B[~one]];s.uv+=[front(x,y),back(x,y)[~one]];s.b+=[bi,bi[~one]];s.w+=[bw,bw[~one]];T=[]
        a,b,c,e=idx[:-1,:-1],idx[:-1,1:],idx[1:,:-1],idx[1:,1:];k=cell[:-1,:-1];a,b,c,e=a[k],b[k],c[k],e[k];f=np.concatenate([np.stack([a,c,b],1),np.stack([b,c,e],1)]);s.t+=[f+s.n,bidx[f][:,::-1]+s.n];s.n+=N+int((~one).sum())
def frame(a,b,L,to,mid,s):	# turns a limb in the picture into the bone's own space. to: 'down' hangs along -Z, 'out' lies along +X, 'up' along +Z
    a,b=mid(*a),mid(*b);d=b-a;n=np.linalg.norm(d);d/=n;Z=-d;X=np.array([1.,0,0]);Y=np.cross(Z,X);R=np.stack([X,Y,Z*(L/n)])
    if to=='out':R=np.stack([-R[2],R[1],R[0]])
    if to=='up':R=np.stack([R[0],-R[1],-R[2]])
    M=np.eye(4);M[:3,:3]=R;M[:3,3]=-R@a;return M
def shift(v):M=np.eye(4);M[:3,3]=v;return M
def build(i):
    who=NAMES[i];j=J[who];r,k=i//5+1,i%5;a=max(0,CX[r][k]-HW[r][k]);b=min(1344,CX[r][k]+HW[r][k]);Up=cv2.imread(f'{art}/up/roster{r}.png');im=Up[80:1430,a*2:b*2].copy();h,w=675,b-a
    al=cv2.imread(f'{art}/out/{i:02}_m.png',0)/255.;D=np.load(f'{art}/out/{i:02}_d.npy');Y,X=np.mgrid[:h,:w];P=np.stack([X,Y],-1).astype(float);m=al>.5
    if 'mir' in j:	# a side the weapon hides is taken from the other side
        (x0,y0,x1,y1),cc=j['mir'];x1=min(x1,w);xs=np.arange(x0,x1);sx=np.clip(2*cc-xs,0,w-1);im[y0*2:y1*2,x0*2:x1*2]=im[y0*2:y1*2,::-1][:,::-1][:,np.clip(4*cc-np.arange(x0*2,x1*2),0,w*2-1)];al[y0:y1,x0:x1]=al[y0:y1][:,sx];D[y0:y1,x0:x1]=D[y0:y1][:,sx];m=al>.5
    if j.get('one'):q=cv2.connectedComponentsWithStats(m.astype(np.uint8));m=q[1]==1+q[2][1:,4].argmax()	# a neighbour's sword reaches in
    if j.get('twin')==1:j=dict(j);cc=j['c'];j['L']=[(2*cc-q[0],q[1]) for q in j['R'][:3]]+j['R'][3:]
    for q in j.get('x',[]):m[q[1]:q[3],q[0]:q[2]]=False
    W0=strip((h,w),j['w'],1,2);
    if 'mir' in j:W0[y0:y1,x0:x1]=False
    hand=[seg(P,j[s][2],j[s][2])[0]<(17 if who!='Ape' else 24) for s in 'RL'];W1=W0&~hand[0]&~hand[1] if who not in('Curseborn',) else W0&~hand[0]&~hand[1]
    free=big(m&~W1,300);k0=int(max(q[1] for q in j['w'] if q[1]<40)+7);body=free|(around(free,k0)&W1&m);body=big(cv2.erode(cv2.GaussianBlur(body.astype(np.float32),(0,0),1.2)>.5 and body.astype(np.uint8) if False else (cv2.GaussianBlur(body.astype(np.float32),(0,0),1.3)>.55).astype(np.uint8),np.ones((3,3),np.uint8))>0,300)
    hole=cv2.dilate((W1&body).astype(np.uint8),np.ones((5,5),np.uint8));src=spread(im,cv2.resize(cv2.erode((body&~(W1>0)).astype(np.uint8),np.ones((5,5),np.uint8)),(w*2,h*2),interpolation=cv2.INTER_NEAREST)>0)
    inner=cv2.erode(body.astype(np.uint8),np.ones((3,3),np.uint8));keep=cv2.resize(inner,(w*2,h*2),interpolation=cv2.INTER_NEAREST)>0
    if hole.any():im0=np.where(keep[...,None],im,src);im1=heal(im0,cv2.resize(hole,(w*2,h*2),interpolation=cv2.INTER_NEAREST))
    else:im1=im
    # Who owns each point: an arm wins where it is nearer in its own widths
    nk=j['n'];arms=[];half=np.interp(Y,[nk[1],nk[1]+40,j['hip'],675],[0.30*w*.6,abs(j['R'][0][0]-j['L'][0][0])*.5-14,abs(j['R'][0][0]-j['L'][0][0])*.5-10,400]);core=np.abs(X-(j['R'][0][0]+j['L'][0][0])/2)/half
    head=body&((Y<j['t'])|((Y<nk[1])&(np.abs(X-nk[0])<j['hr'])))
    if who in('Saint','Sovereign'):ring=body&(Y<nk[1])&(np.abs(X-nk[0])>=j['hr']);body&=~(ring&(Y<j['R'][0][1]-22));head&=np.abs(X-nk[0])<j['hr']
    for s in 'RL':
        S,E,H_,ru,rf=j[s];d1,_=seg(P,S,E);end=np.array(H_)+(np.array(H_)-np.array(E))*(.35 if who not in('Shrimp','Squalaef','Keeper','Curseborn') else .2);d2,_=seg(P,E,end);q=np.minimum(d1/ru,d2/rf);side=(X<j['c']) if s=='R' else (X>j['c']);cross=(who in('Curseborn',))
        got=body&~head&(q<1.05)&((q<core*1.02)|(d2/rf<.95));got&=(side|cross)
        if s=='L' and cross:got&=~arms[0]
        if who=='Squalaef' and s=='L':got|=body&(X>205)&(Y>300)&(Y<480)
        if who=='Shrimp':got&=~((Y>400)&(X<60))
        if who=='Saint' and s=='L':got|=body&(X>268)&(Y>235)&(Y<375)
        if who=='Saint' and s=='R':got|=body&(X<128)&(Y>235)&(Y<345)
        n,l,st,_=cv2.connectedComponentsWithStats(got.astype(np.uint8));
        if n>1:got=l==(1+st[1:,4].argmax())
        arms.append(got)
    if j.get('twin')==2:j=dict(j);j['R']=[(2*j['c']-q[0],q[1]) for q in j['L'][:3]]+j['L'][3:]	# a raised arm is drawn too short, so the other one is used twice
    if j.get('twin')==3:j=dict(j);j['L']=[(2*j['c']-q[0],q[1]) for q in j['R'][:3]]+j['R'][3:]	# a hand hidden under crossed arms comes from the other side
    legs=[]
    for s in 'rl':
        A,K,F_,rw,y0=j[s];foot=np.array([[*F_]]);d,_=seg(P,A,K);d2,_=seg(P,K,F_);side=np.abs(X-np.interp(Y,[A[1],K[1],F_[1]],[A[0],K[0],F_[0]]))
        got=body&(Y>=y0)&((np.minimum(d,d2)<rw)|(Y>F_[1]-14));o=j['l' if s=='r' else 'r'];got&=np.abs(X-np.interp(Y,[A[1],K[1],F_[1]],[A[0],K[0],F_[0]]))<np.abs(X-np.interp(Y,[o[0][1],o[1][1],o[2][1]],[o[0][0],o[1][0],o[2][0]]));got&=~arms[0]&~arms[1];legs.append(got)
    allarm=arms[0]|arms[1];leg=legs[0]|legs[1];T0=body&~allarm&~head&~leg;T0=big(T0,220)
    # The chest goes on beneath the arms and the neck, and there it is painted in
    lo=min(j['R'][0][1],j['L'][0][1]);sh=[(j['R'][0][0]+4,j['R'][0][1]-6),(j['L'][0][0]-4,j['L'][0][1]-6)];fill=np.zeros((h,w),np.uint8);cv2.fillPoly(fill,[np.array([sh[0],(nk[0]-26,nk[1]-10),(nk[0]+26,nk[1]-10),sh[1],(int(sh[1][0]-6),j['hip']),(int(sh[0][0]+6),j['hip'])],np.int32)],1)
    tor=T0|((fill>0)&(body|(around(body,20))));tor=cv2.GaussianBlur(tor.astype(np.float32),(0,0),2)>.5;tor=big(tor,900);need=(tor&~T0)
    im2=np.where(cv2.resize((T0|head).astype(np.uint8),(w*2,h*2),interpolation=cv2.INTER_NEAREST)[...,None]>0,im1,spread(im1,cv2.resize((T0&(inner>0)).astype(np.uint8),(w*2,h*2),interpolation=cv2.INTER_NEAREST)>0));im2=heal(im2,cv2.resize(cv2.dilate(need.astype(np.uint8),np.ones((5,5),np.uint8)),(w*2,h*2),interpolation=cv2.INTER_NEAREST))
    # Legs reach up under the cloth
    full=[]
    for s,g_ in zip('rl',legs):
        A,K,F_,rw,y0=j[s];d,_=seg(P,(A[0],A[1]-6),K);up=(d<rw*.72)&(Y<y0+6);full.append(big(g_|up,200))
    P0=spread(im1,keep);legsrc=spread(im1,cv2.resize((leg&(inner>0)).astype(np.uint8),(w*2,h*2),interpolation=cv2.INTER_NEAREST)>0) if leg.any() else im1
    # The back of the head: the face gives way to whatever surrounds it
    P1=spread(im2,cv2.resize((tor|head).astype(np.uint8),(w*2,h*2),interpolation=cv2.INTER_NEAREST)>0)
    if j['f']:
        fx,fy,ra,rb=j['f'];e=np.zeros((h*2,w*2),np.uint8);cv2.ellipse(e,(fx*2,fy*2),(ra*2,rb*2),0,0,360,1,-1);hp=spread(im1,cv2.resize((head&(cv2.resize(e,(w,h))==0)).astype(np.uint8),(w*2,h*2),interpolation=cv2.INTER_NEAREST)>0);hb=heal(np.where(e[...,None]>0,hp,im1),e);hm=cv2.resize(cv2.dilate(head.astype(np.uint8),np.ones((5,5),np.uint8)),(w*2,h*2),interpolation=cv2.INTER_NEAREST)>0;hb=spread(hb,cv2.resize(head.astype(np.uint8),(w*2,h*2),interpolation=cv2.INTER_NEAREST)>0)
        row=nk[1]*2-24;P1[:row][hm[:row]]=hb[:row][hm[:row]]
    # The weapon, from the whole picture, laid upright beside the figure
    gx_,tx=np.array(j['grip'],float),np.array(j['tip'],float);ax=tx-gx_;Lw=np.linalg.norm(ax);ax/=Lw;side_=np.array([-ax[1],ax[0]]);wide=70 if who in('Keeper','Ape','Oracle') else 62 if who=='Shrimp' else 44 if who=='Saint' else 34;below={'Keeper':350,'Shrimp':345,'Squalaef':185,'Unbroken':72,'Villain':52,'Ape':60}.get(who,40);Hw=int(Lw+below+14);
    # wcrop maps (u right, v down) with the tip at the top
    M2=np.float32([[0,0,0],[0,0,0]]);org=(gx_+np.array([a,40])+ax*(Lw+7)-side_*wide);M2[:,0]=side_*2/2;M2[:,1]=-ax*2/2;M2[:,2]=org*2;wi=cv2.warpAffine(Up,M2,(wide*4,Hw*2),flags=cv2.INTER_CUBIC|cv2.WARP_INVERSE_MAP)
    gm=np.zeros((756,1344),np.uint8);fullm=FULL[r];ln=[([(x+a,y+40) for x,y in q[0]],q[1]) for q in j['w']]
    if who=='Shrimp':ln=ln+[([(562,335),(552,190)],10),([(550,165),(548,105)],46)]
    if who=='Oracle':ln=ln[:2]
    if who=='Lamplighter':ln=ln[2:3]
    if who=='Sovereign':ln=ln[:3];fullm=np.ones_like(fullm)
    if who=='Curseborn':ln=[]
    gm=strip((756,1344),ln,1,1)&(fullm>.45)
    if 'poly' in j:gm=np.zeros((756,1344),np.uint8);cv2.fillPoly(gm,[np.array(j['poly'],np.int32)+[a,40]],1)	# traced by hand where it crosses someone else
    wm=cv2.warpAffine(gm.astype(np.uint8)*255,np.float32([[M2[0,0],M2[0,1],org[0]],[M2[1,0],M2[1,1],org[1]]]),(wide*2,Hw),flags=cv2.INTER_LINEAR|cv2.WARP_INVERSE_MAP)>128
    wm=around(wm,6 if who!='Shrimp' else 3);wm=big(wm,160);ww=wide*2 if wm.any() else 0
    # One sheet: the figure, the figure without arms and with the back of the head, the legs' own cloth, the weapon
    CW,CH=150,330;tw=w*3+ww+CW
    if leg.any():	# above the hem the legs wear plain dark cloth of their own colour
        c_=np.median(im1[cv2.resize((leg&(inner>0)).astype(np.uint8),(w*2,h*2),interpolation=cv2.INTER_NEAREST)>0],0)*.6;Lm=cv2.resize((cv2.erode(leg.astype(np.uint8),np.ones((7,7),np.uint8))).astype(np.float32),(w*2,h*2));Lm=cv2.GaussianBlur(Lm,(0,0),3)[...,None];Lm=np.clip(Lm*2.2,0,1);nz=cv2.GaussianBlur(np.random.default_rng(i).standard_normal((h*2,w*2,1)).astype(np.float32),(0,0),2)[...,None]*1.2;low=np.interp(np.arange(h*2),[0,j['g']*2-90,j['g']*2-50],[0,0,1])[:,None,None];Lm=np.maximum(Lm,low);legsrc=np.clip(legsrc*Lm+c_*(1+nz)*(1-Lm),0,255).astype(np.uint8)
    th=max(h,Hw if ww else 0);sheet=np.zeros((th*2,tw*2,3),np.uint8);sheet[:h*2,:w*2]=P0;sheet[:h*2,w*2:w*4]=P1;sheet[:h*2,w*4:w*6]=legsrc;sheet[:CH*2,(w*3+ww)*2:]=weave(im1,BACK[who][0],CW*2,CH*2,i)
    if ww:sheet[:Hw*2,w*6:(w*3+ww)*2]=spread(wi,cv2.resize(wm.astype(np.uint8),(ww*2,Hw*2),interpolation=cv2.INTER_NEAREST)>0)
    U=lambda n:(lambda x,y:np.stack([(np.clip(x,0,w-1)+w*n+.5)/tw,(np.clip(y,0,h-1)+.5)/th],-1))
    # The picture's body, in centimetres: X toward us, Y to the fighter's right, Z up. The neck stands at 138 and the hips at 72
    giant=who=='Saint';NZ=243. if giant else 138.;HZ=118. if giant else 72.;NZ,HZ=(146.,91.) if who=='Curseborn' else (NZ,HZ);s=(j['g']-nk[1])/NZ
    def pos(x,y,z):zz=np.where(y>j['hip'],HZ*(j['g']-y)/(j['g']-j['hip']),HZ+(NZ-HZ)*(j['hip']-y)/(j['hip']-nk[1]));zz=np.where(y<nk[1],NZ+(nk[1]-y)/s,zz);return np.stack([z/s,(j['c']-x)/s,zz],-1)
    mid=lambda x,y:pos(np.float64(x),np.float64(y),np.float64(0));rel=D-cv2.GaussianBlur(D,(0,0),16);rel=rel/max(1e-6,np.abs(rel[cv2.erode(body.astype(np.uint8),np.ones((15,15)))>0]).max())*9;rel=np.clip(rel,-5,5)
    lum=cv2.GaussianBlur(cv2.resize(cv2.cvtColor(im1,cv2.COLOR_BGR2GRAY),(w,h),interpolation=cv2.INTER_AREA).astype(np.float32),(0,0),1.4);rel=rel+np.clip((lum-cv2.GaussianBlur(lum,(0,0),7))/60,-1,1)*1.1
    Q=Mesh();con=lambda n:(lambda x,y:(np.tile(np.array([[n,0]]),(len(x),1)),np.tile([[1.,0]],(len(x),1))))
    def two(a_,b_,A,K,F_,bl):
        def fn(x,y):
            p=np.stack([x,y],-1);u=np.array(K,float)-A;v=np.array(F_,float)-K;u/=np.linalg.norm(u);v/=np.linalg.norm(v);n=u+v if np.dot(u,v)>-.2 else v-u*0;n=n/max(.2,np.linalg.norm(n));dd=(p-np.array(K,float))@n;k_=np.clip(dd/bl*.5+.5,0,1);k_=k_*k_*(3-2*k_);return np.tile([[a_,b_]],(len(x),1)),np.stack([1-k_,k_],-1)
        return fn
    def cloth(x,y):
        k_=np.clip((y-j['hip'])/90,0,1)*.62
        if who=='Curseborn':
            up=np.clip((j['hip']-30-y)/60,0,1);i2=np.where(up>0,13,np.where(x<(j['r'][0][0]+j['l'][0][0])/2,11,12));w2=np.where(up>0,up,k_);return np.stack([np.zeros(len(x),int),i2],-1),np.stack([1-w2,w2],-1)
        return np.stack([np.zeros(len(x),int),np.where(x<(j['r'][0][0]+j['l'][0][0])/2,11,12)],-1),np.stack([1-k_,k_],-1)*np.array([1,1])
    def soft(x,y):
        i_,w_=cloth(x,y);m_=np.abs(x-(j['r'][0][0]+j['l'][0][0])/2);q=np.clip(m_/22,0,1);w_=w_.copy();w_[:,1]*=np.where(i_[:,1]==13,1,q);w_[:,0]=1-w_[:,1];return i_,w_
    wide_=abs(j['R'][0][0]-j['L'][0][0])
    Q.add(tor,lambda x,y:np.interp(y,[nk[1],nk[1]+60,j['hip'],675],[24,wide_*.34,wide_*.34,34]),.86,rel,U(1),U(1),soft,pos)
    Q.add(head,min(j['hr'],34),.98 if who!='Shrimp' else .7,rel,U(0),U(1),con(1),pos,share=j["f"] is None,g=4)
    for n,(sd_,g_) in enumerate(zip('RL',arms)):
        S,E,H_,ru,rf=j[sd_]
        if j.get('twin') and sd_==' LRL'[j['twin']]:
            o=sd_=='R';S,E,H_=j['L' if o else 'R'][:3];n0=len(Q.t);Q.add(arms[o],(ru+rf)/2,.92,rel,U(0),U(0),two(2 if o else 4,3 if o else 5,S,E,H_,14),lambda x,y,z:pos(2*j['c']-x,y,z),g=4);Q.t[n0:]=[q[:,::-1] for q in Q.t[n0:]];continue
        if g_.any():Q.add(g_,(ru+rf)/2,.92,rel,U(0),U(0),two(2+2*n,3+2*n,S,E,H_,14),pos,g=4)
    for n,(sd_,g_) in enumerate(zip('rl',full)):
        A,K,F_,rw,y0=j[sd_];ft=F_[1]
        def lp(x,y,z,ft=ft):return pos(x,y,np.where((y>ft-8)&(z>0),z*(1+1.6*np.clip((y-ft+8)/22,0,1)),z))
        if g_.any():Q.add(g_,rw*.8,.95,rel,U(2),U(2),two(6+2*n,7+2*n,A,K,F_,16) if not giant else soft,lp)
    # The back
    big_=NZ/138.;sz=float(mid(*j['R'][0])[2]);y1_,y2_=float(mid(*j['R'][0])[1]),float(mid(*j['L'][0])[1]);cy,hw_=(y1_+y2_)/2,abs(y1_-y2_)/2;dp=.27*wide_/s+1.5;hem=BACK[who][1]*big_;nu,nv=25,26;rg=np.random.default_rng(i);tat=np.convolve(rg.standard_normal(nu+4),[.3,.6,1,.6,.3],'valid')*3.2*big_
    u_,v_=np.meshgrid(np.linspace(-1,1,nu),np.linspace(0,1,nv));top=sz+7*big_-np.abs(u_)**2.2*7*big_;zz=top+(hem+tat[None]*1.-top)*v_;yy=cy+u_*hw_*(1.02+.14*v_);xx=-(dp*(1-.8*np.abs(u_)**3))*np.interp(v_,[0,.12,.5,1],[.62,1,1.02,1.35])-np.sin(u_*14+v_*1.3)*1.5*big_*np.clip(v_*1.6,0,1)
    k_=np.clip((v_-.42)/.58,0,1)*.6*np.clip(np.abs(u_)/.35,0,1);bb=np.zeros((nu*nv,2),int);bb[:,0]=13 if who=='Curseborn' else 0;bb[:,1]=np.where(yy.ravel()>cy,11,12);ix=np.arange(nu*nv).reshape(nv,nu);a_,b_,c_,e_=[q.ravel() for q in(ix[:-1,:-1],ix[:-1,1:],ix[1:,:-1],ix[1:,1:])];tt=np.concatenate([np.stack([a_,c_,b_],1),np.stack([b_,c_,e_],1)])
    P_=np.stack([xx.ravel(),yy.ravel(),zz.ravel()],-1)
    for sgn in(0,1):Q.p.append(P_+np.array([sgn*.5,0,0]));Q.uv.append(np.stack([(w*3+ww+2+(u_.ravel()*.5+.5)*(CW-4))/tw,(2+v_.ravel()*(CH-4))/th],-1));Q.b.append(bb);Q.w.append(np.stack([1-k_.ravel(),k_.ravel()],-1));Q.t.append((tt if sgn else tt[:,::-1])+Q.n);Q.n+=nu*nv
    if ww:
        H1,W1_=wm.shape;v0=Lw+7;wr=np.zeros((H1,W1_),np.float32);wl=cv2.GaussianBlur(cv2.resize(cv2.cvtColor(wi,cv2.COLOR_BGR2GRAY),(W1_,H1),interpolation=cv2.INTER_AREA).astype(np.float32),(0,0),1.2);wr=np.clip((wl-cv2.GaussianBlur(wl,(0,0),6))/60,-1,1)*.9
        fat={'Keeper':60,'Ape':40,'Oracle':52}.get(who,8);Wp=lambda x,y,z:np.stack([(v0-y)/s,(x-wide)/s,z/s],-1);uv=lambda x,y:np.stack([(np.clip(x,0,W1_-1)+w*3+.5)/tw,(np.clip(y,0,H1-1)+.5)/th],-1);Q.add(wm,fat,.96 if fat>8 else .42,wr,uv,uv,con(10),Wp,g=4)
    # Where each bone's own space lies in the picture's body
    B=[np.eye(4) for _ in range(14)];B[1]=shift([-1 if not giant else -4,0,-NZ]);info=dict(name=who,s=s,sh=[],hp=[])
    if who=='Curseborn':
        B[0]=shift([0,0,-91]);B[13]=shift([0,0,-139]);B[2]=frame(j['R'][0],j['R'][1],28,'up',mid,s);B[3]=frame(j['R'][1],j['R'][2],24,'up',mid,s);B[4]=frame(j['L'][0],j['L'][1],28,'up',mid,s);B[5]=frame(j['L'][1],j['L'][2],24,'up',mid,s)
        for n,q in((6,'r'),(8,'l')):A,K,F_=j[q][:3];B[n]=frame(A,K,43,'up',mid,s);B[n+1]=frame(K,(F_[0],j['g']),47,'up',mid,s)
        B[1]=shift([0,0,-NZ])
    else:
        X1={'Lamplighter':(19,19),'Saint':(48,44)}.get(who);Long={'Unbroken':37,'Zenks':37,'Shrimp':37,'Squalaef':40,'Ranger':38,'Deprived':38,'Keeper':42,'Villain':40,'Ape':50,'Oracle':38,'Sovereign':40,'King':40}.get(who,38)
        far=lambda q,k_:tuple(np.array(q[1])+(np.array(q[2])-np.array(q[1]))*k_)
        if X1:
            for n,q in((2,'R'),(4,'L')):B[n]=frame(j[q][0],j[q][1],X1[0],'out',mid,s);B[n+1]=shift([X1[0],0,0])@frame(j[q][1],j[q][2],X1[1],'out',mid,s)
        else:
            B[2]=frame(j['R'][0],j['R'][1],Long/2,'out',mid,s);B[3]=frame(j['R'][1],j['R'][2],Long/2,'out',mid,s);up={'Zenks':30,'Shrimp':25,'Oracle':25,'Ape':40,'Ranger':28,'Deprived':28}.get(who,29);B[4]=frame(j['L'][0],j['L'][1],up,'down',mid,s);B[5]=frame(j['L'][1],j['L'][2],30 if who!='Ape' else 44,'down',mid,s)
        for n,q in((6,'r'),(8,'l')):A,K,F_=j[q][:3];B[n]=frame((A[0],j['hip']),K,36,'down',mid,s);B[n+1]=frame(K,(F_[0],j['g']),35,'down',mid,s)
        info['grip']=(96 if giant else Long+2)
    hy=[float(mid(*j[q][0])[1]) for q in 'rl'];info['hp']=hy;info['sh']=[float(mid(*j[q][0])[1]) for q in 'RL'];info['shz']=[float(mid(*j[q][0])[2]) for q in 'RL']
    B[10]=shift([info.get('grip',0),0,0]);B[11]=shift([0,-hy[0],-HZ]);B[12]=shift([0,-hy[1],-HZ])
    if who=='Curseborn':
        F=np.diag([1.,-1,-1,1]);B[11]=F@B[11];B[12]=F@B[12]
    p=np.concatenate(Q.p);uv=np.concatenate(Q.uv);bi=np.concatenate(Q.b);bw=np.concatenate(Q.w);t=np.concatenate(Q.t);vol=len(p);info.update(v=vol,i=int(t.size),bones=[np.round(b_.T.ravel(),5).tolist() for b_ in B])
    raw=np.round(p*50).astype('<i2').tobytes()+np.round(uv*65535).astype('<u2').tobytes()+bi.astype('u1').tobytes()+np.round(bw*255).astype('u1').tobytes()+t.astype('<u2').tobytes();raw=gzip.compress(raw,9);open(f'{out}/{who}.bin','wb').write(raw);json.dump(info,open(f'{out}/{who}.json','w'))
    cv2.imwrite(f'{out}/{who}.webp',sheet,[cv2.IMWRITE_WEBP_QUALITY,84])
    view=np.zeros((h,w*2,3),np.uint8);col=[(80,80,200),(200,80,80),(60,200,60),(200,200,60),(200,60,200),(120,120,120)]
    for q,c_ in zip([tor,arms[0],arms[1],full[0],full[1],head],col):view[:,:w][q]=(cv2.resize(im1,(w,h))[q]*.55+np.array(c_)*.45)
    view[:,w:]=cv2.resize(P1,(w,h))*np.repeat((tor|head)[...,None],3,2);cv2.imwrite(f'{art}/out/{i:02}_v.jpg',view);print(who,vol,t.size//3,len(raw)//1024,'KB',flush=True)
FULL={}
for r in(1,2,3):
    f=np.zeros((756,1344))
    for k in range(5):
        a=max(0,CX[r][k]-HW[r][k]);q=cv2.imread(f'{art}/out/{(r-1)*5+k:02}_m.png',0)/255.;f[40:715,a:a+q.shape[1]]=np.maximum(f[40:715,a:a+q.shape[1]],q)
    FULL[r]=f
for i in([int(q) for q in sys.argv[3:]] or range(15)):build(i)
