#!/bin/bash
# usage: rep.sh prog "cand1 cand2" [extra ev args]  -- replace each base context by each candidate
P=$1; C=$2; shift 2
L="e s1 s2 s3 s5 num A4 A8 A1 A1D D word Aline"
for t in $L; do for c in $C; do
  M=$(echo " $L " | sed "s/ $t / $c /" | xargs | tr ' ' ,)
  echo "$t->$c $(./ev $P ctx=$M "$@")"
done; done
