#!/bin/bash
# each stdin line = one arg set, run 2 in parallel
xargs -P${P:-2} -I{} bash -c 'echo "$(timeout ${TL:-60} ./n {} | tail -1)  :: {}"' | tee -a runs.log
