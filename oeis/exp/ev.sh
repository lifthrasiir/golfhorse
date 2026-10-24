#!/bin/zsh
# usage: exp/ev.sh prog.js [tmpl] — checks the program and prints the packed total with the template.
P=$1; T=${2:-entry.tmpl.js}; O=/private/tmp/claude-501/-Users-senokay-Works-git-golfhorse/8931e78c-133f-42b2-a3de-4376fd1eb7ac/scratchpad/ev.$$.js
node exp/check.js $P | tail -3 && node build/build.js $T $P $O && rm -f $O
