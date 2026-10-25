#!/bin/zsh
# usage: var.sh base.tmpl.js name 'perl-subst' [name 'perl-subst' ...]  -> runs traces 3 at a time, prints ideal7/code
cd /Users/senokay/Works/git/golfhorse/wordlist.asc
base=$1; shift
names=()
while (( $# )); do
  perl -pe "$2" $base > exp/pk/var/$1.tmpl.js
  cmp -s $base exp/pk/var/$1.tmpl.js && echo "WARN $1 unchanged"
  names+=($1); shift 2
done
print -l $names | xargs -P3 -I{} zsh -c 'r=$(node --max-old-space-size=4000 build/lib.js exp/pk/var/{}.tmpl.js 2>&1 | tail -1); echo "{} $r"'
