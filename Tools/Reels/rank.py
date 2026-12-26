# Which reels worked, and what to make next. rank.py [posts.csv]
# Fill in posts.csv from Instagram: open the reel, tap "View insights". Leave a cell empty if you do not know it.
import csv,os,sys
from collections import defaultdict
F=sys.argv[1] if len(sys.argv)>1 else os.path.join(os.path.dirname(os.path.abspath(__file__)),'posts.csv')
num=lambda v:float(v.replace(',','').replace('%','')) if v and v.strip() else None
P=[r for r in csv.DictReader(open(F,encoding='utf-8-sig')) if num(r['Views'])]
if not P: sys.exit('No numbers yet. Fill in posts.csv after the first posts have been up for two days.')
FEW=200	# under this many views a result is mostly luck
for r in P:
    v=num(r['Views']);skip=num(r['SkipRate%']);w=num(r['AvgWatchSeconds']);L=num(r['Length'])
    r['stay']=100-skip if skip is not None else None;r['kept']=min(150,100*w/L) if w is not None and L else None
    r['act']=1000*sum((num(r[k]) or 0)*m for k,m in(('Shares',3),('Saves',2),('Comments',2),('Follows',4)))/v
    r['v']=v
def score(r):	# staying past the start and watching to the end matter most, then what people do afterwards
    a=[(r['stay'],.35),(r['kept'],.35),(min(100,r['act']*2),.3)];a=[(x,w) for x,w in a if x is not None];return sum(x*w for x,w in a)/sum(w for _,w in a)
for r in P: r['score']=score(r)
P.sort(key=lambda r:-r['score']);p=lambda x:'  ?' if x is None else f'{x:3.0f}'
print('Score  Views  Stay%  Watched%  Actions/1000  Post')
for r in P: print(f"{r['score']:5.0f} {r['v']:6.0f}  {p(r['stay'])}     {p(r['kept'])}      {r['act']:5.1f}        {r['Reel']} {r['Opening']} ({r['Subject']})"+('   too few views to trust' if r['v']<FEW else ''))
G=[r for r in P if r['v']>=FEW]
if len(G)<3: sys.exit(f'\nOnly {len(G)} posts have {FEW} views or more. Keep posting; wait for three before changing the plan.')
for k in('Subject','OpeningKind'):
    d=defaultdict(list)
    for r in G:
        if r[k]: d[r[k]].append(r['score'])
    print(f'\nBy {k}:',', '.join(f'{a} {sum(b)/len(b):.0f} ({len(b)})' for a,b in sorted(d.items(),key=lambda x:-sum(x[1])/len(x[1]))))
b,w=G[0],G[-1]
print(f"\nMake more like: {b['Reel']} {b['Opening']}: {b['Subject']}, opened with a {b['OpeningKind']}.")
print('Weakest part of it:','the first second. Try a new opening.' if b['stay'] is not None and b['stay']<(b['kept'] or 0) else 'the middle. Make it shorter.')
print(f"Do less of: {w['Subject']} opened with a {w['OpeningKind']}." if w['score']<b['score']*.75 else 'Nothing is clearly bad yet.')
