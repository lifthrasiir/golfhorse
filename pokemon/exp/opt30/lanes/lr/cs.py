import numpy as np,subprocess
from scipy.optimize import minimize
B=np.log(142)
def t(f):
  subprocess.run(['./cs','f='+f]);n=len(f.split());a=np.fromfile('cs.bin').reshape(n+1,-1);X=a[:n].T;s=2*a[n]-1
  F=lambda w:np.logaddexp(0,-s*(X@w)).sum()/B;g=lambda w:-(X*(s/(1+np.exp(s*(X@w))))[:,None]).sum(0)/B
  r=minimize(F,np.full(n,.3),jac=g);print('%.1f'%r.fun,f,np.round(r.x,2),flush=True)
b='0:0 2:0 A-20:0 1:0 -y:0 3:0 '
for e in ['','b/2-y:31','b/2-y:4','b/2-y:1','A/9-l-1:31','A/9-l-1:0','b/2-y:4 b/2-y:1 A/9-l-1:31 -y:31','b/2-y:4 b/2-y:1 A/9-l-1:31 -y:31 3:1 b-9:1 2:2 1:3','l-99:31 A-20:2 -y:2 0:2 0:1 -y:1 b/2-y:31']:t(b+e)
