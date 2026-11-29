#!/bin/zsh
# usage: deep.sh beam tag "<enc args>" ...  -- runs each and saves out/<tag>_<n>.bin
beam=$1; tag=$2; shift 2; n=0
for a in "$@"; do n=$((n+1))
  r=$(./enc --beam $beam --threads 10 ${=a} --out out/${tag}_$n.bin 2>&1 | tail -1)
  echo "$r $beam | $a | out/${tag}_$n.bin" >> out/deep2.txt
done
