# go6.sh "line" name maxstates "Dlist" : trace canonical, encode with every D, keep the smallest
S=/tmp/claude-0/s/832148506583/scratchpad/k; cd /home/user/w/golf/src; N=/home/user/n11/node_modules/node/bin/node
node mk13.js "$1" $S/$2.js; $N trace7.js $S/$2.js.canon.js $S/$2.bin 2>&1 | tail -1
for D in $4; do node mk13.js "$1" $S/$2.$D.js $D; ENC=ansf timeout ${5:-110} node encf.js $S/$2.$D.js $S/$2.$D.out.js $3 ${6:-2,1} $S/$2.bin 2>&1 | sed "s/^/D$D /"; done
