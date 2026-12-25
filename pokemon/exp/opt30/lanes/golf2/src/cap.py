import numpy as np
from math import *
H=2266.23*log(142)
def lam(mu,g,B):
    lo,hi=0.1,20
    for _ in range(60):
        m=(lo+hi)/2
        if np.exp(-m*B-mu*g).sum()>1: lo=m
        else: hi=m
    return lo
def rate(g,B):
    return max((1-mu)/lam(mu,g,B) for mu in np.arange(-1.5,1.5,.02))
c=np.arange(1,2048);B=np.where(c<128,1,2)
def show(n,g,m=None):
    m=np.ones(len(c),bool) if m is None else m
    print(n,'bytes %.1f'%(H*rate(g[m],B[m])))
lit=~np.isin(c,[34,92,10,13]); tpl=~np.isin(c,[96,92,13])
for M in (190,210,220,228,240,260): show('X*%d+c'%M,np.full(len(c),log(M)))
for nm,m in(('comment',None),('dq',lit),('tpl',tpl)):
  for k in (1,1.5,2,3,4,5,6,8): show('%s c*%g'%(nm,k),np.log(k*c),m)
for a in (50,99,150,200): show('c+%d'%a,np.log(c+a))
