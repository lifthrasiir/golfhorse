#!/bin/zsh
# usage: ev.sh "ENV=.. ENV=.." [state]  -> prints config and data
st=${2:-base.json}
r=$(env ${=1} NTH=1 ./js3 $st /dev/null 0 2>&1 | grep START | sed 's/.*data=\([0-9.]*\).*/\1/')
echo "$r  $1"
