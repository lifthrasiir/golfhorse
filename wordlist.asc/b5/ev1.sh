#!/bin/zsh
# usage: b5/ev1.sh tmpl.js -> "name ideal144 rawcode poolused"
cd ${0:A:h}/..
r=$(node --max-old-space-size=6000 b4/build4.js $1 "" ${1:r}.q 2>&1 | tr "\n" " ")
id=$(echo $r | perl -ne 'print $1 if /ideal144 ([\d.]+)/')
cd=$(echo $r | perl -ne 'print $1 if /code (\d+)/')
pl=$(echo $r | perl -ne 'print $1 if /pool used: (\d+)/')
[[ -z $id ]] && id="ERR:$(echo $r | cut -c1-300)"
printf "%-28s %s %s %s\n" ${1:t:r:r} $id $cd $pl
