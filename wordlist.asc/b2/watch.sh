#!/bin/zsh
# usage: b2/watch.sh file...  — whenever a watched template changes, build (pack iters 1) + verify; keep the smallest in b2/best.entry.js
cd /Users/senokay/Works/git/golfhorse/wordlist.asc
THS=9e6,8e6,7e6,6e6,5e6,4e6,3e6,2e6,1e7,M/9,$(seq -s, -f 'M/%g' 10 99 | sed 's/,$//')
export THS
typeset -A seen
while true; do
  for f in "$@"; do
    [[ -f $f ]] || continue
    h=$(md5 -q $f)
    [[ ${seen[$f]} == $h ]] && continue
    seen[$f]=$h
    n=w_${f:t:r:r}_${h[1,6]}
    cp $f b2/q/$n.tmpl.js
    if b2/packentry.sh b2/q/$n.tmpl.js b2/q/$n.entry.js 1 3 >b2/q/$n.log 2>&1 && node verifier.js wordlist.asc b2/q/$n.entry.js 2>&1 | grep -q Verified; then
      sz=$(wc -c < b2/q/$n.entry.js | tr -d ' ')
      best=$(wc -c < b2/best.entry.js | tr -d ' ')
      echo "$(date +%T) $f -> $n $sz VERIFIED (best $best)"
      if (( sz < best )); then cp b2/q/$n.entry.js b2/best.entry.js; cp b2/q/$n.tmpl.js b2/best.tmpl.js; echo "  NEW BEST $sz"; fi
    else echo "$(date +%T) $f -> $n FAILED"; fi
  done
  sleep 15
done
