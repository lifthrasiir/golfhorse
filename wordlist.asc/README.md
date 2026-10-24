# golf.horse wordlist.asc entry

- `entry.js` — the submission, **87,873 bytes** (1,460 code + 86,413 data). The payload is a comment holding raw 7-bit bytes (NUL/CR included, plus 5 U+00AF escapes), so upload the file as-is.
- `entry.tmpl.js` — the same decoder with `DATA` in place of the payload (= `build/v6.tmpl.js`).
- `build/build.js` — encoder: `node --max-old-space-size=4000 build/build.js entry.tmpl.js entry.js` (~25 s).
- `verifier.js` — copy of gh-verifier-lite: `node verifier.js wordlist.asc entry.js` (~5.5 s, ~0.97 GB peak RSS here; v5 took ~23 s and timed out on the golf.horse server).

## Representation

The word set as a DFS over a prefix trie (same skeleton as `../ten-hundred`). Every node is coded in three kinds of binary decisions:

- `E`: is this prefix a word? A leaf is always a word, so when E=0 "has a child" is implied.
- `M`: is there another child? The key holds E and whether this is the first child.
- `L`: unary over the alphabet, starting after the previous child: "is it this letter?" The last letter is implied.

The alphabet order `seiarntloudygcmpbhfvkwzxjq` was found by local search. It matters because the unary codes are cheaper when likely letters come early.

## Model

Each decision is predicted by logistic mixing of 24 adaptive bit counters. The counters are hashed into a single 2^27-slot `Float32Array`. Each counter has an adaptive rate `1/(n+1.5)`, with n capped at 250.

Contexts (each combined with the decision key):

- Path suffix of order 0–7 and 9.
- "Suffix since the nearest word ancestor": the letters after the longest proper prefix that is itself a word. This includes a variant with 1–2 stem letters and a variant for the second-nearest ancestor. This is the morphology channel: `-s`, `-ed`, `-ing`, `-ness` and so on.
- The previous sibling's letter. Most contexts include it.
- The previous output word: its letters at and after the current depth, and its last letters.
- Depth, the depth of the nearest word ancestor, and a vowel/consonant pattern.
- The suffixes of the last 3 words already emitted under the current node (the "family" so far).

The mixer output is a sum of 10 weight vectors. Each vector is selected by a small context: the key, depth, suffix-since-word length, last 1–3 letters, previous sibling, and the previous word's next letter. These selectors gave about 3 KB on their own.

There is no APM stage: v5 had two, but they saved less (167 B of data) than their code cost (244 B).

## Coding

- A binary range coder with 128 digits per char reads the payload back via `g+0`.
- The trailing `*/00` of the source doubles as the last digits.
- A `/` that would follow `*` (which would close the comment) is written as U+00AF instead. The decoder masks every char with `&127`.

## Speed

The golf.horse limit is 100 s on a machine several times slower than the one used here, so v6 trades a few bytes for speed (v5 → v6: 22.4 s → 5.5 s). v6 passed on the server. The changes:

- Every variable is an implicit global, and hot float globals are boxed on every write. The variables of `G` and `A` are therefore extra arrow parameters, i.e. locals. This alone halved the runtime.
- The 24 context strings depend only on the node state, not on the decision key. Their hashes are cached in `H` and reset only after an emission or a returning child. The key is hashed in afterwards (about 3.1 decisions per recompute).
- The family context takes the last 3 words before restricting to the current node (`O.slice(-3).slice(r-O.length||9)`), instead of copying every word emitted under the node first. `r` is undefined during `E`, so v5 copied the whole output list on every `E` decision.
- The mixer loops are plain `for` loops instead of nested `map`s.

`build/v7.tmpl.js` is a spare for a stricter limit: 87,947 bytes, ~3.8 s. It caches the mixer selector hashes the same way and keeps their weights in a hashed 2^20-slot `Float32Array` instead of `Z`. It also seeds the hash with the context index (`A(c+'',j<<8)`) and shortens the `M` key to `'M'+(e+2*!k)` (e.g. `Mfalsetrue` before).

## Workflow

- `exp/h1.js` builds the true decision sequence from the word list.
- `exp/cm2.js` + `exp/c5.js` form a fast parametric harness used for context, selector and order search (`greedy2.sh`, `ordsearch.sh`; the logs are kept).
- `build/lib.js` runs the decoder template in trace mode: true bits in, probabilities out. Encoder and decoder therefore share one model implementation by construction.

## Prior art (strategy only)

The top entries (roller_v6 by Josep del Rio, contraband by dwrensha, Hasegawa Sayuri's notes) were consulted only for their general approach. They model a delete-suffix/append edit stream with bitwise CM, high-order hashed contexts, a column context from the previous word, and APMs. This entry uses a different representation (trie DFS with explicit E/M/L decisions) and its own contexts. No code was taken from them.
