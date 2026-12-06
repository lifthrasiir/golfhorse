#!/bin/zsh
# usage: b8/mk142.sh lr wa lm alpha th out.tmpl.js  -- base-142 template from b8/t142.tmpl.js with given params
sed "s/\/65,/\/$1,/; s/=6-~(/=$2-~(/; s/\*=\.92/*=$3/; s/c\*\*-\.1)/c**-$4)/; s/e<[0-9]e[0-9];/e<$5;/" ${0:A:h}/t142.tmpl.js > $6
