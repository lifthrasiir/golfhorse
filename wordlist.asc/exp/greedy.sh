#!/bin/zsh
# greedy forward selection; usage: greedy.sh cfg cur pool...
cfg=$1; cur=$2; shift 2; pool=($@)
best=$(X=$cur node cm2.js $cfg 2>/dev/null | awk '{print $2}'); echo "start $cur $best"
while (( ${#pool} )); do
  res=$(for c in $pool; do (echo "$c $(X=$cur,$c node cm2.js $cfg 2>/dev/null | awk '{print $2}')") & done; wait)
  top=$(echo $res | sort -k2 -n | head -1); tc=${top% *}; tb=${top#* }
  echo "$res" | sort -k2 -n | tr '\n' ' '; echo
  if (( best - tb < 120 )); then echo "stop"; break; fi
  cur=$cur,$tc; best=$tb; pool=(${pool:#$tc}); echo "ADD $tc -> $best : $cur"
done
