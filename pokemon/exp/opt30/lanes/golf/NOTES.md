# golf lane notes
- 07:2x **uABS/ANS coder replaces range coder**: one state `$`, no `R`. Decode: `b=$%++t<1,$=$*!b-$/t^-b` with t=1+n0/n1 product (P(1)=1/t); refill `$<1e5?$=$*142+(h=h/143|0||READ+15)%143:0`. `^-b` truncates and flips the sign at once (b=1 gives floor(x/t)-1). Code 370 -> 356. Payload encoded backwards (ans.cpp), all end states at once, coalescing. First real build 2630 B, verified both engines (best.js).
- No `h--`: digits 1..143 residue mod 142 (digit 0 == 142) are enough.
- Refill `$>1e3?0:$=$*142+(h=-h/142|0||(F+0).charCodeAt(i++))`: 2nd digit of a 2-byte char is negative (residue 128..141), so no `+15`, no `%`. 
- Encoder = shortest path over (decision,state,pending) backwards (ans4.cpp), with 3-byte alternatives. T=1e3 is enough (2272 B with 1500 states kept); T=511 (`$>>9`, -1 code) about +4 B; no 1/x loss visible above 1e3.
- `$=i=3;`+`F(h='')` build: 350 code + 2272 = **2622**, verified both engines (best.js). `F($=i=h='')` is 348 but forces the first digits to be `(/*` (needs head luck).
- Weight as function of j only (`j=>`, -4 code): 1025 formulas up to 9 chars, best total +3 (.4-!j). M key ~l>>0..6: >>3 best.
- hd2.cpp: finds/anneals alphabets for which the forced first chars `(X/*` decode the first ~24 decisions. `($/*` at T=4e3: ideal 2271.17. Code 348 with `F($=i=h='')`. Real build **2618** verified (T=4e3, 3000 states, `best.head`).
- Tail overlap `*/` as last digits: about -1 B.
- ca.cpp/cb.cpp: class rules usable directly as a negative context number (drop `-20`): best is +1.4 total. No gain.
- hd2 with T=2e4 finds 6-char heads `(X,S/*` (ideal 2272.0). var.cpp: neighbours of a head line that keep the head. fw.cpp: forward beam over the first 300 decisions, estimates the payload each head can reach (best 2265.1 before tail).
- lot.sh: line x T x D(divisor 136..144, free tickets) -> ans4 -> verified file lot.N.js. **2617** (2269 payload, tail `*/` as digits) verified.

# Encoder usage (any model; for lr)
Coder part of a template (state `X`, any names; `$` allowed):
- odds: start `t=1`, multiply by (weight of 0)/(weight of 1), so P(bit 1)=1/(1+t). For a logistic model with logit z=log(P1/P0): t=Math.exp(-z). Then `b=X%++t<1,X=X*!b-X/t^-b`; b is a boolean (use `+b` as an index).
- refill, tested at least once per decision before the ANS step: `X>4e3?0:X=X*142+(h=-h/142|0||(F+0).charCodeAt(i++))`. One test per decision is enough (more are fine, a test every decision is what matters). Threshold 1e3..1e5; 511 costs about 4 B.
- start: either `$=i=3;F=(/*DATA*/X,...` with `F(h='')` (always encodable, +2 B code; i = index of DATA in `F+0`), or `F($=i=h='')` with all text before DATA forced to decode (needs a lucky head; saves 2 code + 2.4 to 5.7 data).
- the oracle in trace.js needs: `D=s=>` as decision function, `F=(X,` with the string first, `~l>>3` somewhere (names the letter variable), a 35-char alphabet literal `"_..."`, E/L call `D(l)`, any other argument = "more children?".
Commands (in golf/src):
- `node enc.js tmpl.js out.js [maxstates=2000] [tm=2,1,0] [dump.bin]`: template containing the word DATA -> traces it with V8 7.0, encodes, writes out.js, verifies on both engines. 6 to 60 s. "nostart" = the forced head does not decode; "none" = retry with more states, other T, or divisor /136../144 (free tickets).
- dump format, if you want to make it yourself (e.g. another decision function): float64 triples, one per decision in decoding order: t as used in `X%t` (after ++), bit, number of refill tests run before this decision. trace.js T.js dump.bin makes it. Any order/number of decisions is fine. t must be bit-exact with V8 7.0, so make it by running the JS there, not from C++.
- `ls *.bin | ./fwg 300 800 '(?/*' 142,141 [T]`: heads for each dump: `?` = free identifier letter; prints estimated payload (before about -1 of tail), 9999 = decodes but no cheap continuation found (often still 2-3 B worse than the rest), head, T, MU, divisor. C++ approximated dumps are good enough here; confirm with enc.js.
- hd2.cpp/var.cpp anneal alphabets for the count model under the constraint that the head decodes; the function `pass()` is the part to copy into another model's annealer.

