// The browser version of Bell of Ash. play.cpp holds the game; this file draws it and reads the controls.
import * as T from 'three';import {EffectComposer} from 'three/examples/jsm/postprocessing/EffectComposer.js';import {RenderPass} from 'three/examples/jsm/postprocessing/RenderPass.js';import {ShaderPass} from 'three/examples/jsm/postprocessing/ShaderPass.js';import {UnrealBloomPass} from 'three/examples/jsm/postprocessing/UnrealBloomPass.js';import {OutputPass} from 'three/examples/jsm/postprocessing/OutputPass.js';
import * as snd from './sound.js';
const $=i=>document.getElementById(i),DATA=JSON.parse($('data').textContent),HERO=['Unbroken','Zenks','Shrimp','Curseborn'],FOE=['Ossric','Vesna','Corvane'];
const store={get(k,d){try{return JSON.parse(localStorage.getItem('boa-play-'+k))??d}catch{return d}},set(k,v){try{localStorage.setItem('boa-play-'+k,JSON.stringify(v))}catch{}}};
let W=0,H=0,DPR=1,turned=false,scale=1,touch=matchMedia('(pointer:coarse)').matches;
const pick=Object.assign({hero:3,foe:0,level:1,build:0},store.get('pick',{})),set=Object.assign({fx:.8,music:.6,sens:1,shake:1},store.get('set',{}));

// ---------- The game ----------
let X,mem;const td=new TextDecoder();
const str=p=>{const b=new Uint8Array(mem.buffer);let e=p;while(b[e])e++;return td.decode(b.subarray(p,e))};
async function boot(){
 const b=atob($('wasm').textContent.trim()),u=Uint8Array.from(b,c=>c.charCodeAt(0));
 const D=()=>new DataView(mem.buffer),env=new Proxy({fd_write(fd,iov,n,out){let t=0,s='';for(let i=0;i<n;i++){const p=D().getUint32(iov+i*8,true),l=D().getUint32(iov+i*8+4,true);s+=td.decode(new Uint8Array(mem.buffer,p,l));t+=l}D().setUint32(out,t,true);console.log(s);return 0},proc_exit(c){throw Error('The game stopped with code '+c)},
  environ_sizes_get(a,b){D().setUint32(a,0,true);D().setUint32(b,0,true);return 0},environ_get:()=>0,clock_time_get(i,p,o){D().setBigUint64(o,BigInt(Math.round(performance.now()*1e6)),true);return 0}},{get:(o,k)=>o[k]||(()=>8)});
 const m=await WebAssembly.compile(u),imp={};for(const i of WebAssembly.Module.imports(m))(imp[i.module]??={})[i.name]=env[i.name];
 X=(await WebAssembly.instantiate(m,imp)).exports;mem=X.memory;X._initialize()}

// ---------- Drawing ----------
const NOISE=`float h3(vec3 p){p=fract(p*.3183099+.1);p*=17.;return fract(p.x*p.y*p.z*(p.x+p.y+p.z));}
float n3(vec3 x){vec3 i=floor(x),f=fract(x);f=f*f*(3.-2.*f);return mix(mix(mix(h3(i),h3(i+vec3(1,0,0)),f.x),mix(h3(i+vec3(0,1,0)),h3(i+vec3(1,1,0)),f.x),f.y),mix(mix(h3(i+vec3(0,0,1)),h3(i+vec3(1,0,1)),f.x),mix(h3(i+vec3(0,1,1)),h3(i+vec3(1,1,1)),f.x),f.y),f.z);}
float grain(vec3 p){return n3(p)*.5+n3(p*2.7+4.)*.3+n3(p*7.1+9.)*.2;}
`;
const at=(x,y,z)=>new T.Vector3(y/100,z/100,-x/100),coarse=touch?1.5:1;
let sky,dome,r,scene,cam,co,bloom,grade,sun,P,groups={},mats={},spell,lamp,key,lamps=[],glow,solid,built=new Set();
// Up against a big warden your fighter would stand inside the robes, so there he is drawn a little nearer than he is
const ahead={value:0},AHEAD='#include <project_vertex>\nvec4 zz=projectionMatrix*(mvPosition+vec4(0.,0.,uZ,0.));gl_Position.z=zz.z/zz.w*gl_Position.w;';
const hex=(h,k=1)=>new T.Color('#'+h).toArray().concat(k),placeOf=w=>w.startsWith('arena')?DATA.Places[+w[5]]:null;
function material(who,s){let q=P[s];const here=placeOf(who);if(here&&s=='Glass')q=hex(here.GlassHex,q[3]);const st={Stone:1,StoneLight:1.6,StoneDark:.45}[s];if(here&&st)q=hex(here.StoneHex,0).map((v,i)=>i<3?v*st:v);if(here&&s=='GlassDeep')q=hex(here.GlassDeepHex,q[3]);mats[who]??={};if(mats[who][s])return mats[who][s];let m;
 if(q[3]>0){m=new T.MeshBasicMaterial();m.color.setRGB(q[0]*q[3],q[1]*q[3],q[2]*q[3]);if(s.startsWith('Ecl')||s=='Window')m.fog=false;if(HERO.includes(who)){m.onBeforeCompile=h=>{h.uniforms.uZ=ahead;h.vertexShader='uniform float uZ;\n'+h.vertexShader.replace('#include <project_vertex>',AHEAD)};m.customProgramCacheKey=()=>'ahead'}}
 else{m=new T.MeshLambertMaterial();m.color.setRGB(q[0],q[1],q[2]);const live_=HERO.includes(who)||FOE.includes(who),u={uZ:HERO.includes(who)?ahead:{value:0},uK:{value:live_?new T.Vector4(7,.13,.5,.5):new T.Vector4(1.7,.34,1.5,0)},uA:{value:new T.Color().setRGB(...P.Ash.slice(0,3))},uF:{value:new T.Color()}};m.userData.u=u;
  m.onBeforeCompile=h=>{Object.assign(h.uniforms,u);h.vertexShader='attribute vec3 ash;varying vec3 vA;varying vec3 vO;uniform float uZ;\n'+h.vertexShader.replace('#include <project_vertex>',AHEAD).replace('#include <begin_vertex>','#include <begin_vertex>\nvA=ash;vO=position;');h.fragmentShader=NOISE+'varying vec3 vA;varying vec3 vO;uniform mat3 normalMatrix;uniform vec4 uK;uniform vec3 uA;uniform vec3 uF;\n'+h.fragmentShader.replace('#include <color_fragment>','float gr=grain(vO*uK.x);diffuseColor.rgb=mix(diffuseColor.rgb,uA,vA.x)*vA.y*(1.-.6*vA.z)*(1.+uK.y*(gr*2.-1.)*1.4);').replace('#include <emissivemap_fragment>',`totalEmissiveRadiance+=uF*vA.z*vA.z;vec3 q0=vO*uK.x*1.7;float b0=n3(q0);vec3 bg=vec3(n3(q0+vec3(.12,0.,0.)),n3(q0+vec3(0.,.12,0.)),n3(q0+vec3(0.,0.,.12)))-b0;normal=normalize(normal-normalMatrix*bg*uK.z*smoothstep(22.,5.,length(vViewPosition)));
  if(uK.w>0.){float ri=pow(1.-max(dot(normal,normalize(vViewPosition)),0.),3.);totalEmissiveRadiance+=vec3(1.,.46,.24)*ri*uK.w*(.35+.65*max(normal.y,0.));}`)};m.customProgramCacheKey=()=>'ash'}
 m.userData.q=q;m.userData.s=s;return mats[who][s]=m}
