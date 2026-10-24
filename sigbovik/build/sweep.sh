#!/bin/zsh
# usage: sweep.sh beam outfile < configs   (one config per line)
beam=$1; out=$2
while read -r cfg; do
  [ -z "$cfg" ] && continue
  r=$(./enc --beam $beam --threads 10 ${=cfg} 2>&1 | tail -1)
  echo "$r | $cfg" >> $out
done
