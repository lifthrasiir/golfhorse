# golf.horse oeis entry

- `entry.js` — the submission, **3,316 bytes** (541 decoder, packed, + 11 wrapper + 2,764 payload). The payload is a comment holding raw 1-byte and 2-byte UTF-8 chars (NUL/CR included), so upload the file as-is.
- `entry.tmpl.js` — the unpacked decoder with `DATA`/`LEN` placeholders (619 B unpacked → 541 B packed).
- `src/prog.js` — the program that the payload decodes to. It prints all 176 lines; `node exp/check.js src/prog.js` checks it line by line.
- `build/build3.js` — encoder + packer for the current (base-141) templates: `node build/build3.js entry.tmpl.js src/prog.js entry.js` (~1 s). `build/lib3.js` is its trace mode. `build/build2.js` is the older 7-bit pipeline (templates up to 4,038 B).
- `build/build2.js` — encoder + packer: `node build/build2.js entry.tmpl.js src/prog.js entry.js`. It runs `build/build.js` (the encoder, unpacked output) and then RegPacks everything after the `g=_=>/*DATA*/0;` prefix with `build/pack.js`.
- `build/pack.js` — self-contained RegPack-compatible beam-search crusher (no var renaming, supports nested token definitions via topological prepend/append ordering); verifies each candidate by exact round-trip unpacking.
- `verifier.js` — copy of gh-verifier-lite: `node verifier.js oeis.txt entry.js` (about 3.5 s and 140 MB here).

## Structure

`entry.js` is a context-mixing decoder; it decodes `src/prog.js`, then `eval`s it.

The program computes most sequences from formulas, using shared helpers: divisors, Möbius, gcd, binomials, the Euler transform, cycle-index sums for graph counting, and so on. The rest are stored verbatim inside one template literal. That data compresses to about 3.5 bits per char, which is cheaper than many formulas, so a formula is kept only if it beats its data in the packed size (`exp/swap.js`).

The independent sequence lines are sorted by their body text, so that similar code ends up adjacent for the model (`exp/reorder.py`). That block and the data lines were then reordered by local search against the proxy model (`exp/osearch.js`).

## Model

The model works on 7-bit symbols, MSB first. Each context gives a count-based input ln((n0+1)/(n1+1)). On each update the observed bit's count becomes `7-~(n*.76)` (about 8+0.76n) and the other count is multiplied by .92. Product-form logistic mixing combines them: p = 1/(1+Π r^w). The learning rate is 1/95, and the weights start at .11.

The contexts are computed once per char:

- orders 0, 1, 2, 3 and 5 (order 1 reuses `d`, the last char). Order 4 does not pay for itself.
- the current word: `s.match(/\w*$/)`, i.e. the identifier or number typed so far (−32 payload for +12 code).
- the class string of the last 8 chars (with the word context, −50 payload for +15 code, after the weight init went to .12).
- number shape: over the whole text, letters become `a` and digits `0`; the context is the match of `/.?0*.?0*$/`, i.e. the char before the previous number, its length, the separator, and the current number's length so far. In the data, this predicts where each number ends.
- the class string of the last 4 chars, from the same replace.
- the class of the last char, plus the paren depth. The depth is tracked incrementally from the decoded chars.

There are two weight sets, selected by the partial byte (key `-o`) and by the previous char (key `d`). Their weights are summed.

A binary range coder reads the payload as base-141 digits: a 1-byte char `c` is the digit `c+13`, a 2-byte char (U+0080–U+07B8) is two digits, read lazily through `h` (`h=h||14+charCodeAt(…)`, `X=X*141+--h%141`, `h=h/141|0`; bijective numeration, cf. `../wordle`). That is 7.14 bits per byte instead of 7.

`exp/fast.js` is a hashed typed-array clone of the older (v15) model; `exp/fast17.js` adds the word and class-8 contexts and sits about 15 chars above the real size. It runs at 20–70 ms per evaluation and sits about 17 chars above the real ideal size. It drives the order search (`exp/osearch.js`) and the context experiments.

## Workflow

