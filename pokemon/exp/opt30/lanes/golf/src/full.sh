# full.sh linefile TH MAXS outname [D]
S=/tmp/claude-0/s/832148506583/scratchpad; N=/home/user/n11/node_modules/node/bin/node; L="$(cat $1)"; H="$(echo "$L"|cut -f2)"; MU=$(echo "$L"|cut -f3); D=${5:-$MU}
node mkt.js "$L" $2 $S/$4.tmpl.js $D && $N trace.js $S/$4.tmpl.js $S/$4.bin && ./ans4 $S/$4.bin $2 $MU $D '*/,?,?' ${TM:-0} "$H" $3 0 > $S/$4.out 2>$S/$4.err; cat $S/$4.err; cut -c1-60 $S/$4.out;node build4.js $S/$4.tmpl.js $S/$4.out $S/$4.js; ./ver.sh $S/$4.js
