#!/bin/zsh
# watch.sh state.json pattern : build+verify an entry at every change of the state file while a process matching pattern runs; keep the smallest as best.js
cd ${0:a:h}
n=${1:r}; last=""; best=$( [ -f best.js ] && wc -c < best.js || echo 99999 )
while :; do
  alive=$(pgrep -f "$2" | head -1)
  cur=$(stat -f %m $1 2>/dev/null)
  if [ "$cur" != "$last" ]; then
    last=$cur; cp $1 $n.w.st.json
    if node mk.js $n.w.st.json $n.w.tmpl.js && node ../../build/build.js $n.w.tmpl.js $n.w.js > $n.w.out 2>&1 && node ../../verifier.js ../../wordle.txt $n.w.js >> $n.w.out 2>&1 && grep -q Verified $n.w.out; then
      sz=$(wc -c < $n.w.js | tr -d ' '); echo "$(date +%H:%M:%S) $1 verified $sz" >> watch.log
      if [ $sz -lt $best ]; then best=$sz; cp $n.w.js best.js; cp $n.w.tmpl.js best.tmpl.js; cp $n.w.st.json best.st.json; echo "NEW BEST $sz" >> watch.log; fi
    else echo "$(date +%H:%M:%S) $1 BUILD FAILED: $(tail -1 $n.w.out)" >> watch.log; fi
  fi
  [ -z "$alive" ] && break
  perl -e 'select(undef,undef,undef,3)'
done
echo "watch done, best $best" >> watch.log