function shape(who,i){if(built.has(who))return;built.add(who);const g=groups[who]=[];
 for(const[n,s,c,p,nr,a,k,t]of JSON.parse(str(X.shape(i,coarse)))){const b=new T.BufferGeometry(),F=q=>new T.BufferAttribute(new Float32Array(mem.buffer,q,c*3).slice(),3);b.setAttribute('position',F(p));b.setAttribute('normal',F(nr));b.setAttribute('ash',F(a));b.setIndex(new T.BufferAttribute(new Uint32Array(mem.buffer,t,k).slice(),1));
  const m=material(who,s),o=new T.Mesh(b,m);o.matrixAutoUpdate=false;o.castShadow=o.receiveShadow=!(P[s][3]>0);if(i>1)o.frustumCulled=false;o.userData.n=n;g.push(o);scene.add(o)}
 X.shapeDone()}
function place(who,f,a,b){const by={};for(let i=a;i<b;i+=13)by[f[i]]=i;for(const o of groups[who]){const i=by[o.userData.n];if(i==null)continue;o.matrix.set(f[i+1],f[i+4],f[i+7],f[i+10],f[i+2],f[i+5],f[i+8],f[i+11],f[i+3],f[i+6],f[i+9],f[i+12],0,0,0,1);o.matrixWorldNeedsUpdate=true}}
const heat=(w,h)=>{for(const m of Object.values(mats[w]))m.userData.u?.uF.value.setRGB(P.AshFire[0]*h,P.AshFire[1]*h,P.AshFire[2]*h)};
const mix=(a,b,k)=>a+(b-a)*k;
function paint(w,t,b){for(const m of Object.values(mats[w])){const q=m.userData.q,k=q[3]>0?q[3]:1,a=t[3];m.color.setRGB(mix(q[0],t[0],a)*k,mix(q[1],t[1],a)*k,mix(q[2],t[2],a)*k);m.userData.u?.uA.value.setRGB(mix(P.Ash[0],t[0],a),mix(P.Ash[1],t[1],a),mix(P.Ash[2],t[2],a));if(b[3]>=0&&m.userData.s=='Shard')m.color.setRGB(b[0]*b[3],b[1]*b[3],b[2]*b[3])}}
function effects(mat){let room=0,ib,g=new T.BufferGeometry(),m=new T.Mesh(g,mat);m.frustumCulled=false;scene.add(m);
 return(ptr,n)=>{const c=n/6;m.visible=c>0;if(!c)return;if(n>room){room=Math.ceil(n*1.5/6)*6;g.dispose();g=m.geometry=new T.BufferGeometry();ib=new T.InterleavedBuffer(new Float32Array(room),6);ib.setUsage(T.DynamicDrawUsage);g.setAttribute('position',new T.InterleavedBufferAttribute(ib,3,0));g.setAttribute('color',new T.InterleavedBufferAttribute(ib,3,3))}
  ib.array.set(new Float32Array(mem.buffer,ptr,n));ib.clearUpdateRanges();ib.addUpdateRange(0,n);ib.needsUpdate=true;g.setDrawRange(0,c)}}
let ashes,shafts=[];
function dust(){const N=touch?260:700,a=new Float32Array(N*3),b=new Float32Array(N);for(let i=0;i<N;i++){a[i*3]=(Math.random()-.5)*26;a[i*3+1]=Math.random()*9;a[i*3+2]=(Math.random()-.5)*26;b[i]=Math.random()}
 const g=new T.BufferGeometry();g.setAttribute('position',new T.BufferAttribute(a,3));g.setAttribute('s',new T.BufferAttribute(b,1));
 ashes=new T.Points(g,new T.ShaderMaterial({transparent:true,depthWrite:false,uniforms:{t:{value:0},px:{value:600}},vertexShader:'attribute float s;uniform float t,px;varying float a;varying float w;void main(){vec3 p=position;p.y=mod(p.y-t*(.18+s*.3),9.);p.x+=sin(t*.5+s*40.)*.5;p.z+=cos(t*.37+s*70.)*.5;vec4 m=modelViewMatrix*vec4(p,1.);gl_Position=projectionMatrix*m;gl_PointSize=min(7.,px*(.018+s*.022)/-m.z);a=smoothstep(.6,2.2,-m.z)*smoothstep(0.,.8,p.y)*smoothstep(9.,7.,p.y);w=s;}',fragmentShader:'varying float a;varying float w;void main(){float d=length(gl_PointCoord-.5);if(d>.5)discard;gl_FragColor=vec4(w>.86?vec3(2.6,.9,.25):vec3(.62,.52,.5),a*(w>.86?.9:.42)*smoothstep(.5,.2,d));}'}));ashes.frustumCulled=false;scene.add(ashes);
 // light through the arches
 for(let i=0;i<4;i++){const m=new T.Mesh(new T.PlaneGeometry(2.2+i%2,13),new T.ShaderMaterial({transparent:true,depthWrite:false,side:2,blending:T.AdditiveBlending,uniforms:{t:{value:i*9}},vertexShader:'varying vec2 u;varying float d;void main(){u=uv;vec4 m=modelViewMatrix*vec4(position,1.);d=-m.z;gl_Position=projectionMatrix*m;}',fragmentShader:'varying vec2 u;varying float d;uniform float t;void main(){float e=smoothstep(0.,.45,u.x)*smoothstep(1.,.55,u.x)*smoothstep(0.,.35,u.y)*smoothstep(1.,.75,u.y);e*=.7+.3*sin(u.x*17.+t*.4);gl_FragColor=vec4(vec3(1.,.42,.2)*e*.13*smoothstep(3.,7.,d),1.);}'}));
  const q=sun.position.clone().normalize();m.position.set((i-1.5)*3.4,3.6,-2+(i%2)*3.5).addScaledVector(q,1);m.quaternion.setFromUnitVectors(new T.Vector3(0,1,0),q);m.rotateY(i*.5);scene.add(m);shafts.push(m)}}
function stage(){
 r=new T.WebGLRenderer({canvas:$('view'),antialias:false,powerPreference:'high-performance'});r.toneMapping=T.ACESFilmicToneMapping;r.toneMappingExposure=.92;r.shadowMap.enabled=true;r.shadowMap.type=T.PCFShadowMap;
 scene=new T.Scene();scene.fog=new T.FogExp2(0x33203a,.017);const G=JSON.parse(str(X.scene()));P=G.pal;
 scene.add(new T.Mesh(new T.SphereGeometry(500,32,16),dome=new T.ShaderMaterial({side:1,depthWrite:false,uniforms:{low:{value:new T.Color(.23,.075,.075)}},vertexShader:'varying vec3 v;void main(){v=normalize(position);gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}',fragmentShader:'varying vec3 v;uniform vec3 low;void main(){float h=max(v.y,0.);gl_FragColor=vec4(mix(low,vec3(.018,.014,.05),smoothstep(-.02,.45,h)),1.);}'})));
 sky=new T.HemisphereLight(0x7d78c0,0x2a1820,.62);scene.add(sky);sun=new T.DirectionalLight(0xff9a62,2.3);sun.position.copy(at(...G.sun.map(x=>x*-4000)));sun.castShadow=true;sun.shadow.mapSize.setScalar(touch?1024:2048);Object.assign(sun.shadow.camera,{left:-20,right:20,top:20,bottom:-20,far:120});sun.shadow.normalBias=.03;scene.add(sun);
 const moon=new T.DirectionalLight(0x6f7cff,.55);moon.position.set(-8,14,10);scene.add(moon);
 const light=(c,i,d,x,y,z)=>{const l=new T.PointLight(c,i,d);l.position.copy(at(x,y,z));l.userData.i=i;scene.add(l);return l};
 for(const t of G.torches)lamps.push(light(0xff7a2c,26,11,t[0]*.96,t[1]*.96,t[2]+45));for(const f of G.fires)lamps.push(light(0xff7a2c,34,9,f[0]*.95,f[1]*.95,160));
 light(0xffa040,8,11,G.lantern[0]+20,G.lantern[1],150);spell=light(0xffffff,0,9,0,0,95);lamp=light(0xffb46a,0,13,0,0,100);lamp.decay=1.6;key=light(0xb9c4ff,9,14,0,0,200);key.decay=1.4;
 dust();
 glow=effects(new T.MeshBasicMaterial({side:2,vertexColors:true}));solid=effects(new T.MeshLambertMaterial({side:2,vertexColors:true,flatShading:true}));
 cam=new T.PerspectiveCamera(50,1,.08,1200);co=new EffectComposer(r,new T.WebGLRenderTarget(8,8,{type:T.HalfFloatType,samples:touch?2:4}));co.addPass(new RenderPass(scene,cam));bloom=new UnrealBloomPass(new T.Vector2(8,8),.42,.55,1);co.addPass(bloom);co.addPass(new OutputPass());
 // Color, vignette, grain and the flash, all in one last pass
 grade=new ShaderPass({uniforms:{tDiffuse:{value:null},sat:{value:1},gain:{value:1},dark:{value:.6},flash:{value:0},split:{value:0},asp:{value:1.7},t:{value:0}},vertexShader:'varying vec2 u;void main(){u=uv;gl_Position=vec4(position,1.);}',
  fragmentShader:`varying vec2 u;uniform sampler2D tDiffuse;uniform float sat,gain,dark,flash,split,asp,t;
  float n(vec2 p){return fract(sin(dot(p,vec2(12.9898,78.233))+t)*43758.5453);}
  void main(){vec2 d=u-.5;vec3 c=vec3(texture2D(tDiffuse,u+d*split).r,texture2D(tDiffuse,u).g,texture2D(tDiffuse,u-d*split).b);
  c=mix(vec3(dot(c,vec3(.213,.715,.072))),c,sat);c=((c-.5)*1.08+.5)*gain;float v=smoothstep(.42,1.02,length(d*vec2(asp,1.)));c=mix(c,vec3(.016,.004,.024),v*dark);
  c+=(n(gl_FragCoord.xy)-.5)*.035;c=mix(c,vec3(1.,.925,.84),flash);gl_FragColor=vec4(c,1.);}`});co.addPass(grade);
 shape('room',1);still('room',1)}
