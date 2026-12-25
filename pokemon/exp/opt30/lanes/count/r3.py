from k import *
c=np.fromfile('../cnt.bin');rng=np.random.default_rng(int(sys.argv[2]));fe=['l1','l2','l3','y','A','y+1','c1']
B=np.stack([bits(NAMES.index(z)) for z in fe],1)
# order-0 stretch from history for the correction term
s0=np.bincount(I,n0,N);s1=np.bincount(I,n1,N);z=np.log((1+2*s1)/(2+s0))
def fit(X):
  w=np.zeros(X.shape[1]);w[0]=1
  for _ in range(12):
    t=X@w;p=1/(1+np.exp(-t));w=w-np.linalg.solve((X*(p*(1-p))[:,None]).T@X+1e-6*np.eye(X.shape[1]),X.T@(p-b))
  return np.logaddexp(0,-S*(X@w)).sum()/LB,w
print('base',np.logaddexp(0,-S*c).sum()/LB,'scaled+order0',fit(np.stack([c,z],1)))
import time;T=time.time();best=9e9;x=None
while time.time()-T<float(sys.argv[3]):
  if x is None or rng.random()<.25:q=np.r_[rng.uniform(0,3.5,len(fe))*(rng.random(len(fe))<.7),rng.uniform(-1,4)]
  else:q=x+rng.normal(0,.5,len(x))*(rng.random(len(x))<.4);q[:-1]=np.maximum(q[:-1],0)
  w=np.exp(B@q[:-1])[inv];a=np.exp(q[-1]);k0=np.bincount(I,w*n0,N);k1=np.bincount(I,w*n1,N)
  r=np.log((a+2*k1)/(2*a+k0));f,v=fit(np.stack([c,z,r],1))
  if f<best:best=f;x=q;print('%.2f'%f,dict(zip(fe,np.round(np.exp(q[:-1]),1))),'prior %.2f'%a,np.round(v,3),flush=True)
