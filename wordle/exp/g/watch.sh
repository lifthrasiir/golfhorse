#!/bin/zsh
# watch.sh state.json : on every change of the state, write the template, run the hole search (2 procs), verify, keep the smallest in best.js
cd ${0:a:h}; ST=$1; last=''
while true; do
  cur=$(md5 -q $ST)
  if [[ $cur != $last ]]; then last=$cur; cp $ST w.st.json
    node mkg.js w.st.json w.tmpl.js && MINOK=1 node hole.js w.tmpl.js w.js 3 2>w.err && node ../../verifier.js ../../wordle.txt w.js >/dev/null && {
      n=$(wc -c < w.js); b=$(wc -c < best.js); echo "$(date +%T) $n $(tail -1 w.err)" >> watch.log
      if (( n < b )); then cp w.js best.js; cp w.tmpl.js best.tmpl.js; cp w.st.json best.st.json; fi; }
  fi
  sleep 20
done
