# golf.horse pokemon entry

- `entry.js` — the submission, **2,659 bytes** (369 code + 2,290 data). The payload is a comment holding raw 1-byte chars (NUL/CR included) and 2-byte UTF-8 chars, so upload the file as-is.
- `entry.tmpl.js` — the same decoder with `DATA` in place of the payload, in the canonical form the tools match (see "Build" below).
- The current entry (2026-12-03 round, fixed overlapping weights) is built deterministically with `node exp/fw/build_fw.js entry.tmpl.js entry.js` (~0.5 s). `exp/fw/` holds the fixed-weight builder (`build_fw.js`), Hessian-weighted permutation search (`search_perm.js`), C++17 SA alphabet/digit optimizer source (`opt_ord2.cpp`), and the tied 2,661 B 6-digit bit-shift variant (`alt_rshift_2661.tmpl.js` / `alt_rshift_2661.js`).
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
