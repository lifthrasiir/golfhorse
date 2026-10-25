# golf.horse ten-hundred entry

- `entry.js` — the submission, **1,942 bytes** (418 code + 1,524 data) (the payload lives in a comment containing raw 7-bit bytes, NUL/CR included, so upload it as a file).
- `entry.tmpl.js` — the same decoder with `DATA` in place of the payload.
- `build/build3.js` — encoder: `node build/build3.js entry.tmpl.js entry.js` (traces via `build/lib2.js` + `exp/bits2.js`; `build/build.js`/`lib.js` are the old pipeline for the pre-2026-10-25 templates and cannot read the current one)
- `build/ev2.js`, `build/evs2.js`, `build/ordsearch2.js` — exact-size scoring of a template / of string-replacement variants, and alphabet local search, on the new pipeline. `b2/` holds the templates and variant files of the second round.
- `verifier.js` — copy of gh-verifier-lite: `node verifier.js ten-hundred.txt entry.js`

## Structure

1. **Representation**: the word set as a DFS over a prefix trie. Each node is coded in three kinds of binary decisions:
   - `E`: is this prefix a word? (a leaf is always a word, so when E=0 "has a child" is implied)
   - `M`: is there another child? (context = group of the previous child's index)
   - `L`: unary over the alphabet order from the previous child + 1 onward: "is it this letter?" (sibling-order exclusion comes for free)
   - E is asked at every node; M is skipped only for the first child of a non-word (`l<0>e`, see below); M's key is `l>>4` (first child / child 0–15 / later); the last letter of L is asked too (the model learns it for free and it saves `++l<25&&`).
2. **Model**: logistic mixing (a single-layer mixer) of 8 inputs per decision.
   - Inputs: the path's last 1–4 letters, and the last 1–4 entries of the path's vowel/consonant pattern `u`, each combined with the decision key.
   - Each input is ln((n1+¼)/(n0+¼)) of stationary counts (stored as 4n+1 in properties of `F`).
   - Each input has its own scalar weight (init .2, rate 1/99), keyed by (decision type, order, letter/vowel via `v<s`, whether the path is longer than order+1).
   - Product form (ported from `../pokemon`): p = 1/(1+Π r_j^w_j), r = (n0+¼)/(n1+¼), so no `Math.exp`; `Math.log` only in the gradient.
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
