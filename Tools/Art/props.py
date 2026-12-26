# Turns things in the world pictures into models with a front and a back. Usage: props.py <art folder> <out folder> [name ...]
import cv2,gzip,json,os,sys,numpy as np
art,out=sys.argv[1:3]
# world, box, fat (how deep it bulges), relief (how much of the picture's depth it keeps), how sure the cut must be; then a hand-drawn outline, added (+) or used alone
P={'bell':(1,(665,160,860,350),70,4,.35),'window':(1,None,0,0,0),'fire':(3,(785,515,905,672),5,2,.4,'=',[(790,664),(800,652),(822,642),(838,640),(848,560),(845,522),(866,519),(866,560),(853,600),(850,640),(866,642),(890,652),(903,664),(850,668)]),
'shrine':(2,(195,300,335,480),30,14,.3),'saint':(2,(325,410,420,660),26,6,.4,'+',[(331,574),(400,572),(404,648),(330,652)]),'lantern':(2,(1075,200,1135,340),16,2,.4),
'wreck':(2,(935,300,1240,500),8,8,.2),'coral':(2,(1190,580,1344,756),16,6,9,'=',[(1196,750),(1212,690),(1202,628),(1222,650),(1236,588),(1250,640),(1262,606),(1270,650),(1290,640),(1300,672),(1330,676),(1340,752)]),
'ship':(2,(360,20,660,360),10,8,.3),'altar':(3,(740,170,970,560),14,16,.16),'mummy':(3,(1015,545,1245,725),26,10,.3),'candles':(3,(1190,660,1320,756),16,4,.12),
'king':(4,(20,215,210,610),34,8,.3,'+',[(40,520),(196,515),(192,598),(36,604)]),'throne':(4,(710,350,920,555),10,26,9,'=',[(716,482),(752,420),(782,378),(806,400),(826,360),(848,398),(880,388),(912,440),(916,488),(944,548),(712,550)]),
'organ':(4,(735,195,925,412),8,14,9,'=',[(738,240),(748,226),(778,300),(812,268),(830,232),(852,270),(886,290),(900,206),(918,250),(918,400),(738,400)]),
'crystal':(4,(1215,450,1344,730),16,14,9,'=',[(1218,640),(1232,618),(1262,660),(1254,614),(1280,580),(1262,530),(1300,556),(1304,470),(1322,456),(1343,520),(1343,726),(1240,712)]),
'brazier':(4,(1100,450,1180,605),16,3,.3),'banner':(4,(278,30,335,270),3,3,9,'=',[(289,38),(329,72),(322,250),(304,262),(290,228),(284,232)]),'rose':(4,None,0,0,0),'lancet':(4,None,0,0,0),
'gorilla':(5,(95,190,240,425),40,12,.3),'lion':(5,(785,80,1030,400),22,26,.14,'+',[(790,186),(840,188),(850,150),(970,150),(966,176),(1022,178),(1022,366),(790,360)]),'cage':(5,(230,190,305,340),24,3,.3),'mace':(5,(1155,310,1250,390),32,3,.35),'table':(5,(935,460,1190,610),12,20,.2),
'saloon':(6,(155,360,380,540),8,26,.2,'+',[(165,412),(252,400),(256,382),(300,370),(334,386),(336,404),(374,468),(368,528),(196,532),(162,520)]),'house':(6,(1140,280,1344,585),10,28,.25),'house2':(6,(0,280,205,600),10,28,.2),'clock':(6,(335,285,405,470),18,6,.3),
'lamp':(6,(1105,440,1145,560),5,1,9,'=',[(1116,452),(1124,446),(1133,452),(1130,474),(1127,480),(1129,556),(1120,556),(1122,480),(1118,474)]),'fence':(6,(0,595,210,700),5,2,9,'=',[(0,656),(58,642),(58,616),(82,614),(84,634),(178,616),(180,606),(198,606),(198,684),(180,686),(178,668),(84,680),(84,698),(60,698),(58,684),(0,694)])}
FLAT={'window':(1,[(157,216),(243,216),(215,476),(131,476)],(220,660)),'rose':(4,[(787,158),(886,158),(886,257),(787,257)],(400,400)),'lancet':(4,[(704,170),(753,176),(753,300),(704,300)],(200,520))}
def src(n):
    p=f'{art}/up/world{n}.png'
    if os.path.exists(p):return cv2.imread(p)
    a=cv2.imread(f'{art}/pics/world{n}.png')[:756];return cv2.resize(a,None,fx=2,fy=2,interpolation=cv2.INTER_LANCZOS4)
