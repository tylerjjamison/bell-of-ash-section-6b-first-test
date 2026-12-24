# The cut: every shot, which fight it comes from, its camera and its words. Set ONLY=08,14 to film only some shots again.
import subprocess as sp,json
from concurrent.futures import ThreadPoolExecutor as TP
FPS=30
C=dict(Cinder='#ff9a5a',Sun='#ffd27a',Rage='#ff6a6a',Gale='#c8f4d4',Tide='#7cc4f4',Rime='#c0e6ff',Breath='#d6caf6',Cut='#f6f0e4')
def pw(name,cls,power,tester,seed,t,cap,col,pre=.45,post=.95,**k):
    return dict(n=name,kw=dict(**{'class':cls},path=power,art='Second',tester=tester,seed=seed,magic=1,**{'from':round(t-pre,3),'to':round(t+post,3)},**k),o=dict(cap=cap,col=col,hud=0,y=900,z=84))
def fu(name,cls,power,tester,seed,t,cap,col,pre=.5,post=1.2):
    s=pw(name,cls,power+'+'+power+'+'+power,tester,seed,t,cap,col,pre,post);s['kw']['art']='Fused';return s
S=[
 dict(n='01',kw=dict(seed=3,**{'from':2.45,'to':3.3},speed=.36,cam='mid,-118,-100,560,470,60,75,170,120,58,52'),o=dict(hud=0),out=.0),
 dict(n='black',hold=.7),
 dict(n='02',kw=dict(tester='none',**{'from':2,'to':5.4},cam='hero,-42,-20,300,235,100,132,118,132,42,36'),o=dict(hud=0,noboss=1,key=1.6,quote='He was told to hold the gate until the bell rang.',q0=.35),fin=.7),
 dict(n='03',kw=dict(tester='none',**{'from':6,'to':8.2},cam='hero,30,16,170,150,150,158,150,158,40,38'),o=dict(hud=0,noboss=1,key=1.6,quote='It rang. He held.',q0=.2),fout=.25),
 dict(n='04',kw=dict(seed=3,**{'from':.93,'to':2.4},speed=.6,cam='boss,-44,-30,700,560,45,70,185,215,60,50'),o=dict(hud=0,cap='Ossric, the Bellwarden',big=1,y=905,z=84)),
 dict(n='05',kw=dict(seed=3,**{'from':2.62,'to':8.75},s0=5.66,s1=5.95,slow=.45),o=dict()),
 dict(n='06',kw=dict(tester='Duelist',seed=17,**{'from':42.35,'to':46.0},s0=44.05,s1=44.35,slow=.4),o=dict(ban='#d8413c'),fout=.7),
 dict(n='black',hold=.5),
 dict(n='07',kw=dict(**{'class':'Zenks'},tester='none',**{'from':2,'to':4.5},cam='hero,38,18,290,240,95,125,112,128,42,37'),o=dict(hud=0,noboss=1,key=1.6,quote='He has stopped running.',q0=.3),fin=.6),
 dict(n='08',kw=dict(**{'class':'Zenks'},tester='none',**{'from':6,'to':8.2},cam='hero,-34,-16,175,150,128,136,150,152,46,42'),o=dict(hud=0,noboss=1,key=3,quote='The wind has not noticed.',q0=.2)),
 dict(n='09',kw=dict(**{'class':'Zenks'},tester='Dancer',seed=11,**{'from':39.55,'to':44.6}),o=dict()),
 pw('10','Zenks','Fire','Caster',13,28.12,'Cinder Wake',C['Cinder'],cam='hero,140,118,560,500,190,170,110,120,62,56'),
 pw('11','Unbroken','Heat','Caster',1,18.75,'Sunshot',C['Sun']),
 pw('12','Unbroken','Anger','Veteran',6,24.88,'Red Toll',C['Rage']),
 pw('13','Zenks','Wind','Caster',9,11.6,'Gale Step',C['Gale'],.3,1.0),
 pw('14','Unbroken','Water','Veteran',8,35.43,'Tidewell',C['Tide']),
 pw('15','Zenks','Cold','Veteran',10,28.45,'Rime Ring',C['Rime']),
 pw('16','Unbroken','Stillness','Caster',7,40.57,'Held Breath',C['Breath'],cam='hero,-145,-122,540,470,180,160,110,120,62,56'),
 pw('17','Unbroken','Essentialism','Caster',5,42.18,'One Cut',C['Cut'],.55,1.0,cam='hero,125,105,560,520,190,170,110,120,62,56'),
 dict(n='black',hold=.35),
 fu('18','Zenks','Fire','Caster',15,33.63,'Firestorm',C['Cinder']),
 fu('19','Zenks','Cold','Caster',9,18.33,'Blizzard',C['Rime']),
 fu('20','Unbroken','Anger','Caster',13,20.88,'Quiet Rage',C['Rage']),
 fu('21','Unbroken','Cold','Veteran',4,8.02,'Absolute Zero',C['Breath']),
 dict(n='22',kw=dict(**{'class':'Zenks'},tester='Veteran',seed=20,**{'from':16.75,'to':23.0},s0=20.6,s1=21.3,slow=.4),o=dict(ban='#f0c050'),fout=.6),
 dict(n='23',kw=dict(tester='none',**{'from':8,'to':13},cam='boss,-6,6,1000,860,70,95,330,330,60,56'),o=dict(hud=0,title=1),fin=.8,fout=.9),
]
if __name__=='__main__':
    import os;ONLY=os.environ.get('ONLY','').split(',') if os.environ.get('ONLY') else []
    J=[]
    for s in S:
        if 'kw' in s and (not ONLY or s['n'] in ONLY): J.append(['./film','out=s/'+s['n']]+[f'{k}={v}' for k,v in s['kw'].items()])
    with TP(4) as t: 
        for r in t.map(lambda j:sp.run(j,capture_output=True,text=True),J):
            if r.returncode: print('BAD',r.args,r.stderr[-300:])
    T=[];snd=[]
    for s in S:
        st=len(T)/FPS
        if s['n']=='black':
            T+=[dict(s=None)]*round(s['hold']*FPS);continue
        d=json.load(open('s/'+s['n']+'.json'));N=len(d['frames']);D=N/FPS;s['at']=st;s['dur']=D
        for i in range(N):
            t=i/FPS;o=dict(s['o'],ct=round(t,3),cd=round(D,3));f=0
            if 'fin' in s:f=max(f,1-t/s['fin'])
            if 'fout' in s and s['fout']:f=max(f,1-(D-t-1/FPS)/s['fout'])
            if f>0:o['fade']=round(f,3)
            T.append(dict(s='s/'+s['n'],i=i,o=o))
        for a,k,v,p in d['snd']: snd.append([round(st+a,3),k,v,p,s['n']])
        print(s['n'],'at %.2f'%st,'dur %.2f'%D)
    json.dump(dict(frames=T,snd=snd,shots=[{k:s.get(k) for k in('n','at','dur')} for s in S if 'at' in s],dur=len(T)/FPS),open('timeline.json','w'));print('total',len(T),len(T)/FPS)