const still=(w,i)=>{const p=X.still(i);place(w,new Float32Array(mem.buffer,p),0,X.matrixCount());heat(w,.5)};
// Each warden has their own place: its dressing, its glass and its air
function settle(n){const w='arena'+n,q=DATA.Places[n];if(!built.has(w)){shape(w,0);still(w,0)}for(let i=0;i<FOE.length;i++)for(const o of groups['arena'+i]||[])o.visible=i==n;scene.fog.color.set('#'+q.FogHex);scene.fog.density=+q.Fog;sun.color.set('#'+q.SunHex);sky.color.set('#'+q.SkyHex);dome.uniforms.low.value.set('#'+q.FogHex).multiplyScalar(2.1)}
function size(){const w=innerWidth,h=innerHeight;turned=touch&&h>w;W=turned?h:w;H=turned?w:h;const s=$('stage').style;s.width=W+'px';s.height=H+'px';s.transform=turned?`translateX(${w}px) rotate(90deg)`:'';$('stage').classList.toggle('low',H<460);
 document.documentElement.style.setProperty('--u',Math.min(H/1080,W/1500)+'px');DPR=Math.min(devicePixelRatio||1,2);const c=$('hud');c.width=W*DPR;c.height=H*DPR;
 const most=touch?800:1440,k=Math.min(DPR,most/H)*scale;r.setPixelRatio(1);r.setSize(Math.round(W*k),Math.round(H*k),false);co.setPixelRatio(1);co.setSize(Math.round(W*k),Math.round(H*k));cam.aspect=W/H;grade.uniforms.asp.value=W/H}

// ---------- States: menu, play, pause, evolve, won ----------
let mode='title',watch=false,climb=false,run=store.get('run',null),intro=0,fell=null,F=null,live=null,seed=()=>1+Math.random()*2e9>>>0,seenWins=0,wonAt=0,orbit=.6;
const show=m=>{mode=m;for(const i of['title','menu','story','pause','keys','evolve','won'])$(i).hidden=i!=m;$('stop').hidden=m!='play';if(m!='play'){X.letGo();clear();if(document.pointerLockElement)document.exitPointerLock()}snd.hush(m=='pause'||m=='evolve'||m=='keys')};
function begin(tester,keep=0,points=3){const h=HERO[pick.hero],f=FOE[pick.foe];X.start(pick.hero,pick.foe,pick.level,pick.build,tester,points,keep,seed());settle(pick.foe);shape(h,2+pick.hero);shape(f,6+pick.foe);for(const w of[...HERO,...FOE])if(groups[w])for(const o of groups[w])o.visible=w==h||w==f;live={h,f};seenWins=0;wonAt=0;watch=tester>=0;X.touching(touch?1:0)}
function fight(keep){snd.wake();store.set('pick',pick);begin(-1,keep);show('play');grab();intro=keep==1?0:INTRO;fell=null}
const INTRO=4.2,idle=()=>mode=='title'||mode=='menu';
// ---------- The climb: every warden in turn, one new power after each ----------
const saveRun=()=>store.set('run',run);
function climbOn(){climb=true;pick.hero=run.hero;pick.level=run.level;pick.foe=run.at;pick.build=0;begin(-1,0,run.at);X.carry(run.found|0,run.brew|0);for(const[p,v]of run.ev)X.evolve(p,v);show('play');grab();intro=INTRO;fell=null;const E=JSON.parse(str(X.evolution()));if(E.points>0&&E.stage<3)ring()}
function story(){const h=DATA.Classes[run.hero],end=run.at>=FOE.length;$('lore').textContent=h['Lore'+(end?4:run.at+1)];$('foeName').textContent=end?'The keep is quiet':DATA.Bosses[run.at].Title;
 $('tally').textContent=end?`${h.Title}, ${DATA.Difficulty[run.level]['---']}. ${clock(run.time)} of fighting, ${run.deaths} ${run.deaths==1?'fall':'falls'}`:`Warden ${run.at+1} of ${FOE.length}`;
 $('on').textContent=end?'Back to the title':run.at?'Climb on':'Begin';$('on').onclick=()=>{snd.wake();if(end){run=null;saveRun();home()}else climbOn()};show('story');$('lore').style.animation='none';void $('lore').offsetWidth;$('lore').style.animation=''}
function home(){climb=false;$('climb').textContent=run?`Continue: warden ${run.at+1} of ${FOE.length}`:'Begin the climb';$('anew').hidden=!run;demo();show('title')}
function setup(c){climb=c;$('menuTitle').textContent=c?'Who climbs?':'Choose a fight';$('foes').hidden=$('builds').hidden=$('watch').hidden=$('best').hidden=c;$('fight').textContent=c?'Climb':'Fight';options();demo();show('menu')}
const go=()=>{if(climb){run={hero:pick.hero,level:pick.level,at:0,ev:[],time:0,deaths:0};store.set('pick',pick);saveRun();story()}else fight()};
const leave=()=>climb?home():setup(false);
const demo=()=>{begin(0);for(let i=0;i<110;i++)X.frame(.0999,W/H||1.7,0);orbit=.6};
const grab=()=>{if(!touch&&mode=='play'&&!watch)try{$('stage').requestPointerLock?.()?.catch?.(()=>{})}catch{}};
const el=(t,c,x)=>{const e=document.createElement(t);if(c)e.className=c;if(x!=null)e.textContent=x;return e};
const best=()=>store.get('best',{}),bestKey=()=>`${live.h}-${live.f}-${pick.level}`,clock=s=>`${s/60|0}:${String(Math.floor(s%60)).padStart(2,'0')}`;
function options(){const rows=[['heroes',DATA.Classes,'hero',c=>c.Title],['foes',DATA.Bosses,'foe',c=>c.Title],['levels',DATA.Difficulty,'level',c=>c['---']],['builds',DATA.Builds,'build',c=>c['---']=='Fresh'?'No build':c['---']]];
 for(const[id,l,k,n]of rows){const b=$(id);b.replaceChildren(...l.map((c,i)=>{const e=el('button','',n(c));e.type='button';e.setAttribute('aria-pressed',pick[k]==i);e.onclick=()=>{snd.wake();if(pick[k]==i)return;pick[k]=i;store.set('pick',pick);options();if(k=='hero'||k=='foe')demo()};return e}))}
 const c=DATA.Classes[pick.hero],b=best()[`${HERO[pick.hero]}-${FOE[pick.foe]}-${pick.level}`];$('who').textContent=c.Line;$('how').textContent=HOW[pick.level];$('best').textContent=b?`Your best: ${clock(b.t)}, ${b.g} rank`:'Not beaten yet';
 const mine=c.Spells.split(' ').map(s=>DATA.Powers.findIndex(p=>p['---']==s)),own=mine[0],tell=i=>{const p=DATA.Powers[i];$('gift').textContent=`${p.Art}. ${p.Does}${i==own?' Your strongest.':''}`;$('gift').style.color='#'+p.ColorHex;[...$('book').children].forEach((k,n)=>paintIcon(k,mine[n],mine[n]==i))};
 $('book').replaceChildren(...mine.map(i=>{const k=document.createElement('canvas');k.width=k.height=108;k.title=DATA.Powers[i].Art;k.onclick=k.onmouseenter=()=>tell(i);return k}));tell(own)}
