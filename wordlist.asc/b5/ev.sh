#!/bin/zsh
# usage: b5/ev.sh [-P n] tmpl1.js tmpl2.js ...
P=2
if [[ $1 == -P ]]; then P=$2; shift 2; fi
printf '%s\n' "$@" | xargs -P $P -n 1 ${0:A:h}/ev1.sh
