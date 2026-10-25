#!/bin/zsh
# Build a packed entry from an unpacked template.
# usage: build/packentry.sh tmpl.js out.js [pack-Miterations] [seed]
# 1. build.js encodes the payload with the unpacked template (trace mode = same model code);
# 2. pack.js compresses the template's code (after `g=_=>/*DATA*/0;`);
# 3. mkpacked.js checks that the packed code expands to the template's code and swaps it in.
set -e
tmpl=${1:A}; out=${2:A}
cd ${0:A:h}/..
iters=${3:-4}; seed=${4:-3}
tmp=build/tmp.${out:t:r}
node --max-old-space-size=4000 build/build.js $tmpl $tmp.built.js
perl -pe 's#^g=_=>/\*DATA\*/0;##; s#\n$##' $tmpl > $tmp.code.js
node build/pack.js $tmp.code.js $iters $seed > $tmp.packed.js
node build/mkpacked.js $tmpl $tmp.built.js $tmp.packed.js $out
rm -f $tmp.built.js
