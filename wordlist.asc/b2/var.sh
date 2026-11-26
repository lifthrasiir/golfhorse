#!/bin/zsh
# usage: P=3 b2/var.sh base.tmpl.js name 'perl-subst' [name 'perl-subst' ...]  -> traces in parallel, prints ideal144/code
cd /Users/senokay/Works/git/golfhorse/wordlist.asc
base=$1; shift
names=()
while (( $# )); do
  perl -pe "$2" $base > b2/var/$1.tmpl.js
  cmp -s $base b2/var/$1.tmpl.js && echo "WARN $1 unchanged"
  names+=($1); shift 2
done
print -l $names | xargs -P${P:-3} -I{} zsh -c 'r=$(node --max-old-space-size=6000 b2/lib.js b2/var/{}.tmpl.js 2>&1 | tail -1); echo "{} $r"' | tee -a b2/var.log
