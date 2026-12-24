# golf.horse ten-hundred entry

- `entry.js` — the submission, **1,825 bytes** (352 code + 1,473 data) (the payload lives in a comment containing raw bytes, NUL/CR, 2-byte and 3-byte UTF-8 chars, so upload it as a file).
- `entry.tmpl.js` — the same decoder with `DATA` in place of the payload. Rebuild (from this directory, about 1 s): `LIST='[2,3,0,V=1,-z]' node work/opt33/mk3.js .41 oeaiucrylshtdmgnwkbpfxzvjq 96 1 2 out.js`. See the `opt33` section, which describes the current model.
- `work/opt30/opt_alpha.cpp` & `work/opt30/lottery.cpp` — C++ alphabet SA optimizer and 2-opt / correlated-perturbation / 1B–4B UTF-8 DP lottery that produced the committed **1,861 B** `entry.js` (2026-12-07; see the `opt30` section below).
- `build/build6.js` — encoder for the previous DFS `.some`/base-142 template (2026-12-06, 1,864–1,869 B); `work/opt29/lot/strike2.cpp` produced the previous 1,864 B DFS entry. `build/ev6.js`/`evb6.js` score DFS variants.
- `build/build5.js` — encoder for the older templates (no longer reads the current one) (semi-static weights, 7-bit or base-141 reader, `R=i=3`, shorter weight read emitted from the canonical one): `node build/build5.js entry.tmpl.js entry.js`. Since 2026-11-29 `build/sb.js` derives the true decisions by running the template against an oracle (`ORC` env, default for the current key scheme; the old schemes are listed in a comment there, `NOORC=1` uses `exp/bits2.js`), and `build5.js` retries other levels for the first weight when the fitted one gives no encoding. `exp/b5/` and `exp/b6/` hold the variants of the last two rounds (`v*.js`, scored with `build/evs4.js`).
- `build/build4.js` — encoder for the 1,917 B template: `node build/build4.js entry.tmpl.js entry.js`; `build/sb.js` is its library (dump, offline weight fit, quantisation), `build/evs4.js base.tmpl.js variants.js` scores replacement variants and `build/ordsearch4.js tmpl seed seconds` searches the alphabet.
- `build/build3.js` — encoder for the templates up to 1,934 B (online-learned weights): `node build/build3.js tmpl.js out.js` (traces via `build/lib2.js` + `exp/bits2.js`; `build/build.js`/`lib.js` are the old pipeline for the pre-2026-10-25 templates and cannot read the current one)
- `build/ev2.js`, `build/evs2.js`, `build/ordsearch2.js` — exact-size scoring of a template / of string-replacement variants, and alphabet local search, on the new pipeline. `b2/` holds the templates and variant files of the second round.
- `verifier.js` — copy of gh-verifier-lite: `node verifier.js ten-hundred.txt entry.js`

## Structure

(Describes the 1,859 B decoder. The current one keeps the walk and the coder, but has five contexts, formula weights and no `A`; see `opt33`.)

1. **Representation**: the word set as a **BFS (level-by-level)** traversal over a prefix trie (`for([$,A,z]of Q=[[X=h="","1",R=i=8]])`). Each node is coded in three kinds of binary decisions via a single loop `for(l=-1;F(++l)?F(~l>>3,...):1;);`:
   - `E` (`D = 0`): is this prefix a word? (`l = 0`, prints `$` via `console.log($)`).
   - `L` (`D = 1..26`): unary over the alphabet order `_oeaiusrylhtnpgwcmkbdqvjfzx` ("is child letter `l` present?").
   - `M` (`D = ~l>>3` ∈ `{-1,-2,-3,-4}`): after each positive `E` or `L`, "is there another child?" (stops the scan when `0`).
2. **Model**: logistic mixing (single-layer mixer in product form) of 8 inputs per decision.
   - Inputs: the path's last 1, 2, 3 and 6 letters (`$`), and the last 1, 2, 3 and 6 entries of the path's vowel/consonant pattern `A` (initialized to `"1"`, updated with `+(l>5)` so the 5 true vowels `oeaiu` map to `0` and consonants including `y` map to `1`), combined as `v.slice(-j)+j+D`.
   - **Soft exponential depth kernel (`z = 2**L`)**: because BFS visits depths monotonically, initializing new cells with `[z, z/3]` and updating `c[+b]+=z` while pushing `z*2` to the queue is algebraically identical to multiplying all counts by `0.5` at every level boundary — zero loop over `F`.
   - Each input has one fixed semi-static scalar weight (8 levels `m/7-.5`, 3 bits decoded on first use via exact integer `R>>=3`), keyed by `[D<0, j, v<$, !A[j]]` (**30 weight sets**, merging `E` and `L` weights; `!A[j]` tests `L < j` since `A` has length `L + 1`).
