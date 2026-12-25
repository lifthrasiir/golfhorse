#!/bin/bash
[ -n "$AL" ] || AL="$(cat al0)"
# run.sh file lim margin : both halves in parallel, prints best
f=$1; (head -1 $f; awk 'NR%2==0' $f) > $f.A; (head -1 $f; awk 'NR%2==1 && NR>1' $f) > $f.B
timeout ${4:-110} ./ev "$AL" $2 $3 < $f.A > $f.oA & timeout ${4:-110} ./ev "$AL" $2 $3 < $f.B > $f.oB & wait; sort -n $f.oA $f.oB > $f.out; wc -l < $f.out; tail -qn1 $f.oA $f.oB