- `exp/ids.js` + `exp/meta/`: OEIS metadata for each line (A-number, offset, formulas).
- `exp/check.js prog.js`: line-by-line correctness, plus the compatibility lint.
- `exp/ev.sh prog.js`: check, then a real build size (unpacked). `exp/tt.sh prog.js tmpl...` prints the packed total per template; `exp/tv.js prog.js variants.js [tmpl]` evaluates template variants; `exp/try2.js prog.js variants.json [tmpl]` is `try.js` with packed totals (`J=` sets parallelism).
- `exp/linecost.js prog.js [tmpl]`: per-line cost under the real model. `exp/linemap.js prog.js`: which OEIS line each code line prints. `exp/swapr.js`: real-model formula→data swap estimates (none pays now).
- `exp/osearch_f17.js` / `exp/osearch_r.js`: line-order local search against `fast17` / the real model (the real one is ~1 s per evaluation, too slow to be useful). `exp/try.js prog.js variants.json` evaluates string-replacement variants in parallel; `exp/apply.py` applies the chosen ones.
- `build/lib.js` runs the decoder template in trace mode: the true bits of the program in, probabilities out. Encoder and decoder therefore share one model implementation.
- Always run `verifier.js` on a built entry. Trace mode cannot catch e.g. an undeclared variable read in the decoder.

## 2026-12-04 cross-entry audit (3,316 B unchanged)

Tested cross-entry transfers from sibling entries (`b6/cross/`):

- **Exponent-absorbed learning rate (`1-c**-.01` dropping `/9`, from `../wordle`)**: −1 B raw (618 B), 0 B packed (541 B), +1.09 B ideal payload (`oeis_probe3.js`).
- **Radix binding (`B=142`, from `../wordle`/`../pokemon`/`../ten-hundred`)**: −2 B raw (617 B), +1 B packed (542 B) because RegPack already tokens `142` (`oeis_beam.js`).
- **C++ SA RegPacker (`../wordlist.asc/b3/pack.cpp` with `eval(J)`)**: 542 B vs `build/pack.js` 541 B (+1 B) due to escaping the two `\w` backslashes in template-literal format.
- **Head-char reuse (`e=i=4`, `HEAD="*"`, from `../ten-hundred`)**: starting `prog.js` with `s` (`115`) lands `init_cv=0.098653` inside the exact `[0.098592, 0.100352)` window (−1 B payload), but both `z↔s` global swap (+3.95 B ideal) and moving `s=[0n]` to line 0 (+3.14 B ideal) cost more in identifier/header locality (`oeis_i4_all.js`, `oeis_e4.js`, `oeis_move_s2.js`).

## 2026-12-04 round (3,384 → 3,316)

Model & decoder (`entry.tmpl.js` + `b6/build_new.js` + `b6/find_142.cpp`, 542 → 541 B packed code, −23+ B payload from model/coding):

- **Drop `p=1/++t` and replace `Math.log(c)` with `1-c**-.1`** (−5 B net): `y=R/++t|1`, gradient `(b-1/t)*(1-c**-.1)/9` (cf. `../ten-hundred` and `../wordle`), saving both decoder bytes and ~1 B of payload.
- **Negative-residual number-shape regex `/0*.?.?0*$/`** (−3.6 B payload, 0 B code): the old `/.?0*.?0*$/` broke across the two-char `,-` separator in the `g3` data block; `/0*.?.?0*$/` matches across both `,` and `,-` without crossing newlines.
- **Third weight set `[,A.slice(-2),o]` via `w.map`** (−13 B payload, +8 B packed code): `w=[-o,d,[,A.slice(-2),o]].map((c,j)=>g[c]=g[c]||x.map((c,j)=>.08))` adds a collision-free (leading-comma) weight set keyed by the last two class symbols × bit-tree node, unifying prediction and updates in `w.map(q=>...)` (`q` reused as the arrow parameter so `q[j]` repeats 3 times, −2 B packed).
- **Base-142 range coding (`+15`, `R*=142`)** (−4 B payload, 0 B code; cf. `../ten-hundred`): multi-threaded C++ encoder (`b6/find_142.cpp`, bit-exact with JS trace including the `NaN+bool` quirk on chars 1–3) searched small adjacent delta-block swaps and thresholds to find a valid 1/2-byte UTF-8 encoding (`th=9e6`, 2,764 B payload).
- **Decoder variable swap `R↔e`** (−1 B packed, 542 → 541 B).

Program (`src/prog.js`, payload 2,831 → 2,764 B):

- **Rare-identifier elimination & live-range merges** (`_→x`, `Q→F` moved before use, `q→a`, `W→u`, `O→a`, `H→e`, `Z→a`, `u→a`, `y→h`): removes 9 rare ASCII symbols from the 7-bit character tree.
- **Exhaustive C++ identifier bijection & swap search (`b6/opt_id_bijection.cpp`) + per-line local renames**: optimizes all 35 remaining single-letter identifiers (unused renames and pairwise swaps) against the exact 3-weight-set model, plus per-line `k→h` local renames.
- **Exact-model block reordering (`b6/opt_order.cpp`, `b6/opt_order2.cpp`)**: reordered the helper definitions, the 117-line delta-count block, the 30 atomic standalone sequence groups, and the data blocks under the exact 3-weight-set model.