3. **Coding**: exact integer binary range coder (`R >>= 3`, base `B = 142`, offset `+15`). The payload sits in a comment inside the order array `F=D=>[6,/*DATA*/V=1,2,3]...` starting at index 8 of `F+0`, so `R = i = 8` requires no `HEAD` byte (`R0/8 = 1.0`, `q0 = 0` unconstrained optimal) and places the free identifier `V` (34 safe choices) at `TAIL[2]` (`*/V=1,2,3]`). Payload digits are packed with an exact shortest-path UTF-8 DP packer using 1-byte, 2-byte, 3-byte, and 4-byte surrogate-pair UTF-8 sequences.
4. **Alphabet order**: 5 true vowels first (`l>5` is the consonant flag), tuned by multithreaded simulated annealing (`work/opt30/opt_alpha.cpp`).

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

## 2026-12-06 round (opt27, 1,865 B unchanged)

### Status
- Verified `entry.js` is still **1,865 B** (394 code + 1,471 payload). Nothing in opt27 beat it.
- `build/build5.js` (the build named in the README) **no longer works on the current template**. Its oracle predates the `.some` walker and it fails with `K is not defined`. The 1,865 B entry came from the ad-hoc C++ encoders in `work/` (`enc142_*`), whose drivers point at paths that don't exist here.
- New reproducible pipeline (opt27):
  - `build/build6.js tmpl out`: dump, fit, quantise, head lock, exact replay encode, tail match with renamed params, pack, self-check. Deterministic result on `entry.tmpl.js`: **1,869 B**, verified.
  - `build/search6.js` / `build/search7.js tmpl out secs maxcost shard nshard`: the encoding lottery. It perturbs levels in order of increasing model cost and tries 19 thresholds for each. It reached **1,866 B** (verified) in 2×15 min.
  - `build/ev6.js tmpl [repl..]`: quick estimate of code + quantised data + side info (≈ final size + 2.7).
  - `build/evb6.js tmpl variants.txt shard n`: batch version of ev6. `build/lvsweep.js`: sweeps the level grid.
  - Fast exact replay: cells and bases are precomputed from one template run, then the arithmetic is replayed in 7 ms instead of 200 ms. Exactness was checked against the instrumented template run.
- C++ tools in `work/opt27/`: `common.h` (sim, Newton fit, CD quantiser), `m3.cpp` (N-stream exact-key model), `ords.cpp` (alphabet local search), `feat.cpp`, `upd.cpp`, `gate.cpp`, `base.cpp`.

### Measured in opt27 (all neutral or worse; TOT = code + quantised data + side, baseline 1,867.62)
- Alphabet search in C++, 25 min for each model: base reached `...vjxzq`, which is −0.01 real. The P-stream model gained only −0.2.
- 3rd stream `P=A+a` (`F(...,A+a)`, root `,X`), weights shared with A: best level grid `.7-m/6` gives info −7.6 for +10 code, +2.4 net (about +1.7 counting the extra tail ident). Not worth it.
- Level grids: 8 levels with `.6-m/7` is optimal. 4 levels +5, 16 levels +4.7. An ILS quantiser (100 s) found no improvement over CD+pairs.
- Count updates (`*=k`, `x+=x+k`, sqrt, decay, `x+=y+k`, 1/n): all much worse. Priors and increments `[2..4, .5..1.5]+{4..9}`: all worse.
- Count→stretch shared lookup table g(n0,n1), fitted jointly: worse than ln((3+6n0)/(1+6n1)).
- Unseen/confidence features: per-type or per-(type,k/j) unseen indicators, x·(n≤1), x/(n+1), all at most −0.5. The cheap seen-cell flag `c=='3,1'` (array == string) in the weight key costs 0 update code. As a 5th key element: data −12.5, side +19, code +9. Restricted (`v<$||c=='3,1'`, `j>2&&…`, `D>0&&…`): +14..+16. Replacing `!v[j]`: +38.
- Previous-bit `b` (first scan step after a child): weight key `,b`: data −7.5, side +14, +2 code (+8.7 net). In the count key or replacing `!v[j]`: much worse.
- Weight type `D>>2/3/4`, `D/0+(D>9)`, `D>0`, `D<0`, `D>6`, `D>9`, extra `D>6/D>9/D%2/!v[6]/!v[9]`: all worse.
- Count key orderings (`v.slice(-j)+j+D` is −0.19, the rest worse), orders `[3,1,2,{0,4,6,7}]`, `[…,0]` (full path): worse.
- u-stream variants `A+-(l<7)` +3.3, `A+(l<7)` +73, prepend `+(l<7)+A` +25, interleaved `A+a+ +(l<7)` +50, inverted M polarity `&&C(` +15.
- Gating on the partial log-odds (C++, iterative): q8 −4, side +16.
- Per-key weight `[…,v[j]]` or `[…,v[1]]`: cont −34/−61 but 323/529 weights.

