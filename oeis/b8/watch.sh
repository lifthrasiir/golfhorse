#!/bin/zsh
# usage: b8/watch.sh dir  -- on every change of a state file dir/*.js (symlinks allowed): base-142 lottery (lr x wa x lm, |1 and ^1),
# build each hit that beats entry.js, verify, install (entry.js, entry.tmpl.js, src/prog.js) if strictly smaller.
cd ${0:A:h}/..
W=${TMPDIR:-/tmp}/watch.$$; mkdir -p $W
C="ctx=Aline,A8,s5,s2,word,A1,s3,s1,D,num,A4,A1D,e"
typeset -A seen
while true; do
  for f in $1/*.js(N); do
    [ -f $f ] || continue
    m=$(stat -L -f %m $f); [ "${seen[$f]}" = "$m" ] && continue; seen[$f]=$m
    cp $f $W/p.js; cur=$(wc -c < entry.js)
    node exp/check.js $W/p.js | tail -1 | grep -q "ok 176/176" || continue
    for lm in .91 .92 .93; do for wa in 6 7 8; do
      NT=${NT:-3} b8/lot $W/p.js 142 55,56,57,58,59,60,61,62,63,64,65,66,67,68,69,70,71,72,73,74,75 $C lm=$lm wa=$wa 2>/dev/null | sed "s/^/$lm $wa /"
    done; done > $W/hits.txt
    sed 's/[a-z]*=//g' $W/hits.txt | awk -v c=$cur '$7+547<c' | sort -k7 -n | while read lm wa _ lr th id pb r; do
      cur=$(wc -c < entry.js)
      th=$(node -e 'let t=+process.argv[1],e=0;while(t%10==0)t/=10,e++;console.log(t+"e"+e)' $th)
      b8/mk142.sh $lr $wa $lm .1 $th $W/t.js $r
      out=$(node b8/build.js $W/t.js $W/p.js $W/e.js 32 $th) || continue
      n=$(wc -c < $W/e.js)
      echo "$(date +%T) $f lr=$lr wa=$wa lm=$lm th=$th r=$r -> $out"
      if [ $n -lt $cur ] && node verifier.js oeis.txt $W/e.js 2>&1 | grep -q Verified; then
        cp $W/e.js entry.js; cp $W/t.js entry.tmpl.js; cp $W/p.js src/prog.js; echo "INSTALLED $n"
      fi
    done
  done
  sleep 5
done
