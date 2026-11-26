#!/bin/zsh
# usage: P=3 b2/run.sh name...   (traces existing b2/var/NAME.tmpl.js in parallel)
cd /Users/senokay/Works/git/golfhorse/wordlist.asc
print -l "$@" | xargs -P${P:-3} -I{} zsh -c 'r=$(node --max-old-space-size=6000 b2/lib.js b2/var/{}.tmpl.js 2>&1 | tail -1); echo "{} $r"' | tee -a b2/var.log
