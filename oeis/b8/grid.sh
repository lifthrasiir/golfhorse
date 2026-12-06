#!/bin/zsh
# usage: b8/grid.sh prog.js [maxpayload]  -- pause opt4, base-142 lottery over lr 55..75 x lm .91-.93 x wa 6,7 (exact model, template ctx order), resume
cd ${0:A:h}/..
P=$1; MX=${2:-99999}
pid=$(pgrep -f "^./b8/opt4"); [ -n "$pid" ] && kill -STOP $pid
C="ctx=Aline,A8,s5,s2,word,A1,s3,s1,D,num,A4,A1D,e"
for lm in .91 .92 .93; do for wa in 6 7 8; do
  NT=2 b8/lot $P 142 55,56,57,58,59,60,61,62,63,64,65,66,67,68,69,70,71,72,73,74,75 $C lm=$lm wa=$wa 2>/dev/null | awk -v lm=$lm -v wa=$wa -v mx=$MX '{split($6,a,"="); if (a[2]<=mx) print "lm="lm" wa="wa" "$0}'
done; done
[ -n "$pid" ] && kill -CONT $pid
