// Plays the original browser build with a scripted player and writes down every frame.
// Usage: node record.js <path to the 17.3 index.html> <output file> [fights for each difficulty] [class: unbroken or zenks] [evolutions, such as heat or heat+v,heat+g: v is a vow, g the boss's gift]
const {chromium}=require('playwright'),fs=require('fs'),path=require('path'),os=require('os');
(async()=>{
  const [src,out,n]=[process.argv[2],process.argv[3],+(process.argv[4]||30)],cls=process.argv[5]||'unbroken',evo=(process.argv[6]||'').split(',').filter(Boolean).map(s=>({p:s.split('+')[0],vow:s.includes('+v'),gift:s.includes('+g')}));
  let h=fs.readFileSync(src,'utf8');
  const cut=(a,b)=>{if(h.split(a).length!==2)throw Error('not found once: '+a);h=h.replace(a,()=>b)};
  // decoration uses the same random numbers as the rules, so switch the decoration off
  cut("  if(Math.random()<.5){const e=EMIT()","  if(false){const e=EMIT()");
  cut("if(P.t>.25&&Math.random()<.5)mote","if(false)mote");
  cut("if(Math.random()<.7)mote(P.x","if(false)mote(P.x");
  for(const [n,at] of [['.35','f.x'],['.3','P.x+(Math.random()-.5)*30'],['.2','o.x'],['.3','o.x+(Math.random()-.5)*o.r,o.y+(Math.random()-.5)*o.r,40+Math.random()*50,\'#ff8a3a\'']])cut(`if(Math.random()<${n})mote(${at}`,`if(false)mote(${at}`);
  cut("function frame(t){",`window.__go=${play.toString()};window.__run=(...a)=>__go({
    get P(){return P},get B(){return B},get waves(){return waves},get shots(){return shots},seen:()=>lock===B,
    start(diff){newJourney('${cls}');save.diff=diff;save.evo=${JSON.stringify(evo)};save.art=save.evo.length?'fuse':null;pf=[];wells=[];if(typeof PT!=='undefined')Object.assign(PT,{rolls:0,heals:0,parries:0,swings:0,greedy:0,block:0,close:0,mid:0,far:0,rush:0,recovery:0,lastState:'',prevD:{}});B.rushCd=0;B.chill=B.burn=B.scorch=B.bd=0;P.flasks=flMax();resetBoss();foes=[];arrows=[];waves=[];shots=[];running=true;paused=false;lock=null;buf=null;now=0;stop=0;guardOn=false;guardT=guardP=dodgeT=-9;dropDodge();HB.roll=HB.block=0;P.x=1600;P.y=500;P.kx=P.ky=P.vx=P.vy=0;P.rip=null;P.rec=0;P.breath=0;P.mvg=false;P.spr=false;P.face=0;camYaw=0;P.mv='l1';
      burst=spray=mote=impact=()=>{};for(const k in snd)snd[k]=()=>{}},
    full(){P.fo=100},evo:${evo.length},
    stick,press,guard,dodge,toggleLock,step(){update(1/60)}},...a);
function frame(t){return;`);
  function play(g,diff,seed){
    let s=seed,q=seed*7+3;const real=Math.random;Math.random=()=>{s=(s*16807)%2147483647;return s/2147483647};const me=()=>{q=(q*48271)%2147483647;return q/2147483647};
    g.start(diff);s=seed;const skill=me(),rows=[];let gu=0,dg=0,wx=1,wy=0,think=0;
    for(let i=0;i<60*100;i++){
      const P=g.P,B=g.B,inp=[];
      if(B.active&&B.alive&&!g.seen()&&me()<.05){g.toggleLock();inp.push('L')}
      if(--think<=0){think=4+me()*22|0;const a=Math.atan2(B.y-P.y,B.x-P.x),d=Math.hypot(B.x-P.x,B.y-P.y),r=me();
        const m=!B.active?a:d>150?a+(me()-.5):a+(me()<.5?1.6:-1.6),v=me()<.15?0:1;wx=Math.cos(m)*v;wy=Math.sin(m)*v;
        const danger=B.state==='str'&&me()<skill;
        if(gu&&me()<.6){gu=0;g.guard(false);inp.push('g')}
        else if(danger&&B.str[B.i].par&&r<.6){if(!gu){gu=1;g.guard(true);inp.push('G')}}
        else if(danger||r<.08){if(!dg){dg=1+me()*40|0;g.dodge(true);inp.push('D')}}
        else if(P.hp<60&&r<.3){g.press('flask');inp.push('5')}
        else if(d<130&&r<.75){const k=me();if(k<.65){g.press('light');inp.push('1')}else{g.press('heavy');inp.push('2')}}
        else if(r<.8){if(g.evo&&me()<.5){g.full();inp.push('F')}const k=g.evo?me():0;if(k>.85){g.press('art');inp.push('A')}if(k>.45){g.press('arm');inp.push('6')}else{g.press('spell');inp.push('3')}}
        else if(r<.93){g.press('shot');inp.push('4')}}
      if(dg&&--dg===0){g.dodge(false);inp.push('d')}
      g.stick.x=wy;g.stick.y=-wx;g.step();
      const b=g.B,p=g.P;rows.push([inp.join('')||'-',wx,wy,p.x,p.y,p.face,p.hp,p.st,p.fo,p.t,p.state,p.flasks,b.x,b.y,b.face,b.hp,b.poise,b.t,b.state,b.phase,g.waves.length,g.shots.length,s].join(' '));
      if(!b.alive||p.state==='dead'&&p.t>3.4)break;
    }
    Math.random=real;return rows;
  }
  const tmp=path.join(os.tmpdir(),'boa_parity_'+process.pid+'.html');fs.writeFileSync(tmp,h);
  const b=await chromium.launch(),p=await b.newPage({viewport:{width:320,height:200}});p.on('pageerror',e=>{console.error(e.message)});
  await p.addInitScript(()=>{try{localStorage.setItem('boaGfx','low')}catch(e){}});
  await p.goto('file://'+tmp);await p.waitForFunction(()=>window.__run,null,{timeout:30000});
  let text='';for(let d=0;d<3;d++)for(let i=0;i<n;i++){const seed=1000+d*1000+i*17;const r=await p.evaluate(([x,y])=>__run(x,y),[d,seed]);text+=`FIGHT ${d} ${seed} ${r.length}\n${r.join('\n')}\n`}
  fs.writeFileSync(out,text);await b.close();fs.unlinkSync(tmp);
})().catch(e=>{console.error(e);process.exit(1)});