## 2026-12-03 round (3,475 → 3,384)

Program (`src/prog.js`, payload 2,907 → 2,831 B, −76 B):

- **A005470 via forward Euler transform of A003094** (−12.7 B): A005470 (unlabeled planar graphs) is the Euler transform of A003094 (connected unlabeled planar graphs), so `L(99,X(13,n=>t[n]))` computes it directly from the decoded A003094 array `t` instead of storing it verbatim.
- **3rd-order log-polynomial geometric predictor (`g3`) for 8 growing data sequences** (−43 B): A000105, A000109, A006966, A000112, A055512, A000609, A001035, and A003094 are stored as residuals from `o[n-1]**4n*o[n-3]**4n/o[n-2]**6n/o[n-4]` (for `n>3`), cutting 214 raw digits (1,258 → 1,044 chars) with one shared 105-char loop. Placing A003094 last leaves it in `t` for `X(13,n=>t[n])`; greedy swap search over the remaining 7 lines saved −2.4 B, using `\ns=` instead of `;` saved −1.3 B, and renaming `d`→`x` in the decoder line saved −0.8 B.
- **First-difference coding of Mersenne prime exponents (A000043)** (−8.2 B): `L(99,I=[...].map(k=>t+=k,t=0))` saves 34 raw chars while letting the model exploit evenness of all differences after `3-2=1`.
- **Uniform `L(99,...)` and `A+=` absorption** (−8.1 B): exact-length `L(k,...)` calls unified to `L(99,...)` (−4.6 B), and Kolakoski `S(108,...)` absorbed into the `A+=` delta block (−3.5 B).
- Measured and dropped: `g4` hybrid for `n>=6..10` (+25..33 chars), Tutte asymptotic residuals for A000109 (+20.8 B vs `g3`), `L=(a,n)` arg swap (+10.0 B), Lucas–Lehmer up to `p<=4500` (+15.8 B), A000001 partial formula + 36 exceptions (+5.6 B), half-differences `2*k||1` on Mersenne exponents (+0.8 B), `g` exponent accumulation (+3.4 B).

Decoder (`entry.tmpl.js` + `build/pack.js`, packed code 557 → 542 B, −15 B):

- **Self-contained beam-search RegPack crusher** (`build/pack.js`): supports nested token definitions via prepend/append ordering, saving −4 B on the baseline template (557 → 553 B).
- **Zero-brace inner loop** (−4 B packed): moved `x,w,v,t,q,p` into the renorm `for` init and `R=...,x.map(...),o+=o+b` into the `o`-loop post-expression, removing `{`, `}`, and `;`.
- **Range-coder `h` update** (−4 B packed): `h=h/141|0||14+(g+0).charCodeAt(i++),X=X*141+--h%141` (cf. `../pokemon/entry.tmpl.js`), saving `,h=h/141|0`. `build/lib3.js` updated to match.
- **Class symbol `'a'` → `1`** (−2 B packed, +1 B payload, −1 B net): `s.replace(/\w/g,c=>1/c?0:1)`.
- **Hyperparameter retuning** (−1 B packed, −1.1 B payload): `.12`, `/95`, `6-~(g[c+b]*.8)`, `*=.92`.
- Measured and dropped: `v=g[A.slice(-2)]` (−3..6 B payload, +6 B packed code), incremental number-length difference `u>l?9:l-u` (−16 B payload, +30 B packed code), match models, upper/lowercase class split, separate `v` learning rates, `d+D` / `A.slice(-2)+D`.

## 2026-11-29 second round (3,536 → 3,475)

Decoder (`b4/c1`–`c7.tmpl.js`, scored with `b4/tvp.js` / `b4/tvi.js` for the ideal size and `b3/tv.js` for built totals):

