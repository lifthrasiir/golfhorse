# golf.horse wordle entry

- `entry.js` — the submission, **10,301 bytes** (587 code + 9,714 data). The payload is a comment that holds raw 1-byte chars (NUL/CR included) and 2-byte UTF-8 chars, so upload the file as-is.
- `entry.tmpl.js` — the same decoder with `DATA` in place of the payload. (`build/mk.js` still emits the older v7 layout; the current template was golfed from that output by hand, and its T string is in the new flag-first digit order.)
- `build/mk.js` — generates a decoder template from a feature list: `node build/mk.js <feats> out.tmpl.js '<json opts>'`.
- `build/build.js` — encoder: `node build/build.js entry.tmpl.js entry.js` (~5 s).
- `verifier.js` — copy of gh-verifier-lite: `node verifier.js wordle.txt entry.js` (~6 s, ~300 MB).

The list is 12,947 five-letter words and may be printed in any order, so it is a set.

## Representation

The word set is coded as a DFS over the prefix trie. Every node asks one binary question per letter of the alphabet `Y`: "is this letter a child?" (a 26-bit child bitmap). Depth 5 is always a word, so no end-of-word flags are needed. Tries over other position orders were measured (`exp/perm.js`); the forward order is within 30 B of the best one and needs no unscrambling code.

## Model

Each bit is predicted by logistic mixing of N count-based inputs, in product form p = 1/(1+Π r_j^w_j) with r = (n0+a0)/(n1+a1). Counts are stored as `inc·n` (inc 6), with the asymmetric prior written in directly (`-~g[e+0]/(~~g[e+1]+.2)`). The asymmetric prior matters: the zero side of a bitmap is far more common, and a symmetric or offset prior costs 80–850 B.

The contexts all come from one family, and each is packed into a single char of the `T` string: `(c+243).toString(3)` is a letter digit + a flag digit + 4 position digits. (The flag is the most significant of the five because that puts more of the chars below 128, so they take 1 byte in UTF-8.)

- Each known position is either the exact letter (2), its vowel class (1, with `aeiouy` as vowels: the first 6 letters of `Y`), or ignored (0), via `[,Y.search(x)<6,x][digit]`. The positions are joined with `[...s].map(...)` coercion, so an ignored position becomes an empty field between commas. Depths 0 and 1 therefore share a key when every position is ignored, and all other depths stay distinct. Measured: slightly better than keeping the depth.
- The flag adds the previous child letter (1) or the number of children so far (2), which is no longer capped.
- The leading digit is `1` for chars below 243, which key on the candidate letter `c` as usual, and `2` for chars 243–485, which leave `c` out (`[,c][d[0]]`, `undefined` takes its place). A context without `c` counts how many of the letters tried so far at this pattern were children: it measures how productive the node is, which no letter-keyed context sees. The exact-prefix one (`02222`) alone was worth 32 B of data for 2 B of `T` and 9 B of code. Three are used (`02222`, `02210`, `21022`).

The original 24 features came from greedy add/remove/swap search over the whole 243-member family, using an exact fast replica of the decoder model. The first selection was greedy forward selection (`exp/greedy.js`, logs `exp/g2.log`, `exp/g3.log`). Mixer weights are selected by depth × (first child or not), `[s.length,!k]`; this beat depth × min(k,2) by about 1 B of data and saves 4 B of code. Counter and mixer constants were tuned by coordinate descent (`exp/tune.js`) and rechecked after each model change. The sibling order `uoaieynsbdrltcfmphxwgkzjvq` came from a fresh swap/move local search under the current model. It keeps the six vowel-class letters first and was worth about 30 B over the old order. In the 2026-11-26 round, greedy add/remove over both the letter-keyed and the letter-free families (`exp/b/greedy2.js`, objective data + `T` bytes) added the three letter-free contexts and dropped two old ones (25 in all). One parallel steepest-descent step on the sibling order (`exp/b/ys3.js`) then gave `uoaieysbdrnltcfmphxwgkzjvq` (−3.6 B), and the mixer rate went from 800 to 900 (−1.3 B).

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
- dual-prior inputs;
- count decay (multiplying the opposite count on update): +76 to +420 B;
- a separate increment for 1-bits: −3 B of data for +4 B of code;
- `with(Math)`: +5 B, since `Math.` appears only once;
- RegPack 5.0.1, and any packer stub: the code has too few repeats to pay for a stub;
- level-order (BFS) traversal: same cost as DFS with the same contexts, and it makes the complete lower levels available, but contexts on them (is `s` minus one letter plus `c` a prefix, sibling count, substitution neighbours, ...) gained ≤ 50 B of data for ~30 B of loop code plus their own code (`exp/b/bfs.js`). The DFS-visible parts of the same contexts were worth ≤ 6 B;
- coding the child count first and then the children given it: naively (+365 B), and with exact conditioning by elementary symmetric polynomials of the letter odds (`exp/b/esp.js`, about the current cost before tuning, but ~+200 B of decoder);
- learning rate proportional to depth+1: −11 B of data for +10 B of code;
- per-depth priors and increments, rate annealing, a bias input, other weight-set selectors: ≤ 2 B, or negative.

