import re,sys
src=open(sys.argv[1]).read().split('\n')
a=src.index('I=R(300).filter(P)')+1
b=next(i for i,l in enumerate(src) if l.startswith('L(31,r='))
blk=src[a:b]
def k(l):
  m=re.match(r'[STFL]\((\d+),',l); return int(m.group(1)) if m else None
assert all(k(l) is not None for l in blk), [l for l in blk if k(l) is None]
s=sorted(blk,key=k)
open(sys.argv[2],'w').write('\n'.join(src[:a]+s+src[b:]))
prev=0;out=[]
for l in s:
  kk=k(l); out.append(re.sub(r'^([STFL])\(\d+,',lambda m:'%s(A+=%d,'%(m.group(1),kk-prev),l)); prev=kk
open(sys.argv[3],'w').write('\n'.join(src[:a]+['A=0']+out+src[b:]))