const HOW=['Gentle wardens, six flasks. Each fall makes the next try easier.','A fair fight, five flasks. Each fall helps you a little.','No help. They hit hard and you have four flasks.','For people who have beaten Hard. Three flasks.'];
const grades=[['S','#ffd36b'],['A','#f3a35a'],['B','#d8c8b0'],['C','#a99c8d']];
function won(){const[t,h,p,f]=F.won,s=(h==0?3:h<=2?2:h<=5?1:0)+(t<45?2:t<90?1:0)+(p>=3?1:0)+(f==0?1:0),g=grades[s>=5?0:s>=3?1:s>=1?2:3],b=best(),k=bestKey(),old=b[k];const isNew=!old||t<old.t;if(isNew){b[k]={t,g:g[0]};store.set('best',b)}
 $('grade').textContent=g[0];$('grade').style.color=g[1];$('wonTitle').textContent=DATA.Bosses[pick.foe].Won;$('stats').replaceChildren(...[['Time',clock(t)+(isNew?' (best)':'')],['Hits taken',h],['Parries',p],['Flasks',f],['Deaths',F.deaths],...(climb?[['Flasks heal',`+${F.brew*20}%`]]:[])].map(([a,b])=>{const d=el('div');d.append(el('dt','',a),el('dd','',b));return d}));
 if(climb){run.found=F.found;run.brew=F.brew;run.at++;run.time+=t;run.deaths+=F.deaths;saveRun()}$('next').textContent=climb?(run.at<FOE.length?'Climb on':'Reach the top'):'Fight '+DATA.Bosses[(pick.foe+1)%FOE.length]['---'];$('again').hidden=climb;$('leave').textContent=climb?'Save and rest':'Change fighter or boss';show('won')}
let chosen=0;
function ring(){const E=JSON.parse(str(X.evolution()));if(!E.near)return;show('evolve');draw(E.stage?E.second:E.own);
 function draw(i){chosen=i;const E=JSON.parse(str(X.evolution())),own=DATA.Powers.find(p=>p['---']==E.powers[E.own].id),c=E.powers[i],I=DATA.Powers.find(p=>p['---']==c.id);
  $('ring').replaceChildren(...E.powers.map((p,n)=>{const a=(n-E.own)/8*6.2832-1.5708,q=DATA.Powers.find(x=>x['---']==p.id),b=el('button','',q.Title);b.style.left=50+Math.cos(a)*38+'%';b.style.top=50+Math.sin(a)*40+'%';b.style.setProperty('--c','#'+q.ColorHex);b.append(el('small','',Math.round(p.next*100)+'%'));b.disabled=E.stage>0&&!p.has;b.setAttribute('aria-pressed',n==i);b.onclick=()=>draw(n);return b}),Object.assign(el('p','',`${E.stage} of 3`)));
  const same=c.id==own['---'],fu=DATA.Fusions.find(f=>f['---']==c.id+own['---']||f['---']==own['---']+c.id),hero=DATA.Classes[pick.hero];
  $('eName').textContent=(same?'True ':I.Adjective+' ')+hero.Short;$('eName').style.color='#'+I.ColorHex;$('eFuse').textContent=same?`${I.Art} at nearly double strength`:`${fu?.Title||'Fused'}: ${own.Art} and ${I.Art} in one cast`;$('eArt').textContent=I.Art+'. '+I.Does;$('eOn').textContent='Always on. '+I.AlwaysOn;$('eLeft').textContent=E.points?`Evolutions left: ${E.points}`:'No evolutions left. Beat a boss to earn one';
  $('take').disabled=!c.may;$('vow').hidden=!c.vow;$('take').onclick=()=>{if(X.evolve(i,0)){note(i,0);snd.play('great',.7,2);after(i)}};$('vow').onclick=()=>{if(X.evolve(i,1)){note(i,1);snd.play('great',.7,1.5);after(i)}};$('forget').onclick=()=>{X.forget();if(climb){run.ev=[];saveRun()}draw(E.own)}}
 const note=(p,v)=>{if(climb){run.ev.push([p,v]);saveRun()}},after=i=>{const E=JSON.parse(str(X.evolution()));if(E.points&&E.stage<3)draw(i);else resume()}}
const resume=()=>{show('play');grab()};

// ---------- Controls ----------
const down=new Set();let press=0,mx=0,my=0,padWas=[],padGuard=false,padDodge=false,mouse=0,dragging=false;
const clear=()=>{down.clear();press=mx=my=0;mouse=0;dragging=false;padGuard=padDodge=false};
const KEY={KeyJ:1,KeyK:2,KeyX:4,KeyR:16,KeyF:32,KeyQ:64,KeyE:128,KeyB:512};
addEventListener('keydown',e=>{if(e.metaKey||e.ctrlKey)return;const c=e.code;if(c=='Escape'||(c=='KeyP'&&mode!='menu')){if(mode=='play')pause();else if(mode=='pause'||mode=='evolve')resume();else if(mode=='keys')$('keysClose').click();return}
 if(c=='Enter'&&!e.target.closest?.('button,input')&&(idle()||mode=='story')){$({title:'climb',menu:'fight',story:'on'}[mode]).click();return}if(mode!='play')return;if(/^(Space|Tab|Arrow)/.test(c))e.preventDefault();if(e.repeat)return;down.add(c);if(intro>0){intro=Math.min(intro,.5);return}
 const num=/^(?:Digit|Numpad)([1-9])$/.exec(c);if(num){X.spell(num[1]-1,1);return}
 if(c=='KeyH'){openKeys();return}if(c=='KeyT'){F?.near&&!watch?ring():press|=256;return}if(c=='KeyC'||c=='KeyV'){press|=8;return}press|=KEY[c]||0});
