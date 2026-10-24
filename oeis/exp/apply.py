# usage: python3 exp/apply.py in.js out.js variants.json label[,label...]
import json,sys
p=open(sys.argv[1]).read();V=dict((l,r) for l,r in json.load(open(sys.argv[3])))
for lab in sys.argv[4].split(','):
    for a,b in V[lab]:
        assert p.count(a)==1,(lab,a[:60],p.count(a));p=p.replace(a,b)
open(sys.argv[2],'w').write(p)
