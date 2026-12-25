S=/tmp/claude-0/s/832148506583/scratchpad/k
one(){ echo "MU $1 D $2: $(timeout 100 ./ansf $S/b.bin 3e3 $1 $2 '*/,A' ${3:-0} '' 400 0 3 3 2>&1 | grep -aE 'work|notail|nostart' | cut -c1-120)"; }
one 142 142 & one 143 143 & wait; one 144 144 & one 145 145 & wait; one 144 142 & one 141 141 & wait
