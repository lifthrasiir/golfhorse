# random/coordinate local search: python srch.py name metric(0 alone,1 mix) seconds 'base args' 'k=lo:hi[:i] ...'  (multiplicative) or k={a;b;c}
import sys,subprocess,random,time,re,math
nm,met,tl,base,sp=sys.argv[1:];met=int(met);t0=time.time();random.seed(nm)
P={};
for t in sp.split():
    k,v=t.split('=',1);P[k]=v
cur={};fix=[]
for t in base.split():
    k,v=t.split('=',1)
    if k in P:cur[k]=v
    else:fix.append(t)
def run(x):
    def sub(k,v):return v
    sk=fix[:];xs=dict(x);s=[k for k in xs if k.startswith('sk_')]
    if s:sk.append('sk='+','.join(k[3:]+':'+xs.pop(k) for k in s if float(x[k])>0.002))
    sk+=[k+'='+v for k,v in xs.items()]
    try:o=subprocess.run(['./n']+sk,capture_output=True,text=True,timeout=90).stdout.strip().split('\n')[-1]
    except subprocess.TimeoutExpired:return 1e9,'timeout',sk
    m=re.match(r'avg (\S+) mix (\S+)',o)
    return (float(m[1+met]) if m else 1e9),o,sk
best,o,a=run(cur);L=open(nm+'.log','a');print(o,' '.join(a),file=L,flush=True)
while time.time()-t0<float(tl):
    x=dict(cur)
    for k in random.sample(sorted(P),random.choice([1,1,2,3])):
        v=P[k]
        if v[0]=='{':x[k]=random.choice(v[1:-1].split(';'))
        else:
            lo,hi=map(float,v.split(':')[:2]);y=float(x[k])*math.exp(random.gauss(0,.7));y=min(hi,max(lo,y));x[k]='%.3g'%(round(y) if v.endswith(':i') else y)
    if x==cur:continue
    r,o,a=run(x)
    if r<best:best=r;cur=x
    print('*' if x is cur else ' ',o,' '.join(a),file=L,flush=True)
