# golf.horse pokemon entry

- `entry.js` — the submission, **2,600 bytes** (340 code + 2,260 payload). The payload is a comment holding raw control chars (NUL/CR included) and 2-byte and 3-byte UTF-8 chars, so upload the file as-is and never paste it as text.
- `entry.tmpl.js` — the same decoder with `DATA` in place of the payload.
- Build (2026-12-25, `opt30`), about 1 minute, deterministic (needs g++):

  ```
  cd exp/opt30 && g++ -O3 -march=native -std=c++17 -o ansg ansg.cpp
  TM=5 node mk.js entry.line ../../entry.js ../../entry.tmpl.js
  ```

  `mk.js` runs `verifier.js` itself; `node exp/opt30/bare.js entry.js` (ideally with a V8 7.0 node, such as the npm package `node@11.14.0`) also checks it in a context that has only `console.log`.
- Older entries: 2,636 B `opt29`: `node exp/opt29/mkp2.js "$(cat exp/opt29/entry.hit)" out.js`; 2,638 B `opt28`: `node exp/opt28/mk.js "$(cat exp/opt28/entry.hit)" out.js out.tmpl.js`. `exp/opt30/entry2602.js` is the previous 2,602 B file of this round.
- The 2,649 B `opt27` entry was built with `exp/opt27/mk.js` (`exp/opt27/cand_2649.tmpl.js`).
- The 2,650 B `opt26` entry and the 2,659 B one before it were built with `exp/opt26/build_u2.js` / `exp/cross/`; the 2,661 B fixed-weight entry with `node exp/fw/build_fw.js entry.tmpl.js entry.js`. `exp/fw/` holds the fixed-weight builder (`build_fw.js`), Hessian-weighted permutation search (`search_perm.js`), C++17 SA alphabet/digit optimizer source (`opt_ord2.cpp`), and the tied 2,661 B 6-digit bit-shift variant (`alt_rshift_2661.tmpl.js` / `alt_rshift_2661.js`).
- The previous 2026-11-29 evening semi-static entry (2,680 B) was built with `node exp/or/xp.js` (oracle decisions; `build6.js` cannot read the current walker). `exp/lp/` holds that round (`ord7.js`: alphabet search with oracle bits, symbol 0 fixed).
- `build/build6.js` — encoder (up to the 2,695 B template): `node build/build6.js entry.tmpl.js entry.js` (~25 s, nearly all of it the weight fit). It uses `build/fit.js` (weight levels) and `build/build5.js` (trace and range encoder for both digit readers; on its own it builds the online-learning templates).
- `build/ordsearch6.js` — alphabet search for the semi-static templates. `build/build3.js`, `lib2.js`, `evs2.js`, `ordsearch2.js` are the 2026-10-25 pipeline (7-bit reader, online weights); `b2/` holds its templates.
- `verifier.js` — copy of gh-verifier-lite: `node verifier.js pokemon.txt entry.js`.

## Representation

The word set as a DFS over a prefix trie (same skeleton as `../ten-hundred` and `../wordlist.asc`), over a 34-symbol alphabet. The alphabet is the 26 letters plus `. é'-2♀♂`. Each node is coded in three kinds of binary decisions:

- `E`: is this prefix a word? This is asked at every node, the root included.
- `M`: is there another child? The key is `[b,l>>4]` (the previous decision's bit × group of the previous child's index; see below). It is always asked, even when a child is implied. The model learns those cases almost for free, and skipping the condition saves code.
- `L`: unary over the alphabet, starting after the previous child: "is it this symbol?" The last symbol is asked too, for the same reason.

The L key is the bare index `++l`, a number, so its weight-set selector `K[0]` is undefined.

The M key reads the global `b`, the last decoded bit, instead of a stored word flag. Before the first M of a node, `b` is the node's E. Before every later M it is `false`, because the child that just returned ended with its own final M, which is always 0. So `[b,l>>4]` splits first M at word nodes (`true,-1`), first M at non-word nodes (`false,-1`, always 1) and later Ms (`false,l>>4`). The old `[e,l>>4]` needed `e=D`E`&&console.log(s)` as a default parameter; now E runs in the `for` init without a name (−3 code). Word nodes' first M now has its own weight sets (`K[0]` is `true`) rather than sharing L's: +13 sets (+3.6 B) for −2.6 B of data, net −1 (2,696 → 2,695).

The alphabet order `iaoeurylhtngdbkcpsfmwzvxqjé .-'2♀♂` was found by local search against the real decoder (`build/ordsearch6.js`).

## Model

Every decision mixes 6 count-based inputs in product form, p = 1/(1+Π r_j^w_j) with r = n0/n1 of a count cell. A cell is a `[2,1]` array in a property of `F`, bumped by 1 for a 0 and by 2 for a 1 (`c[+b]-=~b`). The contexts, each combined with the decision key, are:

- order 0–3 path suffixes, written `j+s.slice(L-j)`;
- the depth, as index `-L`, where `s.slice(2L)` is always empty;
- the depth **again** as `~L`. Its key `-(L+1)` is the `-L` key of the next depth, so it reads (and bumps) the cells of depth L+1: a smoothed depth estimate with a second weight. The weight sets are shared the same way (`~L` at depth d uses the `-L` set of depth d+1).

**Semi-static weights** (2026-11-26, ported from `../ten-hundred`). The mixer does not learn. Each weight set, keyed `[K[0],L>1,j]` (decision kind × "past the first letter" × input; the depth inputs get one set per depth because `j` is in the key; 65 sets in use), has one fixed weight of 4 levels, `.6-m/3`, read from the payload the first time it is needed. A weight read takes a uniform 2-bit symbol straight out of the range decoder, `F[m=key]=F[m]||.6-(X-(X%=R>>=2))/R/3`. The level must never be 0, or it would be read again.

