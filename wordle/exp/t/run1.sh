#!/bin/zsh
cd ${0:a:h}
T0V=2 NTH=2 PARAMS=1 FIXLR=1 ./js2 half.json r_half2.json 4 > r_half2.log 2>&1 &
FEAT8=12 NTH=2 ./js2 ../o/sa21_final.json r_f12.json 4 > r_f12.log 2>&1 &
FEAT8=14 NTH=2 ./js2 ../o/sa21_final.json r_f14.json 4 > r_f14.log 2>&1 &
FEAT8=13 NTH=2 ./js2 ../o/sa21_final.json r_f13.json 4 > r_f13.log 2>&1 &
X9=7 MAXC=39366 NTH=2 ./js2 ../o/sa21_final.json r_x7.json 4 > r_x7.log 2>&1 &
TPS=0.5 MAXN=80 NTH=2 ./js2 ../o/sa21_final.json r_tps.json 4 > r_tps.log 2>&1 &
wait
