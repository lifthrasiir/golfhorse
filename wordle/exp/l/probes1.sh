#!/bin/zsh
cd /Users/senokay/Works/git/golfhorse/wordle/exp/l
run() { tag=$1; shift; env "$@" NTH=2 NOADD=1 NOMUT=1 ORDN=4 PARAMS=1 ./js3 s1.json p_$tag.json 1 0 > p_$tag.log 2>&1; echo "$tag $(tail -1 p_$tag.log)"; }
run K144 K=144 FIXK=1
run W144 W0D=144 FIXW=1
run cls5 CLSP=5
run cls7 CLSP=7
run cls3s CLSM=1 CLSP=3
run cls2s CLSM=1 CLSP=2
run eselc ESEL=2
run eselq ESEL=3
