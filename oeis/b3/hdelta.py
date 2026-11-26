# Convert all top-level S/F/T/L calls to bare deltas of a running count A kept by L.
import re,sys
src=open(sys.argv[1]).read();ci=src.index('console.log(`')
code=src[:ci].rstrip('\n').split('\n');rest=src[ci:]
A=0;out=[]
for l in code:
  if l=='A=0':continue
  m=re.match(r'^([STFL])\(A([+-]=)(\d+),',l)
  if m:k=A+int(m.group(3)) if m.group(2)=='+=' else A-int(m.group(3));l=m.group(1)+'(%d,'%(k-A)+l[m.end():];A=k;out.append(l);continue
  m=re.match(r'^([STFL])\((\d+),',l)
  if m and not re.match(r'^[STFL]=',l):k=int(m.group(2));l=m.group(1)+'(%d,'%(k-A)+l[m.end():];A=k
  out.append(l)
s='\n'.join(out)+'\n'+rest
s=s.replace('L=(k,a)=>console.log(a.slice(0,k).join())','A=0\nL=(k,a)=>console.log(a.slice(0,A+=k).join())')
s=s.replace('S=(k,f)=>L(k,R(k).map(','S=(k,f)=>L(k,R(A+k).map(')
open(sys.argv[2],'w').write(s)
