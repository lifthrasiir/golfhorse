#!/bin/zsh
cd /Users/senokay/Works/git/golfhorse/wordle/exp/l
run() { tag=$1; shift; env "$@" NTH=2 NOADD=1 NOMUT=1 ORDN=6 PARAMS=1 ./js3 s1.json p_$tag.json 1 0 > p_$tag.log 2>&1; echo "$tag $(tail -1 p_$tag.log)"; }
run lr1e15 LRC=1 FIXLR=1 EPS=.015
run lr1e2 LRC=1 FIXLR=1 EPS=.02
run lr1e1 LRC=1 FIXLR=1 EPS=.01
run a0j99 A0M=1 A0O=1 A0D=99
run a0j60 A0M=1 A0O=1 A0D=60
run a0z300 A0M=2 A0D=300
