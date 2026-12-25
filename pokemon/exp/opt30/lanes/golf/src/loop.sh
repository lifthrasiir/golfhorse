#!/bin/bash
# encode new tail lines as they appear (estimate below $1), until epoch $2
cd /home/user/w/golf/src; touch done.lst; while [ $(date +%s) -lt $2 ]; do L="$(cat tm.?.txt tlall.txt | sort -n | awk -F'\t' -v m=$1 '$1<m' | grep -vFf done.lst | head -1)"; if [ -z "$L" ]; then sleep 5; continue; fi; echo "$L" > lp.$3; echo "$L" | cut -f8 >> done.lst; node enc14.js lp.$3 1 "$4" 1500 lp$3 auto >> lp.log 2>&1; done
