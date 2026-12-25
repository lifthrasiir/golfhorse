S=/tmp/claude-0/s/832148506583/scratchpad;set -f
while read a; do echo "== $a"; eval timeout 80 ./ans4 $S/a1.bin $a 2>&1 | grep -v '^[0-9]* [0-9]* [0-9]* '|cut -c1-90;done
