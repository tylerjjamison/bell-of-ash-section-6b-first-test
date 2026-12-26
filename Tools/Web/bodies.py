# Makes the light copies of the Blender fighters that the page carries: fewer triangles, smaller pictures, and the joints body.js needs.
# Usage (with Blender's bpy): bodies.py make <folder of .blend files> <Art/Models> <name>
# and, to put them in the page:  bodies.py pack <Art/Models> bodies.json
import base64,glob,gzip,json,os,sys
if sys.argv[1]=='pack':
	import csv,numpy as np
	o={};E=lambda q:base64.b64encode(q).decode();B=lambda f:E(open(f,'rb').read());SHAPE={r['---']:r for r in csv.DictReader(open(sys.argv[2]+'/Proportions.csv'))}
	# How long each fighter's arms and legs are and how big the head is, against the model as built. Numbers come from Proportions.csv
	def shape(J,raw,r):
		v=J['v'];b=J['bones'];A=lambda q:np.array(q,float);old=[A(x[2]) for x in b];new=[None]*len(b);names=[x[0] for x in b];M=[]
		for i,(n,up,h,*_) in enumerate(b):
			k=float(r[{'upperarm':'UpperArm','forearm':'Forearm','thigh':'Thigh','shin':'Shin','head':'Head'}[n.split('.')[0].rstrip('2')]]) if n.split('.')[0].rstrip('2') in('upperarm','forearm','thigh','shin','head') else 1
			m=np.eye(3)*(k if n=='head' or n.startswith('feeler') else 1)
			if n.startswith('feeler'):m=np.eye(3)*float(r['Head'])
			if k!=1 and n!='head':	# only along the limb
				c=n.replace('upperarm','forearm') if 'upperarm' in n else n.replace('forearm','hand') if 'forearm' in n else n.replace('thigh','shin') if 'thigh' in n else n.replace('shin','foot')
				d=A(b[names.index(c)][2])-old[i];d/=np.linalg.norm(d);m=m+np.outer(d,d)*(k-1)
			if n.startswith('sway'):m[1,1]=(float(r['Thigh'])+float(r['Shin']))/2	# the cloth keeps up with the legs
			M.append(m);new[i]=A(h) if up<0 else new[up]+M[up]@(old[i]-old[up])
		f=names.index('foot.L');new=[q+[0,old[f][1]-new[f][1],0] for q in new];new[0]=old[0]
		P=np.frombuffer(raw,'<i2',v*3).reshape(3,v).T/32767*J['box'];at=v*6+v*4+J['i']*2+v*3;I=np.frombuffer(raw,'u1',v*4,at).reshape(4,v).T;K=np.frombuffer(raw,'u1',v*4,at+v*4).reshape(4,v).T/255;Q=np.zeros((v,3))
		for i in range(len(b)):
			w=(K*(I==i)).sum(1);on=w>0;Q[on]+=w[on,None]*((P[on]-old[i])@M[i].T+new[i])
		J['box']=float(np.abs(Q).max()*1.001)
		for i,x in enumerate(b):x[3]=[round(float(q),4) for q in M[i]@(A(x[3])-old[i])+new[i]];x[2]=[round(float(q),4) for q in new[i]]
		return np.round(Q/J['box']*32767).astype('<i2').T.tobytes()+raw[v*6:]
	for f in sorted(glob.glob(sys.argv[2]+'/*.json')):
		b=f[:-5];J=json.load(open(f));raw=gzip.decompress(open(b+'.bin','rb').read());raw=shape(J,raw,SHAPE[J['name']]);o[os.path.basename(b)]=dict(j=J,b=E(gzip.compress(raw)),t=B(b+'_color.webp'),n=B(b+'_normal.webp'),a=B(b+'_aux.webp'))
	json.dump(o,open(sys.argv[3],'w'));print(len(o),'bodies,',os.path.getsize(sys.argv[3])//1024,'KB');sys.exit()
import bpy,numpy as np
from mathutils import Vector as V
from mathutils.kdtree import KDTree
from PIL import Image
src,out,name=sys.argv[2:5];TRIS=int(os.environ.get('TRIS',16000));SIZE=1024;os.makedirs(out,exist_ok=True)
bpy.ops.wm.open_mainfile(filepath=f'{src}/{name}.blend')
B=next(o for o in bpy.data.objects if o.type=='MESH');R=next(o for o in bpy.data.objects if o.type=='ARMATURE')
# Blender (ahead, left, up) in metres to the page (right, up, back)
P=lambda a:np.stack([-a[...,1],a[...,2],-a[...,0]],-1)
def get(c,k,n,t=np.float32): a=np.empty(len(c)*n,t);c.foreach_get(k,a);return a.reshape(-1,n) if n>1 else a
# ---------- Pictures ----------
def pic(kind):
	i=bpy.data.images.get(f'{name}_{kind}')
	if not i:return None
	w,h=i.size;a=np.empty(w*h*4,np.float32);i.pixels.foreach_get(a);a=a.reshape(h,w,4)[::-1,:,:3];k=w//SIZE;return a.reshape(h//k,k,w//k,k,3).mean((1,3)) if k>1 else a
C,O,N,G=pic('Color'),pic('ORM'),pic('Normal'),pic('Glow')
g=np.zeros(C.shape[:2]) if G is None else np.clip(G.max(-1)*1.15,0,1)
if G is not None:C=C*(1-g[...,None])+G/np.maximum(G.max(-1,keepdims=True),.01)*g[...,None]
save=lambda a,n,q:Image.fromarray((np.clip(a,0,1)*255+.5).astype('u1')).save(f'{out}/{name}_{n}.webp',quality=q,method=6)
save(C,'color',84);save(N,'normal',82);X=np.stack([g,O[...,1],O[...,2]],-1);save(X.reshape(SIZE//2,2,SIZE//2,2,3).mean((1,3)),'aux',80)
# ---------- Shape ----------
M=B.data;M.calc_loop_triangles();n0=len(M.loop_triangles);kd=None
fine=P(get(M.vertices,'co',3));fn=P(get(M.corner_normals,'vector',3));vi=get(M.loops,'vertex_index',1,np.int32)
B.modifiers.clear();m=B.modifiers.new('Less','DECIMATE');m.ratio=min(1,TRIS/n0);m.use_collapse_triangulate=True;bpy.context.view_layer.objects.active=B;B.select_set(True)
if B.animation_data:B.animation_data_clear()
bpy.ops.object.modifier_apply(modifier='Less');M=B.data;M.calc_loop_triangles()
co=P(get(M.vertices,'co',3));cn=P(get(M.corner_normals,'vector',3));lv=get(M.loops,'vertex_index',1,np.int32);uv=get(M.uv_layers[0].data,'uv',2);uv[:,1]=1-uv[:,1];tri=get(M.loop_triangles,'loops',3,np.int32)
fa=np.cross(co[lv[tri[:,1]]]-co[lv[tri[:,0]]],co[lv[tri[:,2]]]-co[lv[tri[:,0]]]);fl=np.linalg.norm(fa,axis=1);tri=tri[fl>1e-9];fa=(fa[fl>1e-9].T/fl[fl>1e-9]).T
# The fine shape's own shading, where it faces the same way
kd=KDTree(len(fine));[kd.insert(p,i) for i,p in enumerate(fine)];kd.balance();by=[[] for _ in fine]
for l,v in enumerate(vi):by[v].append(l)
near=[[i for _,i,d in kd.find_n(p,4) if d<.004] for p in co]
for t,f in zip(tri,fa):
	for l in t:
		c=[fn[q] for i in near[lv[l]] for q in by[i]]
		if c:
			c=np.array(c);d=c@f;c=c[d>max(.35,d.max()-.25)]
			if len(c):s=c.sum(0);cn[l]=s/np.linalg.norm(s)
# ---------- Joints ----------
bones=list(R.data.bones);idx={b.name:i for i,b in enumerate(bones)};gi=[idx.get(q.name,0) for q in B.vertex_groups];W=np.zeros((len(co),4));I=np.zeros((len(co),4),int)
for v in M.vertices:
	q=sorted(((x.weight,gi[x.group]) for x in v.groups),reverse=True)[:4];s=sum(w for w,_ in q)
	for k,(w,i) in enumerate(q):W[v.index,k]=w/s;I[v.index,k]=i
p=lambda v:[round(float(x),4) for x in P(np.array(v))];main=I[:,0];J=dict(bones=[[b.name,idx[b.parent.name] if b.parent else -1,p(b.head_local),p(b.tail_local)] for b in bones],weapons={})
for b in bones:
	if not b.name.startswith('weapon'):continue
	d=(b.tail_local-b.head_local).normalized();f=d.cross(V((1,0,0)));up=V((0,1,0)) if abs(d.z)>.97 or name=='Asheladd' else V((0,0,1)) if abs(d.x)>.75 or name=='Fourswarm' else f if f.z>0 else -f
	z=(up-d*up.dot(d)).normalized();q=co[main==idx[b.name]];a=(q-np.array(p(b.head_local)))@np.array(p(d));J['weapons'][b.name]=dict(d=p(d),e=p(z),lo=round(float(a.min()),3),hi=round(float(a.max()),3))
# How far each sole reaches ahead and behind its ankle
for s in 'LR':q=co[(main==idx['foot.'+s])&(co[:,1]<.05)]-np.array(p(R.data.bones['foot.'+s].head_local));J.setdefault('soles',[]).append([round(float(x),3) for x in(q[:,2].min(),q[:,2].max(),q[:,1].min())])
# ---------- Out ----------
raw=np.concatenate([lv[tri.ravel()][:,None],np.round(uv[tri.ravel()]*65535).clip(0,65535),np.round(cn[tri.ravel()]*127)],1).astype(np.int64)
u,ix=np.unique(raw,axis=0,return_inverse=True);first=np.full(len(u),1<<40);ix=ix.ravel();np.minimum.at(first,ix,np.arange(len(ix)));o=np.argsort(first);r=np.empty_like(o);r[o]=np.arange(len(o));u=u[o];ix=r[ix];v=u[:,0]
w=np.round(W[v]*255).astype(int);w[:,0]+=255-w.sum(1);box=np.abs(co).max()*1.001;assert len(u)<65536
J.update(name=name,v=len(u),i=len(ix),box=float(box),lit=bool(G is not None))
open(f'{out}/{name}.bin','wb').write(gzip.compress(b''.join([np.round(co[v]/box*32767).astype('<i2').T.tobytes(),u[:,1:3].astype('<u2').T.tobytes(),ix.astype('<u2').tobytes(),u[:,3:6].astype('i1').T.tobytes(),I[v].astype('u1').T.tobytes(),w.astype('u1').T.tobytes()]),9))
json.dump(J,open(f'{out}/{name}.json','w'))
print('MADE',name,n0,'->',len(ix)//3,'triangles,',len(u),'points,',{e:os.path.getsize(f'{out}/{name}{e}')//1024 for e in('.bin','_color.webp','_normal.webp','_aux.webp')},{k:(x['lo'],x['hi']) for k,x in J['weapons'].items()},flush=True)
