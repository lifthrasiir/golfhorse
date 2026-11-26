#!/bin/zsh
# watch.sh state.json searchpattern : builds + verifies an entry at every change of the state file while the search runs;
# keeps the smallest verified entry as best.js / best.tmpl.js / best.st.json and logs every build to watch.log
cd ${0:a:h}
last=""; n=0
best=$( [ -f best.js ] && wc -c < best.js || echo 99999 )
while :; do
  alive=$(pgrep -f "$2" | head -1)
  cur=$(stat -f %m $1 2>/dev/null)
  if [ "$cur" != "$last" ]; then
    last=$cur; n=$((n+1))
    if ./bs2.sh $1 w2_tmp > w2_tmp.out 2>&1 && grep -q Verified w2_tmp.out; then
      sz=$(wc -c < w2_tmp.js | tr -d ' ')
      echo "$(date +%H:%M:%S) $1 verified $sz" >> watch.log
      if [ $sz -lt $best ]; then best=$sz; cp w2_tmp.js best.js; cp w2_tmp.tmpl.js best.tmpl.js; cp w2_tmp.st.json best.st.json; echo "NEW BEST $sz"; fi
    else echo "$(date +%H:%M:%S) $1 BUILD FAILED: $(tail -1 w2_tmp.out)" >> watch.log; fi
  fi
  [ -z "$alive" ] && break
  perl -e 'select(undef,undef,undef,3)'
done
echo "watch done, best $best"
