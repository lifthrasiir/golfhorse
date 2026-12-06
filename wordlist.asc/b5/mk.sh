#!/bin/zsh
# usage: b5/mk.sh tmpl.js out.js [pack-Miterations] [threads]
# Builds payload with b5/build5.js (Q cache next to tmpl; tries K=1..9 in e=d*m|K and thresholds),
# packs code with b5/pack5 (= b3/pack_cpp + SEED env), assembles + checks roundtrip.
set -e
tmpl=${1:A}; out=${2:A}
cd ${0:A:h}/..
iters=${3:-2}; threads=${4:-2}
tmp=${tmpl:r}
[[ -x b5/pack5 ]] || clang++ -O3 -mcpu=native -std=c++20 -pthread b5/pack.cpp -o b5/pack5
KS=${KS:-1,2,3,4,5,6,7,8,9} node --max-old-space-size=6000 b5/build5.js $tmpl $tmp.built.js $tmp.q
perl -0777 -pe 's#^.*?\*/0;##s; s#\n$##' $tmp.built.js > $tmp.code.js
b5/pack5 $tmp.code.js $iters $threads > $tmp.packed.js
node -e '
const fs=require("fs"),{unpack}=require("./build/pack.js");
const [built,code,packed]=process.argv.slice(1,4).map(f=>fs.readFileSync(f,"utf8"));
if(!built.endsWith("*/0;"+code)) throw "built mismatch";
if(unpack(packed)!==code) throw "unpack mismatch";
const out=built.slice(0,built.length-code.length)+packed;
fs.writeFileSync(process.argv[4],out);
console.error("code",code.length,"-> packed",Buffer.byteLength(packed),"total",Buffer.byteLength(out));
' $tmp.built.js $tmp.code.js $tmp.packed.js $out
