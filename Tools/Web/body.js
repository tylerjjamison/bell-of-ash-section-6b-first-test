// Bodies made from the pictures by Tools/Art/bodies.py, hung on the same joints as the shapes they replace
import*as T from'three';
let pack={};const made={};
export const load=p=>{pack=p||{};return Object.keys(pack).length};
export const has=n=>!!pack[n];
const bytes=s=>Uint8Array.from(atob(s),c=>c.charCodeAt(0));
const [FIXED,HEAD,LEG,ARM,BONE,GRIP,SHIN,SLEEVE,OFF,ELBOW]=[0,1,2,4,9,10,12,13,14,15];
// What stays of the old shape: a rope and its dart, a lamp that hangs from a hand
export const keeps=(rig,n)=>{const[k,i]=rig[n];return k==BONE&&i>=11||k==ARM&&i==2||k==17&&!rig.some(r=>r[0]==13)||k==11};
// Stands in until the real one has been unpacked
const blank=()=>{const g=new T.BufferGeometry(),f=(n,k,A=Float32Array)=>g.setAttribute(n,new T.BufferAttribute(new A(3*k),k));f('position',3);f('normal',3);f('uv',2);f('skinIndex',4,Uint8Array);f('skinWeight',4);g.boundingSphere=new T.Sphere(new T.Vector3(),3);return g};
export function make(who,name,rig,ahead,AHEAD){
 const q=pack[name],J=q.j,find=(k,i,own)=>rig.findIndex(r=>r[0]==k&&(i==null||r[1]==i)&&(own==null||r[2]==own)),bone=i=>find(BONE,i),jointed=find(BONE,0)>=0,straight=find(SLEEVE)<0&&!jointed;
 const arm=find(ARM,0),grip=find(GRIP,0),L=i=>jointed?bone(i):-1;
 // body, head, right arm twice, left arm twice, right leg, shin, left leg, shin, weapon, cloth over each leg, chest
 const N=jointed?[bone(0),bone(2),bone(5),bone(6),bone(3),bone(4),bone(9),bone(10),bone(7),bone(8),bone(6),bone(9),bone(7),bone(1)]:
  [find(FIXED,1,-1),find(HEAD,0),straight?arm:find(SLEEVE,0),straight?arm:find(SLEEVE,1),straight?find(ARM,1):find(OFF,0),straight?find(ARM,1):find(ELBOW,0),find(LEG,1),find(SHIN,1),find(LEG,0),find(SHIN,0),arm,find(LEG,1),find(LEG,0),find(FIXED,1,-1)];
 const at=n=>n<0?[0,0,0]:rig[n].slice(3),piv=[jointed?[0,17.5,139]:at(N[2]),jointed?[0,-17.5,139]:at(N[4]),jointed?[0,9,91]:at(N[6]),jointed?[0,-9,91]:at(N[8])],giant=N[6]<0;
 // Game space (cm, X ahead, Y right, Z up) to three
 const C=new T.Matrix4().set(0,.01,0,0,0,0,.01,0,-.01,0,0,0,0,0,0,1),Ci=C.clone().invert(),inv=J.bones.map(b=>new T.Matrix4().fromArray(b).premultiply(C).multiply(Ci));
 if(giant)for(const i of[6,7,8,9,11,12]){inv[i]=new T.Matrix4();N[i]=N[0]}
 const v3=(x,y,z)=>new T.Vector3(y/100,z/100,-x/100),off=[v3(0,J.sh[0]-piv[0][1],J.shz[0]-piv[0][2]),v3(0,J.sh[1]-piv[1][1],J.shz[1]-piv[1][2]),v3(0,J.hp[0]-piv[2][1],0),v3(0,J.hp[1]-piv[3][1],0)],side=[-1,-1,0,0,1,1,2,2,3,3,0,2,3,-1];if(giant)for(const i of[6,7,8,9,11,12])side[i]=-1;
 const bones=N.map(()=>{const b=new T.Bone();b.matrixAutoUpdate=b.matrixWorldAutoUpdate=false;return b}),tex=new T.Texture();tex.colorSpace=T.SRGBColorSpace;tex.flipY=false;tex.anisotropy=8;tex.generateMipmaps=true;tex.minFilter=T.LinearMipmapLinearFilter;
 const u={uZ:ahead,uF:{value:new T.Color()},uT:{value:new T.Vector4()}},m=new T.MeshStandardMaterial({map:tex,bumpMap:tex,bumpScale:2.2,roughness:.8,metalness:0,envMapIntensity:1});m.userData.u=u;
 m.onBeforeCompile=h=>{Object.assign(h.uniforms,u);h.vertexShader='uniform float uZ;\n'+h.vertexShader.replace('#include <project_vertex>',AHEAD);
  h.fragmentShader='uniform vec3 uF;uniform vec4 uT;float metalK;vec3 own;\n'+h.fragmentShader.replace('#include <map_fragment>',`#include <map_fragment>
  own=diffuseColor.rgb;float hi=max(own.r,max(own.g,own.b)),lo=min(own.r,min(own.g,own.b)),sat=(hi-lo)/(hi+.004);metalK=smoothstep(.62,.25,sat)*smoothstep(.012,.10,hi);diffuseColor.rgb=mix(own*1.7,uT.rgb,uT.a*.6);`)
  .replace('#include <roughnessmap_fragment>','float roughnessFactor=mix(.9,.52,metalK)-.10*smoothstep(.1,.5,own.g);').replace('#include <metalnessmap_fragment>','float metalnessFactor=metalK*.5;')
  .replace('#include <emissivemap_fragment>',`float cold=smoothstep(.45,.75,sat)*smoothstep(.28,.6,hi)*(own.r>own.g*2.6||own.g>own.r*1.35?1.:0.);totalEmissiveRadiance+=own*(.24+cold*5.)+uF*pow(max(own.r,.02),.7)*.5;`)};m.customProgramCacheKey=()=>'body';
 const o=new T.SkinnedMesh(blank(),m);o.frustumCulled=false;o.boundingSphere=new T.Sphere(new T.Vector3(),3);o.castShadow=o.receiveShadow=true;o.matrixAutoUpdate=false;o.bindMode='detached';o.visible=false;o.userData.n=-1;o.bind(new T.Skeleton(bones,inv),new T.Matrix4());
 const ready=(async()=>{const im=await createImageBitmap(new Blob([bytes(q.t)],{type:'image/webp'}));tex.image=im;tex.needsUpdate=true;
  const raw=await new Response(new Blob([bytes(q.b)]).stream().pipeThrough(new DecompressionStream('gzip'))).arrayBuffer(),v=J.v,p=new Int16Array(raw,0,v*3),pos=new Float32Array(v*3);for(let i=0;i<v;i++){pos[i*3]=p[i*3+1]/5000;pos[i*3+1]=p[i*3+2]/5000;pos[i*3+2]=-p[i*3]/5000}
  let a=v*6;const uv=new Uint16Array(raw.slice(a,a+=v*4)),bi=new Uint8Array(raw,a,v*2);a+=v*2;const bw=new Uint8Array(raw,a,v*2);a+=v*2;const si=new Uint8Array(v*4),sw=new Uint8Array(v*4);for(let i=0;i<v;i++)for(const k of[0,1]){si[i*4+k]=bi[i*2+k];sw[i*4+k]=bw[i*2+k]}
  const g=new T.BufferGeometry();g.setAttribute('position',new T.BufferAttribute(pos,3));g.setAttribute('uv',new T.BufferAttribute(uv,2,true));g.setAttribute('skinIndex',new T.BufferAttribute(si,4));g.setAttribute('skinWeight',new T.BufferAttribute(sw,4,true));g.setIndex(new T.BufferAttribute(new Uint16Array(raw.slice(a,a+J.i*2)),1));g.computeVertexNormals();g.boundingSphere=new T.Sphere(new T.Vector3(),3);o.geometry=g;o.userData.ok=true})().catch(e=>console.error('body',name,e));
 const body=new T.Matrix4();
 // The weapon arm at its own length: the hand meets the grip and the elbow hangs down instead of standing out
 const sleeve=!jointed&&!straight&&!giant,Long=(J.bones[10][12]-2)/100,V=()=>new T.Vector3(),[vS,vE,vH,vW,vP,vD,vX]=[V(),V(),V(),V(),V(),V(),V()],turn=new T.Quaternion(),whole=new T.Matrix4();
 const lay=(m,from,to)=>{const e=m.elements;vX.set(-e[8],-e[9],-e[10]).normalize();vD.copy(to).sub(from);const l=vD.length();turn.setFromUnitVectors(vX,vD.divideScalar(l));m.setPosition(0,0,0);m.premultiply(whole.makeRotationFromQuaternion(turn));const k=l/(Long/2);e[8]*=k;e[9]*=k;e[10]*=k;m.setPosition(from)};
 const bend=()=>{const U=bones[2].matrixWorld,F=bones[3].matrixWorld,f=F.elements,b=body.elements;vS.setFromMatrixPosition(U);vE.setFromMatrixPosition(F);const g=bones[10].matrixWorld.elements;vH.set(g[12]-g[8]*Long,g[13]-g[9]*Long,g[14]-g[10]*Long);vW.copy(vH).sub(vS);const d=vW.length();if(d<.02)return;vW.divideScalar(d);const D=Math.min(Long*.995,d);
  vP.copy(vE).sub(vS).addScaledVector(vW,-d/2);if(vP.lengthSq()>1e-6)vP.normalize();vP.multiplyScalar(.35);vP.x-=b[4];vP.y-=b[5];vP.z-=b[6];vP.addScaledVector(vW,-vP.dot(vW));if(vP.lengthSq()<1e-4)vP.set(b[0],b[1],b[2]);vP.normalize();
  const h=Math.sqrt(Math.max(0,Long*Long/4-D*D/4))*.6;vE.copy(vS).addScaledVector(vW,D/2).addScaledVector(vP,h);vH.copy(vS).addScaledVector(vW,D);lay(U,vS,vE);lay(F,vE,vH)};
 return made[who]={o,ready,place(f,a,b){const by={};for(let i=a;i<b;i+=13)by[f[i]]=i;const get=(n,m)=>{const i=by[n];return i==null?null:m.set(f[i+1],f[i+4],f[i+7],f[i+10],f[i+2],f[i+5],f[i+8],f[i+11],f[i+3],f[i+6],f[i+9],f[i+12],0,0,0,1)};get(jointed?N[13]:N[0],body);
   for(let k=0;k<N.length;k++){const m=bones[k].matrixWorld;if(!get(N[k],m))continue;if(side[k]>=0){const e=body.elements,v=off[side[k]];m.elements[12]+=e[0]*v.x+e[4]*v.y+e[8]*v.z;m.elements[13]+=e[1]*v.x+e[5]*v.y+e[9]*v.z;m.elements[14]+=e[2]*v.x+e[6]*v.y+e[10]*v.z}}if(sleeve)bend();else if(straight&&!jointed){const e=body.elements,q=at(N[2]),v=v3(...q);vS.set(e[0]*v.x+e[4]*v.y+e[8]*v.z+e[12],e[1]*v.x+e[5]*v.y+e[9]*v.z+e[13],e[2]*v.x+e[6]*v.y+e[10]*v.z+e[14]);const g=bones[10].matrixWorld.elements,k=.8;vD.set((vS.x-g[12])*k,(vS.y-g[13])*k,(vS.z-g[14])*k);if(vD.length()<1.2)for(const i of[2,3,10]){const m=bones[i].matrixWorld.elements;m[12]+=vD.x;m[13]+=vD.y;m[14]+=vD.z}}},
  heat(r,g,b){u.uF.value.setRGB(r,g,b)},paint(t){u.uT.value.set(...t)}}}
export const of=n=>made[n];
