#!/bin/zsh
# usage: b3/packentry.sh tmpl.js out.js [pack-Miterations] [threads]
set -e
tmpl=${1:A}; out=${2:A}
cd ${0:A:h}/..
iters=${3:-12}; threads=${4:-8}
tmp=b3/tmp.${out:t:r}
node --max-old-space-size=6000 b3/build.js $tmpl $tmp.built.js b3/${tmpl:t:r}.q
th=$(perl -ne 'print $1 if /\*\/0;.*?d<([^;]+);/' $tmp.built.js)
pre=$(perl -ne 'print $1 if /^([a-z]=_=>\/\*DATA\*\/0;)/' $tmpl)
perl -pe 's#^[a-z]=_=>/\*DATA\*/0;##; s#\n$##; s#d<[^;]+;#d<'$th';#' $tmpl > $tmp.code.js
perl -pe 's#d<[^;]+;#d<'$th';#' $tmpl > $tmp.tmpl.js
./b3/pack_cpp $tmp.code.js $iters $threads > $tmp.packed.js
node -e '
const fs=require("fs"),{unpack}=require("./build/pack.js");
const [tmpl,built,packed]=process.argv.slice(1,4).map(f=>fs.readFileSync(f,"utf8"));
const t=tmpl.replace(/\n$/,"");
const m=t.match(/^([a-z]=_=>\/\*DATA\*\/0;)/); if(!m) throw "bad prefix";
const code=t.slice(m[1].length);
if(!built.endsWith("*/0;"+code)) throw "built mismatch";
if(unpack(packed)!==code) throw "unpack mismatch";
const out=built.slice(0,built.length-code.length)+packed;
fs.writeFileSync(process.argv[4],out);
console.error("code",code.length,"-> packed",Buffer.byteLength(packed),"total",Buffer.byteLength(out));
' $tmp.tmpl.js $tmp.built.js $tmp.packed.js $out
