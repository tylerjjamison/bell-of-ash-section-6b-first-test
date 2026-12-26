// The seven stats, the three paths, the weapon letters, and saves from before any of them existed. Run by run.js
const ok=(n,v,x)=>console.log(v?'ok    ':'FAILED',n,x??'');const e=(f,a)=>p.evaluate(f,a);
await e(()=>{localStorage.clear();window.say=()=>{for(let i=0;i<9&&/story|scene/.test(boa.mode);i++)boa.mode=='scene'?boa.cut():document.querySelector('#storyText .go').click()};window.go=h=>{boa.pick.hero=h;boa.pick.level=1;boa.journey(false);say();for(let i=0;i<30;i++)boa.frame(.0166,false);return boa.F};
 // As a save looked before Luck, Faith and Stillness: nine numbers, no powers owed
 localStorage.setItem('boa-play-road-Unbroken',JSON.stringify({j:[1,60000,2,0,1,0,1,0,0],k:{path:[],points:0,found:0,brew:0,drop:[0,0,0]},told:1,level:1}))});
ok('an old save opens',await e(()=>{const F=go(0);return F.j[2]==2&&F.j[4]==1&&F.j[6]==1&&F.stats.length==7&&F.stats[0]==14&&F.stats[4]==10}),await e(()=>JSON.stringify([boa.F.j,boa.F.stats])));
ok('it is owed three powers',await e(()=>boa.F.pts==3),await e(()=>boa.F.pts));
await e(()=>{boa.ember();boa.frame(.001)});await snap('ember');
const up=await e(()=>{const was=[...boa.F.stats];const n=document.querySelectorAll('#raise button').length;for(let i=0;i<n;i++)document.querySelectorAll('#raise button')[i].click();return[n,boa.F.stats.map((v,i)=>v-was[i]).join()]});ok('all seven stats go up',up[0]==7&&up[1]=='1,1,1,1,1,1,1',up.join(' '));
ok('each says its letter on the weapon',await e(()=>/B on your weapon/.test(document.getElementById('raise').textContent)));
await e(()=>document.getElementById('emPower').click());await snap('ring0');
for(const[i,n]of[[0,'Fire'],[3,'Wind'],[5,'Cold']].entries()){const r=await e(k=>{const b=document.querySelectorAll('#ring button')[k];if(b.disabled)return'shut';b.click();const t=document.getElementById('take');if(t.disabled)return'cannot take';t.click();return JSON.stringify([boa.mode,document.getElementById('eFuse').textContent])},n[0]);ok('path '+(i+1)+' is '+n[1],r[0]=='[',r);await snap('ring'+(i+1))}
await e(()=>{boa.keep();for(let i=0;i<20;i++)boa.frame(.0166,false)});
const S=await e(()=>JSON.parse(localStorage.getItem('boa-play-road-Unbroken')));ok('the save holds three different powers',new Set(S.k.path.map(x=>x[0])).size==3&&S.k.points==0,JSON.stringify(S));
ok('and opens again the same',await e(()=>{const F=go(0);return F.stage==3&&F.pts==0&&F.stats.join()=='15,11,10,9,11,11,11'||F.stage+' '+F.pts+' '+F.stats})===true,await e(()=>boa.F.stage+' '+boa.F.pts+' '+boa.F.stats));
ok('a new journey starts with one path to pick',await e(()=>{boa.pick.hero=1;boa.journey(true);say();for(let i=0;i<30;i++)boa.frame(.0166,false);return boa.F.pts==1}),await e(()=>boa.F.pts));
