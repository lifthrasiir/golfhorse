E="al=_eayiuovnlksbcgdrhwtfqxpjzé'. -2m♀♂"
F="al=_eayiuonkvlsbcdgwrhtfxpz.q'j-é2 m♀♂"
C="h=0 md=23 p0=21 q0=1 rt=6 ti=0 ms=4 fmd=1"
exec 2>&1
./st "$E" "f=3,-y,~l/8-A,~y,1,2" ${=C} seed=201 T0=.9 T1=.04 tl=480 mj=6 > u1.log
./st "$F" "f=-y,2,3,1,~y,~l/9-A,4" ${=C} uf=8 seed=202 T0=.9 T1=.04 tl=480 mj=8 > u2.log
./st "$E" "f=3,-y,~l/8-A,~y,1,2" ${=C} seed=203 T0=.45 T1=.04 tl=420 mj=6 > u3.log
./st "$E" "f=3,-y,~l/8-A,~y,1,2,4" ${=C} seed=204 T0=.45 T1=.04 tl=420 mj=8 > u4.log
