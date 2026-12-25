# rank.sh linesfile n T : fwd-estimate the best n lines (LR); prints est + line
S=/tmp/claude-0/s/832148506583/scratchpad; rm -rf $S/rk; mkdir -p $S/rk; i=0
sort -t$'\t' -k2n $1 | awk -F'\t' '!s[$9 $7]++' | head -$2 > $S/rk/lines
while IFS= read -r L; do i=$((i+1)); node mkl.js "$L" $S/rk/$i.js; /home/user/n11/node_modules/node/bin/node trace.js $S/rk/$i.js $S/rk/$i.bin >/dev/null; done < $S/rk/lines
sed -i 's/{"4e4",4e4}}/{"4e4",4e4},{"5e4",5e4},{"7e4",7e4},{"1e5",1e5}}/' fwg.cpp
while IFS= read -r L; do i=$(( ${j:-0}+1 )); j=$i; H=$(echo "$L"|cut -f4); echo "$S/rk/$i.bin" | timeout 20 ./fwg 300 1500 "$H" $(echo "$L"|cut -f5) $(echo "$L"|cut -f1) | head -1 | cut -f1 | tr '\n' ' '; echo "$i $(echo "$L"|cut -f3)"; done < $S/rk/lines | sort -n
