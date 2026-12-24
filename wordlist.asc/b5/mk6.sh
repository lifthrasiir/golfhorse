#!/bin/zsh
# mk6.sh TMPL OUT [pack Miterations] [threads]: build6 payload + b5/pack5 packed code, with unpack check (byte-exact)
set -e
D=${0:A:h}; export WL_ROOT=${WL_ROOT:-${D:h}}; t=${1:A}; out=${2:A}; b=${out:r}
[[ -x $WL_ROOT/b5/pack5 ]] || clang++ -O3 -mcpu=native -std=c++20 -pthread $WL_ROOT/b5/pack.cpp -o $WL_ROOT/b5/pack5
node --max-old-space-size=6000 $D/build6.js $t $b.built.js $b.q
$WL_ROOT/b5/pack5 $b.built.js.code ${3:-2} ${4:-2} > $b.packed
node -e '
const fs=require("fs"),{unpack}=require(process.env.WL_ROOT+"/build/pack.js");const[B,C,P,O]=process.argv.slice(1);
const built=fs.readFileSync(B),code=fs.readFileSync(C),pk=fs.readFileSync(P);
if(!built.subarray(built.length-code.length).equals(code))throw "built mismatch";if(unpack(pk.toString())!==code.toString())throw "unpack mismatch";
const o=Buffer.concat([built.subarray(0,built.length-code.length),pk]);fs.writeFileSync(O,o);console.error("code",code.length,"packed",pk.length,"total",o.length)' $b.built.js $b.built.js.code $b.packed $out
