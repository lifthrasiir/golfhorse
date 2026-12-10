#!/bin/sh
# 12 parallel lottery seeds, 40 minutes each
cd "$(dirname "$0")/.."
for s in 1 2 3 4 5 6 7 8 9 10 11 12; do
  node flottery.js q_i.json 2e5,3e5,5e5,1e6,2e6,4e6,8e6 2400 0.8 $s > lot/s$s.log 2>&1 &
done
wait
grep -h "best total" lot/s*.log | sort -k6 -n | head -3