- Why it wins: the update pass (`Math.log`, the `[c,m,q]` records) is 18 B of code, and weights fitted offline code the decisions about as well as online learning did. The 65 weights cost 16 B.
- The duplicated depth input matters more than before: two 4-level weights on the same statistics add up to 7 levels with a wider range, and most depth weights sit at the top level. Dropping `~L` costs 28 B.
- `build/fit.js` fits the levels. The counts do not depend on the weights, so the per-decision stretches are dumped once and the cost of a level assignment is exact. It runs coordinate descent, then "kicks" (force one set to another level, hold it for a sweep, descend again) until none helps. Three seeds reach the same optimum; the earlier fitter (Adam, then rounding from several snapshots, in `exp/ss/sb.js`) ended 2 B above it and was noisy enough to misjudge variants by several bytes.
- Measured and not worth it with static weights: 1-, 3- or 4-bit weights, other level formulas, free level values (−0.3 B), other depth splits in the key (`L>2`, `L>1,L>5`, none), a count-confidence flag in the key (−22 B of data, but twice the sets), confidence as a shared exponent factor, additive low-rank weight tables, transmitted initial weights followed by online learning (+8 before code), order 4 or 5, duplicated order inputs (`.5`, `2.5`), a vowel-class pattern input (−16 B of data and sets for 19 B of code), kind-specific priors.

Things that were tried and did not pay for their bytes on this small list (721 words), under online learning:

- order 4–6; previous-word (column) contexts; previous-sibling contexts; first letter; a vowel/consonant pattern; skip contexts; child count;
- a second weight set, additive weight sets keyed by count confidence, an APM/SSE stage, log-free gradients;
- per-input or per-kind count priors (−20 B of data in simulation, but no cheap expression);
- other representations (`exp/rep/`): reversed trie (+52 after its own alphabet search), E folded into the alphabet as a marker (+29), child bitmap (+254), child count first (+30), E asked after the children with leaf ⇒ word (+3), a vowel-class decision before the unary scan (+15), two alphabet orders picked by the last letter's class (−16 B of data, +71 code), adaptive ranked order (+58), plain per-word letters (+710);
- the last printed word as an M context (+9 or more).

The 9 names with special characters cost about 62 B (49 data + 13 for the alphabet bytes) against about 29 B for ordinary names; no fixup is cheaper than that difference.

## Coding

- A binary range coder with base-141 digits. A 1-byte char is one digit and a 2-byte char (U+0080–U+07FF) is two: 128/x + 1920/x² = 1 gives x ≈ 141.6, i.e. 7.14 bits per byte instead of 7. Each char `c` stands for the number `c+14` in bijective base 141, read low digit first: a 1-byte char is the digit 13–140, a 2-byte char is a low digit plus a top digit 0–12. The reader keeps the pending number in `h`: `h=h/141|0||(F+0).charCodeAt(i++)+14,X=X*141+--h%141`. The encoder parses its digit list from the end, where the last digit of each char tells its length. Reader cost: +28 B of code for −46 B of data.
- Base 144 with 3-byte chars (as in `../wordle`) needs about 27 B more reader code for about 10 B of data here, so it is not used. A string literal instead of the comment would need about 50 B of escapes.
- The payload is a comment at the very start of `F`'s parameter list (`F=(/*DATA*/s,…`) and is read back via `(F+0)` starting at `i=3`. `F` also serves as the count and weight store.
- Renormalization sits inside each input (`R<8e6&&(R*=141,…)`), so it runs up to 6 times per decision, like a loop. It comes before the weight read so that `R>>=2` cannot reach 0.
- `R=i=3` instead of `i=3;R=1;`: the decoder starts from `X=0` and so only sees the lower third of the initial range. That works here because the first thing decoded is a weight whose level index is 0 (the level formula is `.6-m/3` rather than `m/3-.4` for that reason). With online weights the first decision is the root's E, which is 0 and takes the upper part, so it did not work there.
- The code text after the payload doubles as the last digits.
- `X` and `h` are initialized by the top call `F(X=h='')` (`''*141` is 0, and `''/141|0` is 0).

## Build

`entry.tmpl.js` keeps two expressions in a longer canonical form, which the tools match by regex, and `build5.js` rewrites them when it emits the program:

- the weight read `F[m]||(R>>=2,m=X/R|0,X%=R,.6-m/3)` becomes `F[m]||.6-(X-(X%=R>>=2))/R/3` (−5);
- `h=(h/141|0)||…` becomes `h=h/141|0||…` (−2).

`build5.js` then tries several renormalization thresholds and keeps the shortest payload without `*/`, and runs the result as a self-check. Always run `verifier.js` as well.

## Golf notes (2026-11-29 round, 2,696 → 2,695)

Tools: `exp/or/xp.js` is a generic harness. It derives the true decisions by running the template with an oracle in place of the decoder (`ORC` env overrides it for new decision structures), fits the levels per weight set (the `fit.js` algorithm, with duplicate keys inside a decision merged; `fit.js` itself cycles forever on those) and builds a real entry. Levels may depend on `j` and `K`. `exp/or/sub.js` applies string substitutions to a template. Totals are est (data + side + code) against 2,696.6 for the old entry.

