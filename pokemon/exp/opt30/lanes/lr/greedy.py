import subprocess,sys,itertools
from concurrent.futures import ThreadPoolExecutor
mode=sys.argv[1];base=sys.argv[2];m0=sys.argv[3];rounds=int(sys.argv[4])
def run(f,tl,m0):
  o=subprocess.run(['./lr','mode='+mode,'f='+f,'m0='+m0,'tl=%g'%tl,'per=4'],capture_output=True,text=True).stdout.strip().split('\n')
  if tl==0:return float(o[0].split()[0]),f,m0
  l=o[-1].split();return float(l[0]),l[1][2:],l[3][3:]
ctx=['','L','L3','u','1','2','3','4','s2','s3','v1','v2','v3','v4','w2','w3','f','f2','p','P','c','l','r','r2']
C=[]
for k in ['','C','G','Z']:
  for a in ctx:
    for b in ['']+ctx:
      if b and ctx.index(b)<=ctx.index(a):continue
      s='+'.join(x for x in [k,a,b] if x)
      if s and s not in C:C.append(s)
best,f,m0=run(base,8,m0);print(best,f,m0,flush=True)
for r in range(rounds):
  have={x.split(':')[0] for x in f.split(',')}
  J=[(c,v) for c in C if c not in have for v in ('.03','.2','.8')]
  with ThreadPoolExecutor(2) as ex:R=list(ex.map(lambda x:run(f+','+x[0]+':'+x[1],0,m0),J))
  R.sort(key=lambda x:x[0])
  top=[];seen=set()
  for x in R:
    n=x[1].split(',')[-1].split(':')[0]
    if n not in seen:seen.add(n);top.append(x)
    if len(top)>=8:break
  print('  top',[(x[0],x[1].split(',')[-1]) for x in top])
  with ThreadPoolExecutor(2) as ex:T=list(ex.map(lambda x:run(x[1],6,m0),top[:4]))
  T.sort();
  if T[0][0]>best-.3:break
  best,f,m0=T[0];print(len(f.split(',')),best,f,m0,flush=True)
