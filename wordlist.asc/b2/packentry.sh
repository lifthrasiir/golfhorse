#!/bin/zsh
# usage: b2/packentry.sh tmpl.js out.js [pack-Miterations] [seed]   (env THS/ALL passed to b2/build.js; Q cached in b2/q/)
set -e
tmpl=${1:A}; out=${2:A}
cd ${0:A:h}/..
iters=${3:-4}; seed=${4:-3}
tmp=b2/q/tmp.${out:t:r}
node --max-old-space-size=4000 b2/build.js $tmpl $tmp.built.js b2/q/${tmpl:t:r}.q
th=$(perl -ne 'print $1 if /\*\/0;.*?d<([^;]+);/' $tmp.built.js)
perl -pe 's#^g=_=>/\*DATA\*/0;##; s#\n$##; s#d<[^;]+;#d<'$th';#' $tmpl > $tmp.code.js
perl -pe 's#d<[^;]+;#d<'$th';#' $tmpl > $tmp.tmpl.js
node build/pack.js $tmp.code.js $iters $seed > $tmp.packed.js
node build/mkpacked.js $tmp.tmpl.js $tmp.built.js $tmp.packed.js $out
