# golf.horse oeis entry

- `entry.js` — the submission, **3,076 bytes** (534 decoder, packed, + 11 wrapper + 2,531 payload). The payload is a comment holding raw 1-, 2- and 3-byte UTF-8 chars (NUL/CR included), so upload the file as-is.
- `entry.tmpl.js` — the unpacked decoder with `DATA`/`LEN` placeholders (packs to 534 B). Its one-letter names come from the search in `b8/co.js`; the text below uses the older, mnemonic names.
- `src/prog.js` — the program that the payload decodes to. It prints all 176 lines; `node exp/check.js src/prog.js` checks it line by line.
- **Build**: `node b8/build.js entry.tmpl.js src/prog.js entry.js` (~6 s; reads base 141/142 and the threshold from the template, falls back to other thresholds if needed, self-checks the range code, RegPacks with beam 32). Then `node verifier.js oeis.txt entry.js`.
- `build/build3.js` — older encoder for the pre-`w=[...x,...z]` templates (does not match the current template). `build/lib3.js` is its trace mode.
- `build/build2.js` — encoder + packer: `node build/build2.js entry.tmpl.js src/prog.js entry.js`. It runs `build/build.js` (the encoder, unpacked output) and then RegPacks everything after the `g=_=>/*DATA*/0;` prefix with `build/pack.js`.
- `build/pack.js` — self-contained RegPack-compatible beam-search crusher (no var renaming, supports nested token definitions via topological prepend/append ordering); verifies each candidate by exact round-trip unpacking.
- `verifier.js` — copy of gh-verifier-lite: `node verifier.js oeis.txt entry.js` (about 11 s unloaded, 18–21 s under load; see Runtime below).

## Structure

`entry.js` is a context-mixing decoder; it decodes `src/prog.js`, then `eval`s it.

The program computes most sequences from formulas, using shared helpers: divisors, Möbius, gcd, binomials, the Euler transform, cycle-index sums for graph counting, and so on. The rest are stored verbatim inside one template literal. That data compresses to about 3.5 bits per char, which is cheaper than many formulas, so a formula is kept only if it beats its data in the packed size (`exp/swap.js`).

The independent sequence lines are sorted by their body text, so that similar code ends up adjacent for the model (`exp/reorder.py`). That block and the data lines were then reordered by local search against the proxy model (`exp/osearch.js`).

## Model

The model works on 7-bit symbols, MSB first. Each context gives a count-based input ln((n0+1)/(n1+1)). On each update the observed bit's count becomes `5-~(.8*n)` (6+⌊.8n⌋) and the other count is multiplied by .93. Product-form logistic mixing combines them: p = 1/(1+Π r^w), with gradient `R=(b-p)*(1-r**-.1)/16`. The rate decays across the weight sets: `w.map(q=>q[j]-=R*=.93)`, so the first sets (with the bit-tree node) learn about 2.4 times faster than the matching ones without it. (These constants are near a flat optimum and were picked by the base-142 lottery.)