- M key `[b,l>>4]` with E in the `for` init: real 2,695 (above). Other `b` keys: `[b,l>>3]` +1.6, `[b,l<0]` +8.6, `[b,l]` +9, `[l>>4,b]` +6.5 (sets 112); `b=D`E`&&…` (restores the old split, +2 code) +1.6. Using `b` as the first-candidate flag in L (`b+[++l]`) +9, as an input index (`[b,t=1,…]`) +4.6, in the weight key +18.
- L keys offset by `.5` so that M can be a number (`b-l`, `b-(l>>4)`): +30 or more, because M then shares all weight sets with L.
- E after the children (leaf ⇒ word) under static weights: +22 at best (`[l<0,l>>4]`); with the last child in the E key (`'E'+l`, `'E'+(l>>3)`) worse still.
- Extra inputs (data + side, no code, against 2,293.6): child count −4, previous sibling −0.4, order 4 +2.4, first letter + depth +4.7, last letter + depth +4, skip context +3.4, last 3 vowel classes +2.2. Depth inputs `1-L` +4.8, `2-L` +21, a third depth copy `-2-L` +4.7.
- Vowel class of the parent passed down as `u` (`u<<1&2|l<6|20`, input `-u`): data −12.6, side +5, code +19. A class bit in the depth (`-~L+(l<6)/2`): +18.
- Count cells: one number per context (`F[c]*=1.5-b`, `F[c]/=b+.7`) overflows to Infinity; `F[c]-=b?F[c]*.6:-1` and similar +66 at best. New cells inheriting the lower order's counts (`[...c]`, `c.map(x=>x/2+1)`, …): +67 or more.
- Fixed weights instead of transmitted ones (−45 B code): best constant `.3` real 2,736, `j`-dependent constants 2,750 and up. Continuous optimum by (kind, j), no side: 2,302 data vs 2,293.6 data + side now. Fixed `.5` for all depth inputs: +16 before its code. Level formulas with `j` or other offsets: all worse. 3 levels: +3.5, 5 levels: +2.8.
- Per-symbol L weight sets: −80 B of data at the continuous in-sample optimum (644 sets), but a simulation of online per-symbol corrections on top of the static weights only loses (+2 at lr .002, worse above). Most of that gain is overfitting. Two-way splits (`K>8` … `K>25`) +5 to +8 with 2-bit levels.
- Alphabet: 4 × 15 min `ordsearch6.js` on the new template converged to `…ndgbkcsp…`, est −0.02 and the same 2,695 real.
- Code ideas that do not shorten: recursive helpers instead of the two `for` loops (+12), a cached `G=F+0` (+2), deferring the count update into the next decision's map (+1 before initialising the queue), `R=i=3` moved into the top call (same length, and it shifts `L`), `[K[0],L>1,j]` as `K[0]+[L>1,j]` (same length), lazy-init helper for cells and weights (+14), base 143 with 3-byte chars (+19 code for −6.5 data), `l.toString(36)` for the letters (sorted order costs +56 B of data).

## Golf notes (2026-11-27 attempt, no change)

Measured on a standalone replica of the static model (same rows and level fit as `build/fit.js`; it reproduces the 2,293.5 B estimate). Totals are payload estimates (data + weights) against 2,293.5 (2,292.1 with a 20 s fit), before any code change:

- Data cost by kind: L 1,632 B (598 of it on the first four candidates), E 201 B, M 200 B.
- No M decision, with a terminator symbol after the alphabet (`for(;!D(++l)||l<34&&!F(…););`, −9 B code): +500 to +630. Every leaf has to reject all 34 symbols.
- Weight-key variants: `L>j` +2.9, `L>j+1` +1.2, `L>j+2` +8.5, `L>j+3` +11.4; `L>j|L>1` −1.9, but for 4 B of code. An L candidate-group flag in the key (`K<1` … `K<8`): +3 to +5.
- Inputs: a child-count input −4.2 and a first-child flag on the L order-0 cell −3.2, both for well over 4 B of code. A previous-sibling input −1; a split of the L sets by first child −1.5 (18 more sets); order 4 +1; depth plus the last letter +20. Other second depth inputs (`-L/2`, `~L/3`, `-L-2`, `L-9`, …): all worse than `~L`.
- Per-input count priors (coordinate search over the orders and the depth inputs): −1.9. Equal increments are at least +20 for every prior tried, and 1:3 or 1:1.5 increments are worse than 1:2.
- Moving `R=i=3` into the top call `F(X=h='',R=i=3)` saves nothing (same length). With `L` shifted to make it pay, `slice(-j)` is not equivalent to `slice(L-j)`: at depths below `j`, `slice(L-j)` gives a shorter suffix under the order-`j` key, which is worth about 4 B.
- Alphabet: the fixed-weight search (`ordsearch6.js`, 4 seeds × 15 min) and a joint search that refits the weights per step found nothing. Their apparent −1.3 B gains were noise in the 3 s fit, and the real builds were all 2,696.
- Non-uniform weight coding: the level counts are [37,12,7,9], so ideal coding saves only 2.8 B, less than the extra reader code.
- `||=` would save 12 B but the scoring V8 (7.0) lacks it.

## Golf notes (2026-11-26 round, 2,753 → 2,696)

- Base-141 reader: −18. Semi-static weights with the `[2,1]` / `-=~b` cell, key `[K[0],L>1,j]`, 2-bit levels, M key `l>>4`: −21. Shorter weight read: −5, and −1 more from the tail. `R=i=3`: −2. Alphabet re-searched for the static model: −7. Exact weight fit: −1. Redundant parentheses in the reader: −2.
- Online-learning side branch (`exp/cx/`), superseded by the static weights: array cells `[2,1]` with `c[+b]+=3+b` −12, rate and key retune −1; with the base-141 reader that was 2,722.
- All 8 polarity combinations of E/M/L with mirrored priors were measured; the current one is the best.
- Not possible: `R=i=3` with online weights (see above); a nonzero initial `X` (it is also the root string `s`). A BigInt code value without renormalization comes out about 38 B longer.

## Golf notes (2026-10-25 round, 2,833 → 2,753)

- Per-input weights in ten-hundred's record form: −28. M key `[e,l>>3]`: −6.8. ``e=D`E`&&console.log(s)`` (e is undefined/0): included in that. `~L` depth copy: −3.9. Retuning lr, init and increment: about −3. Two alphabet searches: −4.4.
- Chained maps `[…].map(input).map(update, R=decode)&&b`. The decode step is `map`'s thisArg, so it runs after all inputs and before the updates.
- `y=R/++t|0`; `t=1` is folded into the order list `[0,t=1,…]` (−2).
- L key `++l` instead of `'L'+ ++l`: −4.2.
- The payload is inside `F` and `F` is the store: −7.
- `L=s.length` replaced by passing the depth down: params `(s,L,l=-1,…)` and child call `F(s+…[l],-~L)`. At the root L is undefined, so `-~L` gives 1 for its children, and the root's own contexts (`NaN`, `-1`, an empty slice) are just one consistent set of keys: −5.
- `with(Math)` and RegPack do not pay. A tagged-template call ``D`E` `` instead of `D('E')`: −2 (`K` is only read as `K[0]` and stringified, both of which give `E`). `Buffer(F+0)[i++]` would save 5 but is Node-only.

