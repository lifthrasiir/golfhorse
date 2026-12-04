# golf.horse ten-hundred entry

- `entry.js` — the submission, **1,865 bytes** (394 code + 1,471 data) (the payload lives in a comment containing raw bytes, NUL/CR and 2-byte UTF-8 chars included, so upload it as a file).
- `entry.tmpl.js` — the same decoder with `DATA` in place of the payload.
- `build/build5.js` — encoder for the current template (semi-static weights, 7-bit or base-141 reader, `R=i=3`, shorter weight read emitted from the canonical one): `node build/build5.js entry.tmpl.js entry.js`. Since 2026-11-29 `build/sb.js` derives the true decisions by running the template against an oracle (`ORC` env, default for the current key scheme; the old schemes are listed in a comment there, `NOORC=1` uses `exp/bits2.js`), and `build5.js` retries other levels for the first weight when the fitted one gives no encoding. `exp/b5/` and `exp/b6/` hold the variants of the last two rounds (`v*.js`, scored with `build/evs4.js`).
- `build/build4.js` — encoder for the 1,917 B template: `node build/build4.js entry.tmpl.js entry.js`; `build/sb.js` is its library (dump, offline weight fit, quantisation), `build/evs4.js base.tmpl.js variants.js` scores replacement variants and `build/ordsearch4.js tmpl seed seconds` searches the alphabet.
- `build/build3.js` — encoder for the templates up to 1,934 B (online-learned weights): `node build/build3.js tmpl.js out.js` (traces via `build/lib2.js` + `exp/bits2.js`; `build/build.js`/`lib.js` are the old pipeline for the pre-2026-10-25 templates and cannot read the current one)
- `build/ev2.js`, `build/evs2.js`, `build/ordsearch2.js` — exact-size scoring of a template / of string-replacement variants, and alphabet local search, on the new pipeline. `b2/` holds the templates and variant files of the second round.
- `verifier.js` — copy of gh-verifier-lite: `node verifier.js ten-hundred.txt entry.js`

## Structure