- Weight sets keyed `g[-o]` and `g[d]`, `d=s.slice(-1)` without the `'P'+` prefix: −2.
- `R=i=5` instead of `i=5,R=1`, with `z=` moved to the first line (the first char must now start with two 1 bits; `build3.js` reads the initial `R` from `R=i=N`): −1.
- Order-1 context as `d` in the context list: −3 (−4.2 payload; order 1 did not pay before the weight-key change).
- `D=''` in the init chain and `D-=(o==169)-(o==168)` (`''-x` is a number): −2.
- The class replace runs over the whole of `s` instead of `s.slice(-99)`: −2, same payload. The verifier takes about 1.2 s longer (3.4 s here, limit 100 s).
- Number-shape regex `/.?0*.?0*$/` instead of `/0*\D?0*$/`: −7. Constants retuned to `.11`, `.76`: −1.
- Measured and dropped: a terminator char instead of `!s[LEN]` (the char costs as much as the code saved), affine char remaps `o*K+C&127` (ASCII is best), priming the model on the unpacked decoder text (−10 payload, more code than that), RegPack variable reassignment (no gain), third weight sets and other weight keys, more contexts (orders 4/6/7/9, class orders 2/3/6/12, digit-explicit number shapes, word variants), other number-shape regexes (`/(.?0*){2}$/` ties, `.?0*.?0*.?0*` +12).

Program, by two subagents (helpers + block, standalone lines), together −45 payload:

- `P` and the divisor count share `Z(D(n).map(d=>1))` (−6), `V` removed in favour of `B(n^n+1)` (−6.6), `H` via `O`, A000262 `N(n-2)*N(n-1)`, `d**2`/`n**2`, A008279 as a recursion, `(-1n)**N(n)`.
- e and π digit loops as `R(400).map(…)` of the same shape (−10), necklaces inline with the previous output via an extra argument `t=o` (−3.6), A002658 shaped like A001699 (−3.1), Bernoulli odd case folded into `N(n%2?0:n)` (−2.1), Kendall–Mann index `n*n+n>>2`, secants `k%2-1`, and a few line moves.

## 2026-11-29 round (3,690 → 3,536)

- Formula golf in two halves by subagents. Helpers and block: −50.6 payload. The helper order was found by greedy move search (`b3/hs.js`, −13.6). Other changes: A000161 as `n?h(n)+1>>1:1` (−10.7), Carmichael as an lcm over all prime-power divisors (−7.4), and many small rewrites. The standalone lines: −96.4 then −4.0. Most of it came from renaming locals to the letters used elsewhere (automated per-line sweeps), line moves, and Kendall–Mann, Landau, A005036 (`u` returns `0n` for non-integer n), A002572 and Bernoulli (as an array) rewrites.
- Re-tuned model constants for the new program (`.13`, `/95`, `7-~(n*.8)`, `*.92`): −3.
- A rename sweep over the helpers and block under the new constants (`b3/rsweep.js prog tmpl out lo hi`): −4.2.
- The program must not start with `z` (or another char that starts with several 1 bits). Otherwise the leading base-141 digit is < 13, which no char can encode first, and `build3.js` reports `no encoding`. That is why `R=` stays first, at a cost of about 1 B.
- Measured and dropped:
  - Data digits cost 3.43 bits against log2 10 = 3.32, so better digit coding is worth only ≈15 B. Number lengths cost ≈85 B, but a length-extrapolation context (two previous lengths) saves only 13 B of payload for 57 B of code.
  - Slow or non-decaying counters, SSE/APM (both keyed by o and by o+d), mixer weights selected by how many contexts have been seen, `g[d+o]` weight sets, separate learning rates for the two weight sets, and context length/depth variants: all ≥ 0 net.
  - Lucas–Lehmer for the small Mersenne exponents (+15), and A003094 by inverse Euler transform of the A005470 data (+2).

## 2026-11-26 round (4,038 → 3,690)

- Base-141 payload in 1/2-byte UTF-8 chars (`build/build3.js`): −40. The base-144 variant with 3-byte chars codes 15 B less payload but costs ~25 B more decoder.
- Counter update split into winner/loser decay (`6-~(n*.79)` / `*.9`), learning rate 1/86: −14, no code.
- New formulas for former data lines (found by a subagent): A005588 (free binary trees admitting height n) by center/bicenter decomposition over rooted binary trees of bounded height with a full level k, A000602 (alkanes) by Newton-identity multisets of A000598 plus Otter's step through `E`, Kolakoski as `1+Z(o.map(x=>(n-=x)>-1))%2`, Hooley's Δ by brute force (`d*2.72` for e): together about −75.
- Formula golf over the whole program by two subagents (parameter renames to a common `n,k,f,d` style, `X`/`E` reshaped like `S`, A025487 as a first-occurrence-of-signature filter, Stirling/Eulerian recurrences shifted to plain `T(k,s)`, extra-argument folds, line moves): about −210.
- **Delta-coded term counts** (suggested by the author): the independent block after `I=` is sorted by term count and each call is written `S(A+=d,…)` / `S(A-=d,…)` with `A=0` before the block. Sorting alone costs +27 (similar lines drift apart), sorting + deltas is −9, five more standalone lines absorbed into the block −5, and an order search in the delta representation (`b3/osd.js`, signed deltas so any order is legal) another −4 (six seeds × ~2,500 moves; converged). Moving `A+=` into the helpers so that every call carries a bare delta is worse (+14): outside the block the counts follow dependency order.
- Measured and dropped: per-context priors (−6 payload) and per-context decays (−19 payload, more code than that), extra contexts (line head −16 payload for +16 code, sparse orders, match models), contexts written as regex literals (+21 code), other weight-set selectors, a learning-rate schedule over the payload position, dual-rate counters, `T(47,s=(n,k)=>…)` folds (+0.6 together, +4 each alone).
- Tools: `b3/tp.js` (program variants: correctness + exact model cost), `b3/tv.js` (template variants, built), `b3/tune.js` (coordinate descent on template constants), `b3/osd.js` (order search with delta-coded counts), `b3/absorb.py`, `b3/ideal.js`, `b3/kcost.js`.