## 08:00-09:30 (golf lane, continued)
- LR model on ANS coder: best variant 357 code + 2258.8 (md21, `~l*9-A`), heads searched at T=1e5, no file encoded; superseded by equal-weight template. Dead.
- Class rule scan, all rules <= 7 chars (genD.js, g2.cpp): none within 9 B of `3*A%9^l<7` in the part scanned (stopped by timeout, not exhaustive). `A*8&8^l<7`: +3; `A%4*2|l<7`: +3 (not re-annealed). Dropping parameter A and the class context: -23 code, net +11. Dead.
- MU 142..145 equivalent within 0.5 B (unforced start), 141 about +2: free tickets. T 1500..4e4 no effect on payload.
- **2605** (lr root-prior template, h7), **2604** (enum guard template + [2.7,2+!y], t=1, 6-char head `(O,c/*`, T=2500): golf/best.js, both engines.
- src/gf.h: fast exact evaluator (4.7 ms), h10.cpp: search+refine; objective = ideal - bits decoded by head - log(state) + forward beam excess; rejects alphabets with an event probability below 4/(T*MU) (not encodable: "notail"/"none").
  search `h10 seed secs spread minheadchars alphabet`; refine `h10 seed secs 0 4 alphabet "line" T0`; `encm.sh TAG lines n "D list" states` encodes and updates best.js.
- Beam 1500 vs 5000 states: no gain. Real file = metric + 2..3 (luck of connecting to one exact start state).
- Guard syntax: `j>y||` (5 B) or `t*=j>y||c[0]/c[1]` (5 B too); nothing shorter found. Head parameter order gives nothing: all names are free, `(X/*`, `(X,y/*`, `(X,y,A/*` already cover every order.
- Reader brute force (rd.cpp, generic backward DP on the real decision dump cal.bin): 1692 readers = M 142..151 x D 118..170, `~h/D`, `b-h/D`, `-h/D%b`, `-h%b/D`, `-|h|/D`, fresh offset `charCodeAt()+K`. 9000-decision scan has about 3 B noise; top 26 rerun on 35000 decisions (scaled to full payload): current M142 D142 2268.3; best free M148 D145 2266.8, M143 D133 2267.4; best paid `.1-h/144` 2266.5 (+2 B code), M148 D142 K2 2266.7 (+2 B). Nothing gains 1.5 B net. Beam 300 vs 4000: same. The 144.7 bound is not reached because the 3-digit chains need residues that are not free, and dead residues force 3-byte escapes. M 146..148 are extra free tickets.
- 09:58 **2603** (enum guard template, two independent heads `(U/*` and `(c/*` with order-4 context).
- 10:20 **2602** golf2 template (`slice(-j)`, `~l*6-A`, `6*A%9^l<7`): gk.h/h13.cpp/mk13.js/go13.sh/encm13.sh. Head `(P/*`, T=3e4, MU=148, D=144, prior `[2.6,2+!y]`, ideal 2267.32. Saved as best2602.js too. Several more 2602 files from other alphabets (D=142), none smaller.
- Unguarded `-j` form: ideal 2272.61, 333 + 2272.61 = 2605.61; included as ticket in h13, never won. Class rule 3*A instead of 6*A: +0.8. Class multiplier 6 best (5: +1.7, others worse).
- 10:33 final: 2602 re-verified (verifier both engines, bare vm context src/iso.js).
- 11:20 **2600** (best2600.js): stage 2 tail-aware search. src/tl.cpp / tv.cpp walk near a line and find alphabets for which the text after the payload, `*/,?,` (free identifier), decodes the last 4-5 digits correctly (est. -1.6..-2.9 B); enc14.js encodes with the free tail identifier. gk.h is now bit-exact with V8 (string-key collisions of porygon2 and ho-oh modelled, 0 of 39102 decisions differ). fwd(): forward check to 450 decisions with run-to-next-read; excess is an integer number of wasted bytes. Real size = estimate + 0.6..1. Best estimate 2598.98 encodes to 2600 at best (D=143) or "none".
