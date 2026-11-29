#!/bin/zsh
# usage: try.sh tmpl.js [ORC]  -> builds+verifies, prints total
cd /Users/senokay/Works/git/golfhorse/ten-hundred
[[ -n $2 ]] && export ORC=$2
o=$TMPDIR/try.$$.js
r=$(perl -e 'alarm 60; exec @ARGV' node exp/b6/golf/build5g.js $1 $o 2>&1 | tail -1); v=$(node verifier.js ten-hundred.txt $o 2>&1 | tail -1)
echo "$1: $r | $v"; rm -f $o