## Compatibility

The official verifier embeds V8 directly (the repo mentions V8 7.0). So the program sticks to ES2018 + BigInt + `flatMap`: no `??`, `?.`, `.at()` or logical assignment. `exp/check.js` lints for those.

## Prior art (strategy only)

The leaderboard entries were consulted only for their general approach, and no code was taken from them:

- a000001 by Josep del Rio: a compressed JS program (formulas plus data in one stream) unpacked by a CM decoder;
- Hasegawa Sayuri's notes: about half of the sequences generated by formulas with shared primitives, and the rest stored with rANS plus an order-2 model.

## Log (this round, 4,214 → 4,038)

- RegPack the decoder (no renaming): −23.
- `L=s.length` removed (`s.slice(-1)`, `s.substr(-j,j)`): −7; `p=` moved into the renorm `for(` init: −1.
- Word + class-8 contexts, weight init .12: −35; count increment 6 → 9: −1.
- A005036 by formula (ternary-tree g.f. with u(n,r) = r·C(3n+r,n)/(3n+r)): −11. A001034 as PSL(2,q) orders for prime powers 5 ≤ q ≤ 71 plus 11 listed orders: −21.
- Small rewrites, mostly for similarity to neighbouring lines: Landau over distinct parts (−6), Stern's `~((2n)**.5-.5)` (−4), Jacobsthal as a recurrence next to Fibonacci (−5), A001057 as `n%2-~~o[n-1]` (−2), e-digits loop shaped like the π loop (−5), lcm via `x` (−2), `6*n-3` (−2), Motzkin `3*(n-1)` (−3), reorder by `fast17` search (−4).
- `x.map(_=>.12)` → `x.map((c,j)=>.12)` (twice): +8 raw but −2 packed, because `x.map((c,j)=>` then occurs 4 times. A single-letter parameter gains nothing, and `R<<=7` instead of `R*=128` is −1 raw but +1 packed.
- `y=R*p|0||1` → `y=R*p|1` (forcing an odd split point also keeps it ≥ 1; the split moves by at most 1 of R ≥ 9e6): −3, payload unchanged. `9+g[c+b]*.9|0` instead of `8-~(g[c+b]*.9)` loses a fresh context's first count (+251); `g[c+!b]=g[c+!b]*.9` instead of `*=.9`: +2 packed.
- `(t*=(c=…)**W,Math.log(c))` → `Math.log(c=…,t*=c**W)` (the extra argument is evaluated after `c=` and ignored): −4 raw, −1 packed.
- Micro-golf sweep (v25–v28): `c=c*2+b` → `c+=c+b`, `1/(1+t)` → `1/++t`, braces → comma expression (−3); `z.map((j,k)=>…)` renamed to `(c,j)=>` to match the other maps (−5); `s.substr(-c,c)` → `s.slice(-c||1e9)` (−4); the context list written directly as `'',s.slice(-2),s.slice(-3),s.slice(-5),…` with the index added per bit in `x=z.map((c,j)=>j+c+o)`, after renaming the bit-context variable `c` to `o` (−20). Dropped: renormalization inside `Math.log` (+3 packed); no single-letter rename helps (`sweep_rename.js`).
- Tried and dropped: `with(Math)` (prog runs 13× slower inside `with`, 46 s here; decoder only: +9), SSE/APM (+50), a third weight set (+4 or more), more contexts (order 4/7, last-paren name, previous word, line head: all ≥ −1 net), tagged-template `slice\`-1\`` (+3 decoder, +4..6 per use in prog), more formula→data swaps (all positive).
