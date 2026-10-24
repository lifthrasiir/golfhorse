# golf.horse wordle entry

- `entry.js` — the submission, **10,427 bytes** (614 code + 9,813 data). The payload is a comment that holds raw 1-byte chars (NUL/CR included) and 2-byte UTF-8 chars, so upload the file as-is.
- `entry.tmpl.js` — the same decoder with `DATA` in place of the payload (= `build/v7.tmpl.js`).
- `build/mk.js` — generates a decoder template from a feature list: `node build/mk.js <feats> out.tmpl.js '<json opts>'`.
- `build/build.js` — encoder: `node build/build.js entry.tmpl.js entry.js` (~5 s).
- `verifier.js` — copy of gh-verifier-lite: `node verifier.js wordle.txt entry.js` (~6 s, ~300 MB).

The list is 12,947 five-letter words and may be printed in any order, so it is a set.

## Representation

The word set is coded as a DFS over the prefix trie. Every node asks one binary question per letter of the alphabet `Y`: "is this letter a child?" (a 26-bit child bitmap). Depth 5 is always a word, so no end-of-word flags are needed. Tries over other position orders were measured (`exp/perm.js`); the forward order is within 30 B of the best one and needs no unscrambling code.

## Model

Each bit is predicted by logistic mixing of N count-based inputs, in product form p = 1/(1+Π r_j^w_j) with r = (n0+a0)/(n1+a1). Counts are stored as `inc·n`, with the asymmetric prior written in directly (`-~g[k0]/(~~g[k1]+pri)`). The asymmetric prior matters: the zero side of a bitmap is far more common, and a symmetric or offset prior costs 80–850 B.

The contexts all come from one family, and each is packed into a single char of the `T` string: `(c+243).toString(3)` is `1` + 4 position digits + a flag digit.

- Each known position is either the exact letter (2), its vowel class (1, with `aeiouy` as vowels: the first 6 letters of `Y`), or ignored (0). The ignored positions still keep their place, so the depth is part of every key.
- The flag adds the previous child letter (1) or the number of children so far, capped at 3 (2).

The features were picked by greedy forward selection over the 162-member family (`exp/greedy.js`, logs `exp/g2.log`, `exp/g3.log`). Mixer weights are selected by depth × min(children so far, 2). Counter and mixer constants were tuned by coordinate descent (`exp/tune.js`). The sibling order `eaoiuysbrltndcpmhgkfwjvzxq` came from a local search (`exp/ordsearch.js`) that keeps the six vowel-class letters first.

Things that were measured and did not pay for their bytes:

- finer letter classes (3–4 groups found by local search);
- sibling-set contexts;
- depth-independent n-grams;
- unary child coding instead of the bitmap;
- learned state maps instead of the count formula;
- confidence-bucketed weights;
- summed weight sets;
- a 2-layer mixer;
- an APM;
- tuned initial weights;
- dual-prior inputs.

All of these were worth ≤ 15 B, or negative.

## Coding: base 141 in UTF-8

A 1-byte char holds 128 values, but a 2-byte char (U+0080–U+07FF) holds 1920. The payload is read as base-141 digits:

- a char `c < 128` is the digit `c`;
- a 2-byte char is the digit pair `c + 17920 = d1·141 + d2` with `d1 ∈ [128,141)`.

Every digit sequence packs this way, at exactly log2(141) = 7.14 bits per byte, versus 7 for plain 7-bit packing. That is worth about 200 B here.

The payload is expanded to a digit array once (`U=[...g+0].flatMap(...)`), and the decoder is then an ordinary base-141 range decoder. This matters. A first version read both digits of a 2-byte char in one renormalization (`R*=141²`). That put each 2-byte region on a finer scale than the neighbouring 1-byte regions, so the decision thresholds were quantized differently on either side of every unit boundary. The set of code values decoding to the target could then be empty, and the search encoder dead-ended after ~1800 decisions.

Further details:

- `R=i=5` initializes the range to 5. The first unit is wasted (2.3 bits), but it saves 4 code bytes.
- Renormalization is a single step inside the per-input map, so it runs N times per decision and acts as a loop.
- The trailing `*/00` of `g+0` doubles as the last digits. The encoder tries thresholds until the payload contains no `*/`.

## Workflow

- `exp/cm.js` / `exp/cm2.js` form the fast parametric harness. It reproduces the decoder's cost to 0.1 B.
- `build/lib.js` runs a template in trace mode: true bits in, probabilities out. Encoder and decoder therefore share one model implementation.
- `build/evs.js tmpl variants.js` scores template variants by exact size.

## Prior art (strategy only)

The leaderboard entries were consulted only for their general approach. luke_g's zymic write-ups describe a prefix trie with a 26-bit child bitmap, count contexts (position, letter, children so far, last 1–3 letters, vowel/consonant patterns) with fixed tuned weights, and a base-138 digit packing into JS strings. The adieu (Josep del Rio) and fable (dwrensha) sources were not read. This entry has its own context family, adaptive mixer, base-141 digit expansion and encoder. No code was taken from any of them.
