#!/bin/zsh
# usage: watch.sh state.json tag [code_bytes]  -- steer+build+verify whenever the state's obj improves by >=0.25
st=$1; tag=$2; code=${3:-619}
cd /Users/senokay/Works/git/golfhorse/wordle/exp/l
last=${4:-1e9}
while true; do
  if [[ -f $st ]]; then
    obj=$(jq -r .obj $st 2>/dev/null)
    if [[ -n $obj ]] && (( obj < last - 0.25 )); then
      cp $st snap_$tag.json; last=$obj
      pkill -STOP -f "js[0-9] "
      echo "[$tag] steering obj=$obj $(date +%T)"
      CODE0=$code NTH=2 FIXK=1 DW=150 LRS=2,3,4 NP=60 NB=800 ./steer2 snap_$tag.json wins_$tag.json 1.2 > steer_$tag.log 2>&1
      grep -m1 "total" steer_$tag.log | sed "s/^/[$tag] pred /"
      node mk.js wins_$tag.json 3 b_$tag 2>&1 | grep -E "VERIFY|built" | sed "s/^/[$tag] /"
      pkill -CONT -f "js[0-9] "
    fi
  fi
  sleep 20
done
