cd /home/user/w/lr
{ echo "# TEMPLATE (lr lane, $(date -u +%H:%M)): 339 code + 2266.33 ideal = 2605.33 (exact JS on V8 7.0; free head, NOT built)"
echo 'Guarded 6-context list, converged: same optimum reached from seeds 211 and 212. `$` stands for the head char.'
echo '```'; GD=1 /home/user/n11/node_modules/node/bin/node nt.js "_eayiuovnlksbcgdrhwtfjxpézq'. 2-m♂♀" "3,-y,~l/8-A,~y,1,2" 0 "c[+b]+=b||2/t" 1 "2.6-!y,2" 4 | head -1; echo '```'
echo 'Starting points for the head-constrained search (annealer figures: data + variable bytes; TOTAL is about objective + 295.6):'
for L in u5 u6 u7 u8 u2; do [ -f $L.log ] && echo "$L:" && { grep -ao 'best=[0-9.]* ([0-9]*b) al=.*' $L.log | cut -c1-260 | sort -u -t= -k2 | awk '{k=$0;sub(/.*al=/,"",k);sub(/ "f=.*/,"",k)} !s[k]++' | head -5; grep -a FINAL $L.log | cut -c1-260; }; done
echo; echo 'Head-constrained WITHOUT the guard (tk logs, hr):'; grep -ahE 'FINAL|HEAD' tk1.log; tail -n1 tk2.log | cut -c1-260; } > T0 && mv T0 TEMPLATE.md