1. **Representation**: the word set as a DFS over a prefix trie. Each node is coded in three kinds of binary decisions:
   - `E`: is this prefix a word? (a leaf is always a word, so when E=0 "has a child" is implied)
   - `M`: is there another child? (context = group of the previous child's index)
   - `L`: unary over the alphabet order from the previous child + 1 onward: "is it this letter?" (sibling-order exclusion comes for free)
   - E is asked at every node; M is skipped only for the first child of a non-word (`l<0>e`, see below); M's key is `l>>4` (first child / child 0–15 / later); the last letter of L is asked too (the model learns it for free and it saves `++l<25&&`).
2. **Model**: logistic mixing (a single-layer mixer) of 8 inputs per decision.
   - Inputs: the path's last 1, 2, 3 and 5 letters, and the last 1, 2, 3 and 5 entries of the path's vowel/consonant pattern `u`, each combined with the decision key.
   - Each input is ln((6·n1+1)/(6·n0+3)) of stationary counts (a `[3,1]` array per context in properties of `F`, bumped by 6).
   - Each input has its own fixed scalar weight (8 levels, m/7−.4, sent in the payload; see "Semi-static weights" below), keyed by (decision type, order, letter/vowel via `v<s`, whether the path is longer than the order, `!s[j]`).
   - Product form (ported from `../pokemon`): p = 1/(1+Π r_j^w_j), r = n0/n1 of the cell, so no `Math.exp` and, with fixed weights, no `Math.log` either.
3. **Coding**: a binary range coder with 7 bits/char. The payload is a comment at the very start of `F`'s parameter list and is read back through `F+0` (so no separate `g=_=>0` holder; `F` also stores counts and weights). The code text after the payload doubles as the last digits of the code value.
4. **Alphabet order**: vowels first (`l<6` is the vowel flag), and the order itself was tuned by local search.

## Golf notes (2026-10-25 round, 1,986 → 1,942)

- Product-form mixer instead of `Math.exp`: −7. Reordering each input record to `[c,m,q,t*=…,renorm]` so the update destructures `[c,m,q]`: −4.
- Always ask the last L: −4.7 (data +0.3). M key `l>>4` instead of `l>>3`: −1.2. Weight key `v<s` instead of the map index `k`: −1.1.
- `y=R/++t|0` with gradient `(b-1/t)` (no `p`): −4. `p=1/++t` before that: −2.
- Payload inside `F`'s own source, `F` used as the store: −7. `t=1` folded into the order list `[t=1,2,3,4]`: −2.
- `u` default dropped; the top call is `F(X='',[R=1,i=3])` (u starts as `[1,3]`): −1.
- Chained maps `[…].map(record).map(update, R=decode)&&b` (the decoding step runs as `map`'s thisArg, before the updates): −5. Count update folded into `Math.log`'s ignored 2nd argument: −2. `g[c+=b]=3-~g[c]`: −1.
- ``e=D`E`&&console.log(s)`` is `undefined` for a word (console.log returns undefined) and `0` otherwise, so `l<0>e` is true only for the first child of a non-word (`true>undefined` is false). The trace in `lib2.js` makes its fake console.log return undefined too.
- Not worth it: order 0 or 5, a depth input (as in pokemon), a duplicated input (pokemon's `~L` trick), depth-based weight sets, M always asked (+5), keys without `K[0]` separation between L and M (+10…+60), `u` derived from `s` by regex, vowel threshold 4/5/7, count decay, log-free gradients, `with(Math)` (only one `Math.` left), RegPack (no gain on the 421-B code), `++l+'L'` as the L key (+16), `R=i=3` (X would only cover the lower third of the initial range). ``D`E` `` instead of `D('E')`: −2. `e=…` moved from a default parameter into the empty `for(;` init: −1. `e` becomes a global and recursion clobbers it, but it is only read at `l<0`, before the first child. The same move costs pokemon +17, because its M key reads `e` after children return.
- `Buffer(F+0)[i++]` would save 5 more bytes but is Node-only, so it is not used.
- Alphabet local search (3×400 s + 600 s, plus all adjacent swaps) found nothing better than the old order.

The `exp/model.js` reference implementation (old pipeline) generates the true bit sequence, and the decoder template is run in trace mode to obtain the probabilities. This guarantees that the encoder and decoder match exactly.

## Golf notes (2026-11-26 round, 1,942 → 1,934)

- Count cells as arrays, `c=F[c=key]=F[c]||[3,2]`, `q=c[0]/c[1]`, `c[+b]+=9`: same code size as the `-~F[c+!1]` form (−10 with `||=`, but the scoring server is too old for it), and it makes an asymmetric prior free: `[3,2]`/9 instead of `[1,1]`/4 is −0.9, and −3 more after re-running the alphabet search.
- Orders `1,2,3,5` instead of `1,2,3,4`: −1.2. `!s[j]` instead of `!s[j+1]`: −2 code, +0.7 data. Alphabet re-searched twice (12×420 s, 4×400 s).
- The model is saturated; all of these were measured and lose: suffix trie (2,264 nodes instead of 2,486, but 1,562 after its own alphabet search), count-splitting instead of M (+10), bitmap without M (+55), BFS / children-first order (+0…+4), context-dependent alphabet rotation (+8), extra contexts (depth, sibling, subtree size, skip, word-boundary restart: −3 at best, never paying for their code), 3–5 letter classes (+10…), weight sets by count / determinism / depth (worse), additive second weight set (−3.6), APM (−2), hierarchical prior inheritance (+20), other stretch functions and count updates (worse), per-context weights (385 B code, 1,580 data), fixed weights (346 B code, 1,613 data).
- Weights fixed at their final learned values give 1,585, against 1,522 learned from .2: the mixer's value is its drift, not its end point. A shared adaptive bias input is −6 in simulation but costs about 23 B.

## Semi-static weights (2026-11-26, 1,934 → 1,917)

- The mixer no longer learns. Each weight set (still keyed `[K[0],j,v<s,!s[j]]`, 48 sets in use) has one fixed weight, read from the payload the first time it is needed: `F[m=key]=F[m]||(R>>=3,m=X/R|0,X%=R,m/7-.4)` takes a uniform 3-bit symbol straight out of the range decoder. The renormalisation moved in front of it so `R>>3` cannot reach 0. The level formula must never give 0, or the weight would be re-read on every use (`sb.js` rejects such formulas).
- Why it wins: weights fitted offline (gradient descent on the dumped stretches, then coordinate descent over the quantised levels) code the decisions in 1,494.6 B, against about 1,517 for online learning. The 48 weights cost 20.6 B, and dropping the update pass (`Math.log`, the `[c,m,q]` records) saves 14 B of code.
- With static weights a stronger count prior pays: `[3,1]`, +6. The alphabet was searched again for this model (12×500 s).
- Measured and not worth it here: 2- or 4-bit weights, more orders (each adds 12 sets), finer weight keys (K-specific M sets, depth, last vowel flag: the data gain never covers 3 bits per set), type- or order-dependent count priors.
- The scoring backend is [gh-verifier](https://github.com/ixchow/gh-verifier): a bare V8 shell (built from branch-heads/7.0 in 2018; whether it was rebuilt since is unknown), the entry runs as a top-level script with only `console.log`; no `Buffer`, `require` or `process`. V8 7.0 has `flatMap`, `**` and BigInt but not `||=`/`??`/`?.`.
- Pretraining the counts on words harvested from builtin identifiers (484 names → 351 word pieces, 78 of them list words; measured on the local Node set as an approximation of V8 7.0) would take the decisions from 1,489 to about 1,441, but the harvest, the camelCase split and a training mode for the walker need roughly 250 B of code. Not viable, whatever the exact version.
- Cold start costs about 55 B in total (first 20 % of the decisions against the later average), which bounds what any small prior sent as side information could save.
- A string-concatenated weight key (`K[0]+j+…`) breaks: `undefined+j` is NaN for the M decisions, so their sets collapse.

## Golf notes (2026-11-27 round, 1,917 → 1,897)

- Weight read emitted as `F[m]||(X-(X%=R>>=3))/R/7-.5` (from `../pokemon`): −6. `R=i=3` now works, because the first decoded symbol is a weight; with `m/7-.5` its level index lands in the lower third: −2.
- Base-141 reader (as in `../pokemon`): +28 code, −30 data, net −2 once the level formula keeps the leading digit ≥ 13 (`pack141` cannot start with a lone low digit).
- L key `++l+.5` and weight-type key `K%1` (NaN for E, 0 for M, .5 for L) instead of `'L'+ ++l` and `K[0]`: −3.
- M key `l/8|0` instead of `l>>4`: −5. It merges the "word node has a child" question with "after an early letter"; `l>15` −4, `l/4|0` −4. Pairwise moves in the level fit: −1.
- Measured and not worth it: online drift on top of the static weights (−0.5 data), indirect (count-state) inputs (+25 and worse), weight sets keyed by cell confidence (−11 data, +20 side), by the asked letter's class or by depth (the gain is ≤ 3 B against 7 B of side data), first-child flag in the L key (+20 data), type-dependent priors via `K%1`, inverted L polarity (+17…+60), a global bias via `t`'s initial value, a full-path context, the count key without `j`, longer orders for `u`, `u+l%2` as the class (+20 even after an order search), nonnegative or nonlinear weight levels, E sharing counts or weights with M. Alphabet searches (6×600 s, 4×900 s) found nothing that survives an exact build.

## Golf notes (2026-11-29 round, 1,897 → 1,875)

The current walker, `l` starting at −1:

```
for(;D(++l)?D(~l>>3,l?F(s+'_oeiauy…'[l],u+ +(l<7)):console.log(s)):1;);
```

- **Word end as letter 0** (−2): the E decision is the first L candidate (key `0`), and the pad `_` sits at index 0 of the alphabet string. A "yes" at index 0 prints `s` instead of recursing. The decision sequence is the same as before: the first M of a node is still skipped, and M after the word-end is the old "word node has a child" question. `K/0` gives the weight type for free: NaN for E (0/0), −Inf for M (negative keys), +Inf for L.
- **One loop** (−9): `D(++l)?D(~l>>3,CHILD):1`. When the letter is found, the child call (or the print) is passed as an ignored second argument of the M decision, so it runs before the M decision, as it should. `~l>>3` is evaluated before the child, but `l` is local, so that is harmless. (An intermediate `do{…}while(D(~l>>3))` was −1.)
- Before those, from a golf subagent: 1-based `l` with `K/0` types (`l=0`, ``D`` `` for E, `~l>>3` for M, `!l>b` skip test, `l<7` class), the weight key `!v[j]` instead of `!s[j]` (45 sets, −2 data), and `|b` instead of `&&b` (the array of counts becomes NaN), net −4. `e=` dropped by reading the global `b` (`-l>b`, then `!l>b`): −2.
- Count key `K+v.slice(-j)+j` instead of `j+v.slice(-j)+K`: −2 data. With integer L keys, the u-type keys of short paths collided (`3`+`31`+`12` = `3`+`311`+`2`).
- Alphabet re-searched for the new structure (4×900 s, then 6×900 s): `oeiauyrlhntspgwcmdkfbvzxjq`, −3 real.
- Measured and not worth it: M asked at every entry (+15 or worse), E after the children (+32), an order-0 input via `j=-9` (`slice(9)` is empty; −6 data, +5 code and side), orders 1,2,3,6, a third mixed context `u+s.slice(-1)` (−14 data, +26 code and side), a second class string (`l%2`, `l>12`, …), confidence- or time-scaled inputs, asymmetric stretch (`c[0]/c[1]**1.1`), type-dependent priors and increments, `!s[j]` variants, the parent's E in the E key, `m/7-.4` and `+=5` (same real size).

## Golf notes (2026-12-03 round, 1,875 → 1,865)

The current walker uses `.some` (same 394 B code as the `for` loop, while exposing free parameter names right after `*/` for tail matching):

```
F=(/*DATA*/$,A,C=D=>[3,t=1,2,5].flatMap(j=>[$,A].map(v=>(c=F[c=D+v.slice(-j)+j]=F[c]||[3,1],R<4e5&&(R*=B=142,h=h/B|0||(F+0).charCodeAt(i++)+15,X=X*B+--h%B),t*=(c[0]/c[1])**(F[m=[D/0,j,v<$,!v[j]]]=F[m]||.6-(X-(X%=R/=8))/R/7),c))).map(c=>c[+b]+=6,R=(b=X<(y=R/++t|0))?y:(X-=y,R-y))|b)=>[...'_oeiauyrlhntspgwcmdkfbvzxqj'].some((a,l)=>C(l)&&!C(~l>>3,l?F($+a,A+ +(l<7)):console.log($)));F(X=h='',[R=i=2])
```
(In the final 1,865 B entry, `A+ +(l<7)` is used; see the `v.slice(-j)+j+D` + `l>6` note below for the −0.50 B entropy follow-up.)

- **Radix in variable (`R*=B=142`, ported from `../wordle`)** (−4 code): `R*=B=142,h=h/B|0||...,X=X*B+--h%B` drops 4 B of code with no data change.
- **Holed base-142 (`+15`)** (−2.1 data, 0 code): 128 one-byte ASCII chars + 1,920 two-byte UTF-8 chars (`U+0080..U+07FF`) leave 68 missing pairs at top digit 13 (`low = 74..141`), giving a ~1/99 survival rate over ~132 two-byte chars. Fast C++/OpenMP search (`work/enc142*.cpp`) finds hole-free encodings easily.
- **Shifted weight levels (`.6-m/7`, range `[−0.40, +0.60]`)** (−0.9 data, 0 code): replaces `m/7-.5` (`[−0.50, +0.50]`).
- **Leading comment char `*` reuse (`R=i=2`, `HEAD="*"`, digit 56)** (−1.0 data, 0 code): with order permutation `[3,t=1,2,5]`, the first 3 weights are locked to `q[0..2] = (1,4,6)` (`+0.457, +0.029, −0.257`), matching their optimal values within +0.08 B.
- **Exact float weight split (`R/=8` instead of `R>>=3`)** (−1 code + ~0.2 data): dividing by 8 is exact in IEEE-754 binary64, avoids integer truncation waste on the 45 weight reads, and `R` returns to an exact integer on every `b=1` (`R=y`). The encoder (`work/enc142_div8.cpp`, `work/enc142_go1865.cpp`) tracks exact `double R` and fractional `L` until `frac_L` clears via even-radix `×142` renorms.
- **`.some` loop + 5-byte tail matching (`*/$,A`)** (−1 data): ties the `for` loop at 394 B code while placing free variable names `$`, `A`, `C`, `D` immediately after `*/`. With `D=1477`, `tl=5` (`*/$,A`), `th=4e5`, and alphabet `oeiauyrlhntspgwcmdkfbvzxqj`, this reaches **1,865 B** (394 code + 1,471 data, verified with `verifier.js` and strict UTF-8).
- **Follow-up finding for 1,864 B (`v.slice(-j)+j+D` + `l>6`)**: moving `j` between `v.slice(-j)` and `D` eliminates cross-`D` hash collisions on numeric `u` contexts (`j=3, 5` act as free separators), and flipping `l<7` to `l>6` further trims collisions for **−0.50 B** real quantized entropy (`1454.810 B → 1454.315 B` at 0 extra code, `code + eff = 1866.20 B`). ~1.9M OpenMP encodings (`work/enc142_go1864.cpp`, `enc142_laser1864.cpp`, `enc142_ultra1864.cpp`, `enc142_strike1864.cpp`) have not yet hit `payload = 1470` (1,864 B), which remains reachable with longer search.
- **Measured and not worth it**: online weight learning without side data (~1,493 B data vs 1,454.8 + 18.9 side; cold start costs ~40 B on 21k decisions), `R=i=1` (`HEAD="/*"` with `u+(l<7|2)` fixes the start-of-word collision but locks 6 weights for +2.5 B vs −1 B head), `u+(l>>3)`/`u+(l>>4)`/`u+l%2`/`u+l%3` (+35…+48 B), `[a,.b], ++` and alternative priors/increments/orders (`[3,1,2,4|6|7]`, `[4,1,2,5]`), `5/6/7/9`-level quantization via `R/=n`, offset `+9` (base-136 loses +12.9 B), base-143/144, `//DATA\n`, and `u[-3]+s[-1]` injection (`−6.1 B` quantized data vs `+11 B` code).

## Golf notes (2026-12-04 cross-entry audit, 1,865 B unchanged)

- **Fixed overlapping digit-table weights (from `../pokemon`)**: tested replacing the 45 semi-static 3-bit weight sets (~52 B code + 18.9 B side data) with fixed 16-set `[D<0,j,v<$]` or 8-set `[j,v<$]` digit tables (`work/cross/th_fw2.js`). Dropping `!v[j]` and `E/M/L` separation loses ~59 B of data entropy against ~49 B saved in code and side data, so semi-static weights remain better here.
