import numpy as np,sys
from scipy.optimize import minimize
b=np.fromfile('b.bin');X=np.stack([np.fromfile(f) for f in sys.argv[1:]],1);s=2*b-1;B=np.log(142)
f=lambda w:np.logaddexp(0,-s*(X@w)).sum()/B
g=lambda w:-(X*(s/(1+np.exp(s*(X@w))))[:,None]).sum(0)/B
for i in range(X.shape[1]):print(sys.argv[1+i],f(np.eye(X.shape[1])[i]))
r=minimize(f,np.ones(X.shape[1])/X.shape[1],jac=g);print(r.fun,r.x)