addEventListener('keyup',e=>down.delete(e.code));addEventListener('blur',()=>{clear();if(mode=='play')pause()});document.addEventListener('visibilitychange',()=>{if(document.hidden&&mode=='play')pause()});
let wasLocked=false;document.addEventListener('pointerlockchange',()=>{const on=!!document.pointerLockElement;if(wasLocked&&!on&&mode=='play')pause();wasLocked=on});
const view=$('hud');$('stage').addEventListener('mousedown',e=>{if(touch||mode!='play'||e.target.closest('button'))return;snd.wake();if(intro>0){intro=Math.min(intro,.5);grab();return}const locked=document.pointerLockElement;if(!locked)grab();dragging=true;press|=[1,64,2][e.button]||0;e.preventDefault()});
let rolled=0;$('stage').addEventListener('wheel',e=>{if(mode!='play'||!F?.book)return;e.preventDefault();const n=performance.now();if(n-rolled<110)return;rolled=n;const b=F.book,i=b.findIndex(p=>p[2]);X.spell((i+(e.deltaY>0?1:-1)+b.length)%b.length,0)},{passive:false});
addEventListener('mouseup',()=>dragging=false);addEventListener('mousemove',e=>{if(mode!='play'||touch)return;mx+=Math.max(-200,Math.min(200,e.movementX));my+=Math.max(-200,Math.min(200,e.movementY))});addEventListener('contextmenu',e=>e.preventDefault());
const ids=new Map(),spot=t=>{const k=1080/H;return turned?[t.clientY*k,(innerWidth-t.clientX)*k]:[t.clientX*k,t.clientY*k]};
for(const n of['touchstart','touchmove','touchend','touchcancel'])view.addEventListener(n,e=>{e.preventDefault();if(!touch){touch=true;X.touching(1);size()}snd.wake();for(const t of e.changedTouches){if(n=='touchstart'&&mode=='play'){if(intro>0){intro=Math.min(intro,.5);continue}const[sx,sy]=spot(t),s=slots.findIndex(q=>Math.hypot(q[0]-sx,q[1]-sy)<q[2]*1.14);if(s>=0){X.spell(s,1);tapped=[s,performance.now()];continue}let i=0;while([...ids.values()].includes(i))i++;ids.set(t.identifier,i)}const i=ids.get(t.identifier);if(i==null)continue;const up=n=='touchend'||n=='touchcancel';X.finger(i,up?0:1,...spot(t));if(up)ids.delete(t.identifier)}},{passive:false});
function pads(dt){let a=0,s=0,y=0,p=0;padGuard=padDodge=false;const g=[...(navigator.getGamepads?.()||[])].find(g=>g&&g.mapping=='standard');if(!g)return[a,s,y,p];
 const v=x=>Math.abs(x)>.18?x:0,on=g.buttons.map(b=>b.pressed),hit=i=>on[i]&&!padWas[i];
 if(mode=='play'){s=v(g.axes[0]);a=-v(g.axes[1]);y=v(g.axes[2])*3*dt;p=v(g.axes[3])*1.6*dt;padGuard=on[4];padDodge=on[1];if(hit(5))press|=1;if(hit(7))press|=2;if(hit(2))press|=4;if(hit(6))press|=8;if(hit(10))press|=16;if(hit(3))press|=32;if(hit(11))press|=64;if(hit(0))press|=128;if(intro>0&&on.some((b,i)=>b&&!padWas[i])){intro=Math.min(intro,.5);press=0}if(hit(14))F?.near?ring():press|=256;if(hit(15))press|=256;if(hit(9))pause()}
 else{const x=(on[15]||g.axes[0]>.6?1:0)-(on[14]||g.axes[0]<-.6?1:0),z=(on[13]||g.axes[1]>.6?1:0)-(on[12]||g.axes[1]<-.6?1:0),now=performance.now();if(!x&&!z)padStep=0;else if(now>padStep){padStep=now+(padStep?170:380);padMove(x,z)}
  if(hit(9))$(START[mode]||'resume').click();else if(hit(0)){const e=document.activeElement;(e&&$(mode).contains(e)&&e.matches('button')?e:$(START[mode]||'resume')).click()}else if(hit(1)){const b={menu:'back',keys:'keysClose',evolve:'close',pause:'resume',won:'leave'}[mode];if(b)$(b).click()}}
 padWas=on;return[a,s,y,p]}
// A controller walks the menus: the stick or D-pad goes to the nearest button that way, A presses it, B goes back
const START={title:'climb',menu:'fight',story:'on',won:'next',keys:'keysClose',evolve:'close'};let padStep=0;
function padMove(x,z){const all=[...$(mode).querySelectorAll('button,input')].filter(e=>!e.disabled&&e.offsetParent),c=e=>{const b=e.getBoundingClientRect();return[b.x+b.width/2,b.y+b.height/2]},from=document.activeElement;
 if(!all.includes(from)){const first=$(START[mode]||'resume');(all.includes(first)?first:all[0])?.focus({focusVisible:true});return}
 if(from.type=='range'&&x){x>0?from.stepUp():from.stepDown();from.oninput?.();return}
 const[ax,ay]=c(from);let best=null,low=1e9;for(const e of all){if(e==from)continue;const[bx,by]=c(e),along=(bx-ax)*x+(by-ay)*z,off=Math.abs((bx-ax)*z)+Math.abs((by-ay)*x);if(along<4)continue;const w=along+off*2.2;if(w<low){low=w;best=e}}best?.focus({focusVisible:true});best?.scrollIntoView({block:'nearest'})}
const rumble=(s,ms)=>{const g=[...(navigator.getGamepads?.()||[])].find(g=>g);g?.vibrationActuator?.playEffect?.('dual-rumble',{duration:ms,strongMagnitude:s,weakMagnitude:s*.6}).catch(()=>{});if(touch)try{navigator.vibrate?.(ms*.4)}catch{}};

// ---------- The HUD ----------
const c2=view.getContext('2d'),NAMES=['Attack','Strong','Roll','Guard','Cast','Second','Shoot','Flask','Lock','Switch','Rest','Leave','Build','Evolve'];
const css=(a,o=1)=>{const s=v=>Math.round(255*(v<=.0031308?v*12.92:1.055*Math.min(1,v)**(1/2.4)-.055));return`rgba(${s(a[0])},${s(a[1])},${s(a[2])},${o})`};
// One drawing for each spell in a box 24 wide, in the order of the powers. The last is the fused one.
const ICONS=['M12 2.5C13 7 18 9.5 18 15a6 6 0 0 1-12 0c0-2.6 1.6-4 2-6.6 1.700.7 2.600 1.900 2.800 3.700C12 9.500 12.800 6 12 2.500z','M12 7.500a4.500 4.500 0 1 0 .01 0zM12 1.800v2.700M12 19.500v2.700M1.800 12h2.700M19.500 12h2.700M4.800 4.800l1.900 1.900M17.300 17.300l1.900 1.900M4.800 19.200l1.900-1.900M17.300 6.700l1.900-1.900','M12 2.500c3.800 5.200 6 8.400 6 11.800a6 6 0 0 1-12 0c0-3.400 2.200-6.600 6-11.800zM12.800 8l-2.300 4.200h3.200L11.200 17','M2.500 9h12a3 3 0 1 0-3-3M2.500 13h15.500a3 3 0 1 1-3 3M2.500 17h7','M2 8.500c2.500-3 4.500-3 7 0s4.500 3 7 0 4-2.600 6-.6M2 14.500c2.500-3 4.500-3 7 0s4.500 3 7 0 4-2.600 6-.6M2 20c2.500-3 4.500-3 7 0s4.500 3 7 0 4-2.600 6-.6','M12 2v20M3.300 7l17.400 10M20.700 7L3.300 17M9.500 3.500L12 6l2.500-2.500M9.500 20.500L12 18l2.500 2.500M3.500 10.300l3.300-1L6 6M20.500 13.700l-3.300 1L18 18M3.500 13.700l3.300 1L6 18M20.500 10.300l-3.300-1L18 6','M6 2.500h12M6 21.500h12M7.500 2.500c0 6 9 8.500 9 19M16.500 2.500c0 6-9 8.500-9 19M10 18.500h4','M3 21L21 3M14.500 3H21v6.500M6 14l4 4','M9 7a5.500 5.500 0 1 0 .01 0zM15 6a5.500 5.500 0 1 0 .01 0z'].map(d=>new Path2D(d));
const hue=i=>'#'+DATA.Powers[i].ColorHex;
function icon(c,i,x,y,R,col,held,can){c.beginPath();c.arc(x,y,R,0,7);c.fillStyle='rgba(12,6,14,.82)';c.fill();if(can){const g=c.createRadialGradient(x,y,0,x,y,R);g.addColorStop(0,col+'55');g.addColorStop(1,col+'08');c.fillStyle=g;c.fill()}
 c.lineWidth=held?R*.13:R*.06;c.strokeStyle=held?'#fff3dc':can?col:'rgba(160,150,140,.4)';c.stroke();c.save();c.translate(x-R*.62,y-R*.62);c.scale(R*1.24/24,R*1.24/24);c.lineWidth=2;c.lineCap=c.lineJoin='round';c.strokeStyle=can?col:'rgba(170,160,150,.45)';c.stroke(ICONS[i]);c.restore()}
