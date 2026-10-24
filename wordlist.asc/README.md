# golf.horse wordlist.asc entry

- `entry.js` — the submission, **87,941 bytes** (1,645 code + 86,296 data). The payload is a comment holding raw 7-bit bytes (NUL/CR included, plus 6 U+00AF escapes), so upload the file as-is.
- `entry.tmpl.js` — the same decoder with `DATA` in place of the payload (= `build/v5.tmpl.js`).
- `build/build.js` — encoder: `node --max-old-space-size=4000 build/build.js entry.tmpl.js entry.js` (~25 s).
- `verifier.js` — copy of gh-verifier-lite: `node verifier.js wordlist.asc entry.js` (~23 s, ~1.05 GB peak RSS here).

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

The mixer output then goes through 2 interpolated APMs (keyed by the decision key, with and without the last letter). They are averaged 50/50 with the mixer.

## Coding

- A binary range coder with 128 digits per char reads the payload back via `g+0`.
- The trailing `*/00` of the source doubles as the last digits.
- A `/` that would follow `*` (which would close the comment) is written as U+00AF instead. The decoder masks every char with `&127`.

## Workflow

- `exp/h1.js` builds the true decision sequence from the word list.
- `exp/cm2.js` + `exp/c5.js` form a fast parametric harness used for context, selector and order search (`greedy2.sh`, `ordsearch.sh`; the logs are kept).
- `build/lib.js` runs the decoder template in trace mode: true bits in, probabilities out. Encoder and decoder therefore share one model implementation by construction.

## Prior art (strategy only)

The top entries (roller_v6 by Josep del Rio, contraband by dwrensha, Hasegawa Sayuri's notes) were consulted only for their general approach. They model a delete-suffix/append edit stream with bitwise CM, high-order hashed contexts, a column context from the previous word, and APMs. This entry uses a different representation (trie DFS with explicit E/M/L decisions) and its own contexts. No code was taken from them.
