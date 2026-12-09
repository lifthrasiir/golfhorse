#!/bin/zsh
cd ${0:a:h}
NTH=9 NB=3000000 HKMIN=5 NC=3000 ./steer145 ../o/sa21_final.json w145_s1.json 0.6 > s1.log 2>&1
node mk145.js w145_s1.json c_s1 12 > mk_s1.log 2>&1
