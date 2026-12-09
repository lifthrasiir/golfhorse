#!/bin/zsh
cd ${0:a:h}
O3=290000 CODE0=538 NTH=9 NB=3000000 HKMIN=4 NC=30000 NOUT=200 ./steer145 ../o/sa21_final.json w145_s2.json 0.6 > s2.log 2>&1
node mk145.js w145_s2.json c_s2 12 > mk_s2.log 2>&1
