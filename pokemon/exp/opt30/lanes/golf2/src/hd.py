import numpy as np
f=np.fromfile('j8.bin').reshape(-1,3);out=[]
def tr(x): return int(x)
for v in 'HGIJKLMNOPQRSTUVWYZabcdefghijklmnopqrstuvwxyz$_':
  for hd in('(%s/*'%v,'(%s,y/*'%v,'(%s,y,A/*'%v):
    for T in range(1000,40001,250):
      X=0;d=0;i=0;ok=1
      while 1:
        while X<=T and i<len(hd): X=X*142+ord(hd[i]);i+=1
        if X<=T: break
        t=f[d,0];b=X%t<1
        if b!=(f[d,1]>0): ok=0;break
        X=tr(X/t)-1 if b else tr(X-X/t);d+=1
      if ok: out.append((d,hd,T,X))
out.sort(reverse=True);print(len(out),out[:15])
