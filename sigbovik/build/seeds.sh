#!/bin/zsh
# usage: seeds.sh beam outfile "seeds" "<enc args>" ...  -- runs every (config, seed) pair, saves out/s<beam>_<seed>_<n>.bin
beam=$1; out=$2; seeds=$3; shift 3; n=0
for a in "$@"; do n=$((n+1)); for s in ${=seeds}; do
  bin=out/s${beam}_${s}_$n.bin
  r=$(./enc --beam $beam --threads 10 --seed $s ${=a} --out $bin 2>&1 | tail -1)
  echo "$r $beam s$s | $a" >> $out
done; done