## Workflow

- `exp/ss/` (semi-static weights: `sb.js` dumps the stretches, `NOTES.md` has every measurement), `exp/cx/` (count cells, contexts and mixer under online learning, with a parametric simulator), `exp/rep/` (representations) are the three parallel explorations of the 2026-11-26 round.
- `exp/cm.js` is the older fast parametric harness (context and alphabet search, `exp/greedy.js`, `exp/ord.js`).
- The tools run a decoder template in trace mode: true decisions in, probabilities out. Encoder and decoder therefore share one model implementation.
- A fake `console.log` in a test harness must return `undefined` like the real one, because `e` is its return value.

## Prior art (strategy only)

The leaderboard entries were consulted only for their general approach:

- porygon (up to v5) by Josep del Rio: previous-word delta (drop count + suffix), bitwise CM over a 6-bit symbol alphabet, rANS. The source of porygon_v6 (2,697 B) was not available.
- Hasegawa Sayuri's notes: prefix-delta, Huffman, an implicit pointer for the special characters.

This entry uses a different representation (trie DFS with explicit E/M/L decisions) and its own model and coder. No code was taken from them.

## Golf notes (2026-11-29 evening, 2,695 → 2,680)

Ported from `../ten-hundred` (same day):

- Word end as symbol 0 (pad `_` at the front of the alphabet) and one loop, `for(;D(++l)?D(~l>>4,l?F(…):console.log(s)):1;);`. The child call is the ignored 2nd argument of the M decision. The first M of a node is no longer asked (a node always has a symbol, the word end included). The weight type is `K/0` (NaN for E = key 0, −Inf for M, +Inf for L), so `[b,l>>4]` and its 13 extra sets are gone. Real 2,684 (−11: code −10).
- `|b` instead of `&&b`: −1. Count key `s.slice(L-j)+K+j`: −1.9 data. Real 2,681.
- Alphabet re-search (4 × 900 s, `exp/lp/ord7.js`): `_iaoeurylhntdpskgfbmcwzvxqjé .-2'♀♂`, real 2,680.
- Not better: M keys `~l>>2`, `~l>>5`, a separate set for the first M after the word end (`l?~l>>4:-.5`), weight keys `L>2`, `L>j`, `L>j|L>1`.

## Golf notes (2026-12-03 round, 2,680 → 2,661)

Tools: `exp/fw/build_fw.js` builds and self-checks any fixed-weight base-141 template across all 3-byte renormalization thresholds (`1e3`…`1e7`). `exp/fw/search_perm.js` ranks all 720 permutations of the 6 contexts by diagonal-Hessian-weighted merge penalty for compact digit-table indexings. `exp/fw/opt_ord2.cpp` is a fast C++17 (`-O3`) replica for simulated annealing + all-pairs swap search over the alphabet and weight digits.

- **Base-141 constant binding** (`R*=B=141,h=h/B|0||…,X=X*B+--h%B`): −4 B code with zero data change (2,680 → 2,676), and expanding the 3-byte renormalization threshold search down to `8e5` gained a 4-byte tail overlap (`tl=4`): 2,675 B.
- **Fixed overlapping digit-table weights replacing `F[m]`** (2,675 → 2,661): the 65 semi-static 2-bit weights cost 44 B of code plus 18.2 B of side data (62.2 B total). Because `E` (`K=0`) and `L` (`K>0`) share nearly identical optimal weights, collapsing the weight selector to `K<0` (`M` vs `E/L`) and embedding a literal digit string eliminates `F[m]` and all side data:
  - 12-digit table (`k+6*(K<0)` with `R=1;i=3;`): 376 code + 2,296 data = 2,672 B.
  - Putting `a` first in the alphabet keeps the root cumulative range `L < 1/3`, restoring `R=i=3;` (−2 B code): 2,670 B.
  - Reordering the 6 contexts to `[-L,0,t=1,~L,2,3]` overlaps 4 weights between `K>=0` (`k`) and `K<0` (`k+2`), shrinking the table to 8 digits (`k+2*(K<0)`, −4 B code): 2,666 B.
  - Switching the M-key from `~l>>4` to `~l>>3` (worth −2.8 B of data under fixed weights) + C++ SA alphabet/digit co-optimization (`opt_ord2.cpp`): 2,663 B.
  - 4-byte linear weight formula `/5-1` (range `[-1.0, +0.8]`, step `0.2`) instead of 5-byte `/7-.6` (−1 B code, −0.9 B data) with `"92867756"[k+2*(K<0)]/5-1` and alphabet `_aioruylehtngdskfbmpczwvxqjé .-♂'2♀` at `R<8e5`: **2,661 B** (369 code + 2,292 payload).
  - Tied 2,661 B alternative (`exp/fw/alt_rshift_2661.js`): 6-digit bit-shift indexing `"675918"[k>>(K<0)]/6-.7` on `[2,3,~L,-L,0,t=1]` (367 code + 2,294 payload at `R<8e6`, `tl=5`).
- Measured and did not beat 2,661 B: `k+(K<0)` 7-digit shift-1 (2,663 B), `k^(K<0)` 6-digit XOR (2,669 B), `k|(K<0)` (2,676 B), `~l` / `~l>>1` / `~l>>2` M-keys, `/4-1` and `/5-.8` formulas, `|1` range rounding, `ten-hundred`-style `flatMap` over `[s,u]`, half-integer `j=.5,1.5` vowel-class contexts, online adaptive-rate mixers (10–27 contexts), unified 44-symbol prefix-delta bitwise CM, categorical softmax/multinomial trie-DFS, and BFS traversal.

