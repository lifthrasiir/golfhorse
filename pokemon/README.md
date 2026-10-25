# golf.horse pokemon entry

- `entry.js` — the submission, **2,753 bytes** (400 code + 2,353 data). The payload is a comment holding raw 7-bit bytes (NUL/CR included), so upload the file as-is.
- `entry.tmpl.js` — the same decoder with `DATA` in place of the payload (= `b2/h15.tmpl.js`).
- `build/build3.js` — encoder: `node build/build3.js entry.tmpl.js entry.js` (<1 s). It traces via `build/lib2.js`; `build/build.js`/`lib.js` only handle the older `g=_=>/*DATA*/0` templates.
- `build/evs2.js`, `build/ordsearch2.js` — variant scoring and alphabet search on the new pipeline. `b2/` holds the second-round templates and variant files.
- `verifier.js` — copy of gh-verifier-lite: `node verifier.js pokemon.txt entry.js`.

## Representation

The word set as a DFS over a prefix trie (same skeleton as `../ten-hundred` and `../wordlist.asc`), over a 34-symbol alphabet. The alphabet is the 26 letters plus `. é'-2♀♂`. Each node is coded in three kinds of binary decisions:

- `E`: is this prefix a word? This is asked at every node, the root included.
- `M`: is there another child? The key is `[e,l>>3]` (word or not × group of the previous child's index). It is always asked, even when a child is implied. The model learns those cases almost for free, and skipping the condition saves code.
- `L`: unary over the alphabet, starting after the previous child: "is it this symbol?" The last symbol is asked too, for the same reason.

The L key is the bare index `++l`, a number, so its weight-set selector `K[0]` is undefined. That is shared with M at word nodes, and its counter keys overlap with M's `,0`…`,4`. Separating them costs more than it gains.

The alphabet order `aieouyrhlndtwcgbsfmkpqvzxj. é'-♀2♂` was found by local search against the real decoder (`build/ordsearch2.js`).

## Model

Every decision mixes 6 count-based inputs. Each input is ln((n1+¼)/(n0+¼)), stored as `4n+1` counts in properties of `F` itself. The contexts, each combined with the decision key, are:

- order 0–3 path suffixes, written `j+s.slice(L-j)`;
- the depth, as index `-L`, where `s.slice(2L)` is always empty;
- the depth **again** as `~L`. Same statistics, different key, so the depth effectively gets two weights. This is worth −7 B of data for 3 B of code.

Each input has its own scalar weight (initially .2, learning rate 1/99), keyed by `[K[0], min(L,6), j]` (the structure is ported from `../ten-hundred`). Per-input weights replaced one weight vector per kind × depth, for −28 B. The mixer is computed in product form, p = 1/(1+Π r_j^w_j) with r = (n0+¼)/(n1+¼). That avoids `Math.exp` entirely; `Math.log` is needed only for the weight gradient. This is algebraically the same as an adaptive counter with step 1/(n+½) inside a logistic mixer, just shorter.

Things that were tried and did not pay for their bytes on this small list (721 words):

- order 4–6;
- previous-word (column) contexts;
- previous-sibling contexts;
- first letter;
- a vowel/consonant pattern;
- a second weight set;
- an APM/SSE stage.

## Coding

- A binary range coder with 128 digits per char. The payload is a comment at the very start of `F`'s parameter list (`F=(/*DATA*/s,…`) and is read back via `(F+0)` starting at `i=3`. `F` also serves as the count and weight store, which saves the `g=_=>0;` holder.
- Renormalization sits inside each input record (`R<9e6&&(R<<=7,…)`), so it runs up to 6 times per decision, like a loop.
- The code text after the payload doubles as the last digits.
- `X` is initialized by the top call `F(X='')` (`''<<7` is 0).

## Golf notes (2026-10-25 round, 2,833 → 2,753)

- Per-input weights in ten-hundred's record form: −28. M key `[e,l>>3]`: −6.8. ``e=D`E`&&console.log(s)`` (e is undefined/0): included in that. `~L` depth copy: −3.9. Retuning lr, init and increment: about −3. Two alphabet searches: −4.4.
- Records `[c,m,q,t*=…,renorm]`, maps chained as `[…].map(record).map(update, R=decode)&&b`. The decode step is `map`'s thisArg, so it runs after all records and before the updates (−4 vs a stored `z`).
- `y=R/++t|0` and gradient `(b-1/t)` with no `p` (−4). `t=1` is folded into the order list `[0,t=1,…]` (−2). The count update sits in `Math.log`'s ignored 2nd argument (−2). `F[c+=b]=3-~F[c]` (−1).
- L key `++l` instead of `'L'+ ++l`: −4.2.
- The payload is inside `F` and `F` is the store: −7.
- `L=s.length` replaced by passing the depth down: params `(s,L,l=-1,…)` and child call `F(s+…[l],-~L)`. At the root L is undefined, so `-~L` gives 1 for its children, and the root's own contexts (`NaN`, `-1`, an empty slice) are just one consistent set of keys: −5.
- `with(Math)` does not pay, because only one `Math.` is left. RegPack gives no gain on the 407-B code. A tagged-template call ``D`E` `` instead of `D('E')`: −2 (`K` is only read as `K[0]` and stringified, both of which give `E`). `R=i=3` does not work: X then only covers the lower third of the initial range. `Buffer(F+0)[i++]` would save 5 but is Node-only.

## Workflow

- `exp/cm.js` is a fast parametric harness (context and alphabet search, `exp/greedy.js`, `exp/ord.js`). `exp/bits.js` builds the true decision sequence.
- `build/lib.js` runs a decoder template in trace mode: true bits in, probabilities out. Encoder and decoder therefore share one model implementation.
- `build/evs.js tmpl variants.js` scores string-replacement variants of a template by exact total size.
- Note that trace mode removes the renormalization code. Always run `verifier.js` on a built entry, because the trace cannot catch e.g. an undeclared `X`.

## Prior art (strategy only)

The leaderboard entries were consulted only for their general approach:

- porygon by Josep del Rio: previous-word delta (drop count + suffix), bitwise CM over a 6-bit symbol alphabet, rANS.
- Hasegawa Sayuri's notes: prefix-delta, Huffman, an implicit pointer for the special characters.

This entry uses a different representation (trie DFS with explicit E/M/L decisions) and its own model and coder. No code was taken from them.
