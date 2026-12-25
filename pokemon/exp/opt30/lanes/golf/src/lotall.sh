# lotall.sh secs MAXS tag maxideal files... : cycle over heads x T x D
end=$(( $(date +%s) + $1 )); M=$2; tag=$3; mi=$4; shift 4; touch done.$tag
while [ $(date +%s) -lt $end ]; do cat "$@" | awk -F'\t' -v m=$mi '$1<m' | sort -u > hl.$tag; n=0
 while IFS= read -r L && [ $(date +%s) -lt $end ]; do T0=$(echo "$L"|cut -f8); for T in 1e3 2e3 3e3 4e3 5e3 6e3 7e3 8e3 9e3 1e4 2e4; do for D in 142 141 140 137; do k="$(echo "$L"|cut -f1-7)|$T|$D"; grep -qF "$k" done.$tag && continue; echo "$k" >> done.$tag; bash lot.sh "$L" $T $D $M $tag; n=$((n+1)); done; done; done < hl.$tag
 [ $n = 0 ] && sleep 10; done