function paintIcon(k,i,on){const c=k.getContext('2d');c.clearRect(0,0,108,108);icon(c,i,54,54,49,hue(i),on,true)}
let slots=[],tapped=[-1,0],foeGhost=1,redEdge=0;
// Short lessons, one at a time, until each has been done once
let taught=new Set(store.get('taught',[])),lesson=null,lessonAge=0,moved=0,lx=0,ly=0;
const LESSONS=[['move','W A S D to walk, mouse to look. The warden waits ahead','Drag on the left to walk, on the right to look',()=>true],['hit','Left click to attack. Right click hits harder','Tap Attack. Strong hits harder',()=>F.boss],['roll','Space to roll. Go through the blows, not away from them','Tap Roll. Go through the blows, not away from them',()=>F.boss],
 ['cast','Press 1 for your first spell. Nobody else knows it','Tap a round icon to cast. Nobody else knows your spells',()=>F.boss],['guard','Gold edge: tap Shift as it lands and you parry it','Gold edge: tap Guard as it lands and you parry it',()=>F.boss],['drink','F drinks a flask','Tap Flask to heal',()=>F.boss&&F.hp<.5&&F.fl>0]];
function coach(dt){if(intro>0)return;moved+=Math.min(20,Math.hypot(F.hero[0]-lx,F.hero[1]-ly));[lx,ly]=F.hero;const done=k=>{if(!taught.has(k)){taught.add(k);store.set('taught',[...taught]);if(lesson?.[0]==k)lesson=null}};
 if(moved>260&&!F.near)done('move');for(const e of F.ev){if(e=='Hit')done('hit');if(e=='Roll')done('roll');if(e=='Parry')done('guard');if(e=='Heal'||e=='Drink')done('drink');if(['Cinder','Sun','Rage','Gale','Tide','Rime','Breath','Cut'].includes(e))done('cast')}
 lessonAge+=dt;if(lesson&&(lessonAge>9||!lesson[3]())){if(lessonAge>9&&lesson[0]!='move')done(lesson[0]);lesson=null}if(!lesson){const n=LESSONS.find(l=>!taught.has(l[0])&&l[3]());if(n&&(taught.has('move')||n[0]=='move')){lesson=n;lessonAge=0}}}
const WHY={gold:'That blow had a gold edge. Guard just as it lands and you parry it.',red:'Red edges break through a guard. Roll into them.',ring:'Roll as the ring reaches you. It passes over.',fire:'Fire stays on the floor. Fight somewhere clean.',Flood:'When he kneels, run to him and keep pushing forward. You crawl inside.','Thrown lamp':'Her lamp leaves fire behind. Roll toward her, not away.',Bones:'Bones rise where the floor glows. Keep moving.','From below':'When he digs down, watch the floor and roll as it cracks.',Scythe:'The scythe comes back. Count two passes.'};
function hud(){const u=H/1080*DPR,w=W/H*1080;c2.setTransform(1,0,0,1,0,0);c2.clearRect(0,0,view.width,view.height);if(!F||mode!='play')return;c2.setTransform(u,0,0,u,0,0);
 const text=(s,x,y,z,col,f='Fell',al='left')=>{c2.font=`${z}px ${f}`;c2.textAlign=al;c2.fillStyle='rgba(0,0,0,.75)';c2.fillText(s,x+2,y+2);c2.fillStyle=col;c2.fillText(s,x,y)};
 if(intro>0){const k=INTRO-intro,e=Math.min(1,k*2.5,intro*1.6),b=DATA.Bosses[pick.foe];c2.fillStyle='#050204';c2.fillRect(0,0,w,120*e);c2.fillRect(0,1080-120*e,w,120);c2.globalAlpha=Math.max(0,Math.min(1,(k-.4)*2,(intro-1)*2));const z=Math.min(124,w*.062);text(b.Title,w/2,850,z,'#f6e6cc','Fell','center');text(b.Line,w/2,850+z*.52,z*.36,'#ffb36b','FellI','center');c2.globalAlpha=1;return}
 // The edges of the screen redden as you near death
 redEdge+=((F.dead?.5:F.hp<.35?.55+.2*Math.sin(performance.now()/170):0)-redEdge)*.1;if(redEdge>.01){const g=c2.createRadialGradient(w/2,540,430,w/2,540,Math.hypot(w/2,540));g.addColorStop(0,'rgba(120,0,6,0)');g.addColorStop(1,`rgba(140,4,10,${redEdge})`);c2.fillStyle=g;c2.fillRect(0,0,w,1080)}
 const bar=(x,y,l,h,s,a,b,s2)=>{c2.fillStyle='rgba(6,3,8,.78)';c2.fillRect(x-4,y-4,l+8,h+8);c2.strokeStyle='rgba(214,178,120,.55)';c2.lineWidth=2;c2.strokeRect(x-4,y-4,l+8,h+8);if(s2!=null){c2.fillStyle='rgba(226,190,130,.9)';c2.fillRect(x,y,l*Math.max(0,s2),h)}const g=c2.createLinearGradient(0,y,0,y+h);g.addColorStop(0,b);g.addColorStop(1,a);c2.fillStyle=g;c2.fillRect(x,y,l*Math.min(1,Math.max(0,s)),h)};
 const m=60+(touch?Math.min(150,Math.max(0,(w-1920)*.35)):0),big=touch?1.35:1.12;
 bar(m,54,F.hw*big,20*big,F.hp,'#7e1519','#d0403c',F.hps);bar(m,54+35*big,F.sw*big,11*big,F.st,'#2f6b3d','#74b878');bar(m,54+60*big,F.fw*big,11*big,F.fo,'#2c469e','#7f9bf0');
 for(let i=0;i<F.fl;i++){const x=m+13*big+i*31*big,y=54+103*big,s=big;c2.fillStyle='#e8622c';c2.strokeStyle='#f0d9ae';c2.lineWidth=2.5*s;c2.beginPath();c2.moveTo(x-4*s,y-15*s);c2.lineTo(x-4*s,y-7*s);c2.arc(x,y+2*s,10*s,-2,5.14);c2.lineTo(x+4*s,y-15*s);c2.closePath();c2.fill();c2.stroke()}
 if(!F.fl)text('No flasks left',m,54+110*big,22*big,'#a99c8d','Sans');
 // Spells
 const n=F.book.length,R=touch?47:37,gap=touch?104:86,x0=touch?w-m-(w>1920?700:706)-(n-1)*gap-R+20:w/2-(n-1)*gap/2,y0=touch?1006:1016;slots=[];
 if(!watch)F.book.forEach(([i,can,held,cost],k)=>{const x=x0+k*gap,pop=tapped[0]==k?Math.max(0,1-(performance.now()-tapped[1])/250):0;slots.push([x,y0,R]);icon(c2,i,x,y0,R*(held?1.1:1)*(1+pop*.2),i==8?'#ffe2a0':hue(i),held,can);if(!touch)text(k+1,x,y0-R-9,21,held?'#fff3dc':'#c9b9a4','Sans','center')});
 const held=F.book.findIndex(b=>b[2]);if(!watch&&held>=0){const x=touch?x0+(n-1)*gap/2:w/2;text(F.art,x,y0-R-(touch?16:40),touch?30:28,F.can?'#f2eadb':'#9a9088','FellI','center')}
 if(F.boss){const l=640,x=(w-l)/2,y=60;text(F.title,x,y,36,'#f2eadb');bar(x,y+15,l,16,F.bh,'#7e1519','#c8393a',F.bs);if(F.po>.01){c2.fillStyle='#f0b84a';const s=l*Math.min(1,F.po);c2.fillRect(w/2-s/2,y+40,s,6)}for(const p of[.33,.66])if(F.bh>p){c2.fillStyle='rgba(250,230,190,.8)';c2.fillRect(x+l*p-1,y+13,2,20)}}
 if(F.lock&&F.boss&&!F.him.hide){const v=at(F.foe[0],F.foe[1],{Ossric:170,Vesna:112,Corvane:180}[live.f]).project(cam),x=(v.x+1)*w/2,y=(1-v.y)*540;if(v.z<1){c2.save();c2.translate(x,y);c2.rotate(.7854);c2.fillStyle='rgba(255,226,170,.95)';c2.fillRect(-5,-5,10,10);c2.strokeStyle='rgba(20,8,8,.7)';c2.lineWidth=2;c2.strokeRect(-6,-6,12,12);c2.restore()}}
 if(watch)text('Watching a playtester',w/2,130,30,'#f0b84a','FellI','center');
 if(F.near&&!watch&&!touch&&(F.pts>0||F.stage>0||!F.alive))text((F.alive?'':'E  Ring the bell again      ')+(F.pts>0?'T  Take a new power':'T  Your powers'),w/2,900,30,'#ffd08a','Fell','center');
 const say=lesson&&taught.size<6?lesson[touch?2:1]:'';
 if(F.ma>=0&&F.ma<2.8&&F.msg){c2.globalAlpha=Math.min(1,(2.8-F.ma)*2);text(F.msg,w/2,F.ba<3.2&&F.ban&&F.ban!=F.title?450:290,36,'#f2eadb','FellI','center');c2.globalAlpha=1}
 else if(say&&!F.dead&&!watch){c2.globalAlpha=Math.min(1,lessonAge*3);c2.font='32px Sans';const l=c2.measureText(say).width+60;c2.fillStyle='rgba(8,3,9,.72)';c2.fillRect(w/2-l/2,178,l,62);c2.fillStyle='#ffb36b';c2.fillRect(w/2-l/2,178,5,62);text(say,w/2,220,32,'#f8ecd8','Sans','center');c2.globalAlpha=1}
 // Your fall, and what to try next time
 if(F.dead&&fell){const a=Math.min(1,F.ba*1.4);c2.globalAlpha=a;const g=c2.createLinearGradient(0,330,0,760);g.addColorStop(0,'rgba(5,1,3,0)');g.addColorStop(.3,'rgba(5,1,3,.86)');g.addColorStop(.7,'rgba(5,1,3,.86)');g.addColorStop(1,'rgba(5,1,3,0)');c2.fillStyle=g;c2.fillRect(0,330,w,430);text('You have fallen',w/2,535,108,'#d8453f','Fell','center');text(WHY[fell.by]||'Watch the shoulders. Every blow is announced.',w/2,605,34,'#f2eadb','FellI','center');if(fell.mercy<1)text(`The ash hardens you. Blows now hurt ${Math.round((1-fell.mercy)*100)}% less`,w/2,655,28,'#ffb36b','Sans','center');c2.globalAlpha=1}
 else if(F.ba<3.2&&F.ban&&F.ban!=F.title){c2.globalAlpha=Math.max(0,Math.min(1,F.ba*4,(3.2-F.ba)*1.5));const g=c2.createLinearGradient(w*.15,0,w*.85,0);g.addColorStop(0,'rgba(3,1,4,0)');g.addColorStop(.5,'rgba(3,1,4,.62)');g.addColorStop(1,'rgba(3,1,4,0)');c2.fillStyle=g;c2.fillRect(0,250,w,150);text(F.ban,w/2,335,72,css(F.bc.map(v=>v*.8+.2)),'Fell','center');text(F.sub,w/2,378,29,'#ece4d6','FellI','center');c2.globalAlpha=1}
 for(const[i,x,y,q,on]of F.pad){c2.beginPath();c2.arc(x,y,q,0,7);c2.fillStyle=i<2?'rgba(110,16,24,.5)':'rgba(16,10,20,.5)';c2.fill();c2.lineWidth=on?8:4;c2.strokeStyle=i==4?css(F.ac,on?1:.75):on||(i==8&&F.lock)?'rgba(255,211,130,.95)':'rgba(236,228,214,.45)';c2.stroke();text(NAMES[i]||'',x,y+q*.12,Math.max(27,q*.36),'#f2eadb','Sans','center')}
 if(F.stick){const[x,y,a,b]=F.stick;c2.fillStyle='rgba(236,228,214,.1)';c2.beginPath();c2.arc(x,y,130,0,7);c2.fill();c2.fillStyle='rgba(236,228,214,.35)';c2.beginPath();c2.arc(a,b,62,0,7);c2.fill()}}

