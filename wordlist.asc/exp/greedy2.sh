#!/bin/zsh
# greedy forward selection over a comma-list env var; usage: greedy2.sh cfg VAR cur "fixed env" pool...
cfg=$1; var=$2; cur=$3; fixed=$4; shift 4; pool=($@)
best=$(env ${=fixed} $var=$cur node cm2.js $cfg 2>/dev/null | awk '{print $2}'); echo "start $cur $best"
while (( ${#pool} )); do
  res=$(for c in $pool; do (echo "$c $(env ${=fixed} $var=$cur,$c node cm2.js $cfg 2>/dev/null | awk '{print $2}')") & done; wait)
  top=$(echo $res | sort -k2 -n | head -1); tc=${top% *}; tb=${top#* }
  echo "$res" | sort -k2 -n | tr '\n' ' '; echo
  if (( best - tb < 100 )); then echo "stop"; break; fi
  cur=$cur,$tc; best=$tb; pool=(${pool:#$tc}); echo "ADD $tc -> $best : $cur"
done
