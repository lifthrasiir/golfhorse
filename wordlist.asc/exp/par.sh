#!/bin/zsh
# usage: par.sh cfg.js "ENV1" "ENV2" ...  -> runs cm2.js with each env assignment in parallel
cfg=$1; shift
for e in "$@"; do ( out=$(env ${=e} node cm2.js $cfg 2>/dev/null); echo "$e :: $out" ) & done; wait
