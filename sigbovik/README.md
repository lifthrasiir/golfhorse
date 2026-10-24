# golf.horse sigbovik entry

- `entry.js` — the submission, **551 bytes** (83 code + 468 data). The data string holds raw UTF-8 and one invalid byte (0xFF → U+FFFD), so upload the file as-is.
- `build/build.sh` — rebuilds `entry.js` from scratch (~1 min on 10 cores).
- `build/enc.cpp` — beam-search encoder; `build/mk.js` — wraps the data in the decoder and runs the verifier.
- `verifier.js` — copy of gh-verifier-lite: `node verifier.js sigbovik.txt entry.js`

## Decoder

```js
for(w=e=i=2;e=i-e/`DATA`.charCodeAt(i/2);)w=i++%65?w+e.toString(16)[9]:[console.log(w)]
```

- The 13 hashes are random, so nothing can be modelled; the job is to carry as many bits as possible per source byte, then turn them back into hex with as little code as possible.
- Each iteration hashes the state with one data char, `e = i - e/c`, and appends hex char 9 of `e`. Every char is read twice (`i/2`), so it has to produce two digits.
- `e` stays close to `i` (≤ 845, 3 hex digits), so `[9]` is always a deep fraction digit. That is what makes a one-digit index possible. A growing state (e.g. `e+=e/c`) needs `[12]`.
- Every 65th iteration prints the line. `[console.log(w)]` stringifies to `""`, so it also resets `w`. `w=2` supplies the first digit of the first line (it must start with `2`), and the lines may come out in any order.
- The loop ends when `charCodeAt` runs past the string: `i-e/NaN` is `NaN`.

## Encoder

The data string isn't computed, it's searched for. `enc` runs a level-ordered beam search over (exact `e`, finished lines, current line, byte cost):

- Children are generated in increasing byte cost; the level that overflows the beam is sampled randomly.
- Candidate chars are the 126 one-byte ones (ASCII minus `` ` `` `\` CR, plus U+FFFD), 1920 two-byte and 61439 three-byte chars. `${` is avoided.
- At each line start it branches over every unfinished line whose first digit matches.
- `e.toString(16)[k]` is emulated with bit operations. For radix 16, V8 prints the exact binary expansion, so the digit is a mantissa bit field. `enc --selftest` checks this against node on 4M values.
- Unreferenced ancestors are dropped every 8 steps, so memory stays at roughly the beam size.

The frame (hash, digit index, loop alignment, output direction) is selectable. Measured data bytes (`out/sweep*.txt`, `out/deep4m.txt`):

| decoder | code | data @256K | data @4M | total |
|---|---|---|---|---|
| `e=i-e/X`, `[9]`, `w=e=i=2`, forward | 83 | 468 | 468 | **551** |
| `e=e/X+i`, `[10]`, `w=e=i=1`, backward | 84 | 468 | 467 | 551 |
| `e=e/X+i`, `[9]` | 83 | 470 | — | 553 |
| `e=e/X-i`, `e=e/X+K` (K=6..9) | 83–84 | 469–475 | — | — |

- The result saturates at about 256K states: 4M gives the same 468.
- 4-byte chars (surrogate pairs, `--maxlen 4`) are supported but never chosen, because two 2-byte chars always beat them.

## Prior art (strategy only)

The hash-and-print idea and beam-search encoding follow luke_g's write-ups and joseprio's notes for auroch/bison (549–550 bytes, hash `e+=e/c` with `[12]`). The decoder above uses a different hash and loop alignment, and the encoder was written from scratch.
