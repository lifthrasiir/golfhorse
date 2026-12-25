#!/bin/bash
# encm.sh TAG lines n "Dlist" states : encode the n best distinct alphabets of a line list; updates ../best.js when smaller and verified
cd /home/user/w/golf/src; S=/tmp/claude-0/s/832148506583/scratchpad/k; TAG=$1
sort -n $2 | awk -F'\t' '!s[$8 $3 $4 $10]++' | head -$3 > $S/$TAG.al
while IFS= read -r A <&4; do for D in $4; do bash go13.sh "$A" $TAG $5 $D 150 2,1 > $S/$TAG.log 2>&1; O=$S/$TAG.$D.out.js; if [ $(grep -cE '(V8 7.0|node *): Verified' $S/$TAG.log) = 2 ]; then n=$(wc -c < $O); echo "$n D$D $(echo "$A"|cut -f1-7)"; if [ $n -lt $(wc -c < ../best.js) ]; then cp $O ../best.js; echo "$A D$D" > ../best.line; echo "NEW BEST $n"; fi; else echo "fail D$D $(echo "$A"|cut -f1-4) $(grep -oE 'nostart|notail|none|contains|best [0-9]+' $S/$TAG.log | tr '\n' ' ')"; fi; rm -f $O; done; done 4< $S/$TAG.al
