# golf.horse "pokemon": shared brief
Goal: the shortest JS program (bytes, UTF-8) that prints the 721 words of pokemon.txt (any order, case ignored, no duplicates; one console.log per word or newline-joined).
Current: 2636 B = 370 code + 2266 payload. Leader: 2626. We want as small as possible, not just <2626.
Runs on V8 7.0 (ES2018, no `||=`, `?.`, `.at`), with ONLY console.log (no Buffer, no require, no process). Limits: 2 GB memory, 100 s on a slow machine: aim for <= 45 s measured HERE with
`/home/user/n11/node_modules/node/bin/node` (V8 7.0). The current entry uses 0.4 s, so nearly ALL the compute budget is unused; that is the main unexplored lever.
Files (read-only, copy what you need):
- /home/user/entry2/pokemon/{README.md,entry.js,entry.tmpl.js,verifier.js,pokemon.txt}. The README has a long log of what was tried: read its opt28/opt29 sections and "Measured and ruled out" first, and do not repeat those. Builders/C++ tools in exp/opt28 and exp/opt29.
- /home/user/w/sim.h: C++ generator of the decision sequence (DFS over trie; K>=0 "is it letter K", K<0 "more children?").
- /home/user/w/cnt.cpp: replica of the current count mixer, 2273.3 B on this scale (the README's exact scorer says 2271.6).
- /home/user/w/b.cpp: L2-regularised logistic regression over n-gram features in dual form, refitted over the whole history at every node (per=3), prior variance per feature, with coordinate search.
- /home/user/w/mix.py: static mix of dumped logits (cnt.bin, lr1.bin, lr2.bin, b.bin), in-sample. python venv: /home/user/w/.venv (numpy, scipy).
Results so far: count mixer 2273.3; LR with 6 plain contexts 2307.4; LR with 13 features 2285.7; in-sample mix of the count mixer and both LRs 2253.4. No alphabet re-optimisation was done for LR (worth several bytes).
Metric that counts: TOTAL = real code bytes + ideal payload (log2/log2(142)). Always write the actual golfed JS for anything promising and count its bytes; a data gain without its code cost is not a result. Baseline on this metric: 370 + 2271.6 ideal (the head trick and tail overlap then bring it to 2636 real).
Rules
- Work only in your own directory /home/user/w/<your name>/. Never modify /home/user/entry2 or others' directories. No git worktrees. Do not spawn subagents. Kill only processes you started, by PID.
- The machine has 4 cores shared by 4 agents: use about ONE core on average. Keep each command to about a minute, use timeouts, run longer searches in the background with periodic logs.
- Do not search for or copy other people's submitted entries; use your own ideas and general literature.
- Results must be causal (decodable): no parameter fitted on the full data unless its cost is counted in the code. Say explicitly which numbers are in-sample bounds.
- Keep NOTES.md in your directory with every measurement, including failures. Stay in your lane (below) and invent further ideas inside it.
- Stop after about 75 minutes of wall time, or earlier if the lane is clearly dead. Final report: best TOTAL, exact code template, ideal payload, runtime, what was verified and how, dead ends, best next step. Under 500 words. State plainly what is unverified.
