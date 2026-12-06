#!/bin/zsh
# usage: b8/bank.sh prog.js tmpl.js  -- build with all thresholds; verify; install as entry.* if strictly smaller
cd ${0:A:h}/..
S=${TMPDIR:-/tmp}; P=$1; T=$2
cp $P $S/bank_p.js
node exp/check.js $S/bank_p.js | tail -1 | grep -q "ok 176/176" || { echo "check failed"; exit 1; }
out=$(node b8/build.js $T $S/bank_p.js $S/bank_e.js 32 1e6,2e6,3e6,4e6,5e6,6e6,7e6,8e6,9e6,1e7,5e5,6e5,7e5,8e5,9e5,4e5,3e5) || { echo "$out"; exit 1; }
echo "$out"
new=$(wc -c < $S/bank_e.js); old=$(wc -c < entry.js)
if [ $new -lt $old ]; then
  node verifier.js oeis.txt $S/bank_e.js || exit 1
  th=$(echo "$out" | sed -n 's/.* th=\([0-9e]*\) .*/\1/p')
  sed "s/e<[0-9]e[0-9];/e<$th;/" $T > $S/bank_t.js
  node b8/build.js $S/bank_t.js $S/bank_p.js $S/bank_f.js >/dev/null && cmp -s $S/bank_e.js $S/bank_f.js || { echo "rebuild mismatch"; exit 1; }
  cp $S/bank_t.js entry.tmpl.js; cp $S/bank_p.js src/prog.js; cp $S/bank_e.js entry.js
  echo "INSTALLED $new (was $old)"
else echo "not smaller: $new vs $old"; fi
