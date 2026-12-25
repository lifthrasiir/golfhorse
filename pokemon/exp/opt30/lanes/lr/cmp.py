import numpy as np,sys
b=np.fromfile('../b.bin');K=np.fromfile('K.bin');n=np.fromfile('nK.bin');s=2*b-1
print('%-12s %8s %8s %8s %8s %8s'%('file','tot','E','L','M','sub1500'))
for f in sys.argv[1:]:
  c=np.logaddexp(0,-s*np.fromfile(f))/np.log(142);print('%-12s %8.1f %8.1f %8.1f %8.1f %8.1f'%(f[-12:],c.sum(),c[K==0].sum(),c[K>0].sum(),c[K<0].sum(),c[n<1500].sum()))
print({int(k):(int((K==k).sum()),int(b[K==k].sum())) for k in np.unique(K)})