// ---------- Every frame ----------
let last=0,slow=0,count=0,trims=0,walked=0,wx=0,wy=0;
function pace(ms){if(ms>200||document.hidden)return;slow+=ms;if(++count<70)return;const a=slow/count;slow=count=0;
 if(a>24&&trims<7){trims++;if(trims==3){lamps.forEach((l,i)=>l.visible=i%2==0);for(const l of lamps)l.intensity=l.userData.i*1.5}else if(trims==5){r.shadowMap.enabled=false;sun.castShadow=false}else{scale=Math.max(.5,scale*.84);size()}}}
export function frame(dt,draw=true){
 const[pa,ps,py,pp]=pads(dt);const stop=['pause','evolve','keys','story'].includes(mode);if(intro>0&&mode=='play'){intro-=dt;clear();press=0}
 if(mode=='play'){const k=c=>down.has(c)?1:0,s=.0025*set.sens;const yaw=mx*s+py*set.sens+(k('ArrowRight')-k('ArrowLeft'))*2.4*dt,pit=my*.0018*set.sens+pp*set.sens+(k('ArrowDown')-k('ArrowUp'))*1.2*dt;const w=W/H*1080;
  const ask=X.input(k('KeyW')-k('KeyS')+pa,k('KeyD')-k('KeyA')+ps,yaw,pit,(k('ShiftLeft')||k('ShiftRight')||padGuard?1:0)|(k('Space')||padDodge?2:0),press,w,Math.min(150,Math.max(0,(w-1920)*.35)));press=mx=my=0;if(ask==1)ring();else if(ask==2)pause()}
 if(!stop||!F){const o=str(X.frame(stop?0:dt,W/H,mode=='play'?1:0));F=JSON.parse(o);const f=new Float32Array(mem.buffer,X.matrices(),X.matrixCount()),e=F.ends;
  place(live.h,f,0,e[0]);place(live.f,f,e[0],e[1]);place('arena'+FOE.indexOf(live.f),f,e[1],e[2]);place('room',f,e[2],e[3]);for(const o of groups[live.f])o.visible=!F.him.hide&&!window.boaAlone;heat(live.h,F.me.heat);heat(live.f,F.him.heat);paint(live.h,F.me.tint,F.me.blade);paint(live.f,F.him.tint,F.him.blade);
  glow(X.glows(),X.glowCount());solid(X.solids(),X.solidCount());
  if(!idle()){for(const[a,b,c]of F.snd)snd.own(a,b,c);snd.events(F.ev);for(const e of F.ev){if(e=='Hurt'||e=='GuardBreak')rumble(.8,180);else if(e=='Parry'||e=='PostureBreak')rumble(1,130);else if(e=='Hit')rumble(.3,60)}walked+=Math.hypot(F.hero[0]-wx,F.hero[1]-wy);if(walked>95){walked=0;if(!F.dead)snd.step()}}[wx,wy]=F.hero;
  if(mode=='play'&&!watch){coach(dt);for(const e of F.ev)if(e=='Died')fell={by:F.by,mercy:F.mercy}}
  if(F.wins>seenWins&&mode=='play'){seenWins=F.wins;if(!watch)wonAt=performance.now()}}
 if(wonAt&&mode=='play'&&performance.now()-wonAt>3800){wonAt=0;won()}
 if(!wonAt&&mode!='won')snd.score({fight:!idle()&&F.boss?1:0,phase:F.ph});else snd.score({fight:0,phase:1});
 spell.color.setRGB(F.light[1],F.light[2],F.light[3]);spell.intensity=Math.min(26,F.light[0]*1.1);lamp.intensity=F.lamp[0]*1.5;lamp.position.copy(at(F.lamp[1],F.lamp[2],F.lamp[3]));spell.position.copy(at(F.hero[0],F.hero[1],95));
 let fov=F.fov;cam.position.copy(at(...F.eye));cam.lookAt(at(...F.to));
 if(idle()){orbit+=dt*.25;const dx=F.hero[0]-F.foe[0],dy=F.hero[1]-F.foe[1],gap=Math.hypot(dx,dy)||1,a=Math.atan2(dy,dx)+.95+Math.sin(orbit)*.3+(mode=='title'?.35:0),k=Math.min(.42,110/gap),x=mix(F.hero[0],F.foe[0],k),y=mix(F.hero[1],F.foe[1],k),d={Ossric:470,Vesna:350,Corvane:560}[live.f];
  cam.position.copy(at(x+Math.cos(a)*d,y+Math.sin(a)*d,150));const l=Math.hypot(cam.position.x,cam.position.z);if(l>7.7){cam.position.x*=7.7/l;cam.position.z*=7.7/l}cam.lookAt(at(x,y,{Ossric:175,Vesna:125,Corvane:185}[live.f]));cam.translateX(mode=='title'?-1.9:-1.15);if(mode=='title')cam.translateZ(.8);fov=78}
 if(intro>0&&mode=='play'){
  // The warden first, then back to you
  const k=INTRO-intro,dx=F.hero[0]-F.foe[0],dy=F.hero[1]-F.foe[1],a=Math.atan2(dy,dx)-.75+k*.22,hi={Ossric:345,Vesna:150,Corvane:270}[live.f],d={Ossric:680,Vesna:350,Corvane:640}[live.f]-k*26,s=Math.max(0,Math.min(1,(k-(INTRO-1.3))/1.3)),e=s*s*(3-2*s);
  const A=at(F.foe[0]+Math.cos(a)*d,F.foe[1]+Math.sin(a)*d,hi*.55+k*8),B=at(F.foe[0],F.foe[1],hi*.74),A2=at(...F.eye),B2=at(...F.to);cam.position.lerpVectors(A,A2,e);cam.lookAt(B.lerp(B2,e));fov=mix(46,F.fov,e)}
 ahead.value=mode=='play'?.75*Math.max(0,Math.min(1,(190-Math.hypot(F.hero[0]-F.foe[0],F.hero[1]-F.foe[1]))/60)):0;
 ashes.material.uniforms.t.value+=stop?0:dt;ashes.material.uniforms.px.value=r.domElement.height;for(const m of shafts)m.material.uniforms.t.value+=dt;
 const q=at(F.hero[0],F.hero[1],260).lerp(cam.position,.55);q.y+=.8;key.position.copy(q);
 const low=mode=='play'?.045*(intro>0?Math.max(0,1-intro/1.3):1):0;low?cam.setViewOffset(W,H,0,H*low,W,H):cam.clearViewOffset();
 cam.fov=2*Math.atan(Math.tan(fov*Math.PI/360)*H/W)*180/Math.PI;cam.updateProjectionMatrix();window.boaLook?.(cam,F,at);bloom.strength=.42+F.flash*.7;
 const g=grade.uniforms;g.sat.value=1.12*(1-(idle()?0:.7*F.dread))*(1-(idle()?0:.45*F.calm))*(stop?.5:1);g.gain.value=(1-(idle()?0:.42*F.gloom))*(stop?.55:1);g.dark.value=Math.min(1,.62+.25*F.dread+.12*F.calm+.2*F.gloom);g.flash.value=Math.min(.3,F.flash*.35);g.split.value=.0012+F.flash*.012+F.dread*.004;g.t.value=performance.now()%1000/160;
 if(draw)co.render();hud()}
