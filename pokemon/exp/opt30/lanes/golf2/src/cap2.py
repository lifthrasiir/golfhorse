import numpy as np
from math import *
H=2266.23*log(142)
def lam(mu,g,B):
    lo,hi=0.1,20
    for _ in range(50):
        m=(lo+hi)/2
        if np.exp(-m*B-mu*g).sum()>1: lo=m
        else: hi=m
    return lo
c=np.arange(0,2048);B=np.where(c<128,1,2)
def show(n,code,g):
    ok=np.isfinite(g)&(g>-3);g=g[ok];b=B[ok]
    r,mu=max(((1-m)/lam(m,g,b),m) for m in np.arange(-1.5,1,.02));l=lam(mu,g,b)
    q=np.exp(-l*b-mu*g);inc=l*b-(1-mu)*g;v=(q*inc**2).sum()-(q*inc).sum()**2;n_=H/(q*g).sum()
    f=lambda L:n_*pi**2*v/2/L**2/l
    print('%-18s code %d cap %.1f sig2 %.2f  total rel to 339+2266.2: L=11 %.1f  L=14 %.1f'%(n,code,H*r,v,code+H*r+f(11)-H/log(142),code+H*r+f(14)-H/log(142)))
np.seterr(all='ignore')
lc=np.log(c)
# code delta: baseline refill expr 'X=X*142+(h=-h/142|0||CC)'=24+CC, '=h' 2, ANS 14->13 (-1)
for M in(200,227,250): show('X*%d+c'%M,-17-1+0,np.full(2048,log(M)))
for k in(1,2,3,4,5): show('-~X*c*%d'%k,-19-1+(2 if k>1 else 0)+0,lc+log(k))
for a in(9,30,50,70,99): 
  for k in(1,2,3): show('-~X*(c+%d)*%d'%(a,k),-19-1+(2 if k>1 else 0)+(4 if a<10 else 5),np.log((c+a)*k))
for e in(1.2,1.3,1.4,1.5): show('-~X*c**%g'%e,-20+5,lc*e)
for e in(2,): 
  for k in(9,20,30,50,99):show('-~X*c*c/%g'%k,-20+9,lc*2-log(k))
