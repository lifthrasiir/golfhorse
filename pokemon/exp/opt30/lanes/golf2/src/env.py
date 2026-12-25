import numpy as np
from math import *
f=np.fromfile('g6.bin').reshape(-1,3);t=f[:,0];b=f[:,1]>0
s=np.where(b,np.log(t),-np.log1p(-1/t));H=s.sum();lx=log(143.6);print('H',H/lx,'bytes at 143.6')
def loss(sp,L,ks):
    best=None
    for name,k in ks:
        a=lx/k;d=a*sp-s;p=L/2;ok=1;cut=0
        c=np.empty(len(d))
        for x in d.tolist():
            p+=x
            if p>L: cut+=p-L;p=L
            if p<0: ok=0;break
        if ok:
            r=((a*sp).sum()-H)/lx
            if best is None or r<best[0]: best=(round(r,1),name)
    return best
forms={'t:1+1/t':np.where(b,np.log(t),np.log1p(1/t)),'t**b':np.where(b,np.log(t),0)}
for z in(1.03,1.05,1.06,1.07,1.08,1.1,1.2): forms['t:%g'%z]=np.where(b,np.log(t),log(z))
for z in(2,3): forms['t:1+1/t/t*%g'%z]=np.where(b,np.log(t),np.log1p(z/t/t))
for n,sp in forms.items():
    r=sp.sum()/H;K=143.6**r
    ks=[(k,log(k)) for k in range(int(K*.8),int(K)+2)]
    print(n,'ratio %.3f K %.1f'%(r,K),[loss(sp,L,ks) for L in(8,11,14)],'fine',[loss(sp,L,[(k,log(k)) for k in np.linspace(K*.8,K,60)]) for L in(8,11,14)])
