#!/bin/bash
# pipe.sh TAG linesfile nheads refinesecs nalph "Dlist" : refine best line per head, encode the best alphabets, keep golf/best.js minimal (verified only)
cd /home/user/w/golf/src; S=/tmp/claude-0/s/832148506583/scratchpad/k; TAG=$1; N=/home/user/n11/node_modules/node/bin/node
AL="_eayiuovnlksbcgdrhwtfqxpjzé'. -2m♀♂"; k=0
cat $2 | sort -n | awk -F'\t' '!s[$3 $4 $5 $6]++' | head -$3 > $S/$TAG.heads
while IFS= read -r L <&3; do k=$((k+1)); ( ./h9 $k $4 0 4 "$AL" "$L" ${7:-1.2}; echo "$L" ) | sort -n | awk -F'\t' '!s[$8 $10]++' | head -$5 > $S/$TAG.$k.al; echo "head $k: $(head -1 $S/$TAG.$k.al | cut -c1-110)"
 while IFS= read -r A <&4; do for D in $6; do bash go8.sh "$A" $TAG 1500 $D 100 2,3,1,4,0 > $S/$TAG.log 2>&1; O=$S/$TAG.$D.out.js; if grep -q 'V8 7.0: Verified' $S/$TAG.log && grep -q 'node *: Verified' $S/$TAG.log; then n=$(wc -c < $O); echo "  $n D$D $(echo "$A"|cut -f1-7)"; if [ $n -lt $(wc -c < ../best.js) ]; then cp $O ../best.js; echo "$A" > ../best.line; echo "NEW BEST $n"; fi; else echo "  fail D$D $(grep -oE 'nostart|notail|none|contains|cost [0-9]+' $S/$TAG.log | tr '\n' ' ')"; fi; rm -f $O; done; done 4< $S/$TAG.$k.al; done 3< $S/$TAG.heads
