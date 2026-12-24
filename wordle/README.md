# golf.horse wordle entry

- `entry.js` — the submission, **9,857 bytes** (591 code incl. the `T`/`P` tables + 9,266 payload). The payload is a comment that holds raw 1-byte chars (NUL/CR included), 64 raw `0xFF` bytes (invalid UTF-8, read as U+FFFD) and 2- and 3-byte UTF-8 chars (some from the private-use area), so upload the file as-is, byte for byte.
- `entry.tmpl.js` — the same decoder with `DATA` in place of the payload; `build/lib.js` cannot trace it. Rebuild from this directory: `node exp/v/mkr.js exp/v/w9857.json out 1` (writes `out.js`/`out.tmpl.js`, identical to `entry.js`/`entry.tmpl.js`, and runs the verifier).
- `exp/v/int9859.js` — a verified 9,859 B fallback with integer range arithmetic, in case the server's `**` ever breaks the real-valued one.
- `build/build.js` — encoder for templates with the canonical identifiers: `node build/build.js tmpl.js out.js`. It handles radix 144 and radix 145 (`-~y%65534`), `|K` and `^K` rounding, the deferred `h=h/B|0||…` renormalization, and writes U+FFFD as the single byte `0xFF`. It still rebuilds the 9,893 entry (`git show HEAD~1:wordle/entry.tmpl.js`) byte for byte.
- `verifier.js` — copy of gh-verifier-lite: `node verifier.js wordle.txt entry.js` (~8 s, ~260 MB).

The list is 12,947 five-letter words and may be printed in any order, so it is a set.

## Representation

The word set is coded as a DFS over the prefix trie. Every node asks one binary question per letter of the alphabet `Y`: "is this letter a child?" (a 26-bit child bitmap). Depth 5 is always a word, so no end-of-word flags are needed. Tries over other position orders were measured (`exp/perm.js`); the forward order is within 30 B of the best one and needs no unscrambling code.

## Model

Each bit is predicted by logistic mixing of N count-based inputs, in product form p = 1/(1+Π r_j^w_j) with r = (I·n0+a0)/(n1+a1), where n0 and n1 are plain occurrence counts. The asymmetric prior matters: the zero side of a bitmap is far more common, and a symmetric or offset prior costs 80–850 B.

**Per-context count parameters** (2026-11-26, second round). Until then every context shared one prior and one increment. Giving each context its own zero-count weight `I` and one-side prior `a1` was worth about 130 B of data. They come from one 1-byte char `z` per context in the string `P`: `I = 2**(2-z%11)` (4 down to 1/256) and `a1 = 3**(5-z/11)` (243 down to about 1/1000; the division is not truncated, so `z%11` also nudges `a1`, which the search simply takes into account). `a0` stays a constant (.2). The optimal values spread over 3 to 5 decades, and some contexts end up as something other than a probability estimate: with a huge `a1` the input is close to the log of how often the context was seen. Measured with continuous parameters (`exp/c/pf2.js`): `I`+`a1` −135 B, `a0`+`a1` −115 B, `a0`+`I` −97 B, all three −151 B; a 3-parameter byte (5 levels each) was only 3 B better than this 2-parameter byte and costs 7 B more code. A per-context input exponent (−29 B continuous) or initial weight and rate (−40 B) would need a second byte per context and were left out.

The contexts all come from one family, and each is packed into a single char of the `T` string. Since 2026-11-27 the candidate letter, the flags and the positions are all handled by one map, and since 2026-11-29 it reads the char code's base-3 digits least significant first: `[q,k,c,...s].map((x,i)=>[x,Y.search(x)<6][e[C]()/3**i%3|0])` turns digit `i` into the exact value (0), its vowel class (1, with `aeiouy` as vowels: the first 6 letters of `Y`) or nothing (2, `undefined`). The elements are the previous child letter `q`, the number of children so far `k`, the candidate letter `c` and the known positions. An ignored element becomes an empty field between commas, so depths 0 and 1 share a key when every position is ignored, and all other depths stay distinct. The char code is the 7-digit number itself, with no offset. (Until 2026-11-29 the digits were read most significant first from `(e[C]()+2309).toString(3)`, with the order `[,c,q,k,...s]`: the hole met the leading digit, always 1, and the offset 122 made `T` shortest. Of all element orders and digit-to-meaning maps, `q,k,c` least significant first with this map is the one that ties that `T` size, 54 B, without an offset (`exp/e/tl.js`); it is 12 B shorter in code.) Compared with the layout before 2026-11-27 (a letter digit, a flag digit and 4 position digits, read by `[...s].map(...)+[,c][d[0]]+[,q,k][d[1]]`), the folded map is shorter in code and longer in `T` (most chars now take 2 bytes). It also makes contexts possible that the old layout could not express: the class of `c` and of `q`, and `q` and `k` together. The 2026-11-27 re-search used the class of `c` (below).

- A context without `c` counts how many of the letters tried so far at this pattern were children: it measures how productive the node is, which no letter-keyed context sees. The exact-prefix one alone was worth 32 B of data for 2 B of `T` and 9 B of code (2026-11-26).
- `k` keys on the exact count, which is not capped. Its class digit is a constant (`Y.search` of a number is -1), so it acts like "ignored".

The original 24 features came from greedy add/remove/swap search over the whole 243-member family, using an exact fast replica of the decoder model. The first selection was greedy forward selection (`exp/greedy.js`, logs `exp/g2.log`, `exp/g3.log`). Mixer weights are selected by depth × (first child or not), `[s.length,!k]`; this beat depth × min(k,2) by about 1 B of data and saves 4 B of code. Counter and mixer constants were tuned by coordinate descent (`exp/tune.js`) and rechecked after each model change. The sibling order `uoaieynsbdrltcfmphxwgkzjvq` came from a fresh swap/move local search under the current model. It keeps the six vowel-class letters first and was worth about 30 B over the old order. In the first 2026-11-26 round, greedy add/remove over both the letter-keyed and the letter-free families (`exp/b/greedy2.js`, objective data + `T` bytes) added the three letter-free contexts and dropped two old ones (25 in all). One parallel steepest-descent step on the sibling order (`exp/b/ys3.js`) then gave `uoaieysbdrnltcfmphxwgkzjvq` (−3.6 B), and the mixer rate went from 800 to 900 (−1.3 B).

In the second 2026-11-26 round the contexts, their parameter bytes and the sibling order were searched jointly (`exp/c/jo.js`, `exp/c/ys.js`, objective data + `T` + `P` bytes): add a context with the best of all 124 parameter bytes, drop one, retune the bytes, redo the order, repeat. The result has 30 contexts (it dropped the three exact-prefix letter contexts, which never repeat and were only constant inputs), the order `uioeaywsfhdrnbltcmpgkzjvxq`, a0 .2 and mixer rate 800.

In the 2026-11-27 round (`exp/d/`) the same joint search was rerun over the folded family (`exp/d/jo3.js`, all 2187 digit strings, objective data + `T` + `P` bytes). It also tries changing one digit of an existing context. It made 10 one-digit changes, added two contexts and dropped two, ending at 30 contexts. The two added contexts (`1211100`, `1211012`; digits `c q k p0 p1 p2 p3`) key on the class of `c` rather than the letter, with mixed class/exact positions. The order search (`exp/d/ys3.js`) found no better order. Mixer rate 800 → 650 (−2 B with the new contexts); a0 and the initial weight are still optimal. A second search pass from that state, with more preset parameter bytes, found nothing. Micro-golf: the ratio, not its log, is stored per input (`t*=(g[j]=…)**w[j]`, with `Math.log(g[j])` in the update): −2.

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
- per-depth priors and increments, rate annealing, a bias input, other weight-set selectors: ≤ 2 B, or negative;
- other position orders with the features re-selected (`exp/c/perm.js`): the reversed trie stays near +250 B, the best other order starts at +95 B;
- mixer update rules (Adagrad, normalized LMS, decaying rate) and finer weight sets (depth × min(k,2), × class of the letter, ...): +10 to +200 B (`exp/c/x.js`);
- new context kinds, measured with per-context parameters in place: the class of the candidate letter instead of the letter, the parent's previous child letter, "this position equals the candidate" (`exp/c/m2.js`). With shared constants single additions looked like −10 to −20 B each, but with tuned parameters the best was −6 B and the next −1 B, for about 23 B of decoder and `T` bytes. First child letter, last printed word, sibling-subtree sizes and repeated-letter counts were in the same range before tuning and need more code;
- per-weight-set learning rate and initial weight: −11 B of data;
- the vowel class decoupled from the sibling order (class fixed to `aeiouy`, +4 B of code): no single swap or move improves the order.

- per-weight-set adaptive mixer rate `1/lr + 1/(c0+c1·n)` (it paid off for wordlist.asc): −11 B of data, ~+22 B of code; with finer weight sets (depth × letter, × class, × last letter, × min(k,5)) it is still +5 to +300 B (`exp/d/r.js`, `exp/d/j1.js`);
- children-first DFS (all bits of a node before recursing, so the parent's whole child set is known): each added context (parent's child count, siblings left, next sibling, sibling set) is worth ≤ 7 B (`exp/d/add.js`), against ~20 B of loop code;
- the folded layout with `k` as the leading element, fixed to "ignored" (no hole, 6-digit codes): `T` −4 B, but losing the two `k` contexts costs +30 B of data;
- `T.map((e,j)=>.04)` in place of `T.map(_=>.04)` (repetition for a packer): there is no packer, so it is +4 B.

Unless a figure is given, each of these was worth ≤ 15 B, or negative.

## Coding: base 144 in UTF-8

(Since 2026-12-09 the radix is 145, with one more 1-byte char: see that round. The rest of this section describes base 144, and the structure is unchanged.)

A 1-byte char holds 128 values, a 2-byte char (U+0080–U+07FF) 1920, and a 3-byte char 61440 (surrogates excluded). The best radix x for a mix of them solves 128/x + 1920/x² + 61440/x³ = 1, x ≈ 144.3. The payload is read as base-144 digits, exactly one digit per byte: 7.17 bits per byte, versus 7.14 for base 141 with 1- and 2-byte chars only (the previous version, 41 B more) and 7 for plain 7-bit packing.

Each char stands for a number `v` in bijective base 144, and its digits are read least significant first:

