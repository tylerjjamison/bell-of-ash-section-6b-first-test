// The fighters made in Blender (Tools/Blender), packed by bodies.py. The game's own joints say where hands, feet and weapon go, and each body bends to match with its own arms and legs
import*as T from'three';
let pack={};const made={};
export const load=p=>{pack=p||{};return Object.keys(pack).length};
export const has=n=>!!pack[n];
const bytes=s=>Uint8Array.from(atob(s),c=>c.charCodeAt(0));
const [FIXED,HEAD,LEG,ARM,BONE,GRIP,SHIN,SLEEVE,OFF,ELBOW,FLY]=[0,1,2,4,9,10,12,13,14,15,17];
// What stays of the old shape: the Curseborn's rope and its dart
export const keeps=(rig,n)=>{const[k,i]=rig.joints[n];return k==BONE&&i>=11};
const V=(x=0,y=0,z=0)=>new T.Vector3(x,y,z),Q=()=>new T.Quaternion(),clamp=(x,a,b)=>Math.min(b,Math.max(a,x)),UP=V(0,1,0);
// Stands in until the real one has been unpacked
const blank=()=>{const g=new T.BufferGeometry(),f=(n,k,A=Float32Array)=>g.setAttribute(n,new T.BufferAttribute(new A(3*k),k));f('position',3);f('normal',3);f('uv',2);f('skinIndex',4,Uint8Array);f('skinWeight',4);g.boundingSphere=new T.Sphere(V(),3);return g};
const picture=(s,color)=>{const t=new T.Texture();if(color)t.colorSpace=T.SRGBColorSpace;t.flipY=false;t.anisotropy=8;t.generateMipmaps=true;t.minFilter=T.LinearMipmapLinearFilter;return[t,async()=>{t.image=await createImageBitmap(new Blob([bytes(s)],{type:'image/webp'}),{colorSpaceConversion:'none',premultiplyAlpha:'none'});t.needsUpdate=true}]};
// A turn that lays one direction, and what is beside it, on another pair
const bA=new T.Matrix4(),bx=V(),by=V(),bz=V();
const frame=(q,d,p)=>{by.copy(d).normalize();bz.copy(p).addScaledVector(by,-p.dot(by));if(bz.lengthSq()<1e-8)bz.set(by.y,by.z,by.x).addScaledVector(by,-(by.y*by.x+by.z*by.y+by.x*by.z));bz.normalize();bx.crossVectors(by,bz);return q.setFromRotationMatrix(bA.makeBasis(bx,by,bz))};
export function make(who,name,rig,ahead,AHEAD){
 const p=pack[name],J=p.j,R=rig.joints,N=J.bones.length,ix={};J.bones.forEach((b,i)=>ix[b[0]]=i);
 const rest=J.bones.map(b=>V(...b[2])),up=J.bones.map(b=>b[1]),find=(k,i=0)=>R.findIndex(r=>r[0]==k&&r[1]==i),jointed=find(BONE)>=0;
 const nBody=jointed?find(BONE,0):R.findIndex(r=>r[0]==FIXED&&r[1]==1&&r[2]<0),nHead=jointed?find(BONE,2):find(HEAD),neck=rest[ix.head].y,headAt=jointed?1.46:R[nHead][5]/100;
 const S=headAt/neck,crouch=jointed?.91:0;	// this body's size beside the game's
 // ---------- What it looks like ----------
 const bones=J.bones.map(()=>{const b=new T.Bone();b.matrixAutoUpdate=b.matrixWorldAutoUpdate=false;return b}),[map,m1]=picture(p.t,true),[normalMap,m2]=picture(p.n),[aux,m3]=picture(p.a);
 const u={uZ:ahead,uR:{value:new T.Vector3(1,.46,.24).multiplyScalar(.07)},uF:{value:new T.Color()},uT:{value:new T.Vector4()}},m=new T.MeshStandardMaterial({map,normalMap,roughnessMap:aux,metalnessMap:aux,roughness:1,metalness:.85,normalScale:new T.Vector2(1,-1),envMapIntensity:1.5});m.userData.u=u;
 m.onBeforeCompile=h=>{Object.assign(h.uniforms,u);h.vertexShader='uniform float uZ;\n'+h.vertexShader.replace('#include <project_vertex>',AHEAD);
  h.fragmentShader='uniform vec3 uF,uR;uniform vec4 uT;vec3 own;\n'+h.fragmentShader.replace('#include <map_fragment>','#include <map_fragment>\nown=diffuseColor.rgb;diffuseColor.rgb=mix(own*1.35,uT.rgb,uT.a*.6);')
  .replace('#include <emissivemap_fragment>',`float lit=texture2D(roughnessMap,vRoughnessMapUv).r;float ri=pow(1.-clamp(dot(normal,normalize(vViewPosition)),0.,1.),3.);
  totalEmissiveRadiance+=own*(.07+lit*lit*3.2)+uR*ri*(.35+.65*max(normal.y,0.))+uF*pow(max(own.r,.02),.7)*.4;`)};m.customProgramCacheKey=()=>'body';
 const o=new T.SkinnedMesh(blank(),m);o.frustumCulled=false;o.castShadow=o.receiveShadow=true;o.matrixAutoUpdate=false;o.bindMode='detached';o.visible=false;o.userData.n=-1;o.boundingSphere=new T.Sphere(V(),3);o.bind(new T.Skeleton(bones,bones.map(()=>new T.Matrix4())),new T.Matrix4());
 const ready=(async()=>{const raw=await new Response(new Blob([bytes(p.b)]).stream().pipeThrough(new DecompressionStream('gzip'))).arrayBuffer(),v=J.v;let a=0;
  const take=(A,n)=>{const q=new A(raw.slice(a,a+n*A.BYTES_PER_ELEMENT));a+=q.byteLength;return q},turn=(q,k,Out,f=x=>x)=>{const w=new Out(v*k);for(let i=0;i<v;i++)for(let c=0;c<k;c++)w[i*k+c]=f(q[c*v+i]);return w};
  const g=new T.BufferGeometry(),set=(n,q,k,z)=>g.setAttribute(n,new T.BufferAttribute(q,k,z));
  set('position',turn(take(Int16Array,v*3),3,Float32Array,x=>x/32767*J.box),3);set('uv',turn(take(Uint16Array,v*2),2,Uint16Array),2,true);g.setIndex(new T.BufferAttribute(take(Uint16Array,J.i),1));set('normal',turn(take(Int8Array,v*3),3,Float32Array,x=>x/127),3);set('skinIndex',turn(take(Uint8Array,v*4),4,Uint8Array),4);set('skinWeight',turn(take(Uint8Array,v*4),4,Uint8Array),4,true);
  g.boundingSphere=new T.Sphere(V(),3);await Promise.all([m1(),m2(),m3()]);o.geometry=g;o.userData.ok=true})().catch(e=>console.error('body',name,e));
 // ---------- How it moves ----------
 const G=R.map(()=>new T.Matrix4()),seen=R.map(()=>false),turnOf=R.map(Q),rot=J.bones.map(Q),at=J.bones.map(()=>V()),done=J.bones.map(()=>false),t1=V(),t2=V(),t3=V(),t4=V(),qa=Q(),qb=Q(),qc=Q();let k=S;
 const dirRest=(a,b)=>rest[ix[b]].clone().sub(rest[ix[a]]);
 // Limbs: first joint, middle and end, how long each piece is, and which way they bend as built
 const limb=(a,b,c,back)=>{const A=dirRest(a,b),B=dirRest(b,c),W=A.clone().add(B),w=W.clone().normalize(),q=A.clone().addScaledVector(w,-A.dot(w));if(q.length()<.02)q.copy(back);return{a:ix[a],b:ix[b],c:ix[c],la:A.length(),lb:B.length(),qa:frame(Q(),A,q).invert(),qb:frame(Q(),B,q).invert()}};
 const legs=['L','R'].map(s=>limb('thigh.'+s,'shin.'+s,'foot.'+s,V(0,0,-1))),arm=s=>ix['upperarm.'+s]==null?null:limb('upperarm.'+s,'forearm.'+s,'hand.'+s,V(0,0,1));
 const put=(i,q,v)=>{rot[i].copy(q);at[i].copy(v);done[i]=true},on=(i,j,v)=>v.copy(rest[j]).sub(rest[i]).multiplyScalar(k).applyQuaternion(rot[i]).add(at[i]);
 // Bends a limb from where it starts so that its end is at W, with the middle pushed toward pole
 const wW=V(),wE=V(),wP=V(),reach=(L,start,W,pole)=>{const a=L.la*k,b=L.lb*k;wW.copy(W).sub(start);let d=wW.length();if(d<1e-5){wW.set(0,-1,0);d=1e-5}wW.divideScalar(d);d=clamp(d,Math.abs(a-b)*1.02+.02,(a+b)*.999);wP.copy(pole).addScaledVector(wW,-pole.dot(wW));if(wP.lengthSq()<1e-6)wP.set(wW.y,wW.z,wW.x).addScaledVector(wW,-(wW.y*wW.x+wW.z*wW.y+wW.x*wW.z));wP.normalize();
  const x=(a*a-b*b+d*d)/(2*d),h=Math.sqrt(Math.max(0,a*a-x*x));wE.copy(start).addScaledVector(wW,x).addScaledVector(wP,h);t4.copy(wE).sub(start);frame(qa,t4,wP).multiply(L.qa);put(L.a,qa,start);const end=wW.multiplyScalar(d).add(start);t4.copy(end).sub(wE);frame(qa,t4,wP).multiply(L.qb);put(L.b,qa,wE);at[L.c].copy(end);return end};
 const nLeg=[0,1].map(i=>jointed?find(BONE,i?9:7):find(LEG,i)),nShin=[0,1].map(i=>jointed?find(BONE,i?10:8):find(SHIN,i)),nArm=find(ARM),nGrip=find(GRIP),nFly=find(FLY),long=(nArm<0?.38:nGrip>=0?R[nGrip][3]/100:(R[find(SLEEVE)]?.[6]??38)/100);
 const lefty=name=='Lamplighter',W=J.weapons[lefty?'weapon2':'weapon'],nW=ix[lefty?'weapon2':'weapon'],hand=lefty?'L':'R';let gripRest=null,slide=0,wide=1,qWeapon=null;
 // Long staffs are held nearer the end, and every weapon ends where the game says its blow ends
 if(W&&!jointed){const want=rig.blade/100/(rig.tall||1)-long,hi=W.hi*S;if(nFly<0){slide=clamp(Math.max(want-hi,-W.lo*S-.6),0,Math.max(0,-W.lo*S-.45));wide=clamp(want/(hi+slide),.8,1.3)}gripRest=rest[nW].clone().addScaledVector(V(...W.d),-slide/S);qWeapon=frame(Q(),V(...W.d),V(...W.e)).invert()}
 const pairs=[['L',0,0],['L2',1,0],['R2',2,0]].concat(nFly>=0?[['R',2,0]]:[]).map(([s,i])=>[arm(s),find(OFF,i),find(ELBOW,i),s]).filter(q=>q[0]&&q[1]>=0&&q[2]>=0),armR=arm(hand),armL=arm('L'),armFree=arm(lefty?'R':'L'),nArm1=find(ARM,1);
 const sways=[60,120,162,198,240,300].map((d,i)=>[ix['sway'+i],V(-Math.sin(d*Math.PI/180),0,-Math.cos(d*Math.PI/180)),V()]).filter(q=>q[0]!=null),last=V(),lag=V();let clock=0,still=true,pace=0,stride=0;const walked=V(),way=V(0,0,-1),smooth=x=>x*x*(3-2*x);
 const bodyQ=Q(),hipQ=Q(),chestQ=Q(),inv=Q(),pole=V(),fwd=V(),hip=ix.body,chest=ix.chest,ONE=V(1,1,1),scaleOf=V(),pos=V(),mat=new T.Matrix4(),size=V();
 const local=(n,x,y,z,v)=>v.set(x,y,z).applyMatrix4(G[n]);
 return made[who]={o,ready,place(f,a,b){seen.fill(false);let turned=false;for(let i=a;i<b;i+=13){const n=f[i],M=G[n];if(n==999){hipQ.setFromRotationMatrix(mat.set(f[i+1],f[i+4],f[i+7],0,f[i+2],f[i+5],f[i+8],0,f[i+3],f[i+6],f[i+9],0,0,0,0,1));turned=true;continue}if(!M)continue;M.set(f[i+1],f[i+4],f[i+7],f[i+10],f[i+2],f[i+5],f[i+8],f[i+11],f[i+3],f[i+6],f[i+9],f[i+12],0,0,0,1);seen[n]=true}
   if(!seen[nBody])return;for(let i=0;i<R.length;i++)if(seen[i])turnOf[i].setFromRotationMatrix(mat.extractRotation(G[i]));
   done.fill(false);const bs=t1.setFromMatrixColumn(G[nBody],0).length();k=S*bs;clock=performance.now()/1000;
   // Trunk and head
   bodyQ.copy(turnOf[nBody]);chestQ.copy(jointed?turnOf[find(BONE,1)]:bodyQ);if(jointed)pos.setFromMatrixPosition(G[nBody]).add(t1.set(0,rest[hip].y*k-crouch*bs,0).applyQuaternion(bodyQ));else pos.copy(rest[hip]).multiplyScalar(S).applyMatrix4(G[nBody]);
   put(ix.root,bodyQ,t1.copy(rest[hip]).multiplyScalar(-k).applyQuaternion(bodyQ).add(pos));put(hip,bodyQ,pos);put(chest,chestQ,on(hip,chest,t1));put(ix.head,nHead>=0&&seen[nHead]?turnOf[nHead]:chestQ,on(chest,ix.head,t1));fwd.set(0,0,-1).applyQuaternion(bodyQ);if(turned)put(hip,hipQ,pos);
   t1.copy(pos).sub(walked);walked.copy(pos);t1.y=0;const gone=t1.length();if(gone<.5){pace+=(gone-pace)*.3;if(gone>.002){way.lerp(t1.divideScalar(gone),.3).normalize();stride+=gone/(1.25*bs)}}
   // Legs. The soles go where the game's soles are, and a foot near the floor lies flat on it
   for(const[i,L]of legs.entries()){const s=nShin[i],n=nLeg[i],start=on(hip,L.a,t2),foot=rest[L.c].y*k;if(n<0||!seen[n]){	// The game gives a gliding robe no legs, so these walk by the ground that has passed
     const u=((stride+i/2)%1+1)%1,go=clamp(pace*60/1.2,0,1),far=1.25*bs;t1.copy(way).multiplyScalar(go*far*(u<.5?.25-u:-.25+.5*smooth((u-.5)*2)));t3.copy(start).add(t1);t1.set(0,0,-1).applyQuaternion(bodyQ);t1.y=0;frame(qb,UP,t1);frame(qc,UP,t4.set(0,0,-1)).invert();qb.multiply(qc);t3.y=foot+(u<.5?0:go*.13*bs*Math.sin((u-.5)*2*Math.PI));reach(L,start.clone(),t3,fwd);put(L.c,qb,at[L.c]);continue}
    const low=s>=0&&seen[s]?s:n,end=low==n?-.73:-.37;if(jointed){qb.copy(turnOf[low]);local(low,0,.4,0,t3)}else{qb.copy(turnOf[low]);local(low,0,end,0,t3)}
    const gx=rest[L.a].x*S-(jointed?(i?.09:-.09):R[n][4]/100);t3.add(t1.set(gx*bs,0,0).applyQuaternion(bodyQ));
    if(jointed){t1.set(0,1,0).applyQuaternion(turnOf[low]).negate();frame(qb,t1,fwd);frame(qc,UP,t4.set(0,0,-1)).invert();qb.multiply(qc)}
    t1.set(0,0,-1).applyQuaternion(qb);const h=clamp(1-t3.y/.13,0,1)*clamp(t4.set(0,1,0).applyQuaternion(bodyQ).y*2-.8,0,1);if(h>0&&(t1.x||t1.z)){t1.y=0;frame(qc,UP,t1);qa.copy(frame(Q(),UP,t4.set(0,0,-1))).invert();qc.multiply(qa);qb.slerp(qc,h*.85)}
    t1.set(0,foot,0).applyQuaternion(qb);t3.add(t1);for(const z of[0,1]){t1.set(0,J.soles[i][2]*k,J.soles[i][z]*k).applyQuaternion(qb).add(t3);if(t1.y<0)t3.y-=t1.y}
    pole.set(0,0,-1).applyQuaternion(qb).lerp(fwd,.6);if(jointed)pole.copy(fwd);start.copy(on(hip,L.a,t2));reach(L,start.clone(),t3,pole);put(L.c,qb,at[L.c])}
   // Arms that hold no main weapon
   const free=(L,nU,nE,s)=>{on(chest,L.a,t2);t3.set(0,-1,0).applyQuaternion(turnOf[nU]).multiplyScalar(L.la*k).add(t2);t3.add(t1.set(0,-1,0).applyQuaternion(turnOf[nE]).multiplyScalar(L.lb*k));pole.set(0,0,1).applyQuaternion(turnOf[nU]);reach(L,t2.clone(),t3,pole);put(L.c,rot[L.b],at[L.c])};
   if(jointed)for(const s of['L','R']){const L=arm.cache?.[s]??((arm.cache??={})[s]=arm(s)),U=find(BONE,s=='L'?3:5),F=find(BONE,s=='L'?4:6);on(chest,L.a,t2);t3.set(0,1,0).applyQuaternion(turnOf[F]).multiplyScalar(.25*bs).add(t1.setFromMatrixPosition(G[F]));pole.setFromMatrixPosition(G[F]).sub(t1.setFromMatrixPosition(G[U]));reach(L,t2.clone(),t3,pole);put(L.c,rot[L.b],at[L.c])}
   else for(const q of pairs)free(...q);
   // The weapon, and the arm that goes with it
   if(!jointed&&nW!=null&&W){const n=nFly>=0?nFly:nArm;if(n>=0&&seen[n]){const g=nGrip>=0?nGrip:n;t1.set(0,0,-1).applyQuaternion(turnOf[g]);frame(qb,t1,t4.set(1,0,0).applyQuaternion(turnOf[g])).multiply(qWeapon);local(n,0,0,nFly>=0?0:-long,pos);if(lefty)pos.add(t1.set(-.4,0,0).applyQuaternion(bodyQ));
     if(nFly<0){const L=armR;on(chest,L.a,t2);pole.set(lefty?-.55:.55,-1,.35).applyQuaternion(chestQ);qc.copy(qb);
      for(let i=0;i<3;i++){t3.copy(rest[L.c]).sub(gripRest).multiplyScalar(k);t3.addScaledVector(t1.set(...W.d),-slide*bs);t3.applyQuaternion(qc).add(pos);reach(L,t2.clone(),t3,pole);qc.copy(rot[L.b]).slerp(qb,.55)}
      put(L.c,qc,at[L.c]);t3.copy(rest[nW]).sub(rest[L.c]).multiplyScalar(k).applyQuaternion(qc).add(at[L.c]);put(nW,qb,t3.addScaledVector(t1.set(...W.d).applyQuaternion(qb),slide*bs))}
     else put(nW,qb,pos)}}
   // An arm the game only raises: Vesna's lamp, Corvane's lantern
   if(nArm1>=0&&seen[nArm1]&&!pairs.length&&!jointed){const L=armFree;on(chest,L.a,t2);if(lefty){t3.set(.12,-1,-.1+.25*Math.sin(clock*1.6)*.3).applyQuaternion(chestQ)}else t3.set(0,0,-1).applyQuaternion(turnOf[nArm1]);t3.normalize().multiplyScalar((L.la+L.lb)*k*.96).add(t2);pole.set(lefty?.3:-.5,-.6,.7).applyQuaternion(chestQ);reach(L,t2.clone(),t3,pole);put(L.c,rot[L.b],at[L.c])}
   if(armL&&!done[armL.a]){const L=armL;put(L.a,chestQ,on(chest,L.a,t2))}
   // Cloth: pushed by the legs, left behind by a run
   t1.copy(at[hip]).sub(last);last.copy(at[hip]);if(still||t1.length()>.5)t1.set(0,0,0);still=false;lag.lerp(t1.multiplyScalar(-60),.18);inv.copy(bodyQ).invert();const drag=t2.copy(lag).applyQuaternion(inv);drag.y=0;
   for(const[i,d,s]of sways){let out=0;for(const L of legs){t1.copy(at[L.b]).sub(at[L.a]).applyQuaternion(inv).normalize();t1.y=0;out=Math.max(out,t1.dot(d)*(1-.35*(Math.sign(d.x)!=Math.sign(rest[L.a].x)?1:0)))}
    t3.copy(d).multiplyScalar(clamp(out*.95,0,1.1)+.03*Math.sin(clock*1.9+i)).addScaledVector(drag,.075);const q=t3.dot(d);if(q<-.05)t3.addScaledVector(d,-.05-q);if(t3.length()>1.2)t3.setLength(1.2);s.lerp(t3,.35);const w=s.length();t1.crossVectors(UP,s).negate();if(w>1e-4)qa.setFromAxisAngle(t1.normalize(),w);else qa.identity();put(i,qb.copy(bodyQ).multiply(qa),on(hip,i,t4))}
   // Everything else follows what it hangs from: tails swing, feelers nod, a hanging lantern stays upright
   for(let i=0;i<N;i++){if(done[i])continue;const j=up[i],b=J.bones[i][0];qb.copy(j<0?bodyQ:rot[j]);
    if(b.startsWith('tail')){const c=+b.slice(4);qb.multiply(qa.setFromAxisAngle(t1.set(0,1,0),Math.sin(clock*1.6-c*.8)*.02)).multiply(qa.setFromAxisAngle(t1.set(1,0,0),clamp(-lag.length()*.02,-.1,0)+Math.sin(clock*1.2-c*.7)*.012))}
    else if(b.startsWith('feeler'))qb.multiply(qa.setFromAxisAngle(t1.set(1,0,0),Math.sin(clock*1.6-+b[6]*.9)*.02+clamp(lag.length()*.02,0,.12)));
    else if(b=='choir')qb.multiply(qa.setFromAxisAngle(t1.set(0,0,1),clock*.25));
    else if(b=='weapon2'&&J.weapons.weapon2.d[1]<-.9){t1.set(0,0,-1).applyQuaternion(bodyQ);t1.y=0;frame(qa,UP,t1);frame(qc,UP,t2.set(0,0,-1)).invert();qb.slerp(qa.multiply(qc),.85)}
    put(i,qb,j<0?t1.copy(rest[i]).multiplyScalar(k):on(j,i,t1))}
   for(let i=0;i<N;i++){const z=k*(i==nW&&nFly<0?wide:1)*(jointed&&J.bones[i][0]=='weapon'?.0001:1);bones[i].matrixWorld.compose(at[i],rot[i],size.setScalar(z)).multiply(mat.makeTranslation(-rest[i].x,-rest[i].y,-rest[i].z))}},
  rim(r,g,b){u.uR.value.set(r,g,b)},heat(r,g,b){u.uF.value.setRGB(r,g,b)},paint(t){u.uT.value.set(...t)}}}
export const of=n=>made[n];
