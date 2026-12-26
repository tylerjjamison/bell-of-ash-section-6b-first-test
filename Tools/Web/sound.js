// With the recorded bank inside (see bank.py) those recordings play. Without it, or where it has none, every sound is made in code: the game's own three, a few more for the hands and feet, and a score that follows the fight
let A,out,duck,fx,room,mus,buf={},next=0,beat=0,mood={fight:0,phase:1,calm:0,low:0},quiet=false,vol={fx:.8,music:.6};
const R=()=>Math.random()*2-1;
const make=(d,f)=>{const n=Math.floor(d*A.sampleRate),b=A.createBuffer(1,n,A.sampleRate),x=b.getChannelData(0);for(let i=0;i<n;i++)x[i]=f(i/A.sampleRate)*Math.min(1,(d-i/A.sampleRate)*40);return b};
const S=(t,h,c)=>Math.sin(6.28318*h*t)*Math.exp(-c*t);
export function wake(){if(A){A.resume();return}
 const C=window.AudioContext||window.webkitAudioContext;if(!C)return;A=new C();out=A.createDynamicsCompressor();out.threshold.value=-14;out.ratio.value=5;
 // Nothing leaves louder than full. The music steps back for the great blows
 const top=A.createDynamicsCompressor(),trim=A.createGain();top.threshold.value=-6;top.knee.value=3;top.ratio.value=20;top.attack.value=.001;top.release.value=.12;trim.gain.value=.76;trim.connect(top);top.connect(A.destination);duck=A.createGain();duck.connect(trim);out.connect(trim);
 fx=A.createGain();mus=A.createGain();levels(vol);fx.connect(out);mus.connect(duck);
 rec=A.createGain();rec.connect(out);song=A.createGain();song.connect(duck);levels(vol);
 room=A.createConvolver();const n=A.sampleRate*2.2|0,ir=A.createBuffer(2,n,A.sampleRate);for(let c=0;c<2;c++){const x=ir.getChannelData(c);for(let i=0;i<n;i++)x[i]=R()*Math.exp(-i/A.sampleRate*3.4)}room.buffer=ir;const w=A.createGain();w.gain.value=.22;room.connect(w);w.connect(out);fx.connect(room);mus.connect(room);
 // the same recipes as EvoSound.cpp
 buf.whack=make(.18,t=>S(t,95,22)*.8+R()*Math.exp(-55*t)*.6);buf.clang=make(.5,t=>S(t,1320,12)*.35+S(t,2110,16)*.25+S(t,3370,24)*.2);buf.bell=make(2.2,t=>S(t,110,1.6)*.4+S(t,220,2)*.3+S(t,262,2.6)*.2+S(t,440,4)*.12);
 // what was struck, and what struck it
 let hush=0;const N=(t,c)=>R()*Math.exp(-c*t),Low=k=>hush+=(R()-hush)*k;
 buf.stone=make(.17,t=>S(t,210,38)*.45+S(t,520,60)*.25+N(t,70)*.6);buf.wet=make(.36,t=>S(t,130,26)*.4+Low(.2)*Math.exp(-13*t)*1.5+N(t,60)*.2);
 buf.bone=make(.15,t=>S(t,640,34)*.4+S(t,1110,48)*.3+N(t,120)*.4);buf.bronze=make(1.1,t=>S(t,196,3.4)*.3+S(t,392,4.4)*.2+S(t,531,6)*.18+S(t,1180,14)*.18+N(t,90)*.3);
 buf.cloth=make(.17,t=>S(t,82,30)*.6+Low(.2)*Math.exp(-30*t)*1.1);buf.steel=make(.36,t=>S(t,1870,15)*.3+S(t,2930,22)*.22+S(t,4410,32)*.14+N(t,140)*.3);
 buf.wood=make(.17,t=>S(t,310,30)*.5+S(t,720,46)*.3+N(t,110)*.3);buf.flood=make(3.2,t=>(Low(.035)*4+Math.sin(6.28318*41*t)*.18)*Math.sin(3.14159*t/3.2));
 let l=0;buf.air=make(.26,t=>{l+=(R()-l)*(.12+.5*Math.sin(Math.min(1,t/.26)*3.14));return l*Math.sin(Math.min(1,t/.26)*3.14)*1.2});
 let q=0;buf.boom=make(1.1,t=>{q+=(R()-q)*.06;return Math.sin(6.28*(44*t+3.2*(1-Math.exp(-t*22))))*Math.exp(-t*4.4)+q*Math.exp(-t*7)*1.6});
 buf.step=make(.07,t=>R()*Math.exp(-t*75)*.5+S(t,70,40)*.5);buf.fire=make(.7,t=>{q+=(R()-q)*.2;return q*Math.exp(-t*4)*1.4*(1-Math.exp(-t*30))});
 buf.drum=make(.5,t=>Math.sin(6.28*(66*t+1.5*(1-Math.exp(-t*38))))*Math.exp(-t*9)+R()*Math.exp(-t*70)*.3);buf.tick=make(.06,t=>R()*Math.exp(-t*90)*.6);
 buf.great=make(6,t=>{let v=0;for(const[r,a,c]of[[.5,.5,.5],[1,.8,.7],[1.19,.5,1.1],[1.5,.28,1.4],[2,.55,1.6],[2.52,.24,2.6],[3.01,.2,3.2],[4.1,.14,5]])v+=a*Math.sin(6.28318*73.4*r*t)*Math.exp(-c*t);return v*.4});
 const noise=A.createBufferSource();noise.buffer=make(4,()=>{q+=(R()-q)*.02;return q*3});noise.loop=true;const g=A.createGain();g.gain.value=.16;noise.connect(g);g.connect(mus);if(!has())noise.start();next=A.currentTime+.1;warm()}
