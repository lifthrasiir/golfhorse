#!/bin/zsh
# watch3.sh state.json pattern : build+verify an entry at every change of the state file; keep the smallest as best.js
cd ${0:a:h}
last=""; best=$( [ -f best.js ] && wc -c < best.js || echo 99999 )
while :; do
  alive=$(pgrep -f "$2" | head -1)
  cur=$(stat -f %m $1 2>/dev/null)
  if [ "$cur" != "$last" ]; then
    last=$cur; cp $1 w_tmp.st.json
    if node mk3.js w_tmp.st.json w_tmp.tmpl.js && node ../../build/build.js w_tmp.tmpl.js w_tmp.js > w_tmp.out 2>&1 && node ../../verifier.js ../../wordle.txt w_tmp.js >> w_tmp.out 2>&1 && grep -q Verified w_tmp.out; then
      sz=$(wc -c < w_tmp.js | tr -d ' '); echo "$(date +%H:%M:%S) $1 verified $sz" >> watch.log
      if [ $sz -lt $best ]; then best=$sz; cp w_tmp.js best.js; cp w_tmp.tmpl.js best.tmpl.js; cp w_tmp.st.json best.st.json; echo "NEW BEST $sz"; fi
    else echo "$(date +%H:%M:%S) $1 BUILD FAILED: $(tail -1 w_tmp.out)" >> watch.log; fi
  fi
  [ -z "$alive" ] && break
  perl -e 'select(undef,undef,undef,3)'
done
echo "watch done, best $best"
