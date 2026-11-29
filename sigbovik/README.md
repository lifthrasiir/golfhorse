# golf.horse sigbovik entry

- `entry.js` — the submission, **550 bytes** (83 code + 467 data). The data string holds raw UTF-8 and one invalid byte (0xFF → U+FFFD), so upload the file as-is.
- `build/build.sh` — rebuilds `entry.js` from scratch (~15 s on 10 cores).
- `build/enc.cpp` — beam-search encoder; `build/frames.js` — the decoder frames (hash form, digit index, `++` placement) and their code; `build/mk2.js` — wraps the data in the decoder and runs the verifier; `build/sweep2.js` — screens every frame.
- `verifier.js` — copy of gh-verifier-lite: `node verifier.js sigbovik.txt entry.js`

## Decoder

```js
for(w=e=i=1;e+=e/`DATA`.charCodeAt(i/2);)w=++i%65?e.toString(16)[10]+w:[console.log(w)]
```

- The 13 hashes are random, so nothing can be modelled; the job is to carry as many bits as possible per source byte, then turn them back into hex with as little code as possible.
- Each iteration multiplies the state by `1+1/c` and prepends hex char 10 of `e`. Every char is read twice (`i/2`), so it has to produce two digits.
- `e` only grows, and it must stay below 16^9: with 10 integer digits (16^9 ≤ `e` < 16^10) index 10 is the `.`, and `e` grows at most 2× per step, so it cannot jump over that band. The growth budget (ln 16^9 ≈ 25 nats) is just about what the natural character mix uses (24.6 in the entry); see `--keepmin` below.
- Every 65th iteration prints the line. `[console.log(w)]` stringifies to `""`, so it also resets `w`. `w=1` supplies the last digit of the first line (the one ending in `1`), and the lines may come out in any order.
- The loop ends when `charCodeAt` runs past the string: `e/NaN` is `NaN`.

## Encoder

The data string isn't computed, it's searched for. `enc` runs a level-ordered beam search over (exact `e`, finished lines, current line, byte cost):

- Children are generated in increasing byte cost; the level that overflows the beam is sampled randomly, or with `--keepmin` its smallest-`|e|` states are kept. That choice is free (they all cost the same), and for a growing state it slows the growth: `[10]` gains a byte and `[9]` stops dying.
- `--mu M` instead overgenerates (`--og`, default 2×) and keeps the lowest `cost + M·ln|e|`, a Lagrangian price on the growth budget. The first-moment bound says the budget is almost free (no limit 462.8, [10] 463.0, [9] 463.4), and `M` ≈ 0.22 bytes/nat is the saddle-point price for `[9]`.
- Candidate chars are the 126 one-byte ones (ASCII minus `` ` `` `\` CR, plus U+FFFD), 1920 two-byte and 61439 three-byte chars. `${` is avoided.
- At each line start it branches over every unfinished line whose first digit matches.
- `e.toString(16)[k]` is emulated with bit operations. For radix 16, V8 prints the exact binary expansion, so the digit is a mantissa bit field. `enc --selftest` checks this against node on 4M values.
- Candidates are first screened on their first digit with a branch-free scan (`digit_fast`: one multiply by a power of 16 per exponent), and `expand` rejects on the same fast digit before the exact one. Results are bit-identical to the unfiltered search, about 3.5× faster.
- Unreferenced ancestors are dropped every 8 steps, so memory stays at roughly the beam size.

The frame is selectable: hash (`--hash`, `--k`), digit index, and the offsets of `i` in the read, the hash and the line test (`--r --h --t`, which fix `w=e=i=` and the output direction). `frames.js` lists 41 hash forms; `sweep2.js` screened all 1301 frames of at most 83 bytes at a 32K beam (`out/sweep2_32k.txt`), the best ones were rerun at 256K (`out/sweep2_256k.txt`) and 1M–4M (`out/deep2.txt`, older runs in `out/sweep*.txt`, `out/deep4m.txt`):

| decoder | code | data @256K | data @1M | data @4M | total |
|---|---|---|---|---|---|
| `e+=e/X`, `[10]`, backward, `--keepmin` | 83 | 467 | 467 | 467 | **550** |
| `e+=e/X`, `[10]`, backward (seeds 1–3) | 83 | 467 | 467 | — | 550 |
| `e+=e/X`, `[11]`/`[12]`, other alignments | 83 | 467–469 | 467–469 | — | 550–552 |
| `e+=e/X`, `[9]`, backward, `--mu 0.3` | 82 | 469 | 468 | 468 | 550 |
| `e=i-e/X`, `[9]`, forward (previous entry) | 83 | 468 | 468 | 468 | 551 |
| `e=9-e/X`, `e=e/X+K`, `e=i+e/X`, … `[9]` | 83 | 468–472 | 468–470 | — | 551–553 |

- Every frame saturates: beyond ~256K states a frame's result no longer depends on the beam or the seed. The first-moment bound is about 463, ~464.5 with the branching-random-walk log correction; the beam can't follow paths that go more than ~3–4 bytes above the cheapest level, and each extra byte of band costs ~140× more states. Frames differ by about ±1 byte, which is the only lever left.
- Dead ends among the 82-byte frames: `e+=X/e`, `e+=X/i`, `e-=X/e` (the first step `V+c/V` is dyadic, so digit 9 doesn't exist), `e+=i/X` (both digits are multiples of 1/c, so the second is nearly fixed by the first), `e*=i/X` and relatives (the log drift far exceeds the range), `e-=e/X` (shrinking by `1-1/c` dies).
- Every `toString(16)[k]` hash tried is random-like: the 126 one-byte chars give ~99 distinct digit pairs per state (`stat.js`), as a random map would.
- A NEON version of the scan (reciprocal multiply, exponent-built scale) was slower than the scalar one on an M4 and was dropped.
- 4-byte chars (surrogate pairs, `--maxlen 4`) are supported but never chosen, because two 2-byte chars always beat them.

## Prior art (strategy only)

The hash-and-print idea and beam-search encoding follow luke_g's write-ups and joseprio's notes for auroch/bison (549–550 bytes, hash `e+=e/c` with `[12]`). The decoder above uses a different hash and loop alignment, and the encoder was written from scratch.
