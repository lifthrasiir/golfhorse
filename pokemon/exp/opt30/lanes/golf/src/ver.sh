#!/bin/sh
cd /home/user/w/golf; for n in /home/user/n11/node_modules/node/bin/node node; do $n verifier.js pokemon.txt "$1" 2>&1|tail -1; done; wc -c "$1"
