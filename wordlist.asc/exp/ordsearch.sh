#!/bin/zsh
# local search over alphabet order with adjacent/near swaps; usage: ordsearch.sh "fixed env" start_order rounds
fixed=$1; ord=$2; rounds=${3:-5}
ev() { env ${=fixed} ORD=$1 node cm2.js c5.js 2>/dev/null | awk '{print $2}' }
best=$(ev $ord); echo "start $ord $best"
for r in $(seq $rounds); do
  # candidates: swap i with i+d for d in 1..2 → ~49 candidates; evaluate in batches of 10
  cands=()
  for d in 1 2; do for i in $(seq 0 $((25-d))); do o=$ord; a=${o:$i:1}; b=${o:$((i+d)):1}; o2="${o:0:$i}$b${o:$((i+1)):$((d-1))}$a${o:$((i+d+1))}"; cands+=$o2; done; done
  improved=0
  for ((s=1; s<=${#cands}; s+=10)); do
    res=$(for c in ${cands[$s,$((s+9))]}; do (echo "$c $(ev $c)") & done; wait)
    top=$(echo $res | sort -k2 -n | head -1)
    if (( ${top#* } < best - 30 )); then ord=${top% *}; best=${top#* }; echo "IMP $ord $best"; improved=1; break; fi
  done
  (( improved )) || { echo "no improvement"; break; }
done
echo "final $ord $best"