function loop(t){const ms=t-last;last=t;pace(ms);try{frame(Math.min(.1,ms/1000))}catch(e){fail(e);return}requestAnimationFrame(loop)}
const fail=e=>{console.error(e);$('load').hidden=false;$('load').textContent='Something broke: '+(e.message||e)+'. Reload the page to try again.'};

const pause=()=>{$('retry').hidden=watch;$('pauseTitle').textContent=watch?'Watching':'Paused';$('quit').textContent=climb?'Save and leave':watch?'Stop watching':'Leave the fight';show('pause')};
let keysFrom='title';const KEYS=()=>touch?[['Left side','Drag to move'],['Right side','Drag to look'],['Attack, Strong','A quick chain, or one slow heavy blow'],['Roll','Tap to dodge. Hold to sprint'],['Guard','Hold to block. Just in time: parry'],['Round icons','Tap a spell to cast it'],['Cast','Your last spell again'],['Gold edge','Parry it or roll'],['Red edge','Roll. A guard will not stop it'],['White ring','A trap. Hold your attack and wait']]
 :[['W A S D, mouse','Move and look'],['Left click or J','Attack, three in a row'],['Right click or K','Strong attack'],['Space','Dodge. Hold it to sprint'],['Shift','Guard. Just in time: parry'],['1, 2, 3','Cast your own spells. The last number is your fused one'],['Wheel, X','Choose a spell, cast it again'],['R','Quick shot'],['F','Drink a flask'],['Q','Lock on'],['Gold edge','Parry it or roll'],['Red edge','Roll. A guard will not stop it'],['White ring','A trap. Hold your attack and wait'],['Esc','Pause']];
function openKeys(){keysFrom=mode;$('keyTable').replaceChildren(...KEYS().map(([a,b])=>{const q=el('tr');q.append(el('td','',a),el('td','',b));return q}));show('keys')}
$('keysClose').onclick=()=>keysFrom=='play'?resume():show(keysFrom);$('keysOpen').onclick=()=>openKeys();
$('help').onclick=()=>{keysFrom='title';$('pauseTitle').textContent='Sound and controls';for(const i of['retry','quit'])$(i).hidden=true;$('resume').textContent='Back';show('pause')};
$('climb').onclick=()=>{snd.wake();if(run){climb=true;pick.hero=run.hero;pick.level=run.level;story()}else setup(true)};$('anew').onclick=()=>setup(true);$('single').onclick=()=>setup(false);$('back').onclick=()=>home();
$('fight').onclick=go;$('resume').onclick=()=>{if($('resume').textContent=='Back'){$('resume').textContent='Keep fighting';$('quit').hidden=false;home()}else resume()};$('quit').onclick=leave;$('again').onclick=()=>fight(1);$('retry').onclick=()=>fight(1);$('next').onclick=()=>{if(climb)return story();pick.foe=(pick.foe+1)%FOE.length;fight(2)};$('leave').onclick=leave;$('close').onclick=resume;$('stop').onclick=()=>pause();
$('watch').onclick=()=>{snd.wake();begin(1+(Math.random()*(DATA.Testers.length-1)|0));show('play')};
for(const[i,k]of[['vFx','fx'],['vMusic','music'],['vSens','sens']]){$(i).value=set[k];$(i).oninput=()=>{set[k]=+$(i).value;store.set('set',set);snd.levels(set)}}snd.levels(set);
(async()=>{try{await Promise.all([boot(),...['Fell','FellI','Sans'].map(f=>document.fonts.load('20px '+f))]);X.start(pick.hero,pick.foe,pick.level,pick.build,0,3,0,7);stage();options();size();addEventListener('resize',size);home();$('load').hidden=true;window.boa={X,frame,get F(){return F},get pick(){return pick},fight,ring,show,won,begin,setup,home,story,climbOn,openKeys,skip:()=>intro=0,set run(v){run=v},info:()=>({tris:r.info.render.triangles,W,H,scale,trims})};if(!window.boaStill)requestAnimationFrame(t=>{last=t;loop(t)})}catch(e){fail(e)}})();
