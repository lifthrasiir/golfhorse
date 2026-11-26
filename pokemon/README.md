# golf.horse pokemon entry

- `entry.js` — the submission, **2,696 bytes** (402 code + 2,294 data). The payload is a comment holding raw 1-byte chars (NUL/CR included) and 2-byte UTF-8 chars, so upload the file as-is.
- `entry.tmpl.js` — the same decoder with `DATA` in place of the payload, in the canonical form the tools match (see "Build" below).
- `build/build6.js` — encoder: `node build/build6.js entry.tmpl.js entry.js` (~25 s, nearly all of it the weight fit). It uses `build/fit.js` (weight levels) and `build/build5.js` (trace and range encoder for both digit readers; on its own it builds the online-learning templates).
- `build/ordsearch6.js` — alphabet search for the semi-static templates. `build/build3.js`, `lib2.js`, `evs2.js`, `ordsearch2.js` are the 2026-10-25 pipeline (7-bit reader, online weights); `b2/` holds its templates.
- `verifier.js` — copy of gh-verifier-lite: `node verifier.js pokemon.txt entry.js`.

## Representation

The word set as a DFS over a prefix trie (same skeleton as `../ten-hundred` and `../wordlist.asc`), over a 34-symbol alphabet. The alphabet is the 26 letters plus `. é'-2♀♂`. Each node is coded in three kinds of binary decisions:

- `E`: is this prefix a word? This is asked at every node, the root included.
- `M`: is there another child? The key is `[e,l>>4]` (word or not × group of the previous child's index). It is always asked, even when a child is implied. The model learns those cases almost for free, and skipping the condition saves code.
- `L`: unary over the alphabet, starting after the previous child: "is it this symbol?" The last symbol is asked too, for the same reason.

The L key is the bare index `++l`, a number, so its weight-set selector `K[0]` is undefined. That is shared with M at word nodes, and its counter keys overlap with M's. Separating them costs more than it gains.

The alphabet order `iaoeurylhtngdbkcpsfmwzvxqjé .-'2♀♂` was found by local search against the real decoder (`build/ordsearch6.js`).

## Model

Every decision mixes 6 count-based inputs in product form, p = 1/(1+Π r_j^w_j) with r = n0/n1 of a count cell. A cell is a `[2,1]` array in a property of `F`, bumped by 1 for a 0 and by 2 for a 1 (`c[+b]-=~b`). The contexts, each combined with the decision key, are:

- order 0–3 path suffixes, written `j+s.slice(L-j)`;
- the depth, as index `-L`, where `s.slice(2L)` is always empty;
- the depth **again** as `~L`. Same statistics, different key, so the depth gets two weights.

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