export function levels(v){vol=v;if(A){fx.gain.setTargetAtTime(v.fx,A.currentTime,.03);if(rec){rec.gain.setTargetAtTime(v.fx*1.15,A.currentTime,.03);song.gain.setTargetAtTime(quiet?v.music*.6:v.music*1.65,A.currentTime,.4)}mus.gain.setTargetAtTime(quiet?v.music*.35:v.music,A.currentTime,.3)}}
export function hush(on){quiet=on;levels(vol)}
export function play(n,v=1,p=1,at=0,to){if(!A||A.state!='running'||!buf[n]||v<=0)return;const s=A.createBufferSource(),g=A.createGain();s.buffer=buf[n];s.playbackRate.value=p;g.gain.value=v;s.connect(g);g.connect(to||fx);s.start(at||0)}
export const own=(k,v,p)=>play(['whack','clang','bell','stone','wet','bone','bronze','cloth','steel','wood','flood'][k],v*.75,p);
const EV={Swing:['air',.5,1.1],Roll:['air',.6,.7],BossSwing:['air',.75,.62],Shot:['air',.5,1.7],Slam:['boom',.9,1],Bomb:['fire',.8,1],Flare:['fire',1,.7],Cinder:['fire',.9,.8],Sun:['fire',.8,1.4],Gale:['air',.8,.5],Rime:['clang',.35,1.9],Cut:['clang',.6,.5],PostureBreak:['boom',1,1.3],Riposte:['boom',1,.9],Backstab:['boom',.8,1.2],Phase:['great',1,.75],Wake:['great',.8,1],Won:['great',1,1.5],Died:['great',.9,.5],Toll:['great',.8,1],Evolved:['great',.6,2],Drink:['tick',.6,.6],Vanish:['air',.7,.45],Appear:['air',.7,1.5],Flood:['great',1,.6],CrawlOut:['boom',.8,1.1],Slip:['air',.6,1.9]};
// Moments a recording answers, so the sound made in code keeps quiet
const TAKEN=new Set('Swing Roll BossSwing Shot Slam Flare Cinder Sun Gale Rime Cut Tide Rage Breath Fused Riposte Backstab Phase Wake Won Died Hit Parry Block GuardBreak PostureBreak Hurt Drink Heal Land Essence FlaskFound Found Evolved Sign Relit Plant Bone Lit Level'.split(' '));
const DUCK={Parry:[.4,.35],PostureBreak:[.32,.6],Riposte:[.35,.5],Backstab:[.35,.5],Phase:[.25,1.6],GuardBreak:[.45,.5],Hurt:[.6,.25],Slam:[.6,.3],Died:[.2,2],Won:[.3,1.6],Ate:[.4,.7]};
function dip(e){const d=DUCK[e];if(!d||!A||A.state!='running')return;const t=A.currentTime,g=duck.gain;g.cancelScheduledValues(t);g.setTargetAtTime(d[0],t,.03);g.setTargetAtTime(1,t+d[1],.45)}
export function events(l){for(const e of l){dip(e);if(has()&&TAKEN.has(e))continue;const q=EV[e];if(q)play(q[0],q[1],q[2]*(1+R()*.05))}}
export const step=()=>play('step',.22,1+R()*.15);
const note=(f,at,d,v,type='sawtooth',cut=700)=>{const o=A.createOscillator(),o2=A.createOscillator(),l=A.createBiquadFilter(),g=A.createGain();o.type=o2.type=type;o.frequency.value=f;o2.frequency.value=f*1.004;l.type='lowpass';l.frequency.setValueAtTime(cut*.5,at);l.frequency.linearRampToValueAtTime(cut,at+d*.4);l.frequency.linearRampToValueAtTime(cut*.4,at+d);g.gain.setValueAtTime(0,at);g.gain.linearRampToValueAtTime(v,at+Math.min(.9,d*.35));g.gain.linearRampToValueAtTime(0,at+d);o.connect(l);o2.connect(l);l.connect(g);g.connect(mus);o.start(at);o2.start(at);o.stop(at+d+.05);o2.stop(at+d+.05)};
const D=73.42,semi=n=>D*2**(n/12),CH=[[0,7,12,15],[-4,8,12,15],[-7,5,8,12],[-5,7,11,14]];
// Called every frame with how the fight stands. Eight beats to a chord, faster in the later phases.
export function score(m){mood=m;if(has())return;if(!A||A.state!='running')return;const bpm=m.fight?[0,92,104,118][m.phase]:58,len=60/bpm/2;
 if(next<A.currentTime-1)next=A.currentTime+.05;
 while(next<A.currentTime+.12){const i=beat%16,c=CH[(beat>>4)%4],t=next;
  if(i==0){for(const n of c)note(semi(n),t,len*17,.05,'sawtooth',m.fight?900:480);note(semi(c[0])/2,t,len*17,.12,'triangle',300);if(!m.fight&&(beat>>4)%2==0)play('great',.12,1,t,mus)}
  if(m.fight){if([0,6,8,14].includes(i)||(m.phase>1&&i%4==2&&i!=2))play('drum',i==0?.7:.45,i==8?1.12:1,t,mus);if(m.phase>1&&i%2)play('tick',.16,1,t,mus);if(m.phase>2||i%2==0)note(semi(c[[0,2,1,3,2,1,3,2][beat%8]])*2,t,len*.95,.035,'sawtooth',m.phase>2?2200:1500)}
  else if(i%4==0&&Math.random()<.6)note(semi(c[1+(Math.random()*3|0)])*4,t,len*6,.018,'sine',2500);
  beat++;next+=len}}

