#!/bin/zsh
cd /Users/senokay/Works/git/golfhorse/wordle/exp/l
run() { tag=$1; shift; env "$@" K=144 FIXK=1 NTH=2 NOADD=1 NOMUT=1 ORDN=6 PARAMS=1 ./js6 k2s.json q_$tag.json 1 0 > q_$tag.log 2>&1; echo "$tag $(head -1 q_$tag.log | cut -c1-60) -> $(tail -1 q_$tag.log)"; }
run base
run a01 A0=.1
run a03 A0=.3
run im7 IMOD=7 REMAP=1
run im9 IMOD=9 REMAP=1
run ib2 IB=2 REMAP=1
run ib0 IB=0 REMAP=1
run a1b8 A1B=.8 REMAP=1
run ib3 IBASE=3 REMAP=1
