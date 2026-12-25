import numpy as np
from math import *
H=2266.23*log(142)
c=np.arange(0,2048.);B=np.where(c<128,1,2)
rng=np.random.default_rng(1)
x0=np.exp(-rng.exponential(1.2,60)) # X at refill / T
def ev(A,K,T):
    g=np.log(K+A[None,:]/(x0[:,None]*T)); g=g.ravel();b=np.tile(B,len(x0));w=1/len(x0)
    r=(0,)
    for m in np.arange(-.6,.61,.1):
        lo,hi=1,12
        for _ in range(25):
            l=(lo+hi)/2
            if (np.exp(-l*b-m*g).sum()*w)>1: lo=l
            else: hi=l
        r=max(r,((1-m)/l,m,l))
    R,mu,l=r
    q=np.exp(-l*b-mu*g)*w;inc=l*b-(1-mu)*g;v=(q*inc**2).sum()-(q*inc).sum()**2;n_=H/(q*g).sum()
    f=lambda L:n_*pi**2*v/2/L**2/l
    return H*R,v,f(10),f(14)
base=H/log(142)
for nm,code,A in(('c**2',-13,c**2),('c**3',-13,c**3),('c**4',-13,c**4),('c**5',-13,c**5)):
    best=[]
    for K in(80,99,110,120,130,140):
        for T in np.exp(np.arange(3,30,.7)):
            R,v,a,b_=ev(A,K,T);best.append((code+R+b_-base,code+R+a-base,K,'%.1e'%T,round(R,1),round(v,2)))
    best.sort();print(nm,best[:3], min(x for x in best if x[2]<=99))