## Golf notes (2026-12-04 cross-entry round, 2,661 → 2,659)

- **Holed base-142 (`R*=B=142`, `+15`, ported from `../ten-hundred` and `../oeis`) + `R/++t|1` rounding** (−2 data, 0 code): switching from base-141 (`+14`) to holed base-142 (`+15`) lowers ideal payload from 2,292.56 B to 2,289.29 B at zero code cost. Searching rare trailing-character swaps and thresholds (`exp/cross/pk_fast142.js`, `pk_search142.js`, `pk_find142.cpp`) found a hole-free encoding with alphabet `_aioruylehtngdskfbmpczwvxq'é j-♂.2♀`, `R<6e5`, `R/++t|1`, `tl=3`: **2,659 B** (369 code + 2,290 payload, verified with `verifier.js`).
- **Remaining headroom**: since base `ideal142` is 2,289.29 B, longer parallel search over trailing special-character swaps (`pos 26..34`) with free parameter-name tail matching (`tl=4..5`) can reach 2,658–2,657 B. `R=i=2` (`HEAD="*"`) requires `init_cv` in `[0.1972, 0.2007)` vs current `0.3178`, which does not pay.

## Golf notes (2026-12-25 round, `opt30`: 2,636 → 2,600)

The sections Representation, Model and Coding above describe much older decoders. The trie walk and the E/M/L decisions are unchanged since `opt29`; the coder and the model are new. Code went from 370 to 340 B, payload from 2,266 to 2,260 B.

### Current decoder

```
F=(c/*DATA*/,p,A,l,D=s=>[3,-p,~l*6-A,~p,t=1,2,4].map(j=>j>p||($>3e4?0:$=$*142+(h=-h/142|0||(F+0).charCodeAt(i++)),Q=F[Q=c.slice(-j)+s+j]=F[Q]||[2.5-!p,2],t*=Q[0]/Q[1],Q)).map(Q=>Q[+b]+=b||2/t,b=$%++t<1,$=$*!b-$/t^-b)|b)=>…;F($=i=h='')
```

- **ANS (uABS) coder instead of the range coder** (370 → about 348 code). One state `$`, no range. With P(b=1) = 1/t, `b=$%++t<1,$=$*!b-$/t^-b`; `^-b` truncates and flips the sign in one step. The encoder runs backwards.
- **Refill** `$>3e4?0:$=$*142+(h=-h/142|0||(F+0).charCodeAt(i++))`: a "digit" may be any integer because the state carries, so the second digit of a 2-byte char is simply negative and no `+15`, `h--` or `%` is needed. Multipliers 141–148, divisors and thresholds 1.5e3–4e4 cost about the same: free lottery tickets.
- **No weights.** `**(k**.2-.8)` and the index `k` are gone; all contexts count equally. What replaces them is the update: a cell gets +1 for a 1 bit, and +2/t, i.e. twice the predicted probability of a 1, for a 0 bit. About +10 B of ideal data against −17 B of code when it was introduced.
- **Root prior** `[2.5-!p,2]`: the depth is `undefined` at the root, so cells created there start differently. About −8 B of data for 3 B.
- **`slice(-j)`** for `slice(y-j)` (−1). The class context must then be an integer below −depth so that its slice is empty: `~l*6-A`, with class rule `6*A%9^l<7`.
- **M key `~l|15`** instead of `~l>>3` (−1). **Order-4 context** added (+2 code, about −2 data).
- **Code as digits at both ends.** `F($=i=h='')` starts the reader at `(c/*`, which has to decode the first decisions; the text after the payload, `*/,p,`, supplies the last five digits. The parameter name `p` was chosen for that. No floating-point `**` is left, only `*` and `/`.
- Runs in about 1.7 s and 70 MB on V8 7.0 (Xeon 2.8 GHz cloud machine, not the Mac).

Path: 2,617 (ANS) → 2,610 (no weights) → 2,605 (root prior) → 2,604 → 2,603 → 2,602 (`slice(-j)`) → 2,600 (order 4, five tail digits).

### Tools (`exp/opt30/`)

Run them from that directory (`m.h` reads `../../pokemon.txt`). Build with `g++ -O3 -march=native -std=c++17`; **no `-ffast-math`** for the searchers: the root state is NaN and the results are then silently wrong.

- `m.h`, `gk.h`: evaluator of this model, bit-exact with V8 on the entry, key collisions included.
- `h13.cpp`: `./h13 seed secs spread 4 "alphabet"` finds and anneals alphabets whose first digits spell a legal head. It minimises the data left *after* the head, not the ideal size. `./h13 seed secs 0 4 "alphabet" "line" .3` refines one line.
- `tv.cpp` (`tl.cpp`: earlier version): `./tv n secs 2603 4 "alphabet" linesfile` walks around line n of the file and looks for alphabets where the text after the payload decodes for free. 2603 is the largest estimate before the tail gain. About 3% of near-optimal alphabets have any match.
- `ansg.cpp`: backward shortest-path encoder. `trace.js`: oracle trace of a template. `tmpl.js`: line → template. `mk.js`: line → verified entry (`D="142 144"` divisors, `TM=5,4,3,2` tail digits, `MS` states).
- `pool.txt`: 661 annealed lines (tab-separated: estimate, ideal, head, threshold, multiplier, config bits, decisions in the head, alphabet, state after the head, class multiplier). `entry.line`: the winner. Real size is usually 0.6–1 B above the estimate, when an encoding exists at all.
- `rd.cpp`: reader brute force. `fwg.cpp`: head finder for arbitrary traces.
- `entry2602.line` is the search line of `entry2602.js`; `mk.js` finds no encoding for it with 2,000 or 4,000 states, because it was packed with the older `lanes/golf/src/ansf.cpp`.
- `lanes/`: all sources and `NOTES.md` files of the parallel explorations, for reference only. Their scripts contain absolute paths of the cloud machine. `sim` first simulations, `lr` logistic/kernel models and the equal-weight model, `nn` neural nets, `count` closed-form predictors, `enum` expression enumeration, `golf` coder, encoder and lottery, `golf2` second look at the syntax.

