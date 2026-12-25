from k import *
K=lambda f,h='':dict(f=f.split(),h=h.split())
import sys
def st(ks,g,th):
  r=[]
  for k,gg in zip(ks,g):r+=[th]*len(k['f'])+[0.,gg,.83,0.,.75]
  return np.array(r)
B=[K(''),K('','l1 l2'),K('','y+1'),K('','A'),K('','l1'),K('','y'),K('','l1 l2 l3')];gB=[-.83,.25,.3,.43,.46,.64,.5]
t=sys.argv[2]
if t=='a': m=B+[K('l1 l2 l3 y A')];g=gB+[.1]
if t=='b': m=[K(''),K('l1 l2 l3','l1'),K('y y+1 l1'),K('A y')];g=[-.8,1.,.8,.5]
if t=='c': m=[K(''),K('l2 l3 y A','l1'),K('y+1 A l1','y'),K('l1 y l2','A')];g=[-.8,.8,.6,.5]
if t=='d': m=[K(''),K('l2 l3','l1'),K('y+1 c1 c2'),K('c2 c3 y','c1'),K('l3 l1 y','l2')];g=[-.8,.8,.6,.5,.2]
Model(m).fit(st(m,g,1.5),it=70)