def spread(im,m):
    _,l=cv2.distanceTransformWithLabels((~m).astype(np.uint8),cv2.DIST_L2,5,labelType=cv2.DIST_LABEL_PIXEL);v=np.zeros((l.max()+1,3),im.dtype);v[l[m]]=im[m];return v[l]
_da=None
def depth(im):
    global _da
    if _da is None:
        import onnxruntime as rt;o=rt.SessionOptions();o.intra_op_num_threads=2;_da=rt.InferenceSession(art+'/models/da.onnx',o)
    x=((cv2.resize(im,(518,518),interpolation=cv2.INTER_CUBIC)[:,:,::-1]/255.-[.485,.456,.406])/[.229,.224,.225]).astype(np.float32).transpose(2,0,1)[None];return cv2.resize(np.squeeze(_da.run(None,{_da.get_inputs()[0].name:x})[0]),im.shape[1::-1])
def main(n):
    if n in FLAT:
        w,q,(tw,th)=FLAT[n];im=cv2.warpPerspective(src(w),cv2.getPerspectiveTransform(np.float32(q)*2,np.float32([(0,0),(tw,0),(tw,th),(0,th)])),(tw,th),flags=cv2.INTER_CUBIC);cv2.imwrite(f'{out}/{n}.webp',im,[cv2.IMWRITE_WEBP_QUALITY,82]);json.dump(dict(flat=1,w=tw,h=th),open(f'{out}/{n}.json','w'));return
    w,(x0,y0,x1,y1),fat,rel,sure=P[n][:5];U=src(w)[y0*2:y1*2,x0*2:x1*2];H,Wd=y1-y0,x1-x0;im=cv2.resize(U,(Wd,H),interpolation=cv2.INTER_AREA);m=np.zeros((H,Wd),np.float32)
    if sure<1:m=cv2.imread(f'{art}/out/p_{n}.png',0)/255.;m=cv2.resize(m,(Wd,H)) if m.shape!=(H,Wd) else m
    m=m>sure
    if len(P[n])>5:
        g=np.zeros((H,Wd),np.uint8);cv2.fillPoly(g,[np.array(P[n][6],np.int32)-[x0,y0]],1);m=(m|(g>0)) if P[n][5]=='+' else g>0
    m=cv2.GaussianBlur(cv2.morphologyEx(m.astype(np.uint8),cv2.MORPH_CLOSE,np.ones((3,3),np.uint8)).astype(np.float32),(0,0),.8)>.5;k,l,st,_=cv2.connectedComponentsWithStats(m.astype(np.uint8))
    for q in range(1,k):
        if st[q,4]<60:m[l==q]=False
    big=2.;M=cv2.resize(np.pad(m,4).astype(np.float32),None,fx=big,fy=big)>.5;sd=cv2.GaussianBlur(cv2.distanceTransform(M.astype(np.uint8),cv2.DIST_L2,5)-cv2.distanceTransform((~M).astype(np.uint8),cv2.DIST_L2,5),(0,0),1.);D=depth(im);a=D[m];D=(D-np.percentile(a,5))/max(1e-6,np.percentile(a,97)-np.percentile(a,5));D=cv2.copyMakeBorder(np.clip(D,0,1),4,4,4,4,cv2.BORDER_REPLICATE);D=cv2.resize(D,M.shape[1::-1]);L=cv2.resize(cv2.cvtColor(U,cv2.COLOR_BGR2GRAY),(Wd*2,H*2)).astype(np.float32);L=np.pad(L,8,'edge');L=np.clip((cv2.GaussianBlur(L,(0,0),2)-cv2.GaussianBlur(L,(0,0),12))/70,-1,1)
    g=max(3,int(round(np.sqrt(M.sum()/4200))));gy,gx=np.gradient(sd);ys,xs=np.arange(0,M.shape[0],g),np.arange(0,M.shape[1],g);X,Y=np.meshgrid(xs,ys);S=sd[Y,X];c=S>0;near=S>-g*1.45;c4=c[:-1,:-1].astype(int)+c[1:,:-1]+c[:-1,1:]+c[1:,1:];cell=(c4>=2)&near[:-1,:-1]&near[1:,:-1]&near[:-1,1:]&near[1:,1:];use=np.zeros(S.shape,bool)
    for dy in(0,1):
        for dx in(0,1):use[dy:S.shape[0]-1+dy,dx:S.shape[1]-1+dx]|=cell
    px,py=X[use].astype(float),Y[use].astype(float);at=lambda q:q[np.clip(py.round().astype(int),0,M.shape[0]-1),np.clip(px.round().astype(int),0,M.shape[1]-1)]
    for _ in range(4):s0,a,b=at(sd),at(gx),at(gy);o=s0<.4;q=np.hypot(a,b)+1e-3;px[o]-=(s0*a/q)[o];py[o]-=(s0*b/q)[o]
    d=np.maximum(at(sd),0)/2;t=np.sqrt(np.maximum(np.minimum(d,fat)*(2*fat-np.minimum(d,fat)),0))*.9;k=np.clip(d/5,0,1);z=t+(rel*at(D)+at(L)*1.1)*k;zb=-t*.9-(at(L)*.6)*k;x,y=px/2-4,py/2-4;idx=-np.ones(S.shape,int);idx[use]=np.arange(len(px));N=len(px);edge=d<.5
    b2=np.where(edge,np.arange(N),N+np.cumsum(~edge)-1);p=np.concatenate([np.stack([x-Wd/2,H-y,z],-1),np.stack([x-Wd/2,H-y,zb],-1)[~edge]]);uv=np.stack([(x+.5)/Wd,(y+.5)/H],-1);uv=np.clip(np.concatenate([uv,uv[~edge]]),0,1);A,B,C,E=[q[cell] for q in(idx[:-1,:-1],idx[:-1,1:],idx[1:,:-1],idx[1:,1:])];f=np.concatenate([np.stack([A,C,B],1),np.stack([B,C,E],1)]);t_=np.concatenate([f,b2[f][:,::-1]])
    low=p[:,1].min();p[:,1]-=low;er=cv2.resize(cv2.erode(m.astype(np.uint8),np.ones((3,3),np.uint8)),(Wd*2,H*2),interpolation=cv2.INTER_NEAREST)>0;cv2.imwrite(f'{out}/{n}.webp',spread(U,er),[cv2.IMWRITE_WEBP_QUALITY,80])
    raw=np.round(p*20).astype('<i2').tobytes()+np.round(uv*65535).astype('<u2').tobytes()+t_.astype('<u2').tobytes();open(f'{out}/{n}.bin','wb').write(gzip.compress(raw,9));json.dump(dict(v=len(p),i=int(t_.size),w=Wd,h=float(p[:,1].max())),open(f'{out}/{n}.json','w'));print(n,len(p),(os.path.getsize(f'{out}/{n}.webp')+os.path.getsize(f'{out}/{n}.bin'))//1024,flush=True)
os.makedirs(out,exist_ok=True)
for n in sys.argv[3:] or P:main(n)
