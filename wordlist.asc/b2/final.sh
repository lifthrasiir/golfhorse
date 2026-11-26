#!/bin/zsh
# usage: b2/final.sh model.tmpl.js out.entry.js   — micro-golf rewrites (FAST=1: loop hash), full pack (4M), verify
set -e
cd ${0:A:h}/..
out=${2:A}; g=b2/q/final.${out:t:r}.tmpl.js
node b2/golf.js $1 $g
THS=9e6,8e6,7e6,6e6,5e6,4e6,3e6,2e6,1e7,M/9,$(seq -s, -f 'M/%g' 10 99 | sed 's/,$//') b2/packentry.sh $g $out 4 3
node verifier.js wordlist.asc $out
wc -c $out