## 2026-12-06 round (opt28, 1,865 B unchanged)

Structural changes, all lose (`work/opt28/`).
Units: base-142 digits ≈ payload bytes. Baseline sim: cont 1450.75, q8 1455.06, +side 1473.94. Build any sim with `clang++ -O3 -std=c++17 x.cpp`. `gsim.h` is a pluggable copy of the model, `fit2.h` is a Newton fit with line search (the opt27 `fit` diverges on collinear inputs).
- Cost breakdown (`brk.js`, bytes of 8 bits): E 205, M 211, L 884 (L=1 554, L=0 331). By quintile: 296/262/253/248/241. No single decision class or depth stands out.
- **Ceiling** (`ceil.cpp`): orders 0–6 × {$, A, A+a}, depth and bias inputs, 147 static weights: cont 1417.8, i.e. −33 before side cost (+62) and code. No count-context extension can pay for itself.
- **Pretraining value** (`pre.cpp`): warming up on N random dictionary words gives −7 (N=100), −23 (300), −42 (1000) in q8. This is the only big lever, but no stable, cheap source exists in V8 7.0 *and* Node 25. Math, String.prototype and error messages all differ between versions, and Object.prototype names hold only about 10 words.
- Child-order changes, all with D = letter key: static per-last-letter bigram order is −62, but that is an oracle (it cheats with full-list statistics). The adaptive versions lose: transition-count order +23, order by order-1/order-2 cell +55/+82, move the top-1/2/3 predicted letters to the front +12/+24/+23, greedy order by the model's own p +50 (`adord*.cpp`, `pord.cpp`). Per-CV-class frequency orders +17, global frequency order +27 (`ord2.cpp`). The fixed tuned order wins because the cells learn P(x | x is reached in the scan).
- Decision structure: class-first scan (a "next child is a vowel?" decision, then a scan within the class) +18 (`vcls.cpp`). "Has children?" before E, so leaves skip E: +28 (`hcf.cpp`).
- Renormalising L on "≥1 remaining child exists" (`renorm.cpp`): −0.6 as an input, and p/S directly is −5.5 cont but needs a predict-only pass. The same quantity as an M input: −0.9 (`mfeat.cpp`).
- Phantom zero updates for unscanned letters after M=0: +30…+110 (`phantom.cpp`).
- Fast/slow count pairs, 45 extra weights: cont −10, q8 worse (`twor.cpp`). Per-order/stream increments: −1 (`incj.cpp`).
- Class-of-D cells as extra inputs: −4.4 net of side, before ~15 B code (`dcls.cpp`). Parent-is-word flag in A: +13…+16 (`pw.cpp`).
- Template variants (ev6 TOT, baseline 1867.62): letter-dependent prior `[3+D/9,1]` etc. +6…+16. Asymmetric increments `6±b` +2…+26. Mixed A streams `A+(l<7?a:1)` +25, `A+(l<7?1:a)` +51, others +60…+90. Single stream (no A, 358 B code): ≈1,906. Weight keys without `!v[j]`, `!v[j±1]`, `!v[2/3]`, `+!v[3]`: +12…+30. M key `~l` +7, `~l>>2/4` +4/+3. `v.slice(-j)+j+D` with `l>6`: +0.1 on this estimator, so the README's −0.5 does not reproduce.
- Coder: 1/2-byte UTF-8 capacity is exactly base 142.05, so base-142 with `+15` is optimal. Adding 3-byte chars raises capacity to base 144.7 (−0.38 %, about 5.5 B), but bijective digits then need high digits ≤13 with 2-byte chars, which creates holes at ~2.5 %/digit. Not usable.
- Golf: no saving found in a full pass over the template. `|0`-free b, `c[b]` with numeric b, a hoisted `S=F+0`, stream index instead of `v<$`, `A+(l<7|0)` and output batching are all ≥0. `print` is not accepted by the local verifier.

Conclusion: data is within ~5 B of what this model family can do at this size, the code shows no slack, and the coder is at capacity. 1,852 B needs outside knowledge (pretraining), which can't be harvested reliably, or a different paradigm.

### Encoder notes (opt27/opt28)
- Payload ≈ info − head (1) − tail (≈1.5 + log142 of the lottery size) + holes. Holes are pairs with q=13 and p≥74, which need a 3-byte char (+1 B each, Poisson(≈5)). The lottery mostly buys fewer holes and a longer tail.
- The cheapest tickets are rarely used weight keys: `NaN,2,true,true` costs <0.1 B at any level. TH>1.5e7 breaks `|0`.

