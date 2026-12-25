# usage: t.sh "sed-script" : code bytes, ideal, total
N=/home/user/n11/node_modules/node/bin/node;f=$(mktemp /tmp/claude-0/s/832148506583/scratchpad/XXXX.js)
sed "$1" ${B:-/home/user/w/golf2/g6.js} > $f
c=$($N -e 'let b=require("fs").readFileSync("'$f'","utf8").trim().replace("DATA","");console.log(Buffer.byteLength(b))');i=$(timeout 20 $N /home/user/w/golf2/src/trace.js $f /dev/null 2>&1|tail -1|sed 's/.*ideal //'|cut -c1-60)
echo "$c $i $(echo "$c+$i"|bc -l 2>/dev/null|cut -c1-7) :: $1";rm $f
