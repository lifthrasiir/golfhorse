from k import *
K=lambda f,h='':dict(f=f.split(),h=h.split())
Model([K('l1 l2 l3 y A')]).fit()
Model([K('l1 l1*l2 l1*l2*l3 y A')]).fit()
Model([K('l1 l2 l3 y y+1 A c1 c2 c3 l4 first')]).fit()
Model([K('l1 l2 l3 y A y+1'),K('l1 l2 l3 y A y+1')]).fit(np.random.default_rng(0).normal(.5,.5,22))
# replicate current
Model([K(''),K('','l1 l2'),K('','y+1'),K('','A'),K('','l1'),K('','y'),K('','l1 l2 l3')]).fit()