### Next steps as of opt28
1. 1,852 B does not look reachable by tuning this model. The structure needs a new piece of information that is worth more than its code. Untested: two-rate counts (fast/slow cells) under one weight; a shared confidence term on the n=0 prior per *stream* via the prior array (e.g. `[3,1]` vs `[v<$?…]`).
2. The lottery could take 1,866 → 1,865/1,864 with more CPU (the previous round needed about 2M tickets in C++).
3. Fix the README build line once an entry built by build6/search7 replaces `entry.js`.

## 2026-12-06 round (opt29, 1,865 → 1,864)

Brief: turn the exp29 probing leads (additive zero-side weight table, stream-index key, depth cell, RegPack/online models, low-rank priors) into real entries. None of them pays once code is counted; the gain of this round comes from the encoding lottery on the `v.slice(-j)+j+D`/`l>6` variant, rerun with a wider ticket pool: **1,865 → 1,864 B** (394 code + 1,470 payload). Tools in `work/opt29/` (`msim.h` generic sim, `evfix.js` exact ideal cost of any template with fixed weights, `part.cpp`/`tab.cpp` digit-table fits, `lot/strike2.cpp` lottery). Units: B142 ≈ payload bytes; TOT = code + quantised data + side (ev6), baseline 1,867.62.

- **Zero-side digit weight tables (the exp29 "additive table" lead) lose on code.** The exp29 figure of "28 chars" counted only the table digits. A string table costs one byte per weight in code (the semi-static scheme costs 3 bits), plus an index expression that must recover the type from `D`. Exact fits of the digits (`part.cpp`, `tab.cpp`, weight = digit/S − off or (A−B)/S, CD over digits 0–9):
  - Flat 48-digit table over (type, order, stream, `!v[j]`): data 1,453.43 (S=7, off=−.4), i.e. −20.2 against q8 + side (1,473.6). The cheapest index found is an input counter whose start depends on the type: `C=(D,n=D&&16)=>`, M call `C(~l>>3,8,…)`, weight `('<48 digits>'[n+++24*!v[j]]/7-.4)`. That is +33 B of code, so **net +13**.
  - `A[ty,oi,st](24) − B[st,nv](4)`: cont 1,463.67, digits 1,476.7. Worse than flat, and still needs the typed counter.
  - Type split via the M call's ignored 2nd argument (`F()` returns `true`, `console.log` returns `undefined`, so `C=(D,n=0)` with `n+=2` separates "M after a letter" from everything else): 32 digits, 1,466.2 data, +15 code, **net +7.6**.
  - Fewer weights: (j,st,nv) 16 → cont 1,482.6, (ty,j,st) 24 → 1,489.7, (j,st) 8 → 1,513.6, (ty,st,nv) 12 → 1,509.7, (st,nv) 4 → 1,525.6, one global weight (best 0.146) → 1,633 (cont, before quantisation; full 48-key is 1,447.9). The (type, order, stream, length) key is the sweet spot.
- **Stream-index weight key** (`[3,t=1,n=2,5]` with `[D/0,n++,!v[j]]`, 0 code): cont 1,448.57, q 1,453.87, but 48 keys instead of 45 (the root collision was saving 3 side reads). TOT +0.39.
- **Depth.** Depth in the E key (`'x'+depth`, capped at 6, `depth>4`) or in the first M key: +7…+25 (the extra split dilutes the cells). A third stream for a (D, depth) cell would have to share weight keys with an existing stream (`v<$` and `!v[j]` have only four combinations). Global bias through `t`'s initial value (only `t=1` is free in `[3,t=1,2,5]`): t0=2 gives +8 cont and +27 q8.
- **Other zero/low-code model changes, all worse.** Single interleaved stream `A+a+ +(l<7)` with 6–9 orders: −11…−15 code, +50…+80 TOT. u-stream replacements: `$` (skip-1 letters) +127, `$+ +(l<7)` +44, `a+A` +100, `A+ +(l<7)+a` +78. Stream of classes plus the last 1/2 letters (C++): +19/+55. Weight-key compressions `[D/0,j,v[j]<$]`, `[D/0,j,1/v[j]]`, `[D/0,j,-v[j]]`, `[D/0,j,v<$,-v[j]]`, `[D/0,j,v[j]<{}]`: +35…+103. Priors `[1,1]`, `[2,2]`, `[.5,.5]`, `[1,1]`+3/+9, `[3,j]`, `[j,1]`, `[5,j]`: +5.7…+30. New cells inheriting the previous cell's counts (the `[...c]` idea, any scaling or iteration order): +27…+170. Time-scaled inputs (1+α·n/N, (n/N)^p): +2.5…+19 cont. An "end of children" pseudo-letter at a fixed alphabet position instead of M after each child: +200…+290.
- **Other paradigms (exp29 numbers, rechecked):** direct online logistic regression with no counts (one learned logit per context; ~60 B less code than counts + semi-static weights): pure SGD 1,621, count-decayed SGD 1,539, AdaGrad 1,548, i.e. +65…+150 data. Static per-D bias / depth bias / rank-1…4 bilinear (prev letter × D) priors: cont −8…−69, but ≥ 0 after 2-bit side cost and before code. DAWG: 698 states / 1,539 edges against 2,485 trie edges, but 842 of the edges become back-references that need a state pointer; not pursued. RegPack: the 394-B code has almost no repeats, and the unpacker alone is ~70 B.