// ---------- The recorded bank ----------
let bank={},ready={},rec,song,layers=[null,null],heard=0;
export const has=()=>heard>0;
export function load(b){bank=b||{};heard=Object.keys(bank).length;return heard}
const bytes=s=>Uint8Array.from(atob(s),c=>c.charCodeAt(0)).buffer;
const fetch_=n=>ready[n]??=bank[n]?A.decodeAudioData(bytes(bank[n][1])).then(b=>(ready[n]=b,b)).catch(()=>null):null;
// The short ones are unpacked at the first touch, a few at a time. Music waits until it is wanted
async function warm(){for(const n in bank)if(!/^(Music|Ambience)/.test(n)){await fetch_(n)}}
// Where a sound is: quieter with distance, and to the side you would turn to. Range 0 is everywhere
export function file(n,v=1,p=1,range=0,side=0,far=0){if(!A||A.state!='running'||!bank[n])return;const b=fetch_(n);if(!b)return;if(b.then){const t=A.currentTime;b.then(q=>q&&A.currentTime-t<.25&&file(n,v,p,range,side,far));return}
 const k=range?Math.max(0,1-far/range)**1.5:1;if(v*k<.004)return;const s=A.createBufferSource(),g=A.createGain();s.buffer=b;s.playbackRate.value=p;g.gain.value=v*k;s.connect(g);if(range&&A.createStereoPanner){const q=A.createStereoPanner();q.pan.value=Math.max(-.8,Math.min(.8,side));g.connect(q);q.connect(rec)}else g.connect(rec);s.start()}
// Two layers that cross over: the music, and the air of the place
export function track(i,n,v=1,next=''){if(!A||A.state!='running'||!has())return;let L=layers[i];if(L&&L.n==n){if(Math.abs(L.v-v)>.01){L.v=v;L.g?.gain.setTargetAtTime(v,A.currentTime,.5)}return}
 if(L?.g){L.g.gain.cancelScheduledValues(A.currentTime);L.g.gain.setTargetAtTime(0,A.currentTime,.45);L.s.onended=null;L.s.stop(A.currentTime+3)}layers[i]=L={n,v};if(!n||!bank[n])return;
 Promise.resolve(fetch_(n)).then(b=>{if(!b||layers[i]!=L)return;const s=A.createBufferSource(),g=A.createGain(),loop=n.includes('_LOOP'),long=bank[n][0],pad=b.duration-long>.02?.0255:0;s.buffer=b;if(loop){s.loop=true;s.loopStart=pad;s.loopEnd=Math.min(b.duration,pad+long)}
  g.gain.value=0;g.gain.setTargetAtTime(L.v,A.currentTime,i?1.2:loop?.5:.15);s.connect(g);g.connect(song);s.start(0,pad);L.s=s;L.g=g;if(!loop)s.onended=()=>{if(layers[i]!=L)return;if(next){track(i,next,v);if(layers[i])layers[i].n=n}}})}
export const state=()=>({on:heard,run:A?.state,layers:layers.map(l=>l&&[l.n,l.v,!!l.s]),ready:Object.values(ready).filter(b=>b&&!b.then).length});
