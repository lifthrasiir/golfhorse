# golf.horse oeis entry

- `entry.js` — the submission, **4,038 bytes** (542 decoder incl. the `g=_=>/*`…`*/0;` wrapper, RegPacked + 3,496 payload). The payload is a comment holding raw 7-bit bytes (NUL/CR included), so upload the file as-is.
- `entry.tmpl.js` — the unpacked decoder with `DATA`/`LEN` placeholders (= `build/v28.tmpl.js`).
- `src/prog.js` — the program that the payload decodes to. It prints all 176 lines; `node exp/check.js src/prog.js` checks it line by line.
- `build/build2.js` — encoder + packer: `node build/build2.js entry.tmpl.js src/prog.js entry.js`. It runs `build/build.js` (the encoder, unpacked output) and then RegPacks everything after the `g=_=>/*DATA*/0;` prefix with `build/pack.js`.
- `build/pack.js` — RegPack 5.0.1 with variable renaming off (renaming breaks the `\w`/`\D` regex escapes), over a grid of crusher factors; it unpacks each candidate and keeps the shortest one that round-trips. It uses `../node_modules/regpack` by default (install with `npm i --no-save --no-package-lock --prefix .. regpack@5.0.1`), or set `REGPACK` to another checkout.
- `verifier.js` — copy of gh-verifier-lite: `node verifier.js oeis.txt entry.js` (about 3.5 s and 140 MB here).

## Structure

`entry.js` is a context-mixing decoder; it decodes `src/prog.js`, then `eval`s it.

The program computes most sequences from formulas, using shared helpers: divisors, Möbius, gcd, binomials, the Euler transform, cycle-index sums for graph counting, and so on. The rest are stored verbatim inside one template literal. That data compresses to about 3.5 bits per char, which is cheaper than many formulas, so a formula is kept only if it beats its data in the packed size (`exp/swap.js`).

The independent sequence lines are sorted by their body text, so that similar code ends up adjacent for the model (`exp/reorder.py`). That block and the data lines were then reordered by local search against the proxy model (`exp/osearch.js`).

## Model

The model works on 7-bit symbols, MSB first. Each context gives a count-based input ln((n0+1/9)/(n1+1/9)) (counts in units of 9, truncated). Both counts decay by 0.9 on each update. Product-form logistic mixing combines them: p = 1/(1+Π r^w). The learning rate is 1/99, and the weights start at .12.

The contexts are computed once per char:

- orders 0, 2, 3 and 5. Orders 1 and 4 did not pay for themselves.
- the current word: `s.match(/\w*$/)`, i.e. the identifier or number typed so far (−32 payload for +12 code).
- the class string of the last 8 chars (with the word context, −50 payload for +15 code, after the weight init went to .12).
- number shape: over the last 99 chars, letters become `a` and digits `0`; the context is the match of `/0*\D?0*$/`, i.e. the previous number's length, the separator, and the current number's length so far. In the data, this predicts where each number ends.
- the class string of the last 4 chars, from the same replace.
- the class of the last char, plus the paren depth. The depth is tracked incrementally from the decoded chars.

There are two weight sets, selected by the partial byte and by the previous char. Their weights are summed.

A binary range coder decodes 128 digits per char.

`exp/fast.js` is a hashed typed-array clone of the older (v15) model; `exp/fast17.js` adds the word and class-8 contexts and sits about 15 chars above the real size. It runs at 20–70 ms per evaluation and sits about 17 chars above the real ideal size. It drives the order search (`exp/osearch.js`) and the context experiments.

## Workflow

- `exp/ids.js` + `exp/meta/`: OEIS metadata for each line (A-number, offset, formulas).
- `exp/check.js prog.js`: line-by-line correctness, plus the compatibility lint.
- `exp/ev.sh prog.js`: check, then a real build size (unpacked). `exp/tt.sh prog.js tmpl...` prints the packed total per template; `exp/tv.js prog.js variants.js [tmpl]` evaluates template variants; `exp/try2.js prog.js variants.json [tmpl]` is `try.js` with packed totals (`J=` sets parallelism).
- `exp/linecost.js prog.js [tmpl]`: per-line cost under the real model. `exp/linemap.js prog.js`: which OEIS line each code line prints. `exp/swapr.js`: real-model formula→data swap estimates (none pays now).
- `exp/osearch_f17.js` / `exp/osearch_r.js`: line-order local search against `fast17` / the real model (the real one is ~1 s per evaluation, too slow to be useful). `exp/try.js prog.js variants.json` evaluates string-replacement variants in parallel; `exp/apply.py` applies the chosen ones.
- `build/lib.js` runs the decoder template in trace mode: the true bits of the program in, probabilities out. Encoder and decoder therefore share one model implementation.
- Always run `verifier.js` on a built entry. Trace mode cannot catch e.g. an undeclared variable read in the decoder.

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
