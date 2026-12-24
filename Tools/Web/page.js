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
const at=(x,y,z)=>new T.Vector3(y/100,z/100,-x/100),coarse=touch?1.5:1;
let r,scene,cam,co,bloom,grade,sun,P,groups={},mats={},spell,lamp,key,lamps=[],glow,solid,built=new Set();
function material(who,s){const q=P[s];mats[who]??={};if(mats[who][s])return mats[who][s];let m;
 if(q[3]>0){m=new T.MeshBasicMaterial();m.color.setRGB(q[0]*q[3],q[1]*q[3],q[2]*q[3]);if(s.startsWith('Ecl')||s=='Window')m.fog=false}
 else{m=new T.MeshLambertMaterial();m.color.setRGB(q[0],q[1],q[2]);const u={uA:{value:new T.Color().setRGB(...P.Ash.slice(0,3))},uF:{value:new T.Color()}};m.userData.u=u;
  m.onBeforeCompile=h=>{Object.assign(h.uniforms,u);h.vertexShader='attribute vec3 ash;varying vec3 vA;\n'+h.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\nvA=ash;');h.fragmentShader='varying vec3 vA;uniform vec3 uA;uniform vec3 uF;\n'+h.fragmentShader.replace('#include <color_fragment>','diffuseColor.rgb=mix(diffuseColor.rgb,uA,vA.x)*vA.y*(1.-.6*vA.z);').replace('#include <emissivemap_fragment>','totalEmissiveRadiance+=uF*vA.z*vA.z;')};m.customProgramCacheKey=()=>'ash'}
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
function stage(){
 r=new T.WebGLRenderer({canvas:$('view'),antialias:false,powerPreference:'high-performance'});r.toneMapping=T.ACESFilmicToneMapping;r.toneMappingExposure=.92;r.shadowMap.enabled=true;r.shadowMap.type=T.PCFShadowMap;
 scene=new T.Scene();scene.fog=new T.FogExp2(0x33203a,.017);const G=JSON.parse(str(X.scene()));P=G.pal;
 scene.add(new T.Mesh(new T.SphereGeometry(500,32,16),new T.ShaderMaterial({side:1,depthWrite:false,vertexShader:'varying vec3 v;void main(){v=normalize(position);gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}',fragmentShader:'varying vec3 v;void main(){float h=max(v.y,0.);gl_FragColor=vec4(mix(vec3(.23,.075,.075),vec3(.018,.014,.05),smoothstep(-.02,.45,h)),1.);}'})));
 scene.add(new T.HemisphereLight(0x7d78c0,0x2a1820,.62));sun=new T.DirectionalLight(0xff9a62,2.3);sun.position.copy(at(...G.sun.map(x=>x*-4000)));sun.castShadow=true;sun.shadow.mapSize.setScalar(touch?1024:2048);Object.assign(sun.shadow.camera,{left:-20,right:20,top:20,bottom:-20,far:120});sun.shadow.normalBias=.03;scene.add(sun);
 const moon=new T.DirectionalLight(0x6f7cff,.55);moon.position.set(-8,14,10);scene.add(moon);
 const light=(c,i,d,x,y,z)=>{const l=new T.PointLight(c,i,d);l.position.copy(at(x,y,z));l.userData.i=i;scene.add(l);return l};
 for(const t of G.torches)lamps.push(light(0xff7a2c,26,11,t[0]*.96,t[1]*.96,t[2]+45));for(const f of G.fires)lamps.push(light(0xff7a2c,34,9,f[0]*.95,f[1]*.95,160));
 light(0xffa040,8,11,G.lantern[0]+20,G.lantern[1],150);spell=light(0xffffff,0,9,0,0,95);lamp=light(0xffb46a,0,13,0,0,100);lamp.decay=1.6;key=light(0xb9c4ff,9,14,0,0,200);key.decay=1.4;
 glow=effects(new T.MeshBasicMaterial({side:2,vertexColors:true}));solid=effects(new T.MeshLambertMaterial({side:2,vertexColors:true,flatShading:true}));
 cam=new T.PerspectiveCamera(50,1,.08,1200);co=new EffectComposer(r,new T.WebGLRenderTarget(8,8,{type:T.HalfFloatType,samples:touch?2:4}));co.addPass(new RenderPass(scene,cam));bloom=new UnrealBloomPass(new T.Vector2(8,8),.42,.55,1);co.addPass(bloom);co.addPass(new OutputPass());
 // Color, vignette, grain and the flash, all in one last pass
 grade=new ShaderPass({uniforms:{tDiffuse:{value:null},sat:{value:1},gain:{value:1},dark:{value:.6},flash:{value:0},split:{value:0},asp:{value:1.7},t:{value:0}},vertexShader:'varying vec2 u;void main(){u=uv;gl_Position=vec4(position,1.);}',
  fragmentShader:`varying vec2 u;uniform sampler2D tDiffuse;uniform float sat,gain,dark,flash,split,asp,t;
  float n(vec2 p){return fract(sin(dot(p,vec2(12.9898,78.233))+t)*43758.5453);}
  void main(){vec2 d=u-.5;vec3 c=vec3(texture2D(tDiffuse,u+d*split).r,texture2D(tDiffuse,u).g,texture2D(tDiffuse,u-d*split).b);
  c=mix(vec3(dot(c,vec3(.213,.715,.072))),c,sat);c=((c-.5)*1.08+.5)*gain;float v=smoothstep(.42,1.02,length(d*vec2(asp,1.)));c=mix(c,vec3(.016,.004,.024),v*dark);
  c+=(n(gl_FragCoord.xy)-.5)*.035;c=mix(c,vec3(1.,.925,.84),flash);gl_FragColor=vec4(c,1.);}`});co.addPass(grade);
 shape('arena',0);shape('room',1);for(const[w,i]of[['arena',0],['room',1]]){const p=X.still(i);place(w,new Float32Array(mem.buffer,p),0,X.matrixCount());heat(w,.5)}}
function size(){const w=innerWidth,h=innerHeight;turned=touch&&h>w;W=turned?h:w;H=turned?w:h;const s=$('stage').style;s.width=W+'px';s.height=H+'px';s.transform=turned?`translateX(${w}px) rotate(90deg)`:'';$('stage').classList.toggle('low',H<460);
 document.documentElement.style.setProperty('--u',Math.min(H/1080,W/1500)+'px');DPR=Math.min(devicePixelRatio||1,2);const c=$('hud');c.width=W*DPR;c.height=H*DPR;
 const most=touch?800:1440,k=Math.min(DPR,most/H)*scale;r.setPixelRatio(1);r.setSize(Math.round(W*k),Math.round(H*k),false);co.setPixelRatio(1);co.setSize(Math.round(W*k),Math.round(H*k));cam.aspect=W/H;grade.uniforms.asp.value=W/H}

// ---------- States: menu, play, pause, evolve, won ----------
let mode='menu',watch=false,F=null,live=null,seed=()=>1+Math.random()*2e9>>>0,seenWins=0,wonAt=0,orbit=.6;
const show=m=>{mode=m;for(const i of['menu','pause','evolve','won'])$(i).hidden=i!=m;$('hint').hidden=m!='play'||touch;$('stop').hidden=m!='play';if(m!='play'){X.letGo();clear();if(document.pointerLockElement)document.exitPointerLock()}snd.hush(m=='pause'||m=='evolve')};
function begin(tester,keep=0){const h=HERO[pick.hero],f=FOE[pick.foe];X.start(pick.hero,pick.foe,pick.level,pick.build,tester,3,keep,seed());shape(h,2+pick.hero);shape(f,6+pick.foe);for(const w of[...HERO,...FOE])if(groups[w])for(const o of groups[w])o.visible=w==h||w==f;live={h,f};seenWins=0;wonAt=0;watch=tester>=0;X.touching(touch?1:0)}
function fight(keep){snd.wake();store.set('pick',pick);begin(-1,keep);show('play');grab();$('hint').classList.remove('gone');setTimeout(()=>$('hint').classList.add('gone'),14000)}
const demo=()=>{begin(0);for(let i=0;i<110;i++)X.frame(.0999,W/H||1.7,0);orbit=.6};
const grab=()=>{if(!touch&&mode=='play'&&!watch)try{$('stage').requestPointerLock?.()?.catch?.(()=>{})}catch{}};
const el=(t,c,x)=>{const e=document.createElement(t);if(c)e.className=c;if(x!=null)e.textContent=x;return e};
const best=()=>store.get('best',{}),bestKey=()=>`${live.h}-${live.f}-${pick.level}`,clock=s=>`${s/60|0}:${String(Math.floor(s%60)).padStart(2,'0')}`;
function options(){const rows=[['heroes',DATA.Classes,'hero',c=>c.Title],['foes',DATA.Bosses,'foe',c=>c.Title],['levels',DATA.Difficulty,'level',c=>c['---']],['builds',DATA.Builds,'build',c=>c['---']=='Fresh'?'No build':c['---']]];
 for(const[id,l,k,n]of rows){const b=$(id);b.replaceChildren(...l.map((c,i)=>{const e=el('button','',n(c));e.setAttribute('aria-pressed',pick[k]==i);e.onclick=()=>{snd.wake();if(pick[k]==i)return;pick[k]=i;store.set('pick',pick);options();if(k=='hero'||k=='foe')demo()};return e}))}
 const c=DATA.Classes[pick.hero],p=DATA.Powers.find(p=>p['---']==c.Principle),b=best()[`${HERO[pick.hero]}-${FOE[pick.foe]}-${pick.level}`];$('who').textContent=c.Line;$('gift').textContent=`${p.Art}: ${p.Does}`;$('gift').style.color='#'+p.ColorHex;$('best').textContent=b?`Your best: ${clock(b.t)}, ${b.g} rank`:'Not beaten yet'}
const grades=[['S','#ffd36b'],['A','#f3a35a'],['B','#d8c8b0'],['C','#a99c8d']];
function won(){const[t,h,p,f]=F.won,s=(h==0?3:h<=2?2:h<=5?1:0)+(t<45?2:t<90?1:0)+(p>=3?1:0)+(f==0?1:0),g=grades[s>=5?0:s>=3?1:s>=1?2:3],b=best(),k=bestKey(),old=b[k];const isNew=!old||t<old.t;if(isNew){b[k]={t,g:g[0]};store.set('best',b)}
 $('grade').textContent=g[0];$('grade').style.color=g[1];$('wonTitle').textContent=DATA.Bosses[pick.foe].Won;$('stats').replaceChildren(...[['Time',clock(t)+(isNew?' (best)':'')],['Hits taken',h],['Parries',p],['Flasks',f],['Deaths',F.deaths]].map(([a,b])=>{const d=el('div');d.append(el('dt','',a),el('dd','',b));return d}));$('next').textContent='Fight '+DATA.Bosses[(pick.foe+1)%FOE.length]['---'];show('won')}
let chosen=0;
function ring(){const E=JSON.parse(str(X.evolution()));if(!E.near)return;show('evolve');draw(E.stage?E.second:E.own);
 function draw(i){chosen=i;const E=JSON.parse(str(X.evolution())),own=DATA.Powers.find(p=>p['---']==E.powers[E.own].id),c=E.powers[i],I=DATA.Powers.find(p=>p['---']==c.id);
  $('ring').replaceChildren(...E.powers.map((p,n)=>{const a=(n-E.own)/8*6.2832-1.5708,q=DATA.Powers.find(x=>x['---']==p.id),b=el('button','',q.Title);b.style.left=50+Math.cos(a)*38+'%';b.style.top=50+Math.sin(a)*40+'%';b.style.setProperty('--c','#'+q.ColorHex);b.append(el('small','',Math.round(p.next*100)+'%'));b.disabled=E.stage>0&&!p.has;b.setAttribute('aria-pressed',n==i);b.onclick=()=>draw(n);return b}),Object.assign(el('p','',`${E.stage} of 3`)));
  const same=c.id==own['---'],fu=DATA.Fusions.find(f=>f['---']==c.id+own['---']||f['---']==own['---']+c.id),hero=DATA.Classes[pick.hero];
  $('eName').textContent=(same?'True ':I.Adjective+' ')+hero.Short;$('eName').style.color='#'+I.ColorHex;$('eFuse').textContent=same?`${I.Art} at nearly double strength`:`${fu?.Title||'Fused'}: ${own.Art} and ${I.Art} in one cast`;$('eArt').textContent=I.Art+'. '+I.Does;$('eOn').textContent='Always on. '+I.AlwaysOn;$('eLeft').textContent=E.points?`Evolutions left: ${E.points}`:'No evolutions left. Beat a boss to earn one';
  $('take').disabled=!c.may;$('vow').hidden=!c.vow;$('take').onclick=()=>{if(X.evolve(i,0)){snd.play('great',.7,2);after(i)}};$('vow').onclick=()=>{if(X.evolve(i,1)){snd.play('great',.7,1.5);after(i)}};$('forget').onclick=()=>{X.forget();draw(E.own)}}
 const after=i=>{const E=JSON.parse(str(X.evolution()));if(E.points&&E.stage<3)draw(i);else resume()}}
const resume=()=>{show('play');grab()};

// ---------- Controls ----------
const down=new Set();let press=0,mx=0,my=0,padWas=[],padGuard=false,padDodge=false,mouse=0,dragging=false;
const clear=()=>{down.clear();press=mx=my=0;mouse=0;dragging=false;padGuard=padDodge=false};
const KEY={KeyJ:1,KeyK:2,KeyX:4,KeyR:16,KeyF:32,KeyQ:64,KeyE:128,KeyB:512};
addEventListener('keydown',e=>{if(e.metaKey||e.ctrlKey)return;const c=e.code;if(c=='Escape'||(c=='KeyP'&&mode!='menu')){if(mode=='play')show('pause');else if(mode=='pause'||mode=='evolve')resume();return}
 if(c=='Enter'&&mode=='menu'&&!e.target.closest?.('button,input')){fight();return}if(mode!='play')return;if(/^(Space|Tab|Arrow)/.test(c))e.preventDefault();if(e.repeat)return;down.add(c);
 if(c=='KeyH'){$('hint').classList.toggle('gone');return}if(c=='KeyT'){F?.near&&!watch?ring():press|=256;return}if(c=='KeyC'||c=='KeyV'){if(F?.near)show('pause');else press|=8;return}if(c=='KeyN'&&F?.near){show('pause');return}press|=KEY[c]||0});
addEventListener('keyup',e=>down.delete(e.code));addEventListener('blur',()=>{clear();if(mode=='play')show('pause')});document.addEventListener('visibilitychange',()=>{if(document.hidden&&mode=='play')show('pause')});
let wasLocked=false;document.addEventListener('pointerlockchange',()=>{const on=!!document.pointerLockElement;if(wasLocked&&!on&&mode=='play')show('pause');wasLocked=on});
const view=$('hud');view.addEventListener('mousedown',e=>{if(touch||mode!='play')return;snd.wake();const locked=document.pointerLockElement;if(!locked)grab();dragging=true;press|=[1,64,2][e.button]||0;e.preventDefault()});
addEventListener('mouseup',()=>dragging=false);addEventListener('mousemove',e=>{if(mode!='play'||touch)return;mx+=Math.max(-200,Math.min(200,e.movementX));my+=Math.max(-200,Math.min(200,e.movementY))});addEventListener('contextmenu',e=>e.preventDefault());
const ids=new Map(),spot=t=>{const k=1080/H;return turned?[t.clientY*k,(innerWidth-t.clientX)*k]:[t.clientX*k,t.clientY*k]};
for(const n of['touchstart','touchmove','touchend','touchcancel'])view.addEventListener(n,e=>{e.preventDefault();if(!touch){touch=true;X.touching(1);size();$('hint').hidden=true}snd.wake();for(const t of e.changedTouches){if(n=='touchstart'&&mode=='play'){let i=0;while([...ids.values()].includes(i))i++;ids.set(t.identifier,i)}const i=ids.get(t.identifier);if(i==null)continue;const up=n=='touchend'||n=='touchcancel';X.finger(i,up?0:1,...spot(t));if(up)ids.delete(t.identifier)}},{passive:false});
function pads(dt){let a=0,s=0,y=0,p=0;padGuard=padDodge=false;const g=[...(navigator.getGamepads?.()||[])].find(g=>g&&g.mapping=='standard');if(!g)return[a,s,y,p];
 const v=x=>Math.abs(x)>.18?x:0,on=g.buttons.map(b=>b.pressed),hit=i=>on[i]&&!padWas[i];
 if(mode=='play'){s=v(g.axes[0]);a=-v(g.axes[1]);y=v(g.axes[2])*3*dt;p=v(g.axes[3])*1.6*dt;padGuard=on[4];padDodge=on[1];if(hit(5))press|=1;if(hit(7))press|=2;if(hit(2))press|=4;if(hit(6))press|=8;if(hit(10))press|=16;if(hit(3))press|=32;if(hit(11))press|=64;if(hit(0))press|=128;if(hit(14))F?.near?ring():press|=256;if(hit(9)||(F?.near&&(hit(12)||hit(15))))show('pause')}
 else if(hit(0)||hit(9)){mode=='menu'?fight():mode=='won'?$('again').click():resume()}padWas=on;return[a,s,y,p]}
const rumble=(s,ms)=>{const g=[...(navigator.getGamepads?.()||[])].find(g=>g);g?.vibrationActuator?.playEffect?.('dual-rumble',{duration:ms,strongMagnitude:s,weakMagnitude:s*.6}).catch(()=>{});if(touch)try{navigator.vibrate?.(ms*.4)}catch{}};

// ---------- The HUD ----------
const c2=view.getContext('2d'),NAMES=['Attack','Strong','Roll','Guard','Magic','Second','Shoot','Flask','Lock','Switch','Rest','Change','Build','Evolve'];
const css=(a,o=1)=>{const s=v=>Math.round(255*(v<=.0031308?v*12.92:1.055*Math.min(1,v)**(1/2.4)-.055));return`rgba(${s(a[0])},${s(a[1])},${s(a[2])},${o})`};
let foeGhost=1;
function hud(){const u=H/1080*DPR,w=W/H*1080;c2.setTransform(1,0,0,1,0,0);c2.clearRect(0,0,view.width,view.height);if(!F||mode!='play')return;c2.setTransform(u,0,0,u,0,0);
 const text=(s,x,y,z,col,f='Fell',al='left')=>{c2.font=`${z}px ${f}`;c2.textAlign=al;c2.fillStyle='rgba(0,0,0,.75)';c2.fillText(s,x+2,y+2);c2.fillStyle=col;c2.fillText(s,x,y)};
 const bar=(x,y,l,h,s,col,s2)=>{c2.fillStyle='rgba(6,3,8,.72)';c2.fillRect(x-3,y-3,l+6,h+6);if(s2!=null){c2.fillStyle='rgba(196,164,120,.9)';c2.fillRect(x,y,l*Math.max(0,s2),h)}c2.fillStyle=col;c2.fillRect(x,y,l*Math.min(1,Math.max(0,s)),h)};
 const m=60+(touch?Math.min(150,Math.max(0,(w-1920)*.35)):0),big=touch?1.35:1.12;
 bar(m,54,F.hw*big,18*big,F.hp,'#a3262a',F.hps);bar(m,54+32*big,F.sw*big,12*big,F.st,'#4f8f58');bar(m,54+56*big,F.fw*big,12*big,F.fo,'#4a68c8');
 text(F.form,m,54+100*big,30*big,'#ece4d6');c2.fillStyle=css(F.ac);c2.fillRect(m,54+117*big,13*big,13*big);text(F.art,m+24*big,54+130*big,25*big,F.can?'#ece4d6':'#9a9088','FellI');text(`Flasks ${F.fl}`,m,54+160*big,22*big,'#d0c4b0','Sans');
 if(F.boss){const l=touch?640:840,x=(w-l)/2,y=touch?60:952;text(F.title,x,y,touch?36:32,'#ece4d6');bar(x,y+14,l,15,F.bh,'#a3262a',F.bs);bar(x,y+38,l,6,F.po,'#f0b84a')}
 if(watch)text('Watching a playtester',w/2,130,30,'#f0b84a','FellI','center');
 if(F.near&&!watch&&!touch&&mode=='play')text((F.alive?'E  Rest':'E  Ring the bell again')+'     T  Evolve     C  Change fighter',w/2,820,30,'#f0b84a','Fell','center');
 if(F.ma>=0&&F.ma<2.8&&F.msg){c2.globalAlpha=Math.min(1,(2.8-F.ma)*2);text(F.msg,w/2,touch?690:886,36,'#ece4d6','FellI','center');c2.globalAlpha=1}
 if(F.ba<4&&F.ban&&mode=='play'){c2.globalAlpha=Math.max(0,Math.min(1,F.ba*4,(4-F.ba)*1.5));c2.fillStyle='rgba(3,1,4,.55)';c2.fillRect(0,300,w,170);text(F.ban,w/2,395,84,css(F.bc.map(v=>v*.8+.2)),'Fell','center');text(F.sub,w/2,445,32,'#ece4d6','FellI','center');c2.globalAlpha=1}
 if(mode=='play'){for(const[i,x,y,R,on]of F.pad){c2.beginPath();c2.arc(x,y,R,0,7);c2.fillStyle=i<2?'rgba(110,16,24,.5)':'rgba(16,10,20,.5)';c2.fill();c2.lineWidth=on?8:4;c2.strokeStyle=i==4?css(F.ac,on?1:.75):on||(i==8&&F.lock)?'rgba(255,211,130,.95)':'rgba(236,228,214,.45)';c2.stroke();text(NAMES[i]||'',x,y+R*.12,Math.max(27,R*.36),'#f2eadb','Sans','center')}
  if(F.stick){const[x,y,a,b]=F.stick;c2.fillStyle='rgba(236,228,214,.1)';c2.beginPath();c2.arc(x,y,130,0,7);c2.fill();c2.fillStyle='rgba(236,228,214,.35)';c2.beginPath();c2.arc(a,b,62,0,7);c2.fill()}}}

// ---------- Every frame ----------
let last=0,slow=0,count=0,trims=0,walked=0,wx=0,wy=0;
function pace(ms){if(ms>200||document.hidden)return;slow+=ms;if(++count<70)return;const a=slow/count;slow=count=0;
 if(a>24&&trims<7){trims++;if(trims==3){lamps.forEach((l,i)=>l.visible=i%2==0);for(const l of lamps)l.intensity=l.userData.i*1.5}else if(trims==5){r.shadowMap.enabled=false;sun.castShadow=false}else{scale=Math.max(.5,scale*.84);size()}}}
export function frame(dt,draw=true){
 const[pa,ps,py,pp]=pads(dt);const stop=mode=='pause'||mode=='evolve';
 if(mode=='play'){const k=c=>down.has(c)?1:0,s=.0025*set.sens;const yaw=mx*s+py*set.sens+(k('ArrowRight')-k('ArrowLeft'))*2.4*dt,pit=my*.0018*set.sens+pp*set.sens+(k('ArrowDown')-k('ArrowUp'))*1.2*dt;const w=W/H*1080;
  const ask=X.input(k('KeyW')-k('KeyS')+pa,k('KeyD')-k('KeyA')+ps,yaw,pit,(k('ShiftLeft')||k('ShiftRight')||padGuard?1:0)|(k('Space')||padDodge?2:0),press,w,Math.min(150,Math.max(0,(w-1920)*.35)));press=mx=my=0;if(ask==1)ring();else if(ask==2)show('pause')}
 if(!stop||!F){const o=str(X.frame(stop?0:dt,W/H,mode=='play'?1:0));F=JSON.parse(o);const f=new Float32Array(mem.buffer,X.matrices(),X.matrixCount()),e=F.ends;
  place(live.h,f,0,e[0]);place(live.f,f,e[0],e[1]);place('arena',f,e[1],e[2]);place('room',f,e[2],e[3]);for(const o of groups[live.f])o.visible=!F.him.hide;heat(live.h,F.me.heat);heat(live.f,F.him.heat);paint(live.h,F.me.tint,F.me.blade);paint(live.f,F.him.tint,F.him.blade);
  glow(X.glows(),X.glowCount());solid(X.solids(),X.solidCount());
  if(mode!='menu'){for(const[a,b,c]of F.snd)snd.own(a,b,c);snd.events(F.ev);for(const e of F.ev){if(e=='Hurt'||e=='GuardBreak')rumble(.8,180);else if(e=='Parry'||e=='PostureBreak')rumble(1,130);else if(e=='Hit')rumble(.3,60)}walked+=Math.hypot(F.hero[0]-wx,F.hero[1]-wy);if(walked>95){walked=0;if(!F.dead)snd.step()}}[wx,wy]=F.hero;
  if(F.wins>seenWins&&mode=='play'){seenWins=F.wins;if(!watch)wonAt=performance.now()}}
 if(wonAt&&mode=='play'&&performance.now()-wonAt>3800){wonAt=0;won()}
 if(!wonAt&&mode!='won')snd.score({fight:mode!='menu'&&F.boss?1:0,phase:F.ph});else snd.score({fight:0,phase:1});
 spell.color.setRGB(F.light[1],F.light[2],F.light[3]);spell.intensity=Math.min(26,F.light[0]*1.1);lamp.intensity=F.lamp[0]*1.5;lamp.position.copy(at(F.lamp[1],F.lamp[2],F.lamp[3]));spell.position.copy(at(F.hero[0],F.hero[1],95));
 let fov=F.fov;cam.position.copy(at(...F.eye));cam.lookAt(at(...F.to));
 if(mode=='menu'){orbit+=dt*.25;const dx=F.hero[0]-F.foe[0],dy=F.hero[1]-F.foe[1],gap=Math.hypot(dx,dy)||1,a=Math.atan2(dy,dx)+.95+Math.sin(orbit)*.3,k=Math.min(.42,110/gap),x=mix(F.hero[0],F.foe[0],k),y=mix(F.hero[1],F.foe[1],k),d={Ossric:470,Vesna:350,Corvane:560}[live.f];
  cam.position.copy(at(x+Math.cos(a)*d,y+Math.sin(a)*d,150));const l=Math.hypot(cam.position.x,cam.position.z);if(l>7.7){cam.position.x*=7.7/l;cam.position.z*=7.7/l}cam.lookAt(at(x,y,{Ossric:175,Vesna:125,Corvane:185}[live.f]));cam.translateX(-1.15);fov=78}
 const q=at(F.hero[0],F.hero[1],260).lerp(cam.position,.55);q.y+=.8;key.position.copy(q);
 cam.fov=2*Math.atan(Math.tan(fov*Math.PI/360)*H/W)*180/Math.PI;cam.updateProjectionMatrix();bloom.strength=.42+F.flash*.7;
 const g=grade.uniforms;g.sat.value=1.12*(1-.7*F.dread)*(1-.45*F.calm)*(mode=='evolve'||mode=='pause'?.5:1);g.gain.value=(1-.42*F.gloom)*(mode=='evolve'||mode=='pause'?.55:1);g.dark.value=Math.min(1,.62+.25*F.dread+.12*F.calm+.2*F.gloom);g.flash.value=Math.min(.3,F.flash*.35);g.split.value=.0012+F.flash*.012+F.dread*.004;g.t.value=performance.now()%1000/160;
 if(draw)co.render();hud()}
function loop(t){const ms=t-last;last=t;pace(ms);try{frame(Math.min(.1,ms/1000))}catch(e){fail(e);return}requestAnimationFrame(loop)}
const fail=e=>{console.error(e);$('load').hidden=false;$('load').textContent='Something broke: '+(e.message||e)+'. Reload the page to try again.'};

$('fight').onclick=()=>fight();$('resume').onclick=resume;$('quit').onclick=()=>{options();demo();show('menu')};$('again').onclick=()=>fight(1);$('retry').onclick=()=>fight(1);$('next').onclick=()=>{pick.foe=(pick.foe+1)%FOE.length;fight(1)};$('leave').onclick=$('quit').onclick;$('close').onclick=resume;$('stop').onclick=()=>show('pause');
$('watch').onclick=()=>{snd.wake();begin(1+(Math.random()*(DATA.Testers.length-1)|0));show('play')};
for(const[i,k]of[['vFx','fx'],['vMusic','music'],['vSens','sens']]){$(i).value=set[k];$(i).oninput=()=>{set[k]=+$(i).value;store.set('set',set);snd.levels(set)}}snd.levels(set);
(async()=>{try{await Promise.all([boot(),...['Fell','FellI','Sans'].map(f=>document.fonts.load('20px '+f))]);X.start(pick.hero,pick.foe,pick.level,pick.build,0,3,0,7);stage();options();demo();size();addEventListener('resize',size);show('menu');$('load').hidden=true;window.boa={X,frame,get F(){return F},get pick(){return pick},fight,ring,show,won,begin,info:()=>({tris:r.info.render.triangles,W,H,scale,trims})};if(!window.boaStill)requestAnimationFrame(t=>{last=t;loop(t)})}catch(e){fail(e)}})();