### Measured and not worth it

Ideal payload bytes. The first four items compare with the old weighted count model (2,271.6; 2,273.3 in the replica used by some of them).

- **Spending the unused time budget does not pay.** Tiny MLP/RNN trained in the decoder with replay: 2,331–2,342 alone, −14 at best when averaged with the count model, for 275 B of code. Logistic regression refitted over the whole history: 2,285–2,307. One online pass is as good as or better than refitting. In-sample mixes of everything stop at about 2,236.
- Online logistic regression with contexts shared between neighbouring letters: 2,256–2,259, but 357 B of code or more on the ANS coder, so it lost to the equal-weight model.
- Backoff chains (Pitman-Yor style) 2,361–2,448, similarity-weighted counts 2,369–2,396, softmax over all symbols 2,429, one number per cell +75.
- Priming the counts with JS built-in names: −13 to −24 of data, estimated 36 B or more of code, and it depends on the judge's globals.
- On the new model: no guard `j>p||` −5 code, +6.5 data; no class context about +11 net; M asked as "last child" about +120; another update, init, context, class rule or M key: none better among the short forms enumerated (about 2,000 updates, 277 inits, 4,000 context edits, 2,700 class rules; not exhaustive).
- Reader capacity: UTF-8 allows base 144.7 against the 142 in use (about 8 B), but none of 1,692 short readers gained 1.5 B net.
- `X/=b?t:1+1/t` without truncation (−2 code) loses 40 B or more; a single digit per char without `h` (−13 to −17 code) loses about 37 B.
- Longer heads (`(X,y/*`): one gave a 2,604 B file, 4-char heads win.

### Next steps

- 2,599 needs a line with an estimate near 2,598.5: more `h13` + `tv` + `mk.js` time. The best other line, 2,598.98, encoded to 2,600 or not at all.
- Not varied yet: order of the context list, other `2/t` spellings of equal length.
- Much below that needs a new model idea; most alphabet and constant annealing runs end within about 1.3 B of the best.

## Golf notes (2026-12-24 round, `opt29`: 2,638 → 2,636)

- **Letter-by-letter recursion** (−1 code): `,l,D=…=>D(l)&&!D(~l>>3,X)||F($,K,A,-~l)` instead of the inner `for`. `l` starts as `undefined`, which `~l`, `l?` and `-~l` handle. (In ten-hundred the loop is shorter.)
- **Free first letter in the head** (about −1 data): `R=i=2` with `(0+F)` puts the first parameter name at index 2, so the first digit can be any identifier letter. The starting range of 2 costs 0.14 B.
- **Mirrored coder** (same length here): `X` stays in `[1,R]`, starts at `R`, is read with `X=X*B-h--%B`, the ratio is `c[1]/c[0]`, and the tail is `X>y?X-=y:!(R=y)`. `X==y` cannot go wrong. A text character is then digit code+15.
- **Class rule `3*A%9^l<7`** instead of `2*A&2|l<7`: −0.5 ideal, same length.
- The output is unchanged with every `**` perturbed by 1e-15 to 1e-12 relative (8 runs each).
- Tools in `exp/opt29/`: `hh.cpp` (head finder, `./hh secs seed LIM secs_per_task`), `lot3.cpp` (`./lot3 secs seed margin maxtl < HEADs`), `mkp2.js` (build). 29 core-minutes gave 14 encodings at 2,636 and none at 2,635. New heads help more than more late-letter lottery: the one found has ideal 2,271.2, the unconstrained optimum is 2,269.3.
- Lost: a BFS walker with its own context search (best 2,667 against 2,633 on the same estimate), depth and class in one number about +9, a single `z` about +34, no class context +21 to +23 data, depth-weighted counts 0 to +4.4, about 12,000 weight formulas (none beat `k**.2-.8`), no `j>K||` guard +17, class cut 6 or 8 +4 to +5.

### Structural second look (2026-12-24, no gain)

All figures are ideal payload bytes from an independent JS scorer that reproduces the entry's 2,271.56; "fit" means continuous in-sample weights without side cost or code, so a lower bound.

- L costs 1,815 B (26,495 decisions), E 228 B, M 228 B. One fitted weight per context gives 2,269.6, so `k**.2-.8` costs only 2 B. Twelve contexts together fit to 2,266.8.
- Weights per decision kind: −15 fit, but a 21-weight table; one context split by kind −6.1 at best; cheap formulas −1.4 for 8 or more bytes. By fresh order-2 cell −5.7, kind × fresh order-3 cell −24 (42 weights). Learned weights −2 to −11 for 20 or more bytes of code.
- Extra contexts (sibling, parent, grandparent, in-word match, order 2 + class): 0 to −1.4 fit.
- Class rule: about 4,600 `a*A%m op l<c` forms and 958 state/context pairs, none better than `3*A%9^l<7`. `.1-A` for `A-20` +10.7 for −1 code.
- Priors per context −3.1; other increments +6 to +70; halving counts +1 to +67; guard variants +10 to +27; alphabet rotated by parent class +7; rare names printed literally about +60; plain 7-bit reader about −15 code, +48 data.

## Golf notes (2026-12-24 round, `opt28`: 2,649 → 2,638)

- **Shorter decision tail** (−3, last step, same payload): `c[b=X<y|0]-=~b,R-=y=R/++t|7)|b?R=y:!(X-=y))`. `R-=y=…` reads the old `R`, so afterwards `R` is the 0-branch range and that branch only needs `X-=y`. `!(X-=y)` would be true at `X==y`; this payload has no such decision (otherwise use `0*(X-=y)`, +1). `mk.js` applies it after the head/tail matching, so `lot.cpp` totals are 3 B too high.
- Measured with the ten-hundred `opt33` ideas: its BFS walker about 2,669 before re-annealing the alphabet, a single `z` instead of `K` and `A` about +60, a separate M weight formula +7 or worse.

