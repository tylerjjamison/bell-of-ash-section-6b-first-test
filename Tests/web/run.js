// node shot.js page.html outprefix script.js   ; script runs in page with helpers
const {chromium}=require('playwright'),fs=require('fs');
(async()=>{const b=await chromium.launch({args:['--disable-dev-shm-usage','--mute-audio','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist']});const [w,h]=(process.env.RES||'960x540').split('x').map(Number);const p=await b.newPage({viewport:{width:w,height:h}});
p.on('crash',()=>console.log('CRASHED'));p.on('pageerror',e=>console.log('ERR',e.message));p.on('console',m=>{const t=m.text();if(!/GL Driver|GPU stall/.test(t))console.log(t)});
await p.addInitScript(()=>{window.boaStill=1});await p.goto('file://'+process.argv[2]);await p.waitForFunction(()=>window.boa,{timeout:60000});
const snap=async n=>{const d=await p.evaluate(()=>new Promise(r=>requestAnimationFrame(()=>r(1))));await p.screenshot({path:process.argv[3]+n+'.jpg',quality:88,type:'jpeg'})};
await eval('(async(p,snap)=>{'+fs.readFileSync(process.argv[4],'utf8')+'})')(p,snap);await b.close()})().catch(e=>{console.log('FAIL',e.message);process.exit(1)});
