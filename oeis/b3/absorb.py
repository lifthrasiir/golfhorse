# usage: absorb.py in.js out.js idx,idx,... — move post-block lines (1-based, counted from `L(31,r=`) into the A-delta block, re-sorted by count.
import re,sys
src=open(sys.argv[1]).read();ci=src.index('console.log(`');code=src[:ci].rstrip('\n').split('\n');rest=src[ci:]
a=code.index('A=0')+1;end=next(i for i,l in enumerate(code) if l.startswith('L(31,r='))
A=0;blk=[]
for l in code[a:end]:
  m=re.match(r'^([STFL])\(A([+-]=)(\d+),(.*)$',l);A=A+int(m.group(3)) if m.group(2)=='+=' else A-int(m.group(3));blk.append((A,m.group(1),m.group(4)))
idx=[int(x) for x in sys.argv[3].split(',')];post=code[end:];mv=[post[i-1] for i in idx]
for l in mv:
  m=re.match(r'^([STFL])\((\d+),(.*)$',l);blk.append((int(m.group(2)),m.group(1),m.group(3)))
post=[l for i,l in enumerate(post) if i+1 not in idx]
blk.sort(key=lambda t:t[0]);P=0;out=[]
for k,f,r in blk:d=k-P;P=k;out.append('%s(A%s%d,%s'%(f,'+=' if d>=0 else '-=',abs(d),r))
open(sys.argv[2],'w').write('\n'.join(code[:a]+out+post)+'\n'+rest)