The Representation, Model and Coding sections above describe older decoders. The current one is the `opt27` DFS walker with these changes.

- **Weights from the context index** (−20 code, about +15 data): `("861757989"[k+!K+(K<1)]/7-.6)` → `(k**.2-.8)`. The convex optimum with one weight per context, shared by E, M and L, is only about 21 B above the untied 21 weights. Its shape is one strongly negative weight (order 0, −.7) and six rising from .25 to .65. `k**.2-.8` gives −.8, .2, .35, .45, .52, .58, .63, so sorting the contexts by weight replaces the table. `(k/8||-.7)` has the same length and is 1.5 B worse after an alphabet search.
- **Code before the payload as leading digits** (0 code, about −5 payload): `R=i=1;F=($,K/*DATA*/,u,l=-1,…`. The reader starts at index 1 of `F+0`, so `$,K/*` are the first five base-142 digits. `$` (digit 50) is the only identifier whose digit falls in the reachable range of the code value (.21–.37). The model must put the value in `$,X/*` (.35502–.35504, X free): this costs about 1.6 B of ideal against the unconstrained optimum.
- **DP packer** (from `../ten-hundred`): 1/2/3-byte chars and surrogate pairs, so a base-142 hole costs about 1 B instead of rejecting the encoding.

Tools (`exp/opt28/`; build with `clang++ -O3 -march=native -std=c++17`):

- `fast.h`: exact integer-keyed replica, 2 ms per evaluation. It matches the JS trace, including the string-key collisions of `2` and `-`.
- `walk.cpp`: DFS/BFS, depth or time kernels, arbitrary context lists and convex weight fits; reads one override line per variant from stdin.
- `sa.cpp`: alphabet annealing. `near.cpp`: vowel × context orders near a target code value.
- `head.cpp`: finds models whose first digits spell a valid head of 5–9 chars. `lot.cpp`: keeps a head, changes late decisions only, encodes exactly and matches the tail with free names. `mk.js`: builds a `HIT` line in JS.

Measured and not worth it (continuous untied optimum unless noted; DFS baseline 2,248.4):

- BFS queue walker, about +11 code: 2,268.2 without a kernel, 2,261.0 with `1.5**L`, 2,265.4 with `2**L`. The depth contexts already carry what the kernel adds in ten-hundred. ten-hundred's own context set with 48 weights gets 2,241.3, before paying for those weights.
- Decision tail of ten-hundred (`c[+b]-=~b,b=X<(y=…))|b?R=y:!(X-=y,R-=y)`): same length.
- Horner form `t=(t*c[0]/c[1])**(j?.75:-3)`: −3 code, +5 data. Equal weights `(.4-!j)`: −7 code, +10 data.
- Order 0 replaced by a prior on the letter index (`t=.9**K`): +50.
- Dropping the `j>L||` guard (−6 code): +10.5. `u-9` for `u-20`: +31. M asked as "is this the last child?", which saves the `!` in a `.some` walker: +43.
- An extra context: at most −3.7 for 5 B or more of code. Other priors, increments, weight constants, time or depth kernels under DFS: no gain above 0.5 B.

Why the search stopped: heads of 6–9 chars would save 1–4 B more, but only about 1,100 distinct 70-decision prefixes exist within 3 B of the optimum (4.6M models tried), so more compute on `head.cpp` does not help. `lot.cpp` still scales with compute, slowly: about 100 encodings per core-second, and 2,641 was reached by two different models in about 13 core-minutes, 2,640 by none.

## Golf notes (2026-12-06 round, `opt27`: 2,650 → 2,649)

### Current verified best
- **2,649 B** (394 code + 2,255 payload). `entry.js` passes `node verifier.js pokemon.txt entry.js`, is strict UTF-8, and uses only ES2018 syntax.
- Build: `node exp/opt27/mk.js entry.tmpl.js - - entry.js` (deterministic, about 1 s). A copy is kept as `exp/opt27/cand_2649.{js,tmpl.js}`.
- Template: same decoder as `opt26`, with alphabet `_oyiaeulrhntdsbkpfgmcwzxvqj- .é♂'2♀`, digits `861757989`, `R<8e4`, `R/++t|3`, and tail `tl=3` (`*/s`).
- The model is unchanged from opt26: contexts `[u-20,2,0,t=1,~L,-L,3]`, `/7-.6`, 3-group overlap `k+!K+(K<1)`.

### Key facts learned this round
1. **The payload is a lottery because of the base-142 "holes".** A 2-byte char whose high digit is 13 must have a low digit ≤ 73. About 10% of digits are high digits, so a ~2,258-digit encoding has about 7.7 expected holes, and P(hole-free) ≈ e^-7.7 ≈ 5e-4 per (model, threshold, rounding) config. This is why opt26 only reached tl=2. More hole-free configs are the only way to reach longer tails.
2. **Free encoding variety:** `R/++t|d` works for any digit d = 0..9, not just 0/1. The rounding change costs nothing measurable at R ≥ 1e3, and it gives 10× more configs. Thresholds `XeY` (45 values) multiply that further.
3. **Tail model:** bytes = D − tl, where R_final ≈ 3·142^(D−ideal). Each fixed tail char costs a factor of 142 in probability. Renaming free identifiers in the tail only helps once their digit falls inside R's span. Realistic targets per hole-free config: P(tl gives payload ≈ ideal−1.2) ≈ 7e-3, P(ideal−2.2) ≈ 5e-5.
4. **Head trick (`R=i=2` saves ~1 B; `R=i=1` saves ~1.8 B) is effectively dead.** The initial fraction `lo` must fall in [0.19718, 0.20070) (for `R=i=2`) or a 1/20164 window at 0.43235 (for `R=i=1`). Over all 720 orders of the six vowel slots, `lo` is ≥ 0.24, and random perturbations (lot2/lot4, about 3,000 near-optimal models) never landed in a window. `lo` is pinned by the root E prior (p ≈ 0.16) plus the first letter's subtree.

