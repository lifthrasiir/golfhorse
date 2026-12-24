#!/bin/zsh
# b8/roll.sh start.js seed rounds [maxpayload=start lottery limit] [seconds=300] : in an empty work dir holding cfg.txt, oeis.txt, check.js, oa, lotdp
# short annealing (4 processes) alternating with the encoding lottery on every result; the next round starts from the best program.
# Different programs of nearly equal ideal size give fresh lottery tickets, which finds payloads a long single run misses.
[[ $1 -ef start.js ]] || cp $1 start.js; C=($(cat cfg.txt)); for ((r=0;r<$3;r++)); do
 for s in 1 2 3 4; do ./oa start.js $(($2+r*10+s)) ${5:-300} usbdrglo $C > sum_$r$s.txt 2> log_$r$s.txt & done; wait
 for s in 1 2 3 4; do n=$(($2+r*10+s)); f=best_$n.js; [[ -f $f ]] || continue; echo "$f $(cut -d' ' -f1 score_$n.txt)"; LR0=14 LR1=22 ./lotdp $f $4 4 $C 2>/dev/null; done
 b=$(for s in 1 2 3 4; do n=$(($2+r*10+s)); [[ -f score_$n.txt ]] && echo "$(cut -d' ' -f1 score_$n.txt) best_$n.js"; done | sort -n | head -1); echo "next start $b"; [[ -n $b ]] && cp ${b#* } start.js; done
