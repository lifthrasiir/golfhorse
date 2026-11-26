#!/bin/zsh
# bs.sh state.json name : build + verify an entry from a jo.js state; prints the verified size
cd ${0:a:h}
cp $1 $2.st.json
node -e "const s=JSON.parse(require('fs').readFileSync('$2.st.json'));require('fs').writeFileSync('$2.f.json',JSON.stringify(s.feats));require('fs').writeFileSync('$2.z.json',JSON.stringify(s.Z))"
export Y=$(node -e "console.log(JSON.parse(require('fs').readFileSync('$2.st.json')).Y||'uoaieysbdrnltcfmphxwgkzjvq')")
node mkt.js $2.f.json $2.z.json $2.tmpl.js >/dev/null && node ../../build/build.js $2.tmpl.js $2.js 2>&1 | tail -1 && node ../../verifier.js ../../wordle.txt $2.js && wc -c $2.js