The 12 contexts `z` are computed once per char (current order in the template is chosen for packed size and payload together, because it also sets each weight set's rate): orders 0 (`1`), 2, 3, 5; the current word `s.match(/\w*$/)`; on the class string `A` (digits → 0, word chars → 1, other chars kept) the last 1, 4 and 8 classes, the number shape `/0*.?.?0*$/`, the current line `/.*$/`; the paren depth `D` alone and with the last class.

Weight sets: `w=[...x=z.map(…),...z]`, i.e. one weight vector per context value both with (`x=[c,j,o]`) and without the bit-tree node, 24 sets in total, keyed `g[[c,j]]`, initialised to .01 and summed.

A binary range coder reads the payload as base-142 digits: a 1-byte char `c` is the digit `c+14`, a 2-byte char is two digits (low digit first), read lazily through `h` (`h=h/142|0||15+(g+0).charCodeAt(i++)`, `X=X*142+--h%142`; bijective numeration, cf. `../wordle`). Not every code string maps to valid chars in base 142, so the program/threshold pair is picked by a lottery (`b8/lotdp.cpp`); base 141 always works and costs ~4 B more.

`exp/fast.js` is a hashed typed-array clone of the older (v15) model; `exp/fast17.js` adds the word and class-8 contexts and sits about 15 chars above the real size. It runs at 20–70 ms per evaluation and sits about 17 chars above the real ideal size. It drives the order search (`exp/osearch.js`) and the context experiments.

## Workflow

- `exp/ids.js` + `exp/meta/`: OEIS metadata for each line (A-number, offset, formulas).
- `exp/check.js prog.js`: line-by-line correctness, plus the compatibility lint.
- `exp/ev.sh prog.js`: check, then a real build size (unpacked). `exp/tt.sh prog.js tmpl...` prints the packed total per template; `exp/tv.js prog.js variants.js [tmpl]` evaluates template variants; `exp/try2.js prog.js variants.json [tmpl]` is `try.js` with packed totals (`J=` sets parallelism).
- `exp/linecost.js prog.js [tmpl]`: per-line cost under the real model. `exp/linemap.js prog.js`: which OEIS line each code line prints. `exp/swapr.js`: real-model formula→data swap estimates (none pays now).
- `exp/osearch_f17.js` / `exp/osearch_r.js`: line-order local search against `fast17` / the real model (the real one is ~1 s per evaluation, too slow to be useful). `exp/try.js prog.js variants.json` evaluates string-replacement variants in parallel; `exp/apply.py` applies the chosen ones.
- `build/lib.js` runs the decoder template in trace mode: the true bits of the program in, probabilities out. Encoder and decoder therefore share one model implementation.
- Always run `verifier.js` on a built entry. Trace mode cannot catch e.g. an undeclared variable read in the decoder.

## 2026-12-24 round (3,217 → 3,076)

Progress: 3,217 → 3,203 → 3,190 (base 141, formula golf) → 3,178 → 3,177 (base 142 with 3-byte chars, annealed) → 3,174 (more annealing) → 3,169 → 3,165 (decoder: decaying rate, shorter tail, 12 contexts). The 3,165 B entry has payload 2,620 (ideal 2,620.23): lr 23, count increment 7, loser decay .91, rate decay .93, threshold 4e6, rounding `|1`. A short annealing trial on Colab then gave the installed **3,164 B** entry, payload 2,619 (ideal 2,619.38): lr 19, count increment 5, loser decay .93, rate decay .93, threshold 3e6, `^1`; its program differs from the 3,165 B one only in `n*(n*3-1)/2`. Longer annealing (8 processes on Colab, 0.7 h) gave 3,163 B: payload 2,618, ideal 2,617.45, lr 17, the other constants as before. Alternating 5 minutes of annealing on 4 cores with a lottery on each result (`b8/roll.sh`) then gave 3,162, 3,160 and 3,159 B. The annealing then flattened out: the last 20 minutes on 4 cores took the best ideal from 2,614.39 to 2,614.32. Renaming the array `p` to `s` in the Euler-transform line and the line after it (`s=[0n]` repeats other text) gave −1.96 at once, and two more rounds gave a **3,158 B** entry: payload 2,613, ideal 2,611.82, lr 16, both decays .93, threshold 8e6, `^1`.

  **Formula changes** then took the ideal from 2,611.3 to 2,581.2 without touching the decoder; annealing after them gave a **3,125 B** entry (payload 2,580, ideal 2,579.48, lr 17, both decays .92, threshold 6e6, `^1`). What helped was making formulas reuse text that already exists, not making them shorter:
  - zigzag/Bernoulli numbers from a convolution recurrence written into `h`, instead of a helper function: -9.5
  - digits of e and pi as factorial sums `v(a(400).map(n=>10n**200n/y(n)))`: -7
  - binomial as a BigInt factorial quotient `y(n)/y(n-k)/y(k)` with all users changed: -4.4
  - a memo initialiser dropped by reusing another array: -3.2
  - necklaces/bracelets without the dependence on the previous line, Catalan numbers from the binomial, and two rewrites towards repeated text: -9

  A second set, on the annealed text, took it to 2,560.2, and annealing gave 3,104 B, 3,100 B and 3,093 B:
  - `M(L+=0,n=>n?S(...):1)` instead of `S(...)||!n`, the same shape as its neighbours: -4.3
  - Schröder, Catalan and Motzkin numbers all written as the convolution `v(a(n).map(k=>h[k]*h[n-k-1]))`: -2.3
  - both `u(94,r.flatMap(...))` lines mapped to pairs, then `.slice(1)`: -1.8
  - `h[n-1]` written out instead of a temporary, perfect numbers and repunits as quotients (`10n**i(n)/9n`), and smaller ones: about -4

  A sweep that tried about 12,000 small rewrites per second on every independent line gave eight more (-2.6 on the annealed text): the falling factorial also assigned to an unused variable, `(n,k)=>y(n)/y(n-k)` as `o=(n,k)=>...` (-1.0), `||1` after `.pop()` as in the neighbouring line (-0.4), `1` for `1n` and the reverse where the check allows it (-0.7 together), `z(n-=j)` (-0.3), and `n<2?n:` in the `l(40,...)` line (-0.1). Annealing after that gave 3,088 B and 3,087 B.

  A last set makes lines more alike even where that makes them longer (-4.8 on the best annealed text): unused results assigned on the `f(62).map(n=>p[n]=...)` line and on both `f(20).map(n=>...)` lines, which pays only when all three have it (-2.3; the first alone looks 0.01 worse, so a greedy script drops it), `99` instead of `54` for the row that has exactly 54 terms (-0.6), `n*(n+2*n-1)/2` for `n*(3*n-1)/2` (-0.45), `||1n` after `(++n)[1]` (-0.2), `(2*n-1)**.5` (-0.1), and the falling factorial assigned to `n` (-0.9 where it was not yet assigned). That gave 3,080 B (payload 2,535).

  Ten more small edits, five of them on pairs of lines (-2.7, ideal before annealing 2,532.67): `p` and `a` swapped in the `c=(p,n,a=[])=>` line (-0.66), `l(09,` for `l(9,` (-0.64; legal only in sloppy mode), `f(++n)` for `f(n+1)` in both `.filter(Q)` and `.filter(R)` (-0.28), `(n,j)` order in the gcd and the divisor helper lines (-0.27 each), `r(99,t=e(2400)` (-0.20), both `.pop()||1)` -> `||1n)` (-0.17), `n+n` for `2*n` in three places (-0.18). Annealing gave 3,078 B, 3,077 B and then the installed **3,076 B** entry (payload 2,531, ideal 2,530.79, lr 16, wa 5, both decays .93, threshold 5e6, `|1`), which passed on golf.horse and is in 1st place. Annealing has stalled there: the last 40-minute cycle on four seeds gained 0.22 B, and eight 10-minute seeds after it 0.05 B. The best program, `src/next.js` (ideal 2,530.39, 176/176), still packs to 2,531 in every lottery ticket; start from it next time. The decoder packs to 534 B when the loser decay and the rate decay are equal (.92 or .93) and to 535 B in the unequal cases tried (.92/.93, .92/.94, .93/.92); renaming variables did not recover that byte.

The packer must avoid `*/` inside the payload. `build.js` used to reject such an encoding and `lotdp` did not notice it, so a 2,617 hit could not be built. Both now run the packing DP with a state for "the last char is `*`", which cost 1 B in that case; a payload may end in `*`.

### Tools

- **3-byte chars make base 142 practical.** The decoder `15+(g+0).charCodeAt(i++)` with `h/142|0||…` reads any code unit unchanged: a 3-byte char is 3 digits when its code + 15 ≥ 20306 (no loss), or 2 digits (1 B lost). `build.js` `pk()` is now a shortest-path DP over 1-, 2- and 3-digit chars. About 30% of tickets encode, against roughly 1 in 2,000 before, so the lottery now also finds payloads at or just below the ideal size.
- **`b8/lotdp.cpp`** — the matching lottery: `lotdp prog.js <max payload> <threads> <LOTCFG entries>` scans lr × wa × lm × dec × thresholds × roundings in 1–2 minutes on 2 cores. Of the rounding constants only `|1` and `^1` pack to the minimum. Build a hit with `mkt.js` and `build.js`.
- **Leftover state and `undefined` as sources of savings.** These beat the usual operand and letter tweaks: see the first group below. Sweeps that try every single-token deletion found most of them.
- `b8/opt.cpp` still uses the old 2-byte `try_encode` for its built-in lottery; run it without `LOT` and use `lotdp` afterwards.

- **`b8/co.js`** — anneals packed decoder size plus ideal payload together, over context order and choice, constants, spellings and one-letter names: `node b8/co.js src/prog.js <seconds> <seed> out.json [init.json]`. It needs `b8/srv` (`srv.cpp`). `out.json` holds the decoder text; put `g=_=>/*DATA*/0;` in front and `LEN` for 8900 to get a template.
- **`b8/mkt.js`** sets lr, wa, lm, dec, threshold and rounding in such a template (`mk142.sh` only fits the older ones). `cm.h` has the new key `dec`; `lotdp` scans it, with lr from `LR0` to `LR1` (default 14–28). `build.js` accepts the new decision tail and any one-letter names.
- **`b8/oa.cpp`** — single-thread annealer with a time limit, an operand-swap move `o`, and copying of better states between seeds. Pass the model as arguments, e.g. `ctx=num,A1,word,A1D,Aline,A8,s5,s3,s2,A4,e,D lr=18 wa=5 wm=0.8 lm=0.93 dec=0.93`.

### What worked: decoder

- **Learning rate that depends on the weight set:** `q[j]-=R*=.93` instead of `q[j]-=R`: about −5.4 payload for +3 packed. Free per-set rates would give about −10, but simple formulas such as `/(k+5)` cost +6 or more.
- **Decision tail** `e-=y=e/++t|1,(b=X<y)?e=y:X-=y`: −2 packed. After the assignment `e` already holds the 0-branch range.
- **`w=[...x=z.map(…),...z]`:** −2 packed.
- **Dropping the order-1 context `s1`:** worth only 2.5 B of payload under the new rates, less than its code.
- **Re-ordering the contexts** for the new rates: about −1 to −2.

### What worked: program (ideal bytes; letters as before the last annealing)

- **Initialisers that are not needed:**
  - `h=[]` in the Euler transform `B`: −2.1.
  - `h=[]` in the g3 loop: −1.7.
  - `c=[]` in the a(20) loop: −2.1.
- **Missing arguments:** in the 9-term line `l(9,…r(k,10)-r(k,n-k)…)` and its helper `u(n,10)` the second argument can be left out, because `undefined<0` is false: −4.2.
- **Printing:** `t=(k,c)=>console.log(c.slice(0,k))` without `+''`: −2.7. The official verifier.cpp converts arguments with `String::Utf8Value`, so arrays print as `1,2,3`.
- **Near-copies of other lines:**
  - Kendall–Mann over `a(400)`: −2.3.
  - Landau with `sort((v,k)=>v-k).pop()`: −2.3, and passing `k` instead of `k+1`: −1.0.
  - Fraction lists sharing `v>1?[k,v]:1`: −1.8.
  - `B(40,…)` for `B(17,…)`: −1.3; `a(400)` for `a(72)`: −0.8.
  - π(n) as `n&&Q(n+1)+h[n-1]`: −1.4.
  - A002572 with `.slice(1)`: −1.4.
  - `c[k]*i(R(n/k))` operand order: −1.0; Bernoulli `g[n-1]*i(…)`: −0.9.
  - φ and ψ through `R`, the lucky sieve with `-~k%r[n+1]`, π digits, `(n+o)[0]` for `(n+'')[0]` (`o` is a function, so the sum is a string): 0.5–0.9 each.
- **Annealing** after the merge: −2.7 in about 25 minutes on 2 cores, then −1.4 in 12 minutes after the last edits.

### Measured and dropped

- Decoder: one closure per context holding ratio and update: +11 packed or more. Count pair as one array: +16. Rates that depend on time or on the bit-tree node, and sharpening the mix: at most −0.3. Per-input rates −3.2, per-input initial weights −2.0, per-input exponents −3.2, all with free constants and before code cost. Other contexts (s4, s6, A2, A3, A6, sline, …): none gains as an addition.
- Posets from topologies (or the reverse) by ratio extrapolation, instead of g3: no gain. Mersenne exponents as mod-3 indices: +4.6. Radon closed forms: +4.8 and up. `Q` through `d(n)`: +3 and up. `k<0?0:c[[n,k]]…` reordered: +2.7 and up.
- `v*++v/2n` for `v*(v+1n)/2n`: +0.1 to +3.5.
- Decoder: `D-=` variants and the update written inside `w.map`: none smaller.
- Independent lines: replacing any single span by any frequent subexpression of the program found nothing below −0.2 on lines 27–102. The sweep ran out of time on part of 103–142 (a smaller token list covered those).
- Dependent and helper lines: 92,538 single-span substitutions gave 9,151 model-improving candidates. None of the 683 checked (largest gain first) was valid; the rest are unchecked.
- Late formula sweep (ideal bytes, against the text current at the time): a shared convolution helper +0.8 or worse; no `p=[]` reset in the sequence printer +4.3; primes tested by the second divisor +3.7; Carmichael by powers +8; Landau with `Math.max` +10.7; Euler inverse through `B` +0.3 and invalid; a factorial that accepts negative arguments +1.0 or worse; other spellings of the partition, chain-count, plane-partition and signature lines and other predictors for the long literals: no gain.
- 39,380 pairs of near-neutral edits on similar lines: only 5 beat their better member by more than 0.03 B, the best by 0.25. Not covered: groups of three or more, the convolution, chain-count and `v=(n,k)=>k<0?` helpers, the lucky-number setup, and part of the candidates on slow lines.

## 2026-12-09/10 round (3,263 → 3,217)

Progress: 3,263 → 3,261 (a `^1` rounding lottery hit) → 3,242/3,236/3,232/3,225 (round-1 formula-golf agents merged, plus annealing) → 3,219/3,218/3,217 (round-2 agents plus annealing). The 3,217 B entry has payload 2,669 (ideal 2,669.79), decoder 537 packed, and lr `/66`, count increment `8-~(…*.8)`, loser decay `*=.92`, threshold `6e6`, rounding `|1`. The leader was at 3,229 B when this round started.

### Tools

- **Rounding `e/++t^1` as an extra lottery ticket.** `|1` and `^1` pack to the same size, and each gives an independent coin flip for base-142 encodability, so they double the tickets per (program, lr, wa, lm, threshold). The pieces:
  - `cm.h` `try_encode(…, rx)` handles both roundings.
  - `opt.cpp` and `lot.cpp` loop over both. Hit files get an `_x1`/`_o1` suffix and are named `hit<pid>_…`, so several annealers can share `b8/lothits/`.
  - `mk142.sh` takes the rounding as a 7th argument.
  - `build.js` accepts `|K`/`^K` and stores `t` per step (`U[]`) for the self-check.
- **`b8/watch.sh dir`: an auto-build watcher.** It polls `dir/*.js` (symlinks to the annealers' `best*.js` work; it uses `stat -L`). When a file changes, it runs `exp/check.js`, then `b8/lot` over lm .91–.93 × wa 6–8 × lr 55–75 × {`|1`, `^1`}. It builds and verifies every hit that beats the current `entry.js` and installs it, along with `entry.tmpl.js` and `src/prog.js`. (`verifier.js` prints `Verified.` to stderr, so grep `2>&1`.)
- **Annealers:** three `opt4n` seeds in parallel (`TEMP=0.05 RESET=1.5 LOT=0.3`, moves `usbdrgl`), restarted from each merged program. They plateaued at ideal 2,669.2–2,669.6 after about 300k iterations. The best ideal reached was 2,668.65, but no encodable ticket gave a payload under 2,669.

### What worked: formula golf by region (subagents, scored with `b8/ev` and checked with `exp/check.js`)

The first round had three agents, each owning a disjoint line range of the annealed program. The second round had two agents: new formulas for expensive lines, and structural or cross-line changes. The results were merged by content, not by line number, because the annealer renames letters.

- **Lines 1–86: −14.0.**
  - Graph-count cycle exponent over all ordered pairs: `W(a.map(v=>W(a.map(k=>x(v,k)))-(v%2|h/2)))*h/2`, −2.5.
  - A002083 as `n?W(h.slice(n>>1)):1`, shaped like Stern's line, −1.6.
  - `U=c(400)` to match the later `c(400)`, −1.1.
  - Sum of squares as `W(c(n+1).map(k=>k**2))`, −1.1.
  - Sylvester `(v=h[n-1])*v-v+1n`, −1.1.
  - Primes `C(m+=1,P)`, −1.2.
  - Many operand swaps, e.g. `i(n)*y(n-1)`, and renames that turn a line into a near-copy of a neighbour.
- **Lines 87–145: −11.8.**
  - Radon `[1,2,4,8,9,10,12][o(n^n+1)-1]`, −2.8.
  - Golomb `-~h[n-h[h[n-1]-1]]` (h[-1] is undefined, so n=0 gives 1), −1.7.
  - `n%10==(''+n)[0]`, −1.4.
  - `o(n)%2-1`, −1.2.
  - `0**n`, −1.0.
  - Hooley `k<2.7*j`, −0.8.
  - Dedekind psi `R(j)&&n/j`, −0.4.
- **Lines 146–end: −7.1.**
  - Statement-order local search inside the region, −2.0.
  - A035099 `s[1]=40n`, −1.0.
  - A025487 range `c(2400)` with key `g(n).map(V)` (a weaker invariant than the prime signature, but its first occurrences still match), −2.3.
  - E4 `…*240||1`, −0.45.
  - `r=[0n]` folded into an extra argument, −0.56.
  - A letter swap in A005588, −0.7.
- **Mersenne exponents (from the user): −1.0.** The difference list halved and summed as `s+=k*2||1`.
- **New formulas (round 2): −3.2.**
  - `q=(h,n,k=1n)` drops two `,1n` arguments, −2.1.
  - Landau `l(48,r=(n,k=1,v=k)=>Math.max(…`, −1.1.
- **Structural changes (round 2): −5.5.**
  - Inline helpers `S` (4 uses) and `f` (2 uses) and delete them, −0.8.
  - Move the necklace pair A000031/A000029 into the delta block, −1.8.
  - Rewrite the odd-divisor sum as `map(j=>j%2&&j)`, like its neighbour, −1.1.
  - `C(m+=3,n=>Q(n)==1)` and `l(m+=1,n=>o(n))` instead of point-free `V`/`o`, −1.1.
  - Greedy helper reordering (`P`, `g`, `u`), −0.66.

The common theme: this model prices repeated code very cheaply, so a change pays when it makes a line look more like code that is already there. That is true even when the change is longer in raw bytes (inlining helpers, `n=>o(n)`, `c(400)`). A change that shortens raw code but breaks a repetition loses.

### Measured and dropped

The agent logs had many more entries. These are the ones worth remembering.

- **New helpers or abstractions all lose:**
  - `G(X,F)` for `W(g(X).map(F))`: +20.
  - Linear-recurrence helper: +25.
  - Triangle helper: +14.
  - e/π digit helper: +11.
  - `l` passing `i(n)` or `h[n-1]` as a 2nd argument: +1.4…+16.
  - Merging `w`/`W`: +6.
  - `++m` for `m+=1`: +8.
- **Shorter raw code that breaks a repetition:**
  - g3 loop `(h[n-1]*h[n-3])**4n`: +0.5.
  - Mersenne `.5` instead of `k*2||1`: +0.12.
  - A000311 with the k=1 term folded: +0.3.
  - q as a single sum: +3.6.
  - Kendall–Mann polynomial as a base-2^64 BigInt: +9.5.
- **Data rows:**
  - A000001 with the cyclic orders removed: +8.
  - A055512 via ρ(n)=L(n)/(n!·U(n)) from the A006966 row: +1 residual char.
  - A000019/A002106 prime positions as d(p−1)+2 plus residuals: +28.
  - g3 is the best integer log-linear predictor (≤6 lags) overall, and the current row and print orders are optimal under exhaustive permutation.
- **Model and decoder:**
  - x-set weights initialised from the z-set: +15, or at best −0.17 with a factor of .1.
  - Single extra contexts (s4, s6, s7, s8, A2, A3, A6, sline, wordD, s2D, A2D): each costs more code than it saves.
  - `ini` .007: −1 ideal, +2 packed.
  - RegPack beam 64/128: no change.
  - Decoder micro-variants: none packed smaller.
- **Encoding:**
  - The wordle 0xFF/U+FFFD trick would make base 142 always encodable (or base 143 a lottery) but costs about +8 B of decoder.
  - Base 141 always encodes, but costs about 4 B.

### Next steps

1. Annealing has plateaued, so further gains need new formulas. The cheapest remaining lines come from `b8/lc src/prog.js | sort -k2 -nr`, and the data rows (A000001, A001034 tail, g3 residuals) still dominate.
2. A third agent round could follow the theme above: look for lines that can be rewritten as near-copies of other lines, rather than for shorter formulas.
3. The scratchpad tools from the agents (variant evaluators `tv.js`/`t.sh`, rename and operand-swap sweeps, block absorb and extract sweeps) were not kept. Their essentials are `b8/ev` plus string-replacement variants.

## 2026-12-06 round (3,300 → 3,263)

Progress: 3,300 → 3,299 (threshold) → 3,294 (z order) → 3,290/3,289 (program search) → 3,288/3,286 (template golf) → 3,282 (search + palindrome) → 3,278…3,273 (base-142 lottery hits) → 3,272/3,270 (base 141 after more search) → 3,267/3,265/3,263 (base-142 lottery over (lr, wa, lm)). Template constants: lr `/68`, count increment `7-~(…*.8)`, loser decay `*=.91`, alpha `.1`, init `.01`, threshold `5e6`. `b7/` holds the previous round's probes of the `w=[...x,...z]` model (`sweep_xz*.cpp`, `lock_best.js`).

### Tools (`b8/`)

- `cm.h` — C++ replica of the current decoder model (exact JS key semantics hashed; `fast` mode = exp(sum log) + log tables, ~80 ms per evaluation; `exact=1` = the sequential `t*=c**w` chain). Matches the JS trace ideal to 3 decimals. Supports extra contexts (`ctx=` names: e, sN, AN, BN (digit-collapsed s), A1D/A4D/s1D, D, num, word, Aline, sline, Bline, A1run, wordD), extra weight-only sets (`wx=`), `amode=1/2`, all hyperparameters, and snapshots (`Model::Snap`) for incremental evaluation.
- `ev` (`ev.cpp`) — ideal size of a program: `b8/ev prog.js [lr=65 ctx=... ...]`. `lc` (`lc.cpp`) — per-line cost.
- `opt3` (`opt.cpp`) — local search over `src/prog.js`. Moves: u (statement move), d (delta-block move with deltas recomputed), r (row swap in multi-line template literals), g (global single-letter bijection swap), l (swap an arrow parameter letter inside one statement). Evaluation resumes from the nearest snapshot of the current best (~2× faster). Every improvement is validated with `node exp/check.js`. The first program char is restricted to `p`…`z`: the range coder needs the first bits to be 1s, so e.g. a leading `b` has no valid encoding.
  - Lottery mode (env `LOT=margin LOTMAX=bytes LOTCFG="ctx=<template order>"`): every candidate within `margin` of the best is traced (fast mode with random lr 58–72 / wa 6,7 / lm .91–.93; `LOTEXACT=1` for the sequential-pow model; fast-mode hits were always confirmed by the JS build so far) and range-coded in base 142 at all thresholds 1e5…1.5e7. Valid encodings (2-byte chars must stay ≤ U+07FF) are validated and written to `b8/lothits/`. Base 142 saves ~4 B over 141, but only ~1 in 1,500–2,500 (program, params, threshold) tickets is encodable; the search walk supplies plenty of tickets.
  - Thresholds must stay ≤ 1.5e7: `e/++t|1` is ToInt32, so R·142 must stay below 2^31 (a C++ "hit" at 9e7 was bogus).
- `opt4` (`opt.cpp` with `TEMP=0.05 RESET=1.5`) — simulated annealing (worse moves accepted only for the always/mostly valid move types g, d, r; validated whenever a new best is reached, reverting on failure), plus moves s (swap two statements) and b (move a block of 2–5 statements). Its built-in lottery draws random (lr, wa, lm) per trace and names hit files `hitN_<payload>_<th>_lr.._wa.._lm...js`.
- `grid.sh prog.js maxpayload` — pauses a running `opt4`, runs the base-142 lottery over lr 55…75 × wa 6,7,8 × lm .91,.92,.93 in fast mode (~10 s), resumes. Build a hit with `b8/mk142.sh lr wa lm .1 th out.tmpl.js` + `b8/build.js`.
- `bank.sh prog.js tmpl.js` — build with every threshold, verify, install only if strictly smaller. `lot` (`lot.cpp`) — lottery over lr values for a fixed program: `NT=1 b8/lot prog.js 142 60,61,... ctx=... lm=.. wa=..`.
- `build.js` — generic builder (base 141/142 auto, threshold fallback list or explicit `th1,th2`, self-check). `pk.js` (packed size of a template), `var.js` (string-replacement template variants → packed size), `zperm.js` (random search over the `z` context order for RegPack), `gswap.js` (global identifier swaps), `rep.sh` (context replacement sweep).
- The best search state is `b8/p14.js`: ideal 2,714.38 (base 142), ~1.7 B better than the installed program, but no encodable shorter parameter set was found for it.

### What worked

- Range-coder threshold `9e6 → 6e5`: −1 (thresholds are free tickets for the payload rounding).
- Context order in `z` chosen for RegPack (random search; the order only changes float summation order): 545 → 540 packed.
- `[c,j,o]` with `g[[c,j]]` (keys parse unambiguously from the right): −1 packed. The order-0 context `''` → `1`, and `t=1` moved into the thisArg slot of `x.map(…,t=1)`: −2 packed (537). `*=.91` happens to pack 1 B shorter (536).
- Program search under the `w=[...x,...z]` model (moves above, then annealing once the greedy search stalled): about −24 B of ideal payload in total.
- Palindromes as `(n+'')[0]==n%10` (n < 700): −0.25.
- Base 142 (`R*=142`, `15+`) via the lottery inside the search, also varying the near-flat constants lr (55–75), count increment (6–8) and loser decay (.91–.93): −4.

### Measured and dropped

- Hyperparameters: near-flat optimum (alpha .1, lr 60–70, init .01, wa 6–7, wm .8, lm .91–.93), so they serve as free lottery parameters. Alpha .11 costs +1 packed; wm .7/.9 +3.8/+9; an order-0 context on the last bit `b` instead of `1`: +6.6.
- Extra contexts (ideal gain / packed cost): s7 −1.85/+2, s6 −0.9/+2, digit-collapsed `s.replace(/\d/g,0).slice(-7)` −6.3/+10, s5 → digit-collapsed s5 −4.2/+9; A2/A3/A6/A4D/A2D/s1D/s2D/wordD/A1run/sline ≥ −1.6. Extra weight-only sets (`wx=`: s1+o, A2+o, word+o, D+o, B7, s7, Aline+o): ≤ −1.3 for ≥ +5 code.
- Dropping contexts: D +2.35 (saves 2 packed), s1 +4.2, A1 +6.7, Aline +6.7 ideal.
- `A=s.replace(/\d/g,0)` as the class string: +70. `A` restricted to the current line (`` s.split`\n`.pop() ``): +2.1 ideal and +13 packed (RegPack does not like the newline), although it would make the decoder ~2× faster.
- Template micro-golf (packed deltas): `D-=o>>1==84&&o*2-337` +3, count update reorder `g[c+!b]*=.92,g[c+=b]=...` +3, `g[c=[j,c]]=g[c]||` +1, `[...[1,2,3,5].map(...)]` +4, `fill(.01)` +8, `c+[,j,o]` (precomputed string keys) +3 with no speedup.

### Runtime

The decoder spends ~5 s of ~11 s (unloaded) in the quadratic regexes `A.match(/.*$/)` and `A.match(/0*.?.?0*$/)` over the whole class string. The verifier takes 18–21 s here at load ~9.5 (the 3,316 B entry: 9 s at the same load). If runtime becomes a concern, `A.slice(-99)` before the two matches (+~10 B) or the per-line `A` (above) would roughly halve it.

### Next steps

1. Keep running `opt4` (annealing + lottery) from `b8/p14.js`: `TEMP=0.05 RESET=1.5 LOT=0.3 LOTMAX=<payload-1> LOTCFG="ctx=Aline,A8,s5,s2,word,A1,s3,s1,D,num,A4,A1D,e" ./b8/opt4 b8/p14.js out.js 400000 <seed> usbdrgl`, and run `b8/grid.sh` on each new best. Gains had slowed to ~0.5 B ideal per 15–30 min at the end.
2. Smarter moves: move a whole helper and re-letter its parameters; swap equal-delta neighbours; per-line renames beyond arrow parameters.
3. Formula golf of expensive lines (`b8/lc src/prog.js | sort -k2 -nr`): the data lines (A001034 tail, g3 residual rows, Mersenne differences) dominate.
4. RegPack: `zperm.js` converged at 537 for the current template; try `beam=64/128` in `build.js` and variants of the `x.map((c,j)=>` repetitions.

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