### Tools in `exp/opt27/`
- `ev27.h`: exact C++ replica of the JS model with string keys. It reproduces the JS ideal (2255.6629) and every `1+t` value bit-for-bit, at 17 ms per evaluation. It has switches for contexts (`u`,`-`,`~`,orders, `uL`,`u~`,`T` = SSE-like, `b`, `bu`), u-transition type, priors, increments (per kind), decay, offsets, and formula.
- `dopt` (digit descent, optionally with context-permutation search), `copt` (continuous untied 3×7 weights: the lower bound for a model variant), `topt` (continuous tied 9-weight table), `sa27b` (alphabet/digit simulated annealing; mode 2 with the window penalty is broken, because the penalty is far too strong), `vperm` (enumerates permutations of alphabet positions [a,b) and prints ideal and lo), `brk` (cost breakdown by kind, depth and symbol).
- Binaries are not kept; build any tool with `clang++ -O3 -std=c++17 -o X X.cpp` in `exp/opt27/` (all include `ev27.h`; `sa27.cpp` is the opt26 SA with the new start alphabet).
- `lottery.cpp` (deduplicates models; `list=FILE part=i parts=n` iterates a fixed list of alphabets such as `list1.txt` instead of random perturbation): random near-optimal model perturbations × 45 thresholds × `|0..|9` × head. It does exact JS-semantics encoding with early exit on a definite hole, plus a DFS over the free-name tail. It prints `HIT` lines, which you then rebuild with `mk.js` (scans every config itself).
- `tail27.js` / `mk.js`: the exact JS builder (heads 1/2/3, tail renaming, `|d`). `mk.js <tmpl> <alpha|-> <digs|-> [out.js] [out.tmpl.js]`, with env `TL` = maximum tail length (default 6).

### Measured and ruled out this round (exact evaluator; ideal in payload bytes; baseline 2255.23 quantized, 2251.80 continuous-untied, 2254.31 continuous-tied)
- **Weight structure:** E sharing M's weights (`k+(K<1)`, 8 digits): +13 to +29 B. E sharing L's weights: +15 B. M sharing L's weights (`k+!K`): +13 B. Offsets (0,1,3) with 10 digits: worse. Formulas: `/7-.6` remains best (`/6-.7` +0.3, `/8-.5` +0.6, others +2 to +3).
- **Quantization/overlap gap:** about 0.9 B (tied continuous vs digits) plus about 2.5 B (untied vs tied). No cheaper code recovers it.
- **Contexts (continuous bound):**
  - SSE-like expert keyed by quantized t: no gain.
  - An extra context of the order-2 suffix × vowel class of K: −3.7 B, but the key needs its own form (≥ +12 B code). Order-2 replaced by that context: +3.4.
  - Previous bit × u (`u-20-4*b`): −1.4 B, but needs ≥ +3 B code.
  - Previous bit alone replacing order 0: +6.
  - `u/4-L`, `u/4+~L` variants: +20 to +33.
  - Replacing order 3 by 4 or 5, or order 2 by 4: much worse.
  - Dropping `3`, `~L` or `0`: +7 to +40.
- **Counts (continuous bound):**
  - Decay of the opposite count (0.95, 0.85): +50 to +90.
  - Equal increments: +70.
  - M-only equal increments: −1.25 B, but about +9 B code.
  - E increment 3: +0.7.
- **u transitions:** 1-bit `l<7`: +19.
- **Code:**
  - `s.slice(-j)` with constant keys `u-B`, `~B`: needs B defined before the first D call (`B` is an undeclared global, so reading it throws). Any initialisation costs +2, net 0.
  - `.some`/`.every` loop over `[..."alpha"]`: tie or +1.
  - Recursive F instead of the `for`: +2.
  - `F(X='',h=0)` with `L+1`: net 0.
  - Polarity flips: no gain without mixed-sign weight tables.

### Lottery calibration (late finding)
- The early lottery runs (lot1–lot7, ~10M "configs") were mostly duplicates of the base model: a perturbation that leaves the model unchanged was re-scored each time. With dedupe (`lottery4`/`lottery5`), only about 135 distinct models per 40 core-minutes stay within +0.25 B of the best ideal under 1–3 random swaps.
- Enumerating permutations of the rare tail symbols (positions 27–30 × 31–34) gives 480 near-optimal models (`list1.txt`, `lottery5 list=…`) and 216k configs, with no ≤ 2,254 hit.
- About 1.4e-4 of configs are hole-free. Per hole-free config, P(payload 2,254) ≈ 3e-3. So 2,648 needs on the order of 2e6 distinct near-optimal configs, and the cheap near-optimal neighbourhood is far smaller than that.
- Best ideal seen: 2255.211 with `_oyiaeulrhntdsbkpgfmcwzxvqjé- .♂'2♀`. It does not change the byte count by itself.

### Next steps
1. **The lottery is not a sure win.** A payload of 2,254 B (total 2,648) needs about 2e6 distinct near-optimal configs. Random swaps give only a few hundred distinct models within +0.25 B per core-hour (see the calibration above). Better generators of distinct near-optimal models are needed: digit-table variants, tail-symbol permutations combined with mid-alphabet adjacent swaps, or an SA that logs every accepted state. Feed them through `lottery list=…`, then rebuild any `HIT` with `node mk.js ../../entry.tmpl.js "<alpha>" "<digs>" out.js out.tmpl.js` and run `verifier.js`.

2. A structural model change is needed to reach ≤ 2,644 (about 4 B of real model gain). Every cheap tweak is within ±1.5 B, and the per-kind continuous optimum is only 3.4 B below the current quantized model.