Conclusion: the leads do not reach 1,852. Data (~1,451 cont) is within a few bytes of this model family's ceiling, code has no slack, and every zero-side weight representation costs more code than the 18.9 B of side data it saves.

- **The 1,864 B entry.** Template changes against 1,865: count key `v.slice(-j)+j+D` (j now separates D from numeric u contexts) and u-flag `l>6` (the README's earlier "follow-up for 1,864"), alphabet `oeiauyrlhntspwgcmdkbfvjxzq`, threshold `2e5`, tail `*/M,$,A` (tl=6, with the four renamable identifiers `M,$,A,C`). The ticket is a 0.64-B level perturbation of the fitted quantised weights. Found by `work/opt29/lot/strike2.cpp`, which is `work/enc142_strike1864.cpp` with env knobs added: `DCX` widens the perturbation pool, `ONLY` restricts it to one alphabet, `OUTP` sets the output prefix, and `TL`/`NP`/`OFF`/`GB`. The full pool (79 alphabets, DCX=0.3, 2.06M encodings, 400 s on 2 threads) hit 1,470 once. Reproduce (15 s, byte-identical):
  ```
  cd work/opt29/lot && clang++ -O3 -std=c++17 -Iinc -Xpreprocessor -fopenmp -I/opt/homebrew/opt/libomp/include -L/opt/homebrew/opt/libomp/lib -lomp strike2.cpp -o strike2
  ONLY=oeiauyrlhntspwgcmdkbfvjxzq GB=1471 DCX=0.3 TL=600 NP=1000000 OMP_NUM_THREADS=2 ./strike2   # writes fused_best_1864.js
  ```

## 2026-12-07 round (opt30, 1,864 → 1,861)

Switch from DFS (`394 B` code, `1,867.24 B` pre-lottery) to **BFS + exponential depth kernel `z = 2**L`** (`415 B` code, **`1,862.60 B` pre-lottery**), combined with `R = i = 8`, 2-opt discrete weight fitting, and an exact 1B/2B/3B/4B-surrogate UTF-8 DP packer: **1,864 → 1,861 B** (`415 B` code + `1,446 B` payload, verified with `verifier.js` and bare V8 sandbox). Tools in `work/opt30/` (`opt_alpha.cpp`, `lottery.cpp`).

```
F=D=>[6,/*DATA*/V=1,2,3].flatMap(j=>[$,A].map(v=>(c=F[c=v.slice(-j)+j+D]=F[c]||[z,z/3],R<5e4&&(R*=B=142,h=h/B|0||(F+0).charCodeAt(i++)+15,X=X*B+--h%B),V*=(c[0]/c[1])**(F[m=[D<0,j,v<$,!A[j]]]=F[m]||(X-(X%=R>>=3))/R/7-.5),c))).map(c=>c[+b]+=z,R=(b=X<(y=R/++V|0))?y:(X-=y,R-y))|b;for([$,A,z]of Q=[[X=h="","1",R=i=8]])for(l=-1;F(++l)?F(~l>>3,l?Q.push([$+"_oeaiusrylhtnpgwcmkbdqvjfzx"[l],A+ +(l>5),z*2]):console.log($)):1;);
```

- **BFS + `z = 2**L` depth kernel** (−22 B data vs DFS for +21 B code): in level-order BFS, depth `L` increases monotonically, so `c=[z,z/3]` and `c[+b]+=z` with `z*2` pushed to the queue gives an exact exponential depth decay (`weight = 2^(L'−L)`) with zero extra loop over `F`. An unconstrained per-level oracle `z(0..12)` is within `0.98 B` of `2**L` (`1427.07` vs `1428.05`). Orders `{1,2,3,6}` beat `{1,2,3,5}` by −2.6 B in BFS.
- **Weight-key merge `D<0` (`nk = 30` instead of `45`)** (−1.0 B net): unlike DFS (where `D<0` loses +2.8 B), in BFS merging `E` and `L` weights costs +5.3 B on `q8` while saving −6.29 B on side data (`12.59 B` vs `18.88 B`).
- **Zero-code BFS refinements**:
  - `vcut = 5` (`oeaiu`, moving `y` to consonants via `l>5`): **−1.40 B** data.
  - `u0 = "1"` (consonant sentinel at root instead of `"2"`/`"3"`): **−0.20 B** data.
  - `!A[j]` instead of `!v[j]`: since `A` has length `L + 1`, `!A[j]` tests `L < j` (fixes the off-by-one boundary where `s.length == j` was lumped into short paths): **−0.26 B** data.
  - `F=D=>...` (single parameter, no parens): −2 B code. Exact integer `R>>=3` (+1 B vs `R/=8`) eliminates a BFS-specific fractional-range boundary bug (at root `""`, ~40 consecutive `b=1` bits keep `L` pinned to a fractional `L_wr` under `R/=8`).
- **`R = i = 8` (`F=D=>[6,/*DATA*/V=1,2,3]...`)**: `DATA[0]` sits at index `8` of `F+0` (`D=>[6,/*`), so `R0 = 8` gives `R0 / 8 = 1.000` exactly with zero `HEAD` constraint, zero clipping, `q0 = 0` unconstrained optimal (`0.000 B` pinning loss, saves `log_142(8) = 0.420 B`), and places the free identifier `V` (34 choices) at `TAIL[2]`.
- **2-opt discrete weight fitting**: collinearity among the 8 contexts traps 1-opt coordinate descent ~0.5–0.9 B above the true discrete minimum (`1436.68 → 1435.97 → 1435.43 B`, pre-lottery **`1,862.60 B`**). Correlated `(k1±1, k2±1)` pair perturbations also unlock dense ultra-low-cost (`dc < 0.30 B`) lottery tickets.
- **Exact 1B/2B/3B/4B-surrogate UTF-8 DP packer**: with the unchanged `h=h/B|0||(F+0).charCodeAt(i++)+15` decoder (`B = 142`), 3-byte UTF-8 chars (`U+0800..U+FFFF`, non-surrogate) encode either 3 base-142 digits at zero overhead (`d2 ∈ {0,1,2}`, shifting parse phase around `(13, >=74)` holes) or 2 digits (`+1 B` fallback instead of rejecting the prefix), and 4-byte UTF-8 chars (`U+10000..U+10FFFF`) decode in V8 as two UTF-16 surrogates emitting **6 base-142 digits for 4 UTF-8 bytes (−2 B)**. The winning **1,861 B** entry packs `pfx = 1,445` (`D = 1,451`, `tl = 6` `"*/V=1,"`, `th = 5e4`) into `1,446 B` (`1,170` 1B + `114` 2B + `16` 3B chars).
- **Measured and not worth it in opt30**:
  - 33-feature BFS Mega Ceiling reaches `1,386.6 B` cont (−45 B; top single features: `+p3_D/0 −9.3`, `+nch_ex −6.5`, `+prev_l>>2 −5.0`, `[c0, 1/c1] −14.8`), but online learners (SGD/AdaGrad/ONS, best `1,431–1,438 B` with 0 side) cost ~490–500 B code, and static side/code overhead blocks adding them to the 415 B decoder.
  - Hardcoded 30-weight ASCII/packed string tables (`charCodeAt` + indexing costs +14…+20 B net over inline `R>>=3` even at `nk = 30`).
  - Alternate 8-level grids (`m/7-.5` beats all other 1-char non-zero `m/d−o` grids by ≥1.12 B), `D>0` / `!D` merges, multi-class `A` (`l>>3`, `l/6|0`, `l+2>>3`), `M`-bucket shifts (`~l>>2/4`, `~l-k>>3`), depth-growing priors `[z, k]`, `+z*k` increments, 3-order/5-order subsets, `j=6` `D`-collapse, binary-heap/2-group/4-group tries, PPM-C, BPE, front-coding, and `B = 143/144`.
- **Build / search commands** (run from repo root):
  ```
  g++ -O3 -std=c++17 -pthread ten-hundred/work/opt30/opt_alpha.cpp -o /tmp/opt_alpha && /tmp/opt_alpha
  g++ -O3 -std=c++17 -pthread ten-hundred/work/opt30/lottery.cpp -o /tmp/lottery && /tmp/lottery
  ```

## 2026-12-24 round (opt33, 1,859 → 1,825)

- **Mirrored coder** (−1, last step): `X` stays in `[1,R]`, starts at `R`, is read with `X=X*B-h--%B`, the ratio is `c[1]/c[0]`, and the tail is `X>y?X-=y:!(R=y)`, so no `0*` is needed. A text character is then digit code+15. Context order `[2,3,0,V=1,-z]`, ideal 1,473.44 at best (`[3,2,0,V=1,-z]` 1,473.27, the older order 1,473.57). Tools: `lot7.cpp` (`T99=1 ORD=3201z ./lot7 .41 <alphabet> <secs> <seed> <margin>`) and `mk3.js`. 40 core-minutes gave about 90 encodings at 1,825 and none at 1,824. The output is unchanged with `**` perturbed by up to 1e-12 relative (8 runs).
- Also lost: exact-letter M keys −0.6 data at most, other priors +3.5 or worse, `.4-!j` (sits exactly on the 1/4 limit), `V=2` or 3 as a bias +19, a 1-digit threshold +13.

The 1,826 B step:

A smaller model: 61 B less code for 28 B more payload.

```
F=D=>/*DATA*/[3,2,V=1,0,-z].map((j,k)=>(c=F[c=$.slice(-j)+j+D]=F[c]||[z,z/3],R<98&&(…),V*=(c[0]/c[1])**(D<0?k/6:.41-!j),c)).map(c=>c[X<y|0]+=z,R-=y=R/++V|1)|X<y?R=y:0*(X-=y);
```

- **Formula weights** instead of transmitted ones: `.41-!j` for E and L, `k/6` for M. This drops `F[m]`, its key and about 11 B of side data.
- **Five contexts** instead of eight: the last 3, 2 and 1 letters, the whole prefix (`j=0`), and `j=-z`.
- **No `A`.** `z*2|l>5` keeps the 2^depth count weight and stores the vowel/consonant pattern in the low bits. For `j=-z` the slice is empty, so that key is the depth plus the whole class pattern.
- **Decision tail**: `R-=y=R/++V|1` reads the old `R`, so afterwards `R` is the 0-branch range. `0*(X-=y)` and not `!(X-=y)`: the root's E decision ends with `X==y`.
- **Payload right after `=>`**, read with `++i`, `R=i=4`: the code value must be below 1/4, which `.41` satisfies and `.40` does not. A raw newline is a syntax error before `=>`.
- `R<98` with `|1` saves 1 B for about 0.2 B of data.
- Portability: the output is unchanged when every `**` result is perturbed by up to 1e-10 relative (`noise.js`), so the old V8's `**` is safe.
- Tools in `work/opt33/`, all run from this directory: `lot.cpp` (exact lottery, `T99=1 ./lot .41 <alphabet> <secs> <seed> <margin>`), `mk.js` (build), `sa.cpp` (alphabet annealing), `s.cpp` (contexts and weight formulas). About 470,000 encodings gave 17 at 1,826 and none at 1,825. Only the order `3,2,1,0` was tried in the lottery.
- **Measured and lost** (estimates): no class bit +14 data for −4 code; M key `~l` +56, `-1` +32, `~l>>2` +7; one weight for all M inputs +15.6 for −7 code; sixth context `1+z%8/9` about +1 net; class cut `l>4` +9, `l>6` +4; prior `z*.3` +2; alphabetical order +82 and more for about −14 code. On the old model: `F(++l)||F(…)` 1,871.8, a fuzzy weight read tied, a flat context list 1,859.1.

## 2026-12-24 round (opt32, 1,860 → 1,859)

- **`*` as a leading digit** (−0.56 ideal, no code): with `R=i=7` instead of `8`, the `*` of `/*` is the first payload digit (56). That fixes the levels of the first four weights (`[false,j,false,true]`) to 0, 3, 5, 0 in reading order for orders `6,1,3,2` or `2,1,3,6`. The orders `6,1,2,3` do not allow it as cheaply. Effective ideal 1,447.18 against 1,447.74 digits. `work/opt32/head.js` enumerates every comment position, start index, order and stream order; nothing else is below 1,447.4.
- `work/opt32/lot7.cpp` is the opt30 lottery for this head, with the current 414 B code, all `|0`–`|9` and `^1`–`^9` roundings and locked first weights (run from the repo root: `NT=<threads> GB=1446 ./lot7 ten-hundred/work/opt32/al.txt`; `GB=1446` hunts 1,859). It found another verified 1,860 B entry after about 3,200 encodings.
- **The 1,859 B entry** came from the same lottery on an 8-vCPU Colab VM with `al.txt` in reverse order: a hit after 385 s and 3.08M encodings (all threads together). Log line: `code=414 + payload=1445 [pfx=1448], D=1451, tl=3, th=80000, bc+dc=1436.060, t=E`. The payload is 3 bytes shorter than its 1,448 digits: one digit is the `*` of `/*`, and one surrogate pair carries 6 digits in 4 bytes.
- Before that, hunting 1,859 locally went through 6 to 7 alphabets of `al.txt` without a hit. Alphabets with a base cost above `BCMAX` (1436.4) are skipped, so the list is shorter than its 137 lines suggest.
- **Letter class by formula** instead of `A+ +(l>5)`, with the alphabet re-annealed for each (`work/opt32/cls.cpp`; reference 1,435.74): `A+l%2` (−4 code) 1,453.46 after 1,361 evaluations, `A+l%3` 1,472.8, `l%4` to `l%9` 1,494 to 1,519, `A+(l>>3)` 1,467.7, `A+(l>>2)` 1,488.4, `A+(l&4)` 1,465.1 (short anneals). None pays.
- **Scored with `var.js`** (TOT, reference 1,862.16): `z=A**.3` instead of the queue's `z` 1,862.12, a tie in code; `z++` clock 1,877.1; `z=Q.push(…)` 1,875.5; read index as clock 1,870.6; inverted M 1,871.8; no `+j` in the cell key 1,897.1; `A[j]` for `!A[j]` 1,867.3; no `!A[j]` 1,877.7; no `D<0` 1,880.3; M key `~l/8` 1,875.5, `~l` 1,874.5, `-1` 1,883.7; prior `[3,1]` 1,882.5; `z/2` 1,868.3; order 4 for 6 1,869.1. Run it under a timeout: the M key `-l>>3` never finishes.

## 2026-12-10 round (opt31, 1,861 → 1,860)

The only gain is a 1-byte golf of the decision tail, found by a golf subagent. It drops the variable `b`:
```
old: .map(c=>c[+b]+=z,R=(b=X<(y=R/++V|0))?y:(X-=y,R-y))|b
new: .map(c=>c[X<y|0]+=z,y=R/++V|0)|X<y?R=y:!(X-=y,R-=y)
```
Only `y` is computed before the update map. Each callback tests `X<y` itself, which is valid because X is unchanged until the map ends. `[cells]|X<y` is `0|bit`. F now returns `y` (truthy) for 1 and `false` for 0, and the walker only tests truthiness. The arithmetic is bit-identical, so the 1,861 B payload is reused unchanged.

Tools are in `work/opt31/`:
- `sim.js`/`var.js` are a BFS template scorer (hooks `LOG(base,key)`/`BIT(D,$,l)`; `var.js base.js <code> '["from","to"]'` prints TOT, baseline 1863.16).
- `golf/check.js` splices the current payload into a template and runs the verifier. It checks bit-identical golf.
- `fenc.js` is a float-exact encoder: trace, backward interval propagation through the exact IEEE ops, forward digit choice, a JS port of the UTF-8 DP packer, and a 4 ms replay.
- `flottery.js` is the lottery on top of `fenc.js`.
- `fable/` holds the paradigm experiments.

Measured and not worth it:
- **Float coder without `|0`** (−2 code; verified locally with `fenc.js`). It is **not portable**. V8 7.0's `**` (x87-based MathPowStub) can differ by an ulp from modern Node's fdlibm pow. A float y then shifts X, the error grows ×142 per digit, and decoding breaks. The `|0` quantisation is what makes the entry robust.
- **`R>>=3` → `R/=8`, keeping `|0`** (−1 code; portable, since basic IEEE ops are identical across engines). Fractional R puts the digit lattice out of phase with the code intervals. Wherever the code value sits at a range edge, the fractional part of X (fixed by the trace, not by the digits) must fall in a narrow window. There is one structural event at the start (the root's run of b=1), which disappears for thresholds ≥ 2e5, plus about one random event mid-stream. Re-fitted levels give info 1448.25 digits. A 12-seed lottery of 3.3M tickets (about 35 % encodable) found nothing below payload 1,448 / total 1,862. The trace ends on upper-half decisions (M=0), so the last read windows are `[lo,141]`, and the low tail digits `*`, `/`, `=` (56, 61, 75) rarely fit. Only `*/E` was ever matched. `lot/best_r8_1862.js` is a verified example.
- **Time-based decay** instead of `z`: +2.8. Per-order and per-stream decay rates: flat. Separate weights for n0 and 1/n1: +4.6. Prior sweep: `[z,z/3]` stays best. `A=""` start: −2 code, +2 data.
- **Paradigms** (Fable agent, `fable/`):
  - Anchored-suffix orders `j=-4`: +1.5.
  - Sibling count in the M key: +9 or worse.
  - "Single word below" tail flag: +15.
  - `+A` (10^depth) as the kernel: +23.
  - Reversed words: +37.
  - One trie per word length: +82.
  - Tail dictionary / DAWG: cannot win.
  - Edit-distance graph: 41 % of the words have no edit-1 neighbour, average degree 1.9.
  - Repeated subtrees are mostly single-word tails (`{er}` ×36, `{ly}` ×18) that the context model already predicts.
- **Code golf** (four agents, `golf/`):
  - Walker: all variants tie at 415.
  - Coder: rANS +12, dropping `--` is unencodable, BigInt reader +43, char-as-one-digit −17 code but +140 data, 0xFF base 143 +7 net.
  - From-scratch rewrite: a self-recursive F driving the node walk ties at 415.
  - Helper for `F[k]=F[k]||v`: +11, because the weight default must be lazy.
- **Key facts:** cell keys (43,799, never contain a comma) and weight keys (30, always contain one) never collide. The order-6 `$` cells are fresh on 97 % of lookups, so that input is in effect a per-weight-key bias.
- **joseprio's 2,083 B entry:** front coding + order-1 context + rANS, base 128. Nothing transferable.
