# lot.sh line TH "D list" MAXS tag
S=/tmp/claude-0/s/832148506583/scratchpad; N=/home/user/n11/node_modules/node/bin/node; L="$1"; H="$(echo "$L"|cut -f2)"; MU=$(echo "$L"|cut -f3); id=$(echo "$L"|cut -f1)
node mkt.js "$L" $2 $S/$5.tmpl.js 142 >/dev/null; $N trace.js $S/$5.tmpl.js $S/$5.bin >/dev/null || exit
for D in $3; do for tm in 2 1; do ./ans4 $S/$5.bin $2 $MU $D '*/,?,?' $tm "$H" $4 0 > $S/$5.out 2>$S/$5.err; r=$(grep -v '^starts\|^tail\|^i ' $S/$5.out | head -1|cut -d' ' -f1); echo "$r TH=$2 D=$D tm=$tm id=$id H=$H MU=$MU | $(grep '^work' $S/$5.err|cut -d'(' -f2)"; grep -q nota $S/$5.out || break; done;
 case $r in [0-9]*) b=$(cat lot.best); if [ $r -lt $b ]; then echo $r > lot.best; node mkt.js "$L" $2 $S/$5.t2.js $D; cp $S/$5.out lot.$r.out; cp $S/$5.t2.js lot.$r.tmpl.js; node build4.js lot.$r.tmpl.js lot.$r.out lot.$r.js; ./ver.sh /home/user/w/golf/src/lot.$r.js; fi;; esac; done
