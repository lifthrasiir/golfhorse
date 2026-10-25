#!/bin/zsh
# usage: exp/tt.sh prog.js tmpl... — packed total (build2) for each template.
P=$1; shift; SP=/private/tmp/claude-501/-Users-senokay-Works-git-golfhorse/08e88342-83b1-4419-a979-508216299d23/scratchpad
for T in "$@"; do O=$SP/tt.$$.${T:t}; echo "${T:t}: $(node /Users/senokay/Works/git/golfhorse/oeis/build/build2.js $T $P $O 2>&1 | tail -1)"; rm -f $O; done