- a 1-byte or 2-byte char `c` is `v = c+17`: one digit 16–143, or two digits whose top digit is 0–12, or 13 with a low digit below 48;
- a 3-byte char is `v = c%57344 + 297361`: three digits with top digit 14 or 15, or 13 with a middle digit of 48 or more. The chars used are U+0800–U+D7FF and U+E000–U+E7FF; the `%57344` folds the second range onto the 2048 values the surrogate gap leaves out, so that exactly 55296 = 384·144 values are covered.

In bijective numeration every number has exactly one digit string and no leading-zero problem, so "extract digits until the number is zero" gives each char the right digit count with one shared offset for 1- and 2-byte chars. Because the digits come out low end first, the code is a complete suffix code rather than a prefix code: the encoder (`build/build.js`) parses its digit list from the end, where the top digit of each char tells its length. Every digit sequence packs, except that the parse can run out one or two digits short at the very start, in which case the encoder tries another threshold.

The decoder never builds a digit array. The renormalization step keeps a pending number `h` and pulls the next char only when it is zero: `h=h||(...charCodeAt(i++)...),X=X*144+--h%144,h=h/144|0`. That is 2 B shorter than the old `flatMap` expansion into base-141 digit pairs. Exact integer digits matter: the standard range encoder is only valid when the decoder's `R` does not depend on the digits. A first version of the old coder read both digits of a 2-byte char in one renormalization (`R*=141²`), which quantized the thresholds differently on either side of every unit boundary and left the search encoder with dead ends.

Further details:

