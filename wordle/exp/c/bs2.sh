#!/bin/zsh
# bs2.sh state.json name : like bs.sh, for the extended-family template (mkt2.js)
cd ${0:a:h}
cp $1 $2.st.json
node mkt2.js $2.st.json $2.tmpl.js >/dev/null && node ../../build/build.js $2.tmpl.js $2.js 2>&1 | tail -1 && node ../../verifier.js ../../wordle.txt $2.js && wc -c $2.js
