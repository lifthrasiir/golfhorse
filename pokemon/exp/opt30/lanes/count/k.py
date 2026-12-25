import numpy as np,sys
from scipy.optimize import minimize
a=np.fromfile(sys.argv[1] if len(sys.argv)>1 else 'd.bin',dtype=np.int32).reshape(-1,4);me=np.fromfile((sys.argv[1] if len(sys.argv)>1 else 'd.bin')+'.m',dtype=np.int32).reshape(-1,6)
I=a[:,0];M=a[:,1];n0=a[:,2].astype(float);n1=a[:,3].astype(float);N=len(me);b=me[:,3].astype(float)
NAMES=['l1','l2','l3','y','A','y+1','c1','c2','first','l4','c3']
LB=np.log(142)
um,inv=np.unique(M,return_inverse=True)
bits=lambda q:((um>>q)&1).astype(float)
S=2*b-1
kinds={'E':me[:,0]==0,'M':me[:,0]<0,'L':me[:,0]>0}
# model: logodds = sum_k g_k * (log(a1+sum w_k[m] inc1 n1) - log(a0+sum w_k[m] n0)) + const
class Model:
  def __init__(s,kern,g=None,inc=2.,pr=(2.,1.)):
    # kern: list of dict(feats=[..], hard=[..])
    s.k=kern;s.X=[];s.P=0
    for kk in kern:
      X=np.stack([np.prod([bits(NAMES.index(z)) for z in f.split('*')],axis=0) for f in kk.get('f',[])]+[np.ones(len(um))],1)
      hard=np.ones(len(um))
      for z in kk.get('h',[]):hard*=bits(NAMES.index(z))
      s.X.append((X,hard));
  def x0(s):
    r=[]
    for (X,h) in s.X:r+= [1.]*(X.shape[1]-1)+[0.]+[.7/len(s.X)**.5, 0.7, 0., 0.7]  # theta, log scale fixed? , g, log a0, log a1, log inc
    return np.array(r)
  def f(s,p,full=False,lam=0):
    G=np.zeros_like(p);t=np.zeros(N);o=0;C=[]
    for (X,h) in s.X:
      n=X.shape[1];th=p[o:o+n].copy();th[-1]=0;w=np.exp(np.clip(X@th,-20,20))*h;g,la0,la1,li=p[o+n:o+n+4]
      wi=w[inv];s0=np.bincount(I,wi*n0,N);s1=np.bincount(I,wi*n1,N);A0=np.exp(la0)+s0;A1=np.exp(la1)+np.exp(li)*s1
      r=np.log(A1/A0);t+=g*r;C.append((o,n,X,wi,g,A0,A1,np.exp(la0),np.exp(la1),np.exp(li),s1,r));o+=n+4
    pr=1/(1+np.exp(-t));e=pr-b;cost=np.logaddexp(0,-S*t)
    for (o,n,X,wi,g,A0,A1,ea0,ea1,ei,s1,r) in C:
      G[o+n]=(e*r).sum();G[o+n+1]=-(e*g/A0).sum()*ea0;G[o+n+2]=(e*g/A1).sum()*ea1;G[o+n+3]=(e*g/A1*s1).sum()*ei
      q=(e*g/A1)[I]*wi*n1*ei-(e*g/A0)[I]*wi*n0;gm=np.bincount(inv,q,len(um));gt=X.T@gm;gt[-1]=0;G[o:o+n]=gt
    if full:return t,cost
    return cost.sum()/LB,G/LB
  def fit(s,x=None,it=300):
    x=s.x0() if x is None else x
    r=minimize(s.f,x,jac=True,method='L-BFGS-B',options=dict(maxiter=it));s.p=r.x;t,c=s.f(r.x,True);s.t=t
    o=0;d=''
    for kk,(X,h) in zip(s.k,s.X):
      n=X.shape[1];d+=' ['+' '.join('%s:%.2f'%z for z in zip(kk.get('f',[]),np.exp(r.x[o:o+n])))+' h=%s g=%.2f a0=%.2f a1=%.2f inc=%.2f]'%(','.join(kk.get('h',[])),r.x[o+n],*np.exp(r.x[o+n+1:o+n+4]));o+=n+4
    print('%.2f'%(c.sum()/LB),' '.join('%s=%.1f'%(k,c[v].sum()/LB) for k,v in kinds.items()),d,flush=True);return s
