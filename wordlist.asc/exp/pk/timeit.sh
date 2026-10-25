#!/bin/zsh
# usage: timeit.sh N file... ; prints min user time per file (interleaved runs)
n=$1; shift
typeset -A best
for k in $(seq $n); do for f in "$@"; do
  t=$( /usr/bin/time -p node verifier.js wordlist.asc $f 2>&1 >/dev/null | awk '/^user/{print $2}')
  if [[ -z ${best[$f]} ]] || (( t < best[$f] )); then best[$f]=$t; fi
done; done
for f in "$@"; do echo "$f ${best[$f]}"; done