Unless a figure is given, each of these was worth ≤ 15 B, or negative.

## Coding: base 141 in UTF-8

A 1-byte char holds 128 values, but a 2-byte char (U+0080–U+07FF) holds 1920. The payload is read as base-141 digits:

- a char `c < 128` is the digit `c`;
- a 2-byte char is the digit pair `c + 17920 = d1·141 + d2` with `d1 ∈ [128,141)`.

Every digit sequence packs this way, at exactly log2(141) = 7.14 bits per byte, versus 7 for plain 7-bit packing. That is worth about 200 B here.

The payload is expanded to a digit array once (`U=[...g+0].flatMap(...)`), and the decoder is then an ordinary base-141 range decoder. This matters. A first version read both digits of a 2-byte char in one renormalization (`R*=141²`). That put each 2-byte region on a finer scale than the neighbouring 1-byte regions, so the decision thresholds were quantized differently on either side of every unit boundary. The set of code values decoding to the target could then be empty, and the search encoder dead-ended after ~1800 decisions.

Further details:

- `R=i=5` initializes the range to 5. The first unit is wasted (2.3 bits), but it saves 4 code bytes. The decoder starts with X=0, so the code value must lie in the bottom 1/5 of that range. Some model variants cannot be encoded for that reason. Example: w0 .03 instead of .04 would save about 1.2 B, but it has no valid encoding. `build.js` now checks this (`V < B^D`) before its self-check.
- `X` is initialized in the top-level call `F(X='')`, because `''*141` is 0.
- Renormalization is a single step inside the per-input map, so it runs N times per decision and acts as a loop.
- The trailing `*/00` of `g+0` doubles as the last digits. The encoder tries thresholds until the payload contains no `*/`.

## Workflow

- `exp/cm.js` / `exp/cm2.js` form the fast parametric harness. It reproduces the decoder's cost to 0.1 B.
- `build/lib.js` runs a template in trace mode: true bits in, probabilities out. Encoder and decoder therefore share one model implementation.
- `build/evs.js tmpl variants.js` scores template variants by exact size.
- `exp/w/`: the exact fast replica of the current decoder model (`fast.js`, about 0.2 s per evaluation; `fast2.js` adds decay and increment options), the feature greedy search (`fg.js`), the sibling-order search (`ys.js`), and the intermediate templates and logs of the 2026-10-25 round. Final micro-golf: `p=1/(1+t)` → `p=1/++t` (−2).
- `exp/b/`: the 2026-11-26 round. `bfs.js` is a fast replica in level order with optional lower-level contexts and letter-free contexts; `greedy2.js`, `ys3.js` and `pool1.js` are the searches on it; `mkn.js` and `sub.js` build and trace template variants. Micro-golf: `{a;g[e+=+b]=…}` → `g[a,e+=+b]=…` (−2), `>127` → `>>7` (−1). (`w=g[[s.length,!k]]||=…` would save 6 more, but golf.horse runs an old Node without logical assignment.)

## Prior art (strategy only)

The leaderboard entries were consulted only for their general approach. luke_g's zymic write-ups describe a prefix trie with a 26-bit child bitmap, count contexts (position, letter, children so far, last 1–3 letters, vowel/consonant patterns) with fixed tuned weights, and a base-138 digit packing into JS strings. The fable (dwrensha) source was not read. In the 2026-11-26 round, the RegPacked adieu_v5 source (Josep del Rio, the only one of his wordle entries published) was unpacked as data and read for its strategy: it codes each node's child count first and then the children given the count via elementary symmetric polynomials of per-letter odds, with fixed weights. That idea was tried (see above) and is not used. This entry has its own context family, adaptive mixer, base-141 digit expansion and encoder. No code was taken from any of them.
