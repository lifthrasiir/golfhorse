# golf.horse pokemon entry

- `entry.js` — the submission, **2,833 bytes** (463 code + 2,370 data). The payload is a comment holding raw 7-bit bytes (NUL/CR included), so upload the file as-is.
- `entry.tmpl.js` — the same decoder with `DATA` in place of the payload (= `build/v17.tmpl.js`).
- `build/build.js` — encoder: `node build/build.js entry.tmpl.js entry.js` (<1 s).
- `verifier.js` — copy of gh-verifier-lite: `node verifier.js pokemon.txt entry.js`.

## Representation

The word set as a DFS over a prefix trie (same skeleton as `../ten-hundred` and `../wordlist.asc`), over a 34-symbol alphabet. The alphabet is the 26 letters plus `. é'-2♀♂`. Each node is coded in three kinds of binary decisions:

- `E`: is this prefix a word? This is asked at every node, the root included.
- `M`: is there another child? The key holds E and whether this would be the first child. It is always asked, even when a child is implied. The model learns those cases almost for free, and skipping the condition saves code.
- `L`: unary over the alphabet, starting after the previous child: "is it this symbol?" The last symbol is asked too, for the same reason.

The alphabet order `eaoiuyrlhnwdtgsfmbpkcqzvx.j é'-2♀♂` was found by local search against the real decoder (`build/ordsearch.js`).

## Model

Every decision mixes 5 count-based inputs. Each input is ln((n1+¼)/(n0+¼)), stored as `4n+1` counts in properties of `g` itself. The contexts, each combined with the decision key, are:

- order 0–3 path suffixes, written `j+s.slice(L-j)`;
- the depth, as index `-L`, where `s.slice(2L)` is always empty.

The mixer weights (initially .3, learning rate 1/70) are selected by decision kind × min(depth, 6). The mixer is computed in product form, p = 1/(1+Π r_j^w_j) with r = (n0+¼)/(n1+¼). That avoids `Math.exp` entirely; `Math.log` is needed only for the weight gradient. This is algebraically the same as an adaptive counter with step 1/(n+½) inside a logistic mixer, just shorter.

Things that were tried and did not pay for their bytes on this small list (721 words):

- order 4–6;
- previous-word (column) contexts;
- previous-sibling contexts;
- first letter;
- a vowel/consonant pattern;
- a second weight set;
- an APM/SSE stage.

## Coding

- A binary range coder with 128 digits per char reads the payload back via `(g+0)`. It renormalizes in a single step (`R<9e6&&(...)`), so the whole model function is one expression.
- The trailing `*/00` of the source doubles as the last digits.
- `X` is initialized by the top call `F(X='')` (`''<<7` is 0).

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
