#!/bin/bash
[ -n "$AL" ] || AL="$(cat al0)"
timeout ${4:-110} ./ev "$AL" $2 $3 < $1 | sort -n > $1.out; wc -l < $1.out