- Since 2026-11-29 (evening) the payload comment sits in `F`'s parameter list, `F=(/*DATA*/s,k=0,q)=>…`, and is read from `F+0`; `R=1;i=3` skips its `(/*`. (Before that it was `g=_=>/*DATA*/0` with `R=1;i=5`.) `R=1;i=5` initializes the range and skips the `_=>/*` of `g+0`. The earlier `R=i=5` is 2 B shorter but needs the code value in the bottom 1/5 of the range (the decoder starts with X=0), which the current model's first decisions rule out. `build.js` tries `R=i=5` first and falls back.
- `X` and `h` are initialized in the top-level call `F(X=h='')`, because `''*144` is 0 and `''` is falsy.
- Renormalization is a single step inside the per-input map, so it runs N times per decision and acts as a loop.
- The code after the comment (the trailing `*/00` of `g+0`, now the rest of `F`'s source) doubles as the last digits. The encoder tries thresholds until the payload contains no `*/`.
- `C="charCodeAt"` with `e[C]()` saves 9 B over three literal calls. Since 2026-11-29 (evening) it is assigned at its first use, `e[C="charCodeAt"]()`.

## Workflow

- `exp/cm.js` / `exp/cm2.js` form the fast parametric harness. It reproduces the decoder's cost to 0.1 B.
- `build/lib.js` runs a template in trace mode: true bits in, probabilities out. Encoder and decoder therefore share one model implementation.
- `build/evs.js tmpl variants.js` scores template variants by exact size.
- `exp/w/`: the exact fast replica of the current decoder model (`fast.js`, about 0.2 s per evaluation; `fast2.js` adds decay and increment options), the feature greedy search (`fg.js`), the sibling-order search (`ys.js`), and the intermediate templates and logs of the 2026-10-25 round. Final micro-golf: `p=1/(1+t)` → `p=1/++t` (−2).
- `exp/f/`: the 2026-11-29 evening round (below). `r.js` is the replica worker with many options (shared counts, update rules, count exponent, tied prior, selectors, `j`/`z`-dependent init weight, prior and rate, weight-set inheritance, previous-bit keys, seen-pattern selectors, bit-history inputs); `pool.js` is its worker pool, `sw.js state v*.js` runs job lists (`v*.js`, logs `v4.out`), `one.js` one evaluation, `zt.js` a Z/lr coordinate retune, `ps.js` the context-order search for the `j`-dependent init, `s2.js` the `exp/e/s.js` joint search on `r.js`. `mkf.js` writes the current template from a state (`final.st.json`). `bs.js`/`mkb.js` are the binary-family search and template (`bin.json`, `bs.log`), `oracle.js` fits static per-set mixer weights, `brk.js` breaks the cost down by depth and bit kind, `dbg.js` finds the first decision where a replica and a template diverge. `f1`–`f4`, `p1`–`p3` `.tmpl.js` are the steps in order.
- `exp/e/`: the 2026-11-29 round. `w.js` is the jo3 replica with per-job `lr`/`a0`/`w0` and `CLS`/`SEL` options; `s.js` is a finer joint search (threshold 0.02, mixer rate included, swaps with the top addition candidates) that went from 9520.7 to 9514.0 (objective) and ended with 29 contexts and rate 578; `mk.js` writes the template, `watch.sh` builds and verifies, `tl.js` computes `T` sizes for the LSB-first layouts. The order search found nothing; the vowel-class size (4–8 letters), `a0`, `w0` and weight sets keyed by the previous child letter or its class were all worse. Micro-golf: `p=1/++t,…y=R*p|0` → `y=R/++t|0` with `(b-1/t)` in the update (−4), `[...Y].map(c=>(…))` → `{for(c of Y)…}` without the outer parens (−4), `b&&(…,k++,q=c)` → `b&&k++|(…)(s+(q=c))` (−2), the LSB-first digit map (−12).
- `exp/d/`: the 2026-11-27 round. `r.js` replicates the current model with mixer options (`sw.js` runs job lists through it). `jo3.js` is the joint search over the folded family and also works as a worker for `ys3.js` (order) and `one.js` (one evaluation). `mk3.js` writes a template from a state, and `watch3.sh` builds and verifies an entry at every change of a state file. `tenc.js`/`tbase.js` compute `T` sizes for element orders and offsets, and `brk.js` breaks the cost down by depth. Depth 4 costs 5,322 B and depth 3 3,468 B of the 9,459 B.
- `exp/t/`: the 2026-12-09 part 2 round (base 145): `steer145.cpp` (steerer; `BASE`, `O3`, `HKMIN`, `VMID` env), `mk145.js` (template, build, verify), `lot.js` (unsteered thresholds × roundings), `kname*.js` (tail names), `js2.cpp`/`core.h` (screens). `run*.sh` are the exact runs (build the binaries first: `clang++ -O3 -march=native -std=c++17 -o steer145 steer145.cpp`, same for `js2`).
- `exp/c/`: the second 2026-11-26 round. `m.js`/`m2.js` are DFS replicas with many more context kinds; `pf*.js` and `q.js` measure continuous and quantized per-context parameters; `jo.js` is the joint context/parameter search, `ys.js` the order search and `mkt.js` writes a template from a search state (`{feats,Z,Y}`). `watch.sh` rebuilds and verifies an entry at every change of a search's state file and keeps the smallest (`best.js`); the final state is `final.st.json`.
- `exp/b/`: the first 2026-11-26 round. `bfs.js` is a fast replica in level order with optional lower-level contexts and letter-free contexts; `greedy2.js`, `ys3.js` and `pool1.js` are the searches on it; `mkn.js` and `sub.js` build and trace template variants. Micro-golf: `{a;g[e+=+b]=…}` → `g[a,e+=+b]=…` (−2), `>127` → `>>7` (−1). (`w=g[[s.length,!k]]||=…` would save 6 more, but golf.horse runs an old Node without logical assignment.)

## 2026-12-24 round, recursive decoder (9,864 → 9,857)

- **One recursive function over the contexts** instead of a map of closures and a second map: `(G=(s,z,e=T[s],…)=>e?(…,t*=…,G(++s),update):a=X<…)(0)`. The updates run as the recursion unwinds, and the end of `T` is the base case. Same decisions, so payloads carry over: −5 (`exp/v/g1.js` converts an `mki.js` build; its result is `int9859.js`).
- **Real-valued `R`**: `a=X<(R/=++t))(0),a||k++|(X+=~R,R*=t-1,…)` is 3 B shorter in code than the integer form, with a payload of 9,266 from a `steerg` run (`w9857.json`). `mkr.js` builds it; use `CODE0=509` for `steerg` totals.
- **Tolerance to `**` differences** (relative noise on every non-trivial `**`, several seeds): the installed form was correct in 5 of 5 runs at 1e-15 to 3e-15 and in 4 of 5 at 1e-14; the integer form passed all 4 runs up to 1e-14. Rounding differences between engines are around 1e-16. The closest rounding margin of `R` is 6.6e-12 relative.
- Lost, as net bytes after a joint anneal over `T`, `P`, order and `w0d` (4–14 minutes, so not proven optima): dropping `/(.)\1/` +4, `A[d+3]==c` instead +3.5, `d||c` → `d` +7, increment `.5**(a*q%8)` +2.2, a second pass over the contexts with other weight keys about +6. Untuned: a summed second weight set −11 to −14 data for 21 or more code, `.2` → `1` +83, `s/99` +126, rate damped by the count +10.
- The state from `exp/t/sa21_k145.json` is still the best known one: 9,356.15 data + table.

## 2026-12-24 round, closure decoder (9,880 → 9,864)

Same decisions, same rounding and same payload as the 9,880 B entry; only the code changed (615 → 599).

- **The first map returns one closure per context**, and the second map is `.map(e=>e(X<y),…)`. The ratio and the weight are locals of the closure (`z` is the callback's unused third argument, `q` and `w` are default parameters), so `F[s]` and the second `F[E+s]` lookup are gone.
- **Count pairs as one array**: `e=F[key]=F[e]||[.9**q*B,.2]`, updated by `e[+a]+=2**(a-a*q%8)`. It replaces both `~~F[…]` reads and `-~F[e]`. With the closures: −9.
- **Weight key** `E=[!k,d=…,s]` as a default parameter, `t=1` moved out: −2. The decision is passed into the closure instead of being stored in `a`: −1.
- **`R-=y=R/++t|5`** leaves `R` as the 0-branch range (−2 on the old decoder; `exp/u/mkf.js` emits it too).
- Counts now accumulate in floating point. Perturbing every non-trivial `**` by a relative 1e-15 to 1e-14 left the output correct in 7 of 7 runs; 1e-13 broke it in the one run made (the 9,880 B decoder passed its one run at 1e-13).
- Time and memory: 36 s against 42 s back to back on a loaded machine, 428 MB against 308 MB.
- **Alternative with real-valued `R`** (598 code): `R/=++t`, `X<R||`, `X+=~R`, `R*=t-1`. `exp/v/steerg.cpp` steers it and `exp/v/mkh.js` builds it; the best total is also 9,864. It needs `R` to agree closely between `**` implementations, so the integer form is installed.
- Lost (ideal data, reference 9,271.8–9,272.1): `P` derived from the context index, about 25 B short after 6-minute anneals (`2**(1-s%5)` 9,393.6 data+`T` against the 9,369–9,372 needed); an extra mixer weight per slot 9,261.2 for +21 code; increments scaled by `|err|**.1` 9,267.8 for +20; zero increment `(t-1)**(a*q%.9)` 9,288.0 for +3; denominator `n*4>>q%8|1` 9,288.2 after one sweep, for about −7 on the old code; storing `ratio**.12` +4.2 for no code.

## 2026-12-24 round (9,890 → 9,880)

- **Longer steering run** (−1): the full `steerx` run on a second machine found payload 9,265 (`w9880.json`: th 9e6, `|5`, offset 294e3, eps .014). Its `total` fields still count the old 617 B code.

- **Shorter decision tail** (−2, last step, same payload): `R-=y=R/++t^3,a=X<y),a?R=y:k++|(X-=y,d?…`. `R-=y=…` reads the old `R`, so afterwards `R` is the 0-branch range. `mkf.js` emits this form; sizes below are from before it. For `steerx`, `CODE0` is therefore 2 lower than written below.

Two bit-identical restructurings (the 9,884 payload is the 9,890 one, byte for byte):

- **One decision tail** (−2, 9,888): the decision is stored in `a`, and both range updates move into the `a?…:…` tail, `a?k++|(R=y,d?F:console.log)(b+(z=c)):(X-=y,R-=y)`, instead of a separate `R=(a=…)?y:(X-=y,R-y)` before it.
- **Chained maps** (−4, 9,884): `x=[..."T"].map(f),a=…,x.map(g)` → `[..."T"].map(f).map(g,a=…)`. The second map's ignored `thisArg` is evaluated after the first map has run and before `g` runs, so `x` is not needed.

Then a re-encoded one:

- **Flipped polarity** (−2 code, +0.6 data untuned; −1 net after steering, 9,883): `a` is now the zero flag and the ones take the upper interval, so the tail is `a?R=y:k++|(X-=y,R-=y,d?F:console.log)(…)`. The ratio is inverted, `(n1+a1)/(n0*I+a0)`. The stream now starts at about .594 in [0,1), which is a letter digit, so the leading payload digits are the source from index 1, `D,J,/*` (`R=i=1;F=(`), and the first of them is a free identifier. Heads are HK4 `s,/*`, HK5 `s,q/*`, HK6 `s,q,/*` and HK7 `s,q,k/*`.

Tools in `exp/u/`:

- `steerx.cpp` is `exp/t/steer145.cpp` for the flipped decoder (`clang++ -O3 -march=native -std=c++17 -pthread`, run from `wordle/`). `mkf.js` turns its wins into templates, traces the unrenamed form and builds with `build/build.js`. The JS trace and the C++ replica agree (9283.0282).
- **Five offsets**: `293e3` to `297e3` have the same length and only move the surrogate hole. The hole is the main reason a stream does not encode (about 1 in 500 does), and earlier rounds only tried `297e3`. The neighbouring holes overlap, so this is worth less than 5×. The 9,883 entry uses `294e3`.
- **Head reuse** (`EXPAND`): swapping or moving late letters of `Y` often leaves the first digits unchanged, so one rare HK6/7 head gives many encoding attempts for +0.4 to +2.6 of data each. 25 heads × 113 orders gave 17,555 encodings and one build at 9,883 or less.
- **HKMIN=7** needs a filter fix, now in `steerx.cpp`: `coarse_rec` rejected identifier digits finer than its tolerance, so HEAD7 was found only through the HEAD6 pattern. Before the fix 1.1M bases gave 0 HEAD7 pairs; with it 200k bases gave 4. HKMIN 5 and 6 keep the old filter: at HKMIN=5 it loses about 1 pair in 8 but runs about twice as fast.
- More steering is worth 1–2 B. From `wordle/`: `CODE0=531 NTH=<cores> NB=3000000 HKMIN=6 NC=30000 EXPAND=3000 XHK=6 XC=2.4 XT=7200 ./steerx exp/t/sa21_k145.json wx.json 1.3`, then `node exp/u/mkf.js wx.json out 5`. `EXPAND` is single-threaded.

Measured and not worth it (objective = data + `T` + `P`, reference 9,368.43):

- Shifted zero counts, `(.2+(F[e+0]*2>>q%8))` (−4 code): 9,388.3 untuned, stuck at 9,375.2 after a partial retune (order moves only); it needs less than 9,372.4 to break even. `F[e+0]>>q%8` (−6 code): 9,441.4 untuned, 9,398.2 partly retuned. Rescaling `P` for multipliers 3, 4, 7, 8, 9 and 16 first: 9,385 to 9,407.
- **No `k` element** (`!k` → `!J`, about −9 code net of one head digit): only 3 of the 30 contexts read `k`, but removing it costs +51 untuned and 9,389.9 after one round of retuning; it needs less than about 9,377.
- **Shorter zero side** (`exp/u/zf.cpp`, descent over `P` only; data, reference 9,282.4): `n0+q%8/10` 9,360, `n0+2**(q%8)/10` 9,356, `n0*(q%8)+.7` 9,350, `n0+.2` 9,375; other starting values of `t` (.3, 4, 9) are worse. The codes save at most about 12 B, so the per-context geometric zero weight stays.

## 2026-12-09 round, part 2 (9,893 → 9,890)

```
R=1;F=(b,/*DATA*/z,k=0)=>{for(c of Y="…")E=!k+[d=b.length-4,t=1],x=[..."T"].map((e,s)=>(…,R<8e6&&(R*=B=145,h=h/B|0||(y=-~(F+0)[C](i++)%65534)+(y>>11?297e3:17),X=X*B+--h%B),q="P"[C](s),…**(F[E+s]=F[E+s]||s/226),e)),R=(a=X<(y=R/++t^6))?y:(X-=y,R-y),x.map((e,s)=>F[F[E+s]-=(a-1/t)*(F[s]**.013-1)/++s,e+=+a]=-~F[e]),a&&k++|(d?F:console.log)(b+(z=c))};F(X=h=i='')
```

- **Base 145 through an invalid byte** (+9 code, −13.4 data): a raw `0xFF` byte reads as U+FFFD. `y=-~(…)[C](i++)%65534` maps U+FFFD to 0 and every other char c to c+1, so there are 129 one-byte values: digits 16–144 in base 145. Two-byte chars cover y 129–2047 (top digit ≤ 12, or 13 with a low digit < 34). Three-byte chars are `y+297e3`; any offset in [292037, 297378] keeps the same 2048-value surrogate hole (3.5 % of the 3-digit range). The ideal payload drops by log(145)/log(144): 9,283.0 → 9,269.6.
  - Platform: the real verifier ([ixchow/gh-verifier](https://github.com/ixchow/gh-verifier) `verifier.cpp`) reads the file in binary and calls `v8::String::NewFromUtf8(…, size)`. In V8 7.0 that runs the Hoehrmann DFA (`src/third_party/utf8-decoder/utf8-decoder.h`), which turns every rejected sequence into U+FFFD. That covers a bad lead byte (`C0`, `C1`, `F5`–`FF`), a lone continuation byte, an overlong form, an encoded surrogate and anything above U+10FFFF. A bad lead byte or lone continuation costs one FFFD per byte, and a truncated prefix one FFFD for the whole prefix. So U+FFFD is the only extra value, and `0xFF` is as good as any other invalid byte. Node's decoder, and so `verifier.js`, agrees. The accepted sigbovik entries (ours, and joseprio's `bison`) already carry a `0xFF`.
  - The new prior constant `.9**q*B` is now 145 (+0.01 data).
- **Base-145 steering** (`exp/t/steer145.cpp`, the radix-general port of `exp/p/steer_h56_v3.cpp`): heads `(s/*`, `(s,/*`, `(s,q/*`, `(s,q,/*` (HK 4–7) with free identifiers, all `|0`–`|9` and `^1`–`^9` roundings and 27 thresholds. With 3M bases (`run_s1.sh`, `s1.log`, ~4 min scan) there were 3,128 HK≤5, 1,221 HK6 and 17 HK7 pairs. They gave 9 encodable builds, the best 9,890 at HK5 (`^6`, `R<8e6`, `w0d=226`, eps .013) and at HK6. A 20k-base run already gave 9,891 at HK4. `exp/t/mk145.js` writes the entry-style template, renames the identifiers for the head (`j→b` and so on), traces the unrenamed template and builds with `build/build.js`.
- `29e4` instead of `297e3` (−1 code) leaves the top 2037 3-digit values without a char as well (hole 7 %). Of 98,956 steered pairs (`run_s2.sh`, `s2.log`) none encoded.
- The runtime: a probe with `b||=4` was rejected on golf.horse as invalid code, so the live V8 is older than 8.5 (no logical assignment). The unmodified `verifier.cpp` compiles against V8 7.0–9.9 (the one-argument `ScriptOrigin` is removed in 10.0), and its README's `branch-heads/7.0` was just "latest stable" in 2018.

The ideas list (`IDEAS.md`, from parallel agents; folded in here and deleted), checked one by one (`exp/t/`: `core.h` adds `TPS`, `T0V`, `FEAT8` 10–14 and `X9=7` to `exp/m/core.h`; `js2.cpp` is `exp/n/js2.cpp` on it; objective = data + `T` + `P` against 9368.42):

- `~~F[e+0]/2**(q%8)+.1` with `t=2` (−2 code; the ratio is exactly the old one / 2, and `t` offsets the bias): 9377.83 after a round (`r_half2.log`), net +7. `t=1`/`3` start worse.
- Free tail name (`*/,k=0`, any of 34 names, `kname.js`, `kname2.js`): every name gives the same size on the 9,893 entry and on a 9,893 HEAD6 candidate.
- 4-byte UTF-8 (surrogate pairs fill the hole only when a high-surrogate triple is followed by a low one): no measurable help to the hole lottery; not implemented.
- HEAD8 `(j,z,k/*`: 52/144 of the HEAD7 rate, and HEAD7 never encoded. Not tried.
- `||=`: not available (above). Base 145 through `0xFF`: done (above).
- Gradient and init forms (`1-F[s]**-.02`, `-.015`, `-.01`, `**.013`, `.017`, `.02`, `s/B`), untuned exact traces: +0.2 to +24.
- Element 8: `/(.).?\1/` (+1 code) 9376.0, `/(.)\1/.test(j+c)||d` (+3) 9370.7, `…||c` (+3) 9373.2, `new Set(j+c).size` +29 untuned, `/(.).*\1/` +23 untuned. 10th element `j[0]` (`X9=7`): −0.02. None pays.
- Cheaper or derived contexts (Cartesian `A×B`, doubled contexts): with the `T`/`P` cost halved (`TPS=.5`, `r_tps.log`) no added context pays, so no cheaper encoding of contexts can.
- Weight sets keyed by `c` or `k` at depth 4, per-depth rates, count decay, BFS, `4,0,1,2,3`, class variants, summed sets, 2-pass conditioning: measured in earlier rounds (below). The shortest 2-pass form found here is still about +50 code for −28 to −37 data.

Next: more base-145 HEAD6 steering, ideally from a state re-annealed with the a1 constant at 145, is worth at most 1–2 B (9,889 needs HK6 at ideal ≤ 9270.0). The leader (9,871) is 19 B away, which needs a new model idea.

## 2026-12-09 round, part 1 (no change, 9,893)

Searched for a larger structural gain, since the leader is at 9,871. Nothing paid for its bytes:

- **Q conditioning (at least one child per node) in JS** (`exp/q/v1.js`, `v2.js`, exact traces): a pre-pass `for(k of[u=1,0])` with `!z&k?F[c]=u*=t/++t:(…)` stores prefix products, and `t*=(1-!k*u/F[c])**.7` conditions while `k==0`. It saves 28.3 B of data (exponent 1) or 36.6 B (exponent .7) for +50 or +56 B of code. Dropping the `!k` weight-set split, which Q might have made redundant, costs +200 B.
- **Online MLP as a mixer input** (`exp/q/nn.cpp`): a one-hidden-layer net (H 16–128) over the position, letter, depth, `k` and previous-child one-hots. It codes 11,700 B on its own, and as a 30th input it saves at most 4.7 B.
- **Hierarchical prior from the partial mix** (`exp/q/pr.cpp`): `a0` and/or `a1` scaled by the running odds `t` of the earlier contexts. It saves at most 0.8 B before a retune.
- **Top-level subtree order** separate from `Y` (`exp/q/top.cpp`): a 400-move hill climb saves 2 B; random orders cost +85 to +140 B.
- **Warm-started mixer weights** (`exp/q/tw.cpp`): rerunning with the weights from the end of a pass costs +24 B. The learning-curve cost lies in the counts, not the mixer.
- **Level-order walk with lower-level and neighbour contexts on the current model** (`exp/r/`, `core.h` with `BFS=1` and `X9=10..18`): the BFS walk alone costs +78 B at the DFS parameters. Neighbour features were tried both as a digit on an existing context (`fs.cpp`) and as one added context (`add.cpp`). The features were: suffix-is-prefix, the longest suffix that is a prefix, deletion neighbours among the lower-level prefixes, known substitution neighbours, and combinations. The best is −4 B of objective, against roughly 30 B of loop code.
- **Bidirectional factorizations**, estimated only: joining the 4-letter prefixes (8,700) with the 4-letter suffixes (6,962) leaves 33,802 candidates for 12,947 words. The 3+3 split leaves 306,178.
- Untested: the encoder could also emit 4-byte UTF-8 chars. Their surrogate halves already decode into the 2,048-value hole of the 3-digit range (`y+29e4` on U+D800–DFFF), so no decoder change is needed. The capacity gain is about 0.0013 bits per byte, roughly 1.7 B.
- **Parent's probability as a context element** (`exp/s/`, `core.h` with `X9=20`, `PPM` quantizer, `pp.txt` from `pp.js`): the node's own `1/t` from its parent decision, taken from a trace of the current template, keys a 10th element. The best quantization (`2·log2 t`) gives −2.0 objective as one added context (`add.cpp`), against about 20 B of code (`F(j+c,t)`, a parameter, `Math.log2`).
- **Comparison with the public adieu_v5 (10,644 B, 2026-10-14)**, read as data only. Its model codes each node's child count first, in unary with its own contexts (parent's child count, vowel pattern, last letters, the node's own log2 probability), then the children given the count by ESP. It uses fixed exponent weights, count decay `.985` and base-141 digits, with 871 B of RegPacked code. Its ideal data is 8,722.6 B. The 2026-10-24 entry here had 8,758 B of data with 614 B of code, and the current model has 8,319.8 B (`exp/s/mine.js` gives per-node costs). So in October it had about 250 B of code slack and none of the adaptive-mixer, per-context-parameter or base-144 gains, while its data was already 35 B better.
  - Its model still codes 5,285 of the 11,784 nodes more cheaply than the current one. A fixed node-level mixture `P = .7·P_here + .3·P_adieu` would cost 8,204.3 B (−115). Mixtures with this entry's own older models (2026-11-26 to 2026-12-04, up to 158 B worse alone) gain only 36–39 B. That leaves about 75 B of information specific to the count-first structure. Without decay, or without the parent-count and parent-probability count contexts, the mixture still gains −95 to −106 B. In its framework the explicit count model costs 2,443 B, against 3,075 B for the count distribution implied by the ESP letter odds.
  - **Count-first ESP on this entry's model** (`exp/s/core.h` with `ESP=1`; `eve.cpp` evaluates, `js2.cpp` is `exp/n/js2.cpp` on this core). Each node gets unary count rows (`n>m`), then 26 letter rows coded given `n` by the Poisson-binomial recursion. Count and letter rows share the context list and are kept apart in the keys. On letter rows `k` is `n`; on count rows it is `m`. `q` is the parent's `n`. Letter rows read the counts at node start, and their updates wait until the node's end (without that, later letters' counters already hold earlier letters' bits, a leak the search exploited at once). Letter weights use the exact gradient `b − P(b=1 | n)` from forward/backward tables (`LUP=2`). The independent-letter gradient (`LUP=0`) costs +138, the sequential conditional one diverges, and depth-only weight sets (`ESK=1`) are best. With the bitmap's state it starts at data 9,482.8 (+200). Two rounds of joint search (`esp1.log`, `esp1.json`) bring it to data 9,331.9 (count rows 2,598, letters 6,734) and objective 9,417.9, still +49.5 over the bitmap's 9,368.4, with about 10 per round left to gain. The JS would need roughly 200 B more code (count loop, 26 stored odds, backward and forward tables, conditional coding, separate recursion), so it is far from paying.
  - The leaderboard has its later line, `level` (10,292) to `level_v8` (9,871), which is unpublished; the names are Wordle words and say nothing about the structure.

## 2026-12-08 round (9,896 → 9,893)

Done together with a parallel Antigravity (Gemini) session, coordinated through Orca; the HEAD4–6 and `|K` ideas and their steerers (`exp/p/`) are its work, the annealing (`exp/o/`) and the `build/` support are this session's.

```
R=1;F=(j,z/*DATA*/,k=0)=>{for(c of Y="…")E=!k+[d=j.length-4,t=1],x=[..."T"].map((e,s)=>(e+=[c,...j.padStart(4),z,d||c,k,/(.)\1/.test(j+c)].map((x,i)=>[,x,Y.search(x)<6][e[C="charCodeAt"]()/3**i%3|0]),R<5e6&&(…),z="P"…
```

(see `entry.tmpl.js` for the exact text; the variables are renamed, the structure is the 9,896 decoder.)

- **Longer fixed head through parameter names** (0 code, −3 payload over HEAD3): the payload comment can sit anywhere in `F`'s parameter list, so everything from `(` to `/*` becomes leading digits of the code value. `F=(j,z/*DATA*/,k=0)` reads `(j,z/*` as 6 head digits (HEAD6; `F=(S,/*DATA*/k=0,q)` is HEAD5, `F=(s/*DATA*/,k=0,q)` HEAD4). The parameter order may change (`(s,q,k=0)` is called with one argument), and the names are free among the 1-byte identifiers that do not collide (swapping with the variables that do), so instead of one 1/144³ window there are up to 54 (HEAD4) or 54·53 (HEAD6) windows at 1/144^HK each. The steerer (`exp/p/steer_h56_v2.cpp`) scans bases (order swaps, Z steps, `w0d`) against all of them.
- **Rounding constant `y=R/++t|K`** (0 code, from `../pokemon`): any `K` in 0–9 is a valid coder (the encoder uses the same rounding), and each gives another digit stream: 10× more encodable candidates per window hit. The steerer checks the first 200 decisions with exact integer arithmetic per `th × K`.
- **Annealing** (`exp/o/`, `exp/n/js2.cpp` SA, seed 21, T0 .3, 30000 batches with `FIXLR=1 PARAMS=1`): objective 9369.49 → 9368.42 (`sa21_final.json`). The 9,894 intermediate came from a snapshot of this run with HEAD5 and `|5`.
- `build/build.js` / `build/lib.js` accept any head before the comment in `F`'s parameters and the `|K` decision; they rebuild this entry and the 9,896 one byte for byte.

Steering after the anneal (`exp/p/steer_h56_v3.cpp`, `steer_h67.cpp`; `wins_h56_v5.json`, `wins_h6_12m.json`, `wins_h67_final.json`): six anchors and 48M bases against HEAD6/HEAD7 windows gave 1,334 live hits (18 HEAD7) and only more 9,893 builds (lowest ideal 9282.78, with an XOR `^7` rounding variant). HEAD7 never encoded. 9,892 needs a HEAD7 encode or about 0.7 B more from the model or the code.

The state is saturated: a fresh SA seed from `sa21_final.json` (`exp/o/sa31.log`), full `js2` rounds (mutate1, exhaustive mutate2, add scan, 1-for-1 swaps) plus a hot SA (T0 .4), and the `Y` move search (`exp/p/y_opt.cpp`, best neighbour +0.39) found nothing.

Measured and not worth it (this session): `~~F[e+0]/2**(z%8)` (−2 code, but the largest zero-count weight drops from 2 to 1: +14 data after a Z/order retune), eps `.02`/`.01` (−1 code, +5.6 untuned), offset `3e5` (−1 code, the 3-byte hole grows to 4687 values and nothing encodes), plain HEAD3 steering with every hit kept (2705 hits → 62 builds, best 9,896, so the state needed to improve); from the Antigravity side, init `(j-8)/B` (+0.35 net), eps `.01` after a full retune (+3.09 net), `a0=1` (`+1`, +36 to +140).

## 2026-12-07 round (9,901 → 9,896)

```
R=1;F=(/*DATA*/s,k=0,q)=>{for(c of Y="…")E=!k+[d=s.length-4,t=1],x=[..."T"].map((e,j)=>(e+=[c,...s.padStart(4),q,d||c,k,/(.)\1/.test(s+c)].map((x,i)=>[,x,Y.search(x)<6][e[C="charCodeAt"]()/3**i%3|0]),R<7e6&&(R*=B=144,h=h/B|0||(y=(F+0)[C](i++))+(y>>11?29e4:17),X=X*B+--h%B),z="P"[C](j),t*=(F[j]=(~~F[e+0]*2**(1-z%8)+.2)/(~~F[e+1]+.9**z*B))**(F[E+j]=F[E+j]||j/252),e)),R=(b=X<(y=R/++t|0))?y:(X-=y,R-y),x.map((e,j)=>F[F[E+j]-=(b-1/t)*(F[j]**.015-1)/++j,e+=+b]=-~F[e]),b&&k++|(d?F:console.log)(s+(q=c))};F(X=h=i='')
```

- **3-byte UTF-8 offset `29e4`** (−1 code): allowing `U+E000–U+F4C0` (Private Use Area) alongside `U+1CC1–U+D7FF` in `build/build.js` lets `y+29e4` (4 B vs `296e3` 5 B) cover the exact same 53,248 of 55,296 3-digit values (identical 2,048-value surrogate hole).
- **3 leading code digits `HEAD3`** (`R=1;…;F(X=h=i='')`, 0 code, −1 payload): reading `(/*` as 3 leading base-144 digits (`v0 ∈ [0.3919465, 0.3919468)`). Moving `v0` near `0.392` first with 1–2 cheap swaps/Z-steps (~0.01–0.04 B) keeps the crossing at optimal `w0d ≈ 240`, and precomputing `ln r` and `r**ε-1` for the first 150 decisions with binary search on `w0d` (`exp/n/steer_h3.cpp`) scans ~4M pair/triple/quadruple bases in ~50 s (~4,300 unique `HEAD3` hits). `build/lib.js` now parses `R=1;` for `R0`.
- **Alphabet `Y` insertion-move search** (−0.8 data, `exp/n/y_opt.cpp`): moving `c` next to `s`/`w` (`uioeaywcsfhdrntblmpgkjzvxq`) improves over the swap-only local optimum.
- **`/++j` with `**.015` + upgraded joint search** (−2 code: −1 formula + −1 `T`, `exp/n/js2.cpp`): 2-digit mutations (`9718→7774`), context-order insertion moves (`ORD_MV`), multi-regime `add_scan`, and SA brought `/++j` + `.015` down to `obj 9369.58` (`data 9284.58`, `tp 85`, `7450→889`, `code = 615 B`) with natural `v0 = 0.3956` right on `HEAD3`. Dense `HEAD3` steering on `ppj_s1_14.json` (`3.96M` bases, 24 thresholds `5e4..1e7`) produced 29 builds, led by **9,896 B** (`code 615 + payload 9281`, ideal `9285.15`, `th=7e6`, `w0d=252`, `eps=.015`).

Measured and not worth it (`exp/n/`):

- **Causal at-least-one-child Bayes conditioning (`Q`)**: precomputing node marginals `p_m` with `k=1` and multiplying `t` by `(1.01 - Q[ci+1])**0.7` when `k==0` saved −35.2 B raw data and −40.4 B objective after 2 rounds of joint search (`js_q.cpp`, `q1.json`), but the shortest 2-pass JS encoding (`for(k of[u=1,0])…!q&k?u*=F[c]=t/++t:…`) costs +57–63 B of code.
- **10th element `parent_k`** (+8 code): −3.75 B single untuned context, −2.24 B objective after greedy add/flip (`test_pk.cpp`, `pk1.json`), net +5.8.
- **Element 8 variants** (Z-retuned): `/(.)\1/.exec(s+c)` (+16.0), `/(.)\1/.test(s)` (−2 code, +11.9), `(s+c).search(/(.)\1/)` (+4 code, +0.46), `dbl_split` (+10 code, −1.69).
- **Other screens**: global LR decay (−1.25), count/log-odds APM (−2.73), L2 weight decay (+8.8 or worse), 2-byte `Z` (0.00), 34 alternative 20-set `E` selectors (+3 or worse), and 25 other DFS-visible/string features (`screen_feats.cpp`, `screen_ideas.cpp`, `screen_esel.cpp`, `test_tweaks2.cpp`).

## 2026-12-06 evening round (9,902 → 9,901)

```
R=i=1;F=(/*DATA*/s,k=0,q)=>{for(c of Y="…")E=!k+[d=s.length-4,t=1],x=[..."T"].map((e,j)=>(e+=[c,...s.padStart(4),q,d||c,k,/(.)\1/.test(s+c)].map((x,i)=>[,x,Y.search(x)<6][e[C="charCodeAt"]()/3**i%3|0]),R<9e6&&(R*=B=144,h=h/B|0||(y=(F+0)[C](i++))+(y>>11?296e3:17),X=X*B+--h%B),z="P"[C](j),t*=(F[j]=(~~F[e+0]*2**(1-z%8)+.2)/(~~F[e+1]+.9**z*B))**(F[E+j]=F[E+j]||j/235),e)),R=(b=X<(y=R/++t|0))?y:(X-=y,R-y),x.map((e,j)=>F[F[E+j]-=(b-1/t)*(F[j]**.02-1)/(3+j),e+=+b]=-~F[e]),b&&k++|(d?F:console.log)(s+(q=c))};F(X=h='')
```

The decoder is unchanged; only the parameters picked by the steering differ (`j/235`, `R<9e6`, `296e3`). The model state is `exp/l/k3.json` (the 15,000-batch anneal of the round below, objective 9370.89).

- **Denser steering** (−1): `exp/m/steer` on `k3.json` with `NP=150` (all pairs of the 150 cheapest single moves), `NB=6000`, `NH=600`, maxcost .8, `DW=200`, `LRS=2,3,4`, `FIXK` (about 10 min on 4 threads): 5,590 window hits, 30 encodable builds. The best is ideal 9285.09, payload 9,283 (2.09 below the ideal; the round below got 1.33 below at ideal 9285.30). With `NB=1500`, `NP=80` the same state gives only 9,902. A payload of 9,282 would need a state about 0.6 B better than `k3.json`, since the payload never came out more than 2.3 below the ideal. A further anneal from `k3.json` (6,000 batches, seed 7, T0 .25, `k4.log`) found nothing better.

The main job of this round was the summed weight set from the round below. It does not pay: the shortest encoding found costs 29 B of code for about 17 B of data.

Tools (`exp/m/`): `core.h` is `exp/l/core.h` with more options. `SETS=key:rate:init,...` evaluates any sum of weight sets (keys `E` = (!k,d), `c`, `d`, `k`, `q`, `g`, `Ec`, `n` = !k, `cn`, `v`, `cd`, `qc`, `pc` = (c, last letter), `p`, `ck`; `Ee1`/`e1` key on the first field of each context). `FEAT8` swaps element 8, `X9` adds a 10th element, `NODIG` forbids a digit, `POSL`/`POSORD` model a left-aligned `...s` element, and there are also `TEMP` (per-letter temperature), `CB`/`CBK` (learned per-letter bias), `GP` (error power), `WMUL`/`LMUL` (per-input init/rate multipliers) and a working `W0M=1` (`z/w0d`). `js.cpp` is the joint search on it. `fs.cpp` greedily sets one digit (`FD`) on every context with a Z rescan. `pm.cpp` screens per-input multipliers. `steer.cpp` adds `EPSS` (an eps list), `HEAD3` (also read the `(` as a leading digit) and `VDBG` (prints the range of code values). `mk.js` writes the template from a wins/state file (`ELS` for another element list). `ev.sh` runs one replica evaluation. `v1.js`–`v5.js` are `build/evs.js` variant lists (exact traces). `build/build.js` now accepts `F(X=h=i='')` (start reading at index 0).

Measured and not worth it (data in base-144 bytes; code from exact builds):

- **Summed c-keyed weight set, encodings.** Only the rate ratio matters, so I write each encoding as (E-set rate·read multiplicity : c-set), and the gain needs a ratio of about 1/4.
  - `E=[G=!k+[…],G,c]` with `E.map(G=>t*=(F[j]=…)**(F[G+j]=F[G+j]||j/711))` in the read and `F[E.map(G=>F[G+j]-=…**.005…),e+=+b]` in the update: +29 code (647). The listed E-set is read and updated twice, so its rate is 4× (ratio 1/4), and the init is j/711 per copy. Data 9270.0 exact (−15.3, the replica agrees to 0.1). A joint search (`ggc1.log`, stopped in round 1) reached −17.3 objective. Net about +11.
  - A two-element list `[X,c]` (ratio 1): +25 code, at best −6.3 data (eps .014).
  - Lists with another key instead of the duplicate (`d`, `!k`, global, `k`, `q`): 4.7 B or more worse than `[G,G,c]`. An extra third key (`q+c`, `c+!k`, `c+d`, (c, last letter)) adds ≤ 2.5 B of gain for 4–9 B of code.
  - Init-free storage with `-[F[c+j]]` (`[undefined]` coerces to 0) in the read and `F[c+j]=[F[c+j]]-v/-4` in the update: +33. `||0` init: +35.
  - Deferred update (do decision i's update inside decision i+1's read loop and drop the second loop): `v2.js`. Without the sum it is +30 code at equal data. With the sum it is +37. Applying the deferred update to the new keys (no `O`) still costs +2 without the sum and puts the c-set update on the wrong letter.
  - The c-set on a single input: at best −3.9. Restricting it to a few inputs (duplicated `T` entries keyed by `c`) cannot pay for the key switch.
- Weights keyed by (E, first field of the context) without a sum: +168. A sum keyed by that field: −12 (c: −15).
- Per-letter temperature on the mixer output: −3. A learned bias per (c, q): −4.6. Both need ≥ 15 B of code.
- **Element 8** (joint searches, objective against 9371.23): dropped (−18 code): +21.3 after one round (`nd1.log`), net +3.3. `s[d+3]==c` (−8 code): +11.0 after two rounds (`f3.log`), net +3. Untuned: `s.includes(c)` +21, `s.search(c)` +24, count of c in s +24, previous decision's bit +33, `s<c` +45, `q<c` +42, `E` +46.
- **10th element** `b` (previous decision's bit, +4 code with the init) or `E` (+2): `fs` finds no context that improves by more than its `T` byte.
- Left-aligned positions `...s` at the end of the list (−12 code): the position digits move to 3^5–3^8 and `T` grows by 33 B before any search.
- `/++j` with eps .015 (−1 code net): joint search 9372.07 against 9370.89 (`pj1.log`). Its code value v0 = 0.404 is far from the window at 0.440, so the best steered build is 9,907.
- Storing `r**ε` in `F[j]` (ε .13, rate 1/(2+j)): +1 code (the ratio needs parentheses), +2 data.
- Init 0 via a `**-[F[E+j]]` read (−5 code): +45 data. `w0=z/w0d`: +14. `t=2`: +16. Error power `er**1.1`/`.9`: +46/+52. A different ratio scale (`IB`): ≥ +1.3.
- Per-input init or rate multipliers (½, 1, 2, 3): −1.0 B each before paying for any storage. The order already captures this.
- **3 leading code digits** (`R=1;…F(X=h=i='')`, 0 code, −1 B of payload): the window moves to v = 0.3919. Over `w0d` 100–640 the code value v spans 0.327–0.465 at about 2.6e-4 per unit of `w0d`. So a 1/144³ window gets about 1e-3 hits per base curve, and the crossings sit near `w0d` ≈ 130, far from the optimum.
- Micro-golf sweep (`v5.js`, exact on the 9,901 template): `/++j`+`.015` 9904.6, `j/B` 9923.8, a constant rate `/9` 9930.8, `(n0+.2)*I` 9948.2, against 9903.1 (estimated total). Nothing else shorter was found in the decoder.

Next: the summed set would need an encoding of about 15 B, and none of the forms above comes close (each of read, update and key list costs 8–10 B). Short of a new model idea, the only lever left is the lottery: better anneals (a state about 0.6 B better than `k3.json` is needed for 9,900) followed by dense steering.

## 2026-12-06 round (9,907 → 9,902)

```
R=i=1;F=(/*DATA*/s,k=0,q)=>{for(c of Y="…")E=!k+[d=s.length-4,t=1],x=[..."T"].map((e,j)=>(e+=[c,...s.padStart(4),q,d||c,k,/(.)\1/.test(s+c)].map((x,i)=>[,x,Y.search(x)<6][e[C="charCodeAt"]()/3**i%3|0]),R<6e6&&(R*=B=144,h=h/B|0||(y=(F+0)[C](i++))+(y>>11?297e3:17),X=X*B+--h%B),z="P"[C](j),t*=(F[j]=(~~F[e+0]*2**(1-z%8)+.2)/(~~F[e+1]+.9**z*B))**(F[E+j]=F[E+j]||j/237),e)),R=(b=X<(y=R/++t|0))?y:(X-=y,R-y),x.map((e,j)=>F[F[E+j]-=(b-1/t)*(F[j]**.02-1)/(3+j),e+=+b]=-~F[e]),b&&k++|(d?F:console.log)(s+(q=c))};F(X=h='')
```

- **Gradient `(F[j]**.02-1)/(3+j)`** (−1 code, −1 data; `exp/k/`, morning): 9,905.
- **`.9**z*B`** (−2 code): the a1 constant 225 becomes the radix variable `B=144`, which the first renormalization sets before any `z` is read. +1.2 data after a Z/order retune; `build/lib.js` defines `B` in the trace. 9,903.
- **Annealing on the K=B model** (`exp/l/js.cpp`, 8000 batches, about 13 min on 2 threads): objective 9372.71 → 9371.23. A second 15000-batch run at T0=.3 (`k3.json`) reached 9370.89, but its best build is also 9,902.
- **Wider `R=i=1` steering** (`exp/l/steer.cpp`): bases are the single order swaps and Z steps plus pairs of the 60–80 cheapest of them (cost estimated as the sum). Each base is scanned over `w0d ±150..250` and `lr ∈ {2,3,4}` with K fixed. This gives 780–1970 window hits and 15–31 encodable builds, against 18 hits and 0 builds with the old K/w0 scan. The entry is `w0d=237`, `th=6e6`, ideal 9285.30, payload 9,284.

Tools (`exp/l/`):

- `core.h` is a fast replica, about 20 ms per evaluation against 365 ms for `exp/j/deep9.cpp`. A context column's counts do not depend on the weights, so `ln r` per decision is precomputed as floats for each (code, z) and kept in an LRU cache. An evaluation is then a streaming dot product with the weight update; the gradient `r**ε-1` is a series in `ln r`. It matches the exact double model to 1e-4 B, and `eval_exact` follows the JS order of operations. It has options for the a0/lr/w0 forms, the class function, extra weight-set keys (`ESEL`), a second summed weight set (`MIX2`), count decay, rate decay, a bias input and a 10th element (`X9`).
- `js.cpp` is the joint search: Z descent, K/w0d/lr, order, drop, one-digit mutation, add scan, swaps and annealing. Use `FIXK`/`FIXW`/`NOADD`/`NOMUT`/`REMAP` and the env model overrides.
- `steer.cpp` does the steering and the exact holed-3-byte encode screen and writes a wins file; `CODE0` is the code size without `T`/`P`.
- `mk.js` writes the template from a wins or state file, builds it and runs the verifier.
- `watch.sh` steers, builds and verifies whenever a search's state improves by 0.25 B, and pauses the search meanwhile.
- `ys.cpp` is a sibling-order swap search; `feat.cpp` tests a 10th element; `perm_el.js` computes `T` bytes for each element block order.

Measured and not worth it (fast replica, with a Z/order/param retune where noted):

- **A second, summed weight set** `w = W[(!k,d)][j] + W[c][j]`, the second set updated at 0.3× the rate: −16 data untuned, −18.6 after a retune; keyed by `c+!k` −17.6 untuned. At rate 1:1 it is only −5. The cheapest encodings cost 32–36 B of code: `[E,E,c].map(G=>…)` around both the read and the update loops (counts then rise by 3 per decision, which the Z retune absorbs), or `+(F[c+j]=F[c+j]||0)` in the read with `v=…,F[c+j]-=v*.3` in the update. Net about +14. A sum keyed by q, by depth, by k or globally is worse than none.
- weight sets keyed by c (alone, × depth, × !k, at depth 4 only, or `(!k,d,c)`): +100 to +370, also with a retuned rate. `(d, min(k,2))`: +24; `(d, min(k,3))`: +42;
- `a0=.2*I` (0 code): +18 after a retune. `a0` .1 / .3: +3.1 / +2.7. `w0=j/B`: +9. `w0=j/z`: far worse;
- `z%7`, `z%9`, `2**(2-z%8)`, `2**(-z%8)`, `.8**z*B`, `3**(1-z%8)` (all after a remap and retune): +0.2 to +7;
- `/++j` with ε .015 (−2 code): +0.4 net. Classes `<5`/`<7` without a digit re-search: +29/+31; `>>3`, `>>2`: +190/+275;
- a learning rate that decays with weight-set visits, a power transform of `ln r`, a learned bias per weight set, count decay (hundreds of B worse), and the previous sibling's child count as a 10th element: no gain;
- sibling order: no single swap of `Y` improves; the element block order already minimizes `T` bytes.

Next: a shorter encoding of the summed weight set is the one lead (it would win outright at ≤ 15 B of code). Otherwise run more annealing seeds and steering; each byte of ideal is worth about a byte.

## 2026-12-04 cross-entry round (9,911 → 9,907)

- **Deferred `h` division (`h=h/B|0||...`, ported from `../pokemon`, `../oeis`, `../ten-hundred`)** (−4 code, 0 data): replaces `h=h||(y=(F+0)[C](i++))+(y>>11?297e3:17),X=X*B+--h%B,h=h/B|0` with `h=h/B|0||(y=(F+0)[C](i++))+(y>>11?297e3:17),X=X*B+--h%B`. Produces a bit-identical digit stream with the existing 9,287 B payload (`exp/cross/wordle_test.js`, verified with `verifier.js`).

## 2026-12-04 round (9,927 → 9,911)

```
R=i=1;F=(/*DATA*/s,k=0,q)=>{for(c of Y="…")E=!k+[d=s.length-4,t=1],x=[..."T"].map((e,j)=>(e+=[c,...s.padStart(4),q,d||c,k,/(.)\1/.test(s+c)].map((x,i)=>[,x,Y.search(x)<6][e[C="charCodeAt"]()/3**i%3|0]),R<3e6&&(R*=B=144,h=h||(y=(F+0)[C](i++))+(y>>11?297e3:17),X=X*B+--h%B,h=h/B|0),z="P"[C](j),t*=(F[j]=(~~F[e+0]*2**(1-z%8)+.2)/(~~F[e+1]+.9**z*225))**(F[E+j]=F[E+j]||j/240),e)),R=(b=X<(y=R/++t|0))?y:(X-=y,R-y),x.map((e,j)=>F[F[E+j]-=(b-1/t)*(1-F[j]**-.03)/(7+j),e+=+b]=-~F[e]),b&&k++|(d?F:console.log)(s+(q=c))};F(X=h='')
```

All figures are objective bytes (data + `T` + `P`) from the C++ replica (`exp/j/deep.cpp`, `deep9.cpp`, both exact against `build/lib.js`), after a joint search (`deep*` with 3 rounds of drop/mutate/add/swap/Z/order).

- **`d||'q'` → `d||c`** (−2 code, −1.2 objective after re-search, `DMODE=1`): at depth 4 the depth element is the candidate letter itself, and its class digit is the vowel class of `c` (depths 0–3 stay `true`). Verified alone at 9,924. Plain `d` (−5 code, class digit constant) ended 4.6 B worse than `d||'q'` once the code is counted; `d||q` started +126.
- **9th element `/(.)\1/.test(s+c)`** (+18 code, −28 objective): whether `s+c` has an adjacent doubled letter. The new digit is binary (its class state is a constant), and contexts that use it get a 3-byte `T` char. Idea from a parallel probing agent (`IDEAS.md`). Measured alternatives, as the 9th element: `c==s[d+3]` (+10 code, −11.0 objective, net −1), `s.match(c)` (+11, −9.6), `s.search(c)` (+12, −5.8), right-aligned `S.search(c)` (+14, −7.2), `(s+c).search(/(.)\1/)` (+22, single-context screen ≤ −9). As a weight-set selector, `c==s[d+3]` is +10 worse.
- **Per-context learning rate `/(7+j)` with `**-.03`** (+4 code): the rate grows with the context index, like the initial weight `j/240`, so the order search can use it. `(1-F[j]**-.1)/(9+j)/3` is the same model up to scale, and the exponent .03 absorbs the `/3` for 1 B less (9,301.36 against 9,301.46). Gain on the `c==s[d+3]` model: −4.5 untuned, about −10 after the re-ordering. The slope (`(5+j)/4`, `(6+j)/4`, `(j+40)`, `(z+20)`) changes it by ≤ 0.2 after re-ordering; `.02`, `.04` are worse; `a0` .2 stays optimal.
- Annealing (`deep9.cpp` SA phase, 3000 batches, ~25 min): −3.9 objective. The `R=i=1` steering (`exp/j/steer9.cpp`, from `exp/i/final_steer.cpp` with the new element and rate) and exact builds (`exp/j/bw9.js`) gave 9,915 for the state before the annealing and 9,911 after (`th=3e6`, `O=297e3`).

Measured and not worth it: a cheaper class test `x>'h'`/`x<'z'` (−9 code, +230 data untuned); power-law priors `1e3/z**3` (−1 code, +5 data) and `99/z/z` (−4 code, +20 data).

## 2026-12-03 round (9,998 → 9,927)

```
R=i=1;F=(/*DATA*/s,k=0,q)=>{for(c of Y="…")E=!k+[d=s.length-4,t=1],x=[..."T"].map((e,j)=>(e+=[c,...s.padStart(4),q,d||'q',k].map((x,i)=>[,x,Y.search(x)<6][e[C="charCodeAt"]()/3**i%3|0]),R<4e6&&(R*=B=144,h=h||(y=(F+0)[C](i++))+(y>>11?296e3:17),X=X*B+--h%B,h=h/B|0),z="P"[C](j),t*=(F[j]=(~~F[e+0]*2**(1-z%8)+.2)/(~~F[e+1]+.9**z*225))**(F[E+j]=F[E+j]||j/252),e)),R=(b=X<(y=R/++t|0))?y:(X-=y,R-y),x.map((e,j)=>F[F[E+j]-=(b-1/t)*(1-F[j]**-.1)/62,e+=+b]=-~F[e]),b&&k++|(d?F:console.log)(s+(q=c))};F(X=h='')
```

- **Right-aligned prefixes with 3-state depth mode** (−93 data, +25 code+T net −68): replacing `[q,k,c,...s]` with `[c,...s.padStart(4),q,d||'q',k]` where `d=s.length-4` aligns the suffix of `s` to the same slots across all depths and gives every context an 8th base-3 element `d||'q'` whose three states (`[,x,Y.search(x)<6]`) are: **ignored** (depth-independent n-gram sharing counts across all depths, including depth-3/depth-4 `s[1:]+c` overlap), **exact** (`-4,-3,-2,-1,'q'`, exact depth), and **vowel-class** (`true` for depths 0–3, `false` for depth 4 `'q'`, separating word-internal transitions from word-final endings). Using `d=s.length-4` also shortens `s[3]?console.log:F` to `d?F:console.log` (−3 code vs `d-4?d:'q'`).
- **`[,x,V]` digit map and element order `[c,...s.padStart(4),q,d||'q',k]`** (−6 `T` bytes, +1 code): putting `ignored` at digit `0` and placing the rarely-used `k`, `d||'q'`, and `q` in the most significant digits keeps 27 of the 30 8-element context codes under 2048 (8 one-byte, 19 two-byte, only 3 three-byte; `T` = 55 B).
- **Mod-8 zero-count scale `2**(1-z%8)`** (−1 code, −0.4 data): since nearly all contexts used `I` in `[1/64, 2]`, reducing `z%11` to `z%8` saves 1 B of code and raises `a1` resolution from 11 to 16 levels.
- **Joint C++ search + 2-digit mutations + `Y` search (`exp/i/deep.cpp`, `push2.cpp`, `ysearch2.cpp`)**: searched all 4,371 8-element features, Z values, `lr`/`w0d`, context order, exhaustive 2-digit mutations (`110→101` alone −2.2 B), and sibling order (`uioeaywsfhdrntbclmpgkjzvxq`, −1.7 B), reaching 9,324.50 B unconstrained ideal data (30 contexts, `T+P` = 85 B).
- **Constrained `R=i=1` steering + C++ range-encoder screener (`exp/i/final_steer.cpp`)**: penalized order swaps steered the code value from 0.626 to 0.4403 at +1.1 B, then screened 1,200 window hits × 15 thresholds × 2 offsets (`296e3`/`297e3`), yielding 58 exact holed 3-byte builds; the best (`K=225`, `w0=252`, `lr=62`, `th=4e6`, `O=296e3`, ideal 9,325.6 B) packs to **9,323 B payload + 604 B code = 9,927 B** (~15 s, ~270 MB).

Measured and not worth it (on top of the right-aligned model):

- additive fine mixer weights `F[E+j]+F[c+j]` (−21.3 B data for +34 B code) and `F[E+j]+F[!k+c+j]` (−22.9 B data for +41 B code);
- per-depth learning rate `/K/~d` (−0.8 B for +3 B) and adaptive per-set rate `c0+c1·n**.5` (−4.3 B for +15 B);
- `k||'q'` (`!k` as a context state, +5 B code): 0 B;
- 5-class `Y.search(x)/6|0` as a base-4 digit (+25 B code+T): −0.1 B;
- online sibling-bitmap linear predictor (−3.7 B), online character-embedding MLP + PAQ (−3.3 B), count-based blended APM (−6.8 B), STOP-bit trie coding (worse);
- base-145 via invalid UTF-8 `0xFF→U+FFFD` (`y%65405`): −13.1 B data against +12–14 B code to remap `65533` and fill the 3-byte hole.

## 2026-12-02 round (10,006 → 9,998)

```
R=i=1;F=(/*DATA*/s,k=0,q)=>{for(c of Y="…")E=!k+[s.length,t=1],x=[..."T"].map((e,j)=>(e+=[q,k,c,...s].map((x,i)=>[x,Y.search(x)<6][e[C="charCodeAt"]()/3**i%3|0]),R<5e6&&(R*=B=144,h=h||(y=(F+0)[C](i++))+(y>>11?297e3:17),X=X*B+--h%B,h=h/B|0),z="P"[C](j),t*=(F[j]=(~~F[e+0]*2**(2-z%11)+.2)/(~~F[e+1]+.9**z*251))**(F[E+j]=F[E+j]||j/278),e)),R=(b=X<(y=R/++t|0))?y:(X-=y,R-y),x.map((e,j)=>F[F[E+j]-=(b-1/t)*(1-F[j]**-.1)/59,e+=+b]=-~F[e]),b&&k++|(s[3]?console.log:F)(s+(q=c))};F(X=h='')
```

- **`R=i=1`: the `/*` of `F+0` as the leading digits** (−2 code, −1 data net). Starting at index 1 makes the decoder read `/` and `*` (digits 63 and 58) before the payload, so with `R=1` the code value must lie in [63/144+58/144², +1/144²), a window 1/20736 wide around 0.44030 (it was at 0.43405). The value depends only on the first few hundred decisions, so it is steered with near-free constants: `exp/h/s1.js` scans init divisor × mixer rate for 23 a1 constants (`.9**z*K`) and every single z step, with a truncated trace (`exp/h/tv.js`, 300 decisions, ~20 ms) as the window test, and costs the hits with `exp/g/fr.js`. About 1,900 hits; the cheapest cost nothing (9419.98 against 9420.07). `build.js` now takes the start index from the template and treats the skipped chars as fixed leading digits (`HEAD`). The holed 3-byte map and the char boundary at the start of the payload (now fixed by the head) still have to work out: of 120 exact builds (60 hits × `O` 296e3/297e3, 9 thresholds, `exp/h/b1.js`) 2 encoded, both at 10,003. The one used costs 9420.3 data (+0.2).
- **Radix in a variable** (−4, spotted by the author): `144` occurs four times; `R*=B=144` at the first use and `B` at the other three.
- **I and a1 re-based** (−1): `2**(1-z%11)` with every z one lower is the old model with a1 × 1/.9; a1 constant 250 → 227–229 under the new base is the old one, 250 is −0.31 data (`exp/h/fx.js` tries same-length formula pairs with a z remap and a Z/lr descent; `2**(3-z%11)`, `3**(2-z%11)`, `2**(2-z%10)`, `%12`, `%13` were worse). But the larger a1 moves the code value to 0.4836, and steering it back with K alone gives the gain back (window hits ≥ 9419.98). Context swaps that cost nothing move it too (`exp/h/sens.js` lists dv and cost for every single swap and z step): three of them put it at 0.4410 for 9419.72, and the K/w0/lr scan then finds hits at 9419.74. A steepest swap descent on top (`exp/g/i3.st.json`) is at 9419.67. `exp/h/s3.js` builds many bases from random disjoint sets of such moves and scans each. The entry itself came from the K-only scan of the re-based state (9420.1 data, built at payload 9418 thanks to the end rounding; 1 of 86 builds encoded).

Measured and not worth it:

- a prepacker (part of the code entropy-coded into the payload and `eval`ed): the 503 code chars outside `T`/`P` cost about 379 B as bits under an adaptive order-0 binary model (order-1 is worse, 391 B), i.e. ~423 payload bytes against 503 raw: −80 B at most, against ~110–130 B for a shared bit-decoder function, the char model, the loop, `String.fromCharCode` and `eval`;
- other char maps (`exp/h/cap.js`, capacity as a suffix code): `y+17` alone (−20 code) has 7.1457 bits/B against 7.1690 (+27 data); `y+(y>>11&&O)` ≤ 7.04; radix 145/146 with `3e5` (−2 code) has the same char-count capacity, but leaves 2.5× to 25× more 3-digit values without a char, so the arithmetic coder cannot avoid them; `y*K+17` cannot keep 1-byte chars at one digit.

## 2026-11-30 round (10,023 → 10,006)

```
R=2;i=3;F=(/*DATA*/s,k=0,q)=>{for(c of Y="…")E=!k+[s.length,t=1],x=[..."T"].map((e,j)=>(e+=[q,k,c,...s].map((x,i)=>[x,Y.search(x)<6][e[C="charCodeAt"]()/3**i%3|0]),R<5e6&&(R*=144,h=h||(y=(F+0)[C](i++))+(y>>11?296e3:17),X=X*144+--h%144,h=h/144|0),z="P"[C](j),t*=(F[j]=(~~F[e+0]*2**(2-z%11)+.2)/(~~F[e+1]+.9**z*250))**(F[E+j]=F[E+j]||j/293),e)),R=(b=X<(y=R/++t|0))?y:(X-=y,R-y),x.map((e,j)=>F[F[E+j]-=(b-1/t)*(1-F[j]**-.1)/57,e+=+b]=-~F[e]),b&&k++|(s[3]?console.log:F)(s+(q=c))};F(X=h='')
```

- **Holed 3-byte map** (−7): `y%57344+297361` → `y+296e3`. Only U+0800–U+D7FF are used as 3-byte chars, so 2048 of the 55296 3-digit values have no char (Kraft sum 0.99933, about 1 B of capacity). The arithmetic coder cannot steer around them, so a payload hits one about 5.7 times on average (P(no hit) ≈ 0.3 %). `build.js` tries 8 thresholds × `R=1`/`R=2` (`R=2` works whenever the code value lies in the bottom half: it is at 0.44), and `exp/g/hole.js` perturbs the mixer rate and the init divisor (`/57`, `j/293`, …) in parallel until one encodes (about 1 min on 10 cores, ≤ 0.5 B of data). Any `O` in [295313, 297361] works; `296e3` is the shortest.
- **`(y=(F+0)[C](i++))+(y>>11?296e3:17)`** (−2, suggested by the author): it ends in `+`, which binds tighter than `||`, so the outer parentheses go.
- **Update `(1-F[j]**-.1)`** instead of `Math.log(F[j])` (−1 code, −0.5 data): a Box–Cox-like gradient. `1-r**-ε` for ε = .03–.1 beats `ln r` by up to 0.9 B; `r**ε-1` is worse (+2 to +370).
- **Prior `.9**z*250`** instead of `3**(5-z/11)` (−2 code, +0.9 data after a remap and retune, `remap.js`, `lzt.js`): one 11-step of `z` is still a factor of about 3 in a1, and `z%11` still picks I. `.9**z*99` (−1) caps a1 too low: +1.1.
- Context order (steepest swap descent, `ord.js`): −1.3 data; sibling order `uioeaywsfhdrnbltcmpgkjvzxq` (`ys.js`): −0.2; z/lr retune: −0.1.
- Annealed random search (`exp/g/sa.js`: batches of 10 candidates with 1–3 moves each among digit mutation, context replace/add/remove, z step, order swap, mixer rate, init divisor; objective data + T + P bytes): −1.9 data over two runs (4 h at temperature .3, then 2 h at .08 from the best), mostly init divisor (`j/255`), order and a few digit/z changes; real 10,008 → 10,006. Both runs stalled after the first hour. `hole.js` now collects `MINOK` successful variants and keeps the smallest (the first one can cost up to 3 B of data).
- `exp/g/fr.js` is a fast replica of exactly this model (identical to `exp/f/r.js` for these options, plus `a1e`, `ie`, `a0e`, `t0`, `w0f`, `sel`, `lazy`). `s2.js` (joint search, WK=fr.js) found no addition, removal, mutation or z change from this state: the add scan's best candidate is +1.8.

Measured and not worth it:

- `R=i=3` (−2 code) needs p(1) < 1/3 at the first decision, i.e. t0 = Π(.2/a1)^(j/293) ≥ 2; the cheapest context order with that (`ordc.js`) costs +2.9 data. With `X=1` the code value would sit in the middle third, but every way to set it (`F(h='',X=1)` with `(s,q,k=0)`, …) is as long as what it saves;
- a lazy update inside the next decision's map (no second `x.map`): −2 B only if the gradient goes to the next decision's weight set, which diverges; the exact version (`G=E`) is +2;
- `I=1/2**(z%11)` with a0 .05 (−1 code): it is the old ratio / 4, a fixed bias, +120; a fixed odds bias `t=2…`: +12 or worse; a0 other than .2, `z/300` (+3 code): −0.6 untuned;
- an init weight that depends on the weight set (depth, first child): ≤ −0.02; weight-set selectors depth only, `!k` only, depth × (k<2), single set: +117 to +336;
- `T` in the payload as uniform symbols: +41; T and P in one pair string read with `.match(/../g)`: +7; digit extraction by repeated division of the char code: +2;
- storing `F[j]=(1/r)**.1` so the update is `(1-F[j])`: ±0 to +2.
- level order again, on this model (`exp/g/bf.js`, `axs.js`): with the same contexts it costs exactly what DFS does (every key has one field per element, so contexts are depth-specific, and both walks visit a depth in the same order). Single lower-level additions, untuned: deletion count `dsum` −27, deletion pattern `del` −26, `s[1:]+c` is a prefix −22, sibling's child count −10, others ≤ −5.5; they overlap. Against about +37 B of loop, +10 of prefix marking and +25 for a key that the positional digit layout has no slot for, it does not pay. The swapped-last-two and sibling-children keys looked like −157 and −17 but read the next level; restricted to what DFS has decoded (an earlier sibling's subtree) they are −2.9 and −3.2.

## 2026-11-29 evening round (10,056 → 10,023)

```
R=1;i=3;F=(/*DATA*/s,k=0,q)=>{for(c of Y="…")E=!k+[s.length,t=1],x=[..."T"].map((e,j)=>(e+=[q,k,c,...s].map((x,i)=>[x,Y.search(x)<6][e[C="charCodeAt"]()/3**i%3|0]),R<9e6&&(…),z="P"[C](j),t*=(F[j]=(~~F[e+0]*2**(2-z%11)+.2)/(~~F[e+1]+3**(5-z/11)))**(F[E+j]=F[E+j]||j/300),e)),R=(b=X<(y=R/++t|0))?y:(X-=y,R-y),x.map((e,j)=>F[F[E+j]-=(b-1/t)*Math.log(F[j])/607,e+=+b]=-~F[e]),b&&k++|(s[3]?console.log:F)(s+(q=c))};F(X=h='')
```

- **Payload in `F`'s parameter list** (−7): `F=(/*DATA*/s,…)` read as `F+0`, and `F` itself is the storage object (its own `length`/`name` never collide with the comma-containing keys). This drops `g=_=>…0;`. `build/build.js` handles both hosts; the tail digits come from the code after the comment.
- **Single-use tables inlined** (−8): the `P` string at its use (`z="…"[C](j)`), `C` at its first use, `Y` assigned in the `for` header.
- **Lazy weights** (−3): `**(w[j]=w[j]||.04)` with an empty array per set, so `T` is used once and is inlined as `x=[..."…"].map(…)`.
- **Context-index initial weight** (−10 with the retune): `w[j]||j/300`. The context order is otherwise free, so a swap search over it (`ps.js`) makes this a per-context initial weight for 2 B of code: −7.2 data at `j/400`, −1.8 more at `j/300`. Coupling it to `z` instead (`z/1500`, `z/2e3`) was −3 to −4 data for +2–3 code.
- **Weights in `F` at `E+j`** (−6): `E=!k+[s.length]` is a string ending in a digit, so `E+j` cannot collide with another set; the per-set arrays and `w=F[e]=F[e]||[]` are gone.
- **`t=1` folded into the set key** (−1): `E=!k+[s.length,t=1]` (the key just gets a constant `,1`).
- Z/lr retune for the new init: −0.4 data (lr 578 → 607).

Measured and not worth it (data unless noted):

- the binary family (no vowel class: digits exact/ignored, `e[C]()>>i&1?'':x`, 1-byte `T` chars): −42 B of code, but the re-searched model (`bs.js`) ended about 180 B worse;
- duplicate contexts sharing counts (same `T` char, other `z`): ≤ −1.7, for 2–3 B each;
- the prior tied to I (`-~F[e+0]*…`, −3 code): +44 after a Z retune;
- count exponents `n**α` (+1 to +73), a separate 1-bit increment (+18 to +107 untuned), nonlinear error terms, rate × (k+1) or × depth;
- numeric mixer keys (`k&&s.length` +32, `s.length*!k` +90, `!k+s.length` +39);
- per-context prior or rate through `j` (`(j+1)/99` and the like): ≥ 0;
- a new weight set copying the last-used one (`[...w||[]]`, +7 code): −0.7;
- from the other entries: the previous decision's bit `b` in the weight key (pokemon; +12 to +166), bit-history inputs (wordlist.asc; +71 or worse, also at small initial weights), a seen-pattern weight selector (wordlist.asc; ≥ +1 for every single context);
- a static oracle mixer (best per-set weights with bias, fitted to all data, `oracle.js`): about 24 B worse than the adaptive one, so semi-static transmitted weights cannot pay here;
- `R=i=3`: the code value must lie in the bottom third, and the first decisions (`u` = 1, then zeros) put it above. `F(h='',X=1)` would fix it but costs the same 2 B.

## Prior art (strategy only)

The leaderboard entries were consulted only for their general approach. luke_g's zymic write-ups describe a prefix trie with a 26-bit child bitmap, count contexts (position, letter, children so far, last 1–3 letters, vowel/consonant patterns) with fixed tuned weights, and a base-138 digit packing into JS strings. The fable (dwrensha) source was not read. In the 2026-11-26 round, the RegPacked adieu_v5 source (Josep del Rio, the only one of his wordle entries published) was unpacked as data and read for its strategy: it codes each node's child count first and then the children given the count via elementary symmetric polynomials of per-letter odds, with fixed weights. That idea was tried (see above) and is not used. This entry has its own context family, adaptive mixer with per-context count parameters, base-144 digit coding and encoder. No code was taken from any of them.
