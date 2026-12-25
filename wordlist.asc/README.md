# golf.horse wordlist.asc entry

- `entry.js` — the current build, **77,908 bytes** (v43, 2026-12-25), about half of v15's running time. The payload is a comment holding raw 1-, 2- and 3-byte UTF-8 chars plus raw 0xFF bytes (read as U+FFFD), with a separate radix for each length; the packed code is a template literal with raw control chars. Upload the file as-is. **Passed on golf.horse (2026-12-25)**, as did v42 (77,924 B, commit 3979915), v41 (77,956 B, commit 3876f4c), v40 (78,017 B, commit c57a6aa), v39 (78,054 B, commit 50bca8c), v38 (78,072 B, commit 4ef5575), v36 (78,158 B, commit a165652), v35-r1 (78,205 B, commit 5425f2d), v35 (78,218 B, commit 8c3f19e), v30 (78,312 B, commit f13ce63; a repacked copy timed out later), v29 (78,345 B, commit 5db598a), v28 (78,383 B, commit 689c856), v26-pre (78,529 B, commit 48d36a0), v23-33 (78,567 B, commit 7f7809c), v21 (78,617 B, commit e1e0b7e), v20 (78,679 B, commit 68cac48) and v19-055 (78,757 B, commit acc6c1e) before it.
- `entry-slow.js` — the v10 model with the recursive hash `A` (82,535 B). It is kept for reference only: it is larger than `entry.js` now.
- `entry.tmpl.js` — the unpacked decoder of `entry.js` (= `b5/v43.tmpl.js`); the build substitutes the renormalization threshold (`d<...`) and the split constant `K` in `e=d*m|K`.
- **Build (v19 on):** `CELL='p[79]' b5/mk6.sh b5/v43.tmpl.js out.js 4 3 && node --stack-size=10240 verifier.js wordlist.asc out.js` (`b5/build6.js` makes the payload). It gives the same payload, the same unpacked code and the same size as `entry.js`; the packed bytes can differ, as the packer is random. `build6.js` stores the rounded probability in an extra element at the end of `q` (v19: `PCELL=1`, a cell of `p` above the weight sets), and must never use one the model touches: always run the verifier on a new build. **Build (v17):** `b5/mk.sh b5/v17.tmpl.js out.js 4 2 && node verifier.js wordlist.asc out.js` — `b5/build5.js` (trace + base-144 range encoder; searches `K=1..9` × thresholds `25e5,1e6..9e6,11e5..99e5,M/9..M/99` for a payload without `*/`), `b5/pack5` (`b5/pack.cpp` = `b3/pack.cpp` + `SEED` env; compiled on demand), unpack roundtrip check. The same command with `b5/v16.tmpl.js` reproduces v16 (commit 6871796) byte for byte; v17 has not been rebuilt that way yet.
- `b5/v16-full.js` (+ `.tmpl.js`) — **78,757 bytes**, the same model with two more contexts. Verified locally, but 424.7-425.6 G instructions, and it **timed out on golf.horse** (submitted 2026-12-24).
- `verifier.js` — copy of gh-verifier-lite: `node verifier.js wordlist.asc entry.js`.
- `build/` holds the v9 pipeline (7-bit coder), `b2/` holds v10–v11 experiments, `b3/` holds v12 scripts and C++ tools, `b4/` holds the v13 C++ simulators (`sim4*.cpp`) and logs, and `b5/` holds the v14 exact-JS experiment harness and logs.

## v43 (2026-12-25): 77,908 (`b5/v43.js`), passed on the server

- v42's form with a further search held to 36 weight sets, 51 contexts and the 2e-5 update threshold: `x` replaces the context `o+f.slice(0,3)+l`, `z+'^'+(h-a)+h` replaces `z+o+a+Math.min(h-a,3)`, output rate 3, new letter order.
- The search has flattened: 8 B in 90 minutes within these limits. Without them it goes back to a 37th set and the 1e-5 threshold, both too slow on the Xeon. A clearly smaller entry needs a new idea or more time per step.
- User time on the Intel Xeon against v26-pre, two rounds in both orders: **-2.7, -3.7, -3.0, -3.2%** (`t-43`, one context different, unpacked: -4.5, -2.7%).
- Build with `CELL='p[79]'`. Correct on Node 16 (same `Math.exp` as x64), 25 and 11.15, and with 24 of 24 noise seeds. Closest probability to a rounding boundary: 972 double steps. Weight bucket 0 unused; factor sums between -42.2 and 4.8. Peak 2.06 to 2.10 GB.

## v42 (2026-12-25): 77,924 (`b5/v42.js`), passed on the server

- v41's form with the search's contexts, sets, letter order and constants (`q` starts at -3.4, output rate 2.5, slot rate `.05+u/71`). The second layer's factor groups are now `Math.min(h-a,3)`, the last letter with the decision's character `yy`, and `n%8` with `h-w[0]>2`; the first two replace `h-a` and `Math.min(h,9)`.
- 36 weight sets. A 37th (`o`, the common prefix with the previous word) saves about 9 B, but `t-42s37` is only -1.7, -1.6% against v26-pre on the Intel Xeon and +2.2, +2.1% against `t-42thr`: too slow.
- User time on the Intel Xeon against v26-pre: **-2.7, -3.9%** (unpacked `t-42s36`: -2.9, -3.9%). An earlier 36-set state, `t-42thr`: -4.2, -5.7%, and +0.4% against v41; updating weights down to an error of 1e-5 instead of 2e-5 (`t-42`) costs +1.7% and saves nothing.
- Build with `CELL='p[79]'`. Correct on Node 16 (same `Math.exp` as x64), 25 and 11.15, and with 24 of 24 noise seeds. Closest probability to a rounding boundary: 14 double steps. Weight bucket 0 unused; factor sums between -40.3 and 4.0. Peak 2.05 to 2.10 GB.

## v41 (2026-12-25): 77,956 (`b5/v41.js`), passed on the server

- **History byte without a length marker.** A slot's byte of recent bits had a leading 1 marking how many bits it held; now it is just halved, with 99 added for a 1 bit. About 47 B less payload than v40, and shorter code. The byte's table index is the context number and the byte only (the decision type is not needed, the context number is worth 75 B, the slot's count hurts by 37 to 120 B), its input scale .7, and a new slot no longer resets it.
- Tuning is nearly flat: other forms and weights (32 to 120) gain at most 2 B; 29 or 33 history inputs instead of 27 are 2.6 and 5 B worse, 23 is 11 B worse.
- User time on the Intel Xeon: **-2.8, -3.8% against v26-pre**, -0.1, -1.0% against v40.
- Build with `CELL='p[79]'`. Correct on Node 16 (same `Math.exp` as x64), 25 and 11.15, and with 24 of 24 noise seeds. Closest probability to a rounding boundary: 77 double steps. Weight bucket 0 unused; factor sums between -46.7 and 3.9. Peak 2.05 GB.

## v40 (2026-12-25): 78,017 (`b5/v40.js`), passed on the server

- 36 weight sets, 27 history inputs, two products per step, no factor cache. A new slot starts at the previous context's prediction divided by the context's number, instead of half of it for the first 7 contexts only: 3 B shorter and about 5 B less payload. Shorter popcount (limit 3 instead of 4) and common-prefix functions, `%64` for `&63`, two context changes from the search.
- User time on the Intel Xeon: **-3.4, -4.3% against v26-pre**, +0.5% against v39.
- Build with `CELL='p[79]'`. Correct on Node 16 (same `Math.exp` as x64), 25 and 11.15, and with 24 of 24 noise seeds. Closest probability to a rounding boundary: 81 double steps. Weight bucket 0 unused; factor sums between -47.6 and 4.7. Peak 2.07 GB.

## Trials after v39 (2026-12-25)

- 36 weight sets, no factor cache, arguments reordered (`t-40`, about 78,049 B): -5.3% against v26-pre on the Xeon, one pair.
- One product per step instead of two is too slow there: in the update loop (-5 B) -1.6, -1.7%, in the sum loop (-4 B) +2.6, +1.4, +0.6%, in both (-11 B) +4.6, +3.4%.
- More model does not pay any more: 29 to 39 history inputs instead of 27 make the payload 1 to 2 B larger; the best of 21 further contexts saves 6 B for as much code.

## v39 (2026-12-25): 78,054 (`b5/v39.js`), passed on the server

- v38's model without cached factor sums (they are recomputed in the weight update; +0.7, +0.2% on the Xeon for about 7 B) and with a history of `x` one digit shorter in the code.
- Build with `CELL='p[79]'`. Correct on Node 16 (same `Math.exp` as x64), 25 and 11.15; the unpacked file passes 24 of 24 noise seeds. Closest probability to a rounding boundary: 290 double steps. Weight bucket 0 unused; factor sums between -45.8 and 2.6. Peak 2.06 GB.
- User time on the Intel Xeon against v26-pre (unpacked test files): **-2.9, -3.9%**; with 36 weight sets instead of 37 (about 6 B larger) -5.5, -6.0%.

## v38 (2026-12-25): 78,072 (`b5/v38.js`), passed on the server although it fails some noise seeds

- 37 weight sets, one clamped byte array instead of two (made from the Float32Array's own buffer), slot checksum `s+u&255`, shorter code for the last two words. Correct on Node 25, 16 and 11.15, but only with 19 of 24 noise seeds (+-1 ulp in `Math.exp`); v37-r1 passes all it was given.
- Cause, traced for seed 3: at decision 58,615 one weight's float32 store lies so close to a rounding boundary that the noise flips it; a rounded probability differs at decision 92,167 and the decoder fails 50 decisions later. The distance of the probabilities to a rounding boundary (397 double steps here) does not cover this. **Use 24 seeds from now on.**
- User time on the Intel Xeon: -5.3, -4.4% against v26-pre, +0.5, -1.6% against v36; correct in all four runs there (x64 Node 11.15).
- `Math.exp` really differs between engines: on arm64, Node 11.15 and 25 agree in every bit of a full run, Node 16 differs by one ulp in 964 of 2,000,000 inputs. On x64 (Xeon and EPYC) Node 8, 10, 11.15, 12, 14, 16, 18, 20 and 25 all give arm64 Node 16's values, so that one is the best stand-in for the server. v38 decodes correctly there, with the same stored weights as on arm64 Node 11.15.

## v37 (2026-12-25): 78,137 (`b5/v37.js`), verified locally, not submitted

- v36's form with 38 weight sets and 27 history inputs, constants and order from a search that charges time as bytes (6 B a weight set, 5.5 B a context, 2 B a history input). Input function `l/(l*l-.262)...`, `|l*l-.262|` never below 0.012.
- User time on the Intel Xeon (unpacked test files): **-3.1, -3.0% against v26-pre**, +0.6% against v36. With four products per step (about 78,141 B) -5.3, -5.4%.
- Adding more has stopped paying: of 25 more sets and 34 more contexts tried singly, the best set saves 10.8 B of payload for 10 B of code, the best context (`s.slice(-7)`) 4.9 B for more than that. 23 history inputs instead of 27 cost 12 B.
- Build with `CELL='p[79]'`. Verified on Node 25, 16 and 11.15 and with noise seeds 1 to 8. Closest probability to a rounding boundary: 32 double steps. Weight bucket 0 unused; factor sums between -45.9 and 3.9. Peak 2.1 GB.

- `b5/v37-r1.js` (78,131 B): the same model and payload arithmetic with a shorter slot formula, `(U[u+29]>>>5^s>>>15&511)<<3`, and four parentheses fewer. Same checks passed.

## v36 (2026-12-25): 78,158 (`b5/v36.js`), passed on the server

- v35-r1 with a history input for only the last 31 of its 51 contexts (the others carried almost no information), two more weight sets (36), no slot prefetch, two products per step in the mixer sum again, and constants retuned for the log-free input, now `l/(l*l-.26)/10-l*4.5` (`|l*l-.26|` never below 0.01).
- User time on the Intel Xeon against v26-pre, both orders (unpacked test files): **this model -2.9, -3.2%**; with four products per step -3.9, -4.9%; without the two sets, four products -7.1, -8.8%; with sets and prefetch, four products -6.9, -8.9%.
- Two more sets on v36's form (38, about 78,141 B, `t-h31ns4`): -0.9, -1.8% against v26-pre, too slow to submit. With four fewer history inputs (27, about 78,142 B) -3.2, -2.5%, with four products per step instead (78,147 B) -4.2, -4.1%, with both (78,147 B) -5.3, -5.5%.
- Weight rows of 80 floats starting on a cache line (float index 12 mod 16, as glibc puts big arrays 16 bytes past a page start; confirmed on Linux): only -0.8, -1.1% for about 13 B, dropped.
- Approximate prices there: weight set +0.9 to 1.7% for 8 to 10 B, context about +1.1 to 1.5% for 4 to 7 B, slot prefetch -3.5% for 28 B, four products per step -1.4 to -2.6% for 5 B.
- Build with `CELL='p[83]'`. Verified on Node 25, 16 and 11.15 and with noise seeds 1 to 8. Closest probability to a rounding boundary: 43 double steps. Weight bucket 0 unused; factor sums between -44.9 and 3.1. Peak 2.1 GB, 0.2 GB less than v30.

## v35 (2026-12-25): 78,218 (`b5/v35.js`), and 78,205 (`b5/v35-r1.js`), both passed on the server, 1st place

- Built for speed: v27's page-local slots with the slot prefetch, three factor groups, three contexts fewer than v33 (49), no `Math.log` in the mixer input (`(l=n[l/4])/(l*l-.27)/6-l*4` instead; `|l*l-.27|` is never below 0.02) and four products per step in the mixer sum, which needs an odd number of contexts.
- User time on the Intel Xeon, one pair each against v34 (unpacked test files): this model -14.3%, so about -12% against v21 (v26-pre: -6.1%). One context removed instead of three -12.1%, the same without page-local slots -5.8%, one factor group with page-local slots and no prefetch -11.8%.
- All 12 test files on the Xeon against v34, one pair each (g = factor groups, r = contexts fewer than v33's 52, L = page-local slots with the slot prefetch, n = page-local without it, none = v33's slots with it): g2r3L -14.9, g3r3L -14.3 (v35), g1r0L -13.2, g3r1L -12.1 (v35-r1), g1r1n -11.8, g3r3 -9.0, g2r3 -8.9, g1r1 -8.3, g1r0n -8.1, g2r1 -6.4, g3r1 -5.8, g3r0 -3.9%. Gaps under 2 points are ties.
- `b5/v35.js` itself against v26-pre on the Xeon, both orders: **-5.9, -5.7%**.
- Build with `CELL='p[99]'`. Verified on Node 25, 16 and 11.15 and with noise seeds 1 to 8. Closest probability to a rounding boundary: 35 double steps. Weight bucket 0 unused; factor sums between -42.9 and 1.5. Peak 2.30 GB.

- `v35-r1.js` has 51 contexts instead of 49 (one fewer than v33); -12.1% against v34 on the Xeon, and -2.3, -3.4% against v26-pre (unpacked test file). Build with `CELL='p[103]'`. Same checks passed; closest rounding boundary 84 double steps, peak 2.33 GB.
- Three full arm64 pairs on Node 11.15 against v30: v35 -12.0, -14.3, -10.8%, v35-r1 -11.2, -11.6, -10.3%.

## v34 (2026-12-25): 78,220 (`b5/v34.js`), ran out of time on the server, and 78,174 (`b5/v34-3g.js`), not submitted

- v33-1g and v33 without the weight prefetch loop; same payloads. On the Intel Xeon, against no prefetch: slot loop only -9.3%, both loops -7.3%, weight loop only +2.4%. On arm64 the weight loop had looked like an 11% gain.
- User time on the Xeon against v21: **v34 +2.3, +3.5%**, v34-3g +4.3, +4.4%.
- v34's timeout breaks the Xeon ranking: v23-33 had passed at +3.4%. All four submissions since v30's pass have failed (v31 twice, v30 again, v34), so the server may have become slower. `b5/v26-pre-r1.js` (v26-pre repacked, -6.1% on the Xeon, passed before) is a probe for that.
- Build with `CELL='p[105]'`. Verified on Node 25; the arithmetic is that of v33, which passed on Node 16 and 11.15 and with noise seeds 1 to 8.

## v33 (2026-12-25): 78,187 (`b5/v33.js`, three factor groups) and 78,233 (`b5/v33-1g.js`, one group), verified locally, not submitted

- Faster forms of v32 and v31: a second prefetch loop reads one weight of every set before the mixer loop, the factor groups are hashed once per decision and their cells are contiguous, and one context and one weight set are gone (52 and 34).
- Build with `CELL='p[105]'` (the factor update loop reads `p[99]`). Weight bucket 0 must stay unused, as in v32; checked.
- User time on the Intel Xeon against v21: **v33 +7.7, +7.2%** (in the range that failed), **v33-1g +4.9, +4.2%** (at the limit). Against v30, one pair each: v33 -4.9% (Ryzen), -2.4% (EPYC); v33-1g -8.1%, -5.4%.
- Time against v30 on Node 11.15, full arm64 pairs: v33 -9.1, -9.1, -8.7%, v33-1g -8.0, -10.6%. Peak 2.33 and 2.29 GB.
- Verified on Node 25, 16 and 11.15 and with noise seeds 1 to 8. Closest probability to a rounding boundary: 69 and 172 double steps.
- Removing the cheapest contexts from v33 costs +7.7, +20, +50, +79 B of payload for 1, 2, 4, 6 of them, before the shorter code.

## v32 (2026-12-25): 78,188 (`b5/v32.js`), verified locally, not submitted

- Each second-layer factor is a sum of three, all chosen by the decision type plus one of `min(h,9)`, `h-a`, and `n&7` with `h-w[0]>2`. Payload 75,862.0 B, packed code 2,424 B; 53 contexts and 35 weight sets. Build with `CELL='p[99]'`.
- **Weight bucket 0 must stay unused** (`p[0..34]` holds the set outputs): with another hash multiplier that used it, the model diverged. Checked over the whole run for v31 and v32.
- The sum of the three factors stays between -40.9 and 3.9 (start -10.8). Closest probability to a rounding boundary: 100 double steps.
- User time on Node 11.15, pairs. Ryzen 7 9700X: +9.5, +10.7% over v30, -3.9, -6.4% against v21. EPYC 7B12: +11.7, +16.3% over v30, **+3.9, +6.3% against v21**, near the slowest build that has passed (v23-33, +5.6, +6.6%). Held back for that reason.
- Time against v30 on Node 11.15, arm64: +14.4, +9.6, +4.5% on a busy machine; a near-identical build gave +9.1, +8.0, +9.3%. Peak 2.37 GB. Verified on Node 25, 16 and 11.15 and with noise seeds 1 to 8.

## v31 (2026-12-25): 78,226 (`b5/v31.js`), ran out of time on the server

- v30's second-layer factors are now chosen by `h-a` (prefix length minus the length of its suffix matched in the table) as well as the decision type, and each weight update is scaled by the set's factor. The set outputs are kept in `p[u]`. Payload 76,037.8 -> 75,960.3 B, packed code 2,374 -> 2,368 B; still 53 contexts and 35 weight sets.
- Build with `CELL='p[99]'`. `p[99]` and `p[0..34]` belong to weight bucket 0, which this model never uses: check that again after any change to the hashes or contexts.
- The factors stay between -10.7 and 7.1 over the whole run (start -3.6), so nothing diverges. Closest probability to a rounding boundary: 348 double steps.
- User time on Node 11.15, pairs. Ryzen 7 9700X: +1.1, +1.6% over v30, -13.1% against v21. EPYC 7B12: -0.3, +1.7% over v30, -6.9% against v21. Peak 2.34 GB on both, as v30.
- One full arm64 pair against v30: +2.2%.
- The timeout is unexplained: v30, at the same speed, had passed. `b5/v31-r1.js` is the same payload and the same unpacked code, packed again with another seed, for a second try (identical files are refused). It ran out of time too. `b5/v30-r1.js` is v30 repacked in the same way, as a probe: it ran out of time as well. So v30 passed at the limit, and v31 needs no cause of its own.
- **Timings on an Intel CPU fit the server results, those on AMD do not.** Xeon 2.20 GHz (Broadwell-EP, 256 KB L2, Colab), Node 11.15 user time, pairs: v24 (failed) +12.5, +12.4% against v21 (passed); v31 +0.9, +0.5% over v30; v30 +5.7% against v21. All builds on that CPU against v21: v26-pre -6.1% (passed), v23-33 +3.4% (passed), v30 +5.7% (passed once, failed once), v31 +6.0% (failed twice), v24-2step +7.7%, v24 +12.5%, v22 +28.5% (all failed). So the limit lies near +5%; v21 itself varies by 4% between pairs. Aim to be faster than v21 there. Denormal floats play no part: there are none in v21, v24, v26-pre, v30 or v31. Verified on Node 25, 16 and 11.15 and with noise seeds 1 to 8.

## v30 (2026-12-25): 78,312 (`b5/v30.js`), passed on the server

- **Second mixing layer:** each weight set's output gets a learned factor, one per decision type (`m`, `e`, `l`). On v29's model it saves 80 B of payload for about 48 B of code and 1% of time. The rest is later search results; 53 contexts, 35 weight sets. Payload 76,037.8 B.
- Build with `CELL='q[200]'` in the environment of `build6.js`: the encoder does not recognise the larger `q` and would otherwise put its rounding cell elsewhere.
- Time against v29, three full arm64 pairs on Node 11.15: +1.3, +3.7, +1.1%. Peak 2.33 GB. Verified on Node 25, 16 and 11.15 and with noise seeds 1 to 8.
- User time on Node 11.15, pairs. Ryzen 7 9700X: +1.7, +1.5% over v29, -12.6% against v21. EPYC 7B12: +3.0, +2.3% over v29, -5.3% against v21.
- Other structural ideas, full-length payload: factors also grouped by the longest-suffix context (64 groups) -12.5 B, weight updates scaled by the factor -8.0 B (both about break-even after code), uneven split of the mixer error -3.9 B, final probability correction (28 variants) +16.7 B at best, counter-state changes -1.4 B at best.

## v29 (2026-12-25): 78,345 (`b5/v29.js`, passed on the server) and 78,354 (`b5/v29-33.js`, not submitted)

- v28's layout with a further greedy and zero-code search: 53 contexts, 34 weight sets (v29-33: 33). Payload 76,124.6 and 76,147.4 B.
- Time against v26-pre, three full arm64 pairs on Node 11.15: v29 +8.6, +8.0, +8.6%, v29-33 +7.1, +8.3, +3.8% (v28: +8.0, +7.7, +6.5%). Peak 2.32 GB.
- User time on Node 11.15, pairs. Against v28, Ryzen 7 9700X: v29 +0.4, +1.0%, v29-33 +0.2, +1.1%; EPYC 7B12: v29 -1.3, +4.0, +1.3, +1.2%, v29-33 +1.0, -0.5%. v29 against v21: -15.5% (Ryzen), -9.4% (EPYC). So all three run at about the same speed.
- Verified on Node 25, 16 and 11.15 and with noise seeds 1 to 8. Closest probability to a rounding boundary: 43 double steps (v29), 7 (v29-33).

## v28 (2026-12-25): 78,383 (`b5/v28.js`), passed on the server

- v26-pre's layout (shared slot buffer + prefetch) with a new model: 53 contexts instead of 48, 33 weight sets. Payload 76,339.4 -> 76,177.3 B.
- Found by a greedy search that adds contexts and weight sets and also removes weak ones. Single additions to v26 had gained only 3 to 4 B each; the alternation gained far more.
- Time against v26-pre, three full arm64 pairs on Node 11.15: +8.0, +7.7, +6.5%. Peak 2.33 GB (v26-pre 2.23 GB).
- User time on Node 11.15, pairs. Ryzen 7 9700X: +6.2, +7.2% over v26-pre, -15.5% against v21. EPYC 7B12: +8.8, +7.3% over v26-pre, -8.7, -7.7% against v21.
- Verified on Node 25, 16 and 11.15 and with noise seeds 1 to 8. One probability is only 6 double steps from a rounding boundary (18 to 269 in other recent builds).

## v27 (2026-12-24): page-local slots, 78,535 (`b5/v27.js`) and 78,562 with prefetch (`b5/v27-pre.js`), verified locally, not submitted

- The context hash picks the 4 KB page and the decision only the slot inside it, so successive decisions at one node reuse the same 48 pages: slot TLB misses per bit 46 -> 10, cache misses 26 -> 23.
- Payload +10 B from more collisions (nine hash variants scored, eight of them +8 to +19 B; half a page +36 B), the rest of the +31 B over v26 is code and rounding.
- User time on the Intel Xeon: `v27.js` -3.2, -4.0% against v26-pre and -8.5% against v21, `v27-pre.js` -5.5, -5.0% against v26-pre. The page-local layout is the fastest there, more so than on AMD.
- Time against v21, three full arm64 pairs: `v27.js` -10.2, -10.6, -10.6%, `v27-pre.js` -14.9, -13.5, -14.1%. Verified on Node 25, 16 and 11.15 and with noise seeds 1 to 8.
- User time against v21 on Node 11.15, pairs. EPYC 7B12: `v27.js` -13.9, -17.6%, `v27-pre.js` -18.9, -18.1%, `v27.js` +2.8% over `v26-pre.js`. Ryzen 7 9700X: `v27.js` -12.5, -12.4%, `v27-pre.js` -24.5, -24.3%, `v27.js` +9.3% over `v26-pre.js`. So page-table misses seem to matter most on the EPYC, ordinary cache misses also on the Ryzen.

## v26 (2026-12-24): 78,529 with prefetch (`b5/v26-pre.js`, passed on the server) and 78,504 (`b5/v26.js`, verified locally, no server result yet)

- v23-33's shared slot buffer and 33 weight sets, with the later zero-code search gains and `t.slice(o,o+4)` in place of a weaker set. `v26-pre.js` adds a prefetch loop, which needs one read per slot here and costs 25 B.
- Time against v21, full arm64 pairs: `v26.js` +2.7, +2.6%, `v26-pre.js` -11.2, -8.6%.
- User time against v21 on Node 11.15, pairs. EPYC 7B12: `v26.js` +1.3, +3.5% (+2.6% over v23-33), `v26-pre.js` -17.6, -18.1%. Ryzen 7 9700X: `v26.js` +2.3, +2.3%, `v26-pre.js` -20.4, -24.6%. Peak 2.17 GB.
- Both verified on Node 25, 16 and 11.15 and with +-1 ulp noise seeds 1 to 8 (same payload).
- **Memory per coded bit** (simulated, first 15,000 words, 4 KB pages): slot pages touched 55 (v21), 58 (v23-33, v26), 214 (v24-2step); slot TLB misses 46, 46, 190; weight-pool TLB misses 22, 22, 25. Keeping all slots of a context on one page cuts the slot misses to 10 (v27); the same for the weight pool cuts 22 to 8 but loses about 100 B more.

## v24 (2026-12-24): 78,516 and 78,523 (verified locally; both timed out on the server)

- **Prefetch**: a short loop first reads all 48 counter slots of a bit, so that their cache misses overlap. No change to the output, about 9% less time on arm64. It needs reads of all four arrays; its code equals what separate arrays save.
- The time goes into two weight sets (`t.slice(o,o+4)`, `w[0]`, 35 in total, about -20 B, +2% each) and, in `b5/v24.js` only, a single-step weight update (-7 B, +4 to 6%). Zero-code search: about -25 B.
- Time against v21, three full arm64 pairs: `v24.js` (78,516 B) +0.9, -1.5, -1.3%; `v24-2step.js` (78,523 B) -4.1, -5.3, -7.3%. Peak 2.1 GB.
- x64 Linux, Node 11.15 (Ryzen 7 9700X), user s in pairs with v21: `v24.js` 34.4/41.6 and 35.7/42.8 (-17%), `v24-2step.js` 33.8/42.2 and 35.9/44.5 (-20%). **Both still ran out of time on the server.** Pattern so far: all builds with one shared slot buffer (v19-055, v20, v21, v23-33) passed, those with four separate arrays (v22 twice, v24, v24-2step) failed. Unexplained; the server may also just have been slow during those runs.
- **Other conditions**, user time against v21, Node 11.15 in pairs. AMD EPYC 7B12 (Colab): v22 +18, +20%; v23-33 +6%; v24 -7, -1, -4%; v24-2step -3%. Ryzen with 6 more memory-heavy jobs: v22 +12%, v23-33 +1%, v24 -22, -14%, v24-2step -16%. None of the machines used huge pages. So the EPYC explains v22's timeouts, but no local condition explains those of v24. Time future builds on the EPYC too.
- Verified on Node 25, 16 and 11.15; +-1 ulp noise seeds 1 to 8 (`v24.js`) and 1 to 3 (`v24-2step.js`, same payload). A 78,531 B sibling failed noise seed 1 although it was right on all three engines, so every build now gets eight seeds.

## v23 (2026-12-24): 78,617 -> 78,567 (v23-33 passed on the server)

v21's shared-buffer slot layout, two golf edits and a later state of the zero-code search. The layout alone left v22's 36 weight sets 6 to 7% above v21 on Node 11 (arm64), so the sets that save the fewest bytes were removed; each costs about 2% of the time.

| build | weight sets | size | time against v21, three full arm64 pairs |
|---|---:|---:|---|
| `b5/v23-33.js` | 33 | 78,567 | +2.6, +1.8, +3.1% |
| `b5/v23-32.js` | 32 | 78,592 | +1.1, +0.7, +1.1% |
| `b5/v23-31.js` | 31 | 78,611 | 0.0, -0.2, +0.2% |

All three verified on Node 25, 16 and 11.15 and with +-1 ulp noise (3 seeds). Peak about 2.2 GB, as v21.

x64 Linux, Node 11.15, user s in pairs with v21: v23-33 44.9/43.9 and 46.0/46.4 (+2.3%, -1.0%), v23-32 44.7/44.3 (+0.9%), v23-31 42.8/42.9 (-0.4%). The differences are within the noise.

## v22 (2026-12-24): 78,537 (`b5/v22.js`, verified locally, failed on the server)

- **Three new weight sets**, `f.slice(0,2)+b`, `xx.slice(-6)`, `t.slice(h,h+3)`: about -40 B of payload for about 12 B of code. The best of 30 new contexts gave only -5 B for 8 to 12 B.
- Separate slot arrays again (still 2^27 slots): code -34 B, payload +2 B, 3 to 5% more time on arm64. Update-skip threshold 3e-5 -> 1e-5: -3 B. Zero-code search: -13 B.
- Verified on Node 25, 16 and 11.15 and with +-1 ulp noise on exp/log (3 seeds); the closest probability is 136 double ulps from a rounding boundary. Peak 2.1 GB. One arm64 pair on a loaded Mac: 1.12 of v21's time.
- **Time, x64 Linux, Node 11.15**, user s against v21: pairs 45.2/43.0 (+5.1%) and 44.4/41.7 (+6.4%), single runs one after the other 39.6/35.4 (+11.7%), with 2 to 3 cores busy with other work. Peak 2.04 GB.

- **Server result**: "Failed verification. Not sure why, maybe an internal error.", neither the timeout nor the wrong-output message. No unusual characters against v19 to v21, and less peak memory than v21. `b5/v22-r1.js` is the same payload and code packed differently (78,537 B, verified on Node 25 and 11.15), for a second try, as the site refuses identical files: it got **"Ran out of time."** So this code is too slow for the server, and the first message was most likely a timeout as well.
- The first v12 (79,683 B) got "Invalid code (or an internal error)" on 2026-12-03. Probes then showed that its syntax, its allocations and its first 15% of words were fine, and a faster version passed. Both failing builds were slower than the last passing one and used no more memory, so a timeout is the likeliest cause, but it is not proven. A possible mechanism in [verifier.cpp](https://github.com/ixchow/gh-verifier/blob/master/verifier.cpp): the watchdog thread calls `std::exit(2)` while the main thread is still running the program, so the process can crash during the exit instead of returning 2.

## v21 (2026-12-24): 78,679 -> 78,617 (passed on server)

- **Plain `Math.log`** instead of the table (-35 B), the history byte in the tag array and smaller spellings (-8 B), zero-code search (-20 B, about half from the hash seed shift).
- **Time, x64 Linux, Node 11.15**, user s against v19-055: alone 36.2/33.4, pairs 41.8/37.8 and 40.2/35.8 (8-12% more; `Math.log` is dearer on x64, on the arm64 VM the two are equal). Peak 2.17 GB. The slowest build known to pass since the server slowed down.
- Verified on Node 25, 16 and 11.15 and with +-1 ulp noise on exp/log (3 seeds); the closest probability is 34 double ulps from a rounding boundary.
- **Larger ideas that do not pay** (exact trace on the v20 model, 76,466.4 B; payload change, packed code): separate mixer weights for young and mature counts +0.2 to +156 B (the +0.2 splits only empty from used slots); shared weights plus a correction for young counts +5.7 to +36 B; a final SSE stage -33 B at best for about 60 B of code; a learning rate per weight from its own error energy -27 to -28 B for 21-25 B of code, about 800 MB and extra time; a learning rate per input +50 to +63 B.

## v20 (2026-12-24): 78,757 -> 78,679 (passed on server)

- **Contexts are string sums** instead of joined arrays, so the direct hashing code of v19 is not needed (-77 B of code, +3 B of model).
- **The rounded probability goes to `q[98]`**, one element behind the mixer inputs.
- Verified on Node 25, 16 and 11.15, and with +-1 ulp noise on exp/log (3 seeds). The closest probability is 9 double ulps from a rounding boundary (v19-055: 361).
- **Time, x64 Linux, Node 11.15**, user s against v19-055: alone 32.2/35.1, pairs 35.4/37.6 and 35.4/38.3 (6-8% less); peak 2.17 GB (2.15).

## v19 (2026-12-24): made for speed, 78,757 B passed on server; 78,804 / 78,728 B not submitted

The server's speed varies a lot (see the probes under v15), so these builds aim at about half of v15's time. All three print the full list on Node 25 and on Node 11.15 (V8 7.0, arm64 and x64 Linux); v19-055 also on Node 16.

| build | bytes | user s, x64 Linux, Node 11, alone (v15: 68.7) | peak RSS |
|---|---:|---:|---:|
| `b5/v19-047.js` | 78,804 | 31.0, 32.4 | 2.1 GB |
| `b5/v19-055.js` (`entry.js`) | 78,757 | 32.2 | 2.2 GB |
| `b5/v19-059.js` | 78,728 | 37.8 | 2.1 GB |

The numbers in the names are the share of v15's time in one pair on the arm64 VM. On x64, v19-047 took 45.4%, 45.7% and, with 6 processes reading memory at random, 46.8% of v15's time.

- **Payload reader**: its own radix for 1-, 2- and 3-byte characters, plus raw 0xFF bytes, about -90 B on any model. The probability has to be rounded, because `Math.exp` differs in the last bits between engines. The same reader on the v15 model is `b5/v15-r1.js` (78,944 B, v15's speed).
- **Array parts are hashed directly** instead of being joined into strings (about +81 B, the largest saving of time).
- **All fields of a slot in one 8-byte cell**, 2^27 slots instead of 2^28: fewer cache misses and most of the memory saving (about +51 B).
- **A table replaces `Math.log`** (about +34 B); the mixer loops take two inputs per step (about +9 B); the bit-history index is no longer hashed (shorter and faster).
- v19-047 and v19-059 also drop 4 contexts and 3 weight sets; v19-059 leaves out the direct hashing.

## v17 (2026-12-24): 78,783 -> 78,672 (timed out on server)

48 contexts / 33 selectors. Verified on Node 25 (393 G instructions, 3.11 GB) and on Node 11.15 (V8 7.0.276, arm64 and x64 Linux).

- **Weight sets keyed by an integer hash**, and the selector strings are built once per node instead of once per decision (`H=(a,h)=>a.map(...)`). This makes it much faster on V8 7.0, which pays for more contexts and a pool of 19e7 floats.
- **Timing on x64 Linux, Node 11.15** (Ryzen 7 9700X), user seconds, each pair started together: v17 against v15 65.2/79.8, 62.4/74.8, 61.3/74.1; against v16 65.1/78.7. That is 17-18% less every time.
- **One at a time under a memory limit** (3.5 and 3.2 GB, with and without swap): mean user time v15 70.2, v16 70.6, v17 54.5 s; nothing was killed or swapped, so memory did not look like the cause of the v16 timeout.
- **It timed out on the server all the same.** So neither instruction counts nor paired Node 11 user time on our machines predicts the server; the cause is unknown until the server itself is measured.
- **Server probes** (2026-12-24). The site shows "Failed verification." with either "Ran out of time." or "Incorrect output." (checked with a control that prints one wrong word and ends). Probes must end the program themselves (print a wrong word, then throw), as the site may check the output only after the end. Results: v15 did not finish within 85 s; v17 did not reach 75% of the words within 100 s; **v15 did not reach 75% within 100 s either**. The same v15 code had passed earlier that day, so the server was much slower during the probes than during that pass. On a Ryzen 7 9700X (Node 11, alone) v15 takes about 71 s and v17 about 57 s: the pass means a server at most 1.4 times slower than that machine, the probes mean at least 1.9 times (v15) and 2.3 times (v17). So the v16 and v17 timeouts do not show that these builds are slower than v15.

## v16 (2026-12-24): 79,029 -> 78,783 (timed out on server)

Ideal payload 76,737.31 -> 76,577.10, packed code 2,281 -> 2,195; 41 contexts / 33 selectors. `b5/v16-full` is 76,541.15 / 2,205 with 43 contexts. All ideals are exact JS traces.

- **Two-way hash bucket** (-31 B): on a tag mismatch with an occupied slot, the neighbour `l^1` is tried, and replaced if it does not match either. Always keeping the slot with the higher count instead gains 1 B more, for more code. Doubling the table without buckets gave -17 B.
- **8-bit tag that includes the context index**, `s=s+u*7&255` (-13 B), and inheritance up to `u<9` (-3 B). A three-way bucket or a table twice the size gains nothing more.
- **Contexts and selectors**: `[p&63,m,U]`, `[p&63,n&63,l]`, `[y,e,b]`, `[f,b]` added as contexts and `[x&63,b]` for all of `p,y,e,g` as selectors; `m+k`, `i+k`, `s.slice(-7)`, `[p&63,m]`, `[n,l]`, `[g,l]`, `[e,l]`, `f&63` removed.
- **Decision-independent contexts are hashed once per node** (-10 G instructions, +1 B): everything that does not use the match bits moved from the per-decision list to the cached list `u`.
- **Golf**: one object `z` with key prefixes 0/1/2 replaces two Maps and the weight-set index (-22 packed); `[r,o,e0,y0]=[f,d,e,y].map(...)` (-15); weight-set and slot indices stored as properties of the functions `A` and `F` (-9); no `f&&` / `d&&` guards (-15, and -15 B ideal); `d-=e=d*m|1,(b=f<e)?d=e:f-=e` (3 raw chars, 0-1 packed). `build5.js` accepts the old and new decoder forms; `b4/build4.js` accepts only the old one.
- **Zero-code search** (`b5/search.js`: random moves of `b`/`b0` letters, constants, and context/selector positions, traced on other machines through a shared folder): about -30 B over some 860 traces. The biggest were `b0` swap 11/4 (-6), a selector reorder (-9) and a selector reorder (-7).
- **Ruled out** (ideal B against the variant's base): new weight sets copied from the previous set of the same selector +648, blended 50/50 or 25/75 with the constant -4/-5, copied from another selector +29..+162; input scale that depends on the context index -2..+104 or on the count +6/+17; error blended over two groups of inputs +80/+140; masks of sibling nodes (`z[0+parent+'e']`), cousins and shorter suffixes as contexts -18..+13, for 13+ packed bytes each; shorter tuple contexts, 1-6 packed bytes saved for 5-35 B of payload; dropping the caps of `Math.min(h,9)` +26.
- **Ruled out for size and speed**: one update closure per context (`x[j]=u=>...`) +10 packed and +92 G instructions; a shared `G=x=>Math.log(1/x-1)` helper +5 packed.

## v15 (2026-12-24): 79,250 -> 79,029 (passed on server)

Ideal payload 77,049.10 -> 76,737.31, packed code 2,189 -> 2,281. All numbers are exact JS traces (`b4/build4.js`); "ideal" is the base-144 payload.

- **Counter inheritance**: contexts are now visited in ascending order, and on a tag mismatch the order-2..7 suffix counters start at `p/2+.25`, where `p` is the current probability of the next-lower order, instead of .5. Inheriting everything gives p = 0 or 1 and NaN; .7/.4/.2 of it are worse than .5/.6.
- **Larger count offset**: `.18` -> `.3` pays only together with, or because of, the inheritance (-41 B for both, -13.6 B for the offset alone). An offset that grows with the context index, `.1+u/200`, is about 14 B better again.
- **Split mixer error** (-71 B): the selectors are split into two contiguous halves (`u<15`), and each half is trained on the prediction `t/2 + (its own half's sum)` instead of the shared one. Interleaved halves gain 52 B, three interleaved groups with weight .3 gain 64 B, 8 or 31 groups lose.
- **Ancestor-mask x suffix contexts**: `[p&63,m]` (-60 B), then `[p&63,s.slice(-4)]`, `[g&63,m]`, `[n&63,m]`, `[dd,b]`, and the selector `[e&63,b]`.
- **Removed** (weak in the drop-one test): `s.slice(w[0]-1)`, `h+b`, `[p,l]`, and the contexts `e0`, `y0` (both stay as selectors). 46 contexts / 32 selectors.
- **Ruled out** (ideal B against the variant's base): skip context `s.slice(0,-2)+b` -1..+1; cousin masks (OR of the nodes `prefix+*+b`) -3 at best, as a selector +5; a node looked up with one letter deleted +3; compound-word flags -3..+19; OR of all prefix-strip matches +9; per-input variance normalisation +98; NLMS step +45; counters pulled towards the mixed prediction +18/+97; output temperature 1.03 +10, .97 -7 (useless after the offset change); label smoothing ~0; learned second-layer weights over the groups -20 at best for ~100 raw chars; per-decision-type rates +6..+93.
- **Server limit** (100 s on V8 ~7.0): v15 passed; v16 (78,783 B), `v16-full` (78,757 B) and v12 (79,683 B) timed out. **Instruction counts on a new Node do not predict this**: v16 needs 410 G against v15's 411 G on Node 25 and still failed. Compare user time on Node 11.15 (V8 7.0.276) against v15, both started together. x64 Linux: v16 +1.6% and +0.8%, v16 with its mask tables back in Maps -2.7% (one pair). arm64 Linux VM, one pair: v16 +7%. v17 was 17-18% faster than v15 by this measure and still timed out, so it does not predict the server either; v16 also commits about 0.8 GB more memory on Windows (4.0 against 3.2 GB).
- `b5/gen.js`-style variants were traced 8 at a time on the Windows machine; its ideals equal the local ones exactly.

## v14 (2026-12-06): 79,406 -> 79,250

Payload 77,201 -> 77,050 (ideal 77,200.04 -> 77,049.10), packed code 2,194 -> 2,189. Every number below comes from the exact JS trace (`b4/build4.js`), not from a simulator.

- **Harness (`b5/`)**: `gen.js` applies variant definitions (`[from,to]` string edits or functions) to a base template into `b5/v/`; `h.js` has helpers to add contexts/selectors and fix all the count-dependent constants (`for(u=50…)`, `Float32Array(101)`, `j=101`, `r+=102`, `p[s+101]`, `U[26]`); `ed.js` removes list items; `loo.js` writes drop-one variants (item replaced by `0`); `ord.js` writes adjacent-swap variants of `b`/`b0` (and permutes the phonetic table with `b`); `ev.sh` runs the traces 2 at a time and prints `name ideal144 rawcode poolused`, caching Q next to each variant so `mk.sh` can reuse it; `anal.js` breaks the cost down by decision type.
- **Encoding knob `K`** (0 B): with the new model no threshold gave a payload free of `*/`. `build5.js` also tries `e=d*m|K` with `K=2..9`, which gives a different digit stream for each K at no code cost.
- **New selectors** (each measured on the base before it):
  - `F+[y&63,U]` (childSibOr low bits × last letter rank): −41 B.
  - `F+[C,dd0,q(e),q(y)]` (agreement pattern of the prefix-strip, suffix-map, sibOr and childSibOr match bits): −23 B.
  - `yy+[p&63,b]` (parent mask × last letter): −39 B.
  - `yy+[y&63,b]` (childSibOr × last letter): −20 B.
- **Skip near-zero mixer updates**: `for(u=(b-m)**2>1e-5&&31;u--;)` skips the weight update when |err| ≤ 0.0032. This is −9 B (it regularizes) and −35 G instructions, which paid for the two new `yy` selectors. `1e-4` gives +18 B, `1e-3` gives +300 B, and `2e-5` / `5e-6` are within ±2 B.
- **Context pruning** (a drop-one test on the new base showed that several contexts had become harmful): removed `x.slice(-5)+b`, `y.map(x=>x.slice(h,h+2))^U`, `[M,t[o]]` and `[n,U]`, for −10 B ideal and −22 B packed; 46 contexts / 31 selectors remain.
  - Also removing `[h-o,f.slice(0,3),M]` and `x.slice(-8)` (variant `c5`) gives the same total size with 2 fewer contexts, which is a fallback if speed matters (`b5/c5.tmpl.js`, 79,258 B).
- **Vowel/consonant context** `xx.slice(-8)+b` -> `xx.slice(-9)+b`: −5 B, 0 code.
- **Order search** (one pass of adjacent swaps, `b5/o.log`): `b` swaps `h`/`b` (positions 16/17), and `b0` swaps positions 5, 12 and 24: −6 B.
- **Golf**: `l.m` is folded into `m` with key `c+1`; `s=A(g,C[u])` replaces the inline double `Math.imul`; `q=new Float32Array(101).fill(-5)`. Together −20 B packed.
- **Ruled out**:
  - Mixer hyperparameters (`b5/hp1.log`: lr base/step/floor, w_init, cnt_off, hist scale, bias, `.9999`) were already optimal; every change was worse.
  - Heavy packing (20M iterations) gives the same size as 2M, the packer gives the same size for every seed, and the packer parameters (`extra2`, `gap`) gain 0.
  - **Morph context** (masks of the sibling `y`/`e` nodes, i.e. `l.get(parent+'y'/'e')`, as `[Z,b,U]`): −28..−39 B ideal but +26..+29 B packed. That is net ≈0, even when the masks are passed from the parent (`b5/mz.js`).
  - `[p&63,n&63,b]` context: −15 B ideal, ≈ +14 B packed.
  - Counter-count caps 30/80/160: +11..+404 B.
  - Hist-slot keyed by full `g`: +43 B.
  - 3-state `e`/`y`: −2..+7 B.
  - y-context variants: +3..+7 B.
  - `yy+[e&63,b]`, `yy+[g&63,b]`, `yy+[n&63,b]`: −6..+5 B on top of `yy+[y&63,b]`.
  - `F+[k,U]`, `yy+x.slice(-3)+b`, `[d&63,b]`, `[f&63,b]`: all worse.
  - Using a `Map` for the selector keys: −3% instructions but +19 raw chars.
  - `N=Math.min` and the `Q=x=>j(x>>>U+2)` helper: both pack worse.
- **Next steps**:
  - Each extra raw code char now costs about 0.7–0.8 packed bytes, so features must gain about 15–20 B or more to be worth adding.
  - Cycles are about 12% above v13 while instructions are slightly lower. The extra time is probably memory traffic from 31 selector weight-sets. If server timing is a concern, use `c5` and/or drop the near-free contexts (`f&&[C,M,b]` costs +1.4 B, `e0`/`y0` contexts about +5 B each).
  - Remaining small items: a second order-search pass with wider swaps, and finding a cheaper encoding of the morph context.

## v13 (2026-12-06): 79,655 -> 79,406

Payload 77,563 -> 77,201 (ideal 77,563.25 -> 77,200.04, −363 B), packed code 2,081 -> 2,194 (`b4/`: C++ simulators `sim4.cpp`, `sim4b.cpp`, `sim4c.cpp`, logs `wave1_math.log`, `wave2_feats.log`, `wave2b.log`; builder `build4.js`, which supports the deferred `h=h/144|0||(...)` form and checks for pool overflow).

- **Suffix map `m`** (−183 B, no extra contexts/selectors): matches the full string first (`for(a=h+1;--a>1…)`), has minimum length 2, keeps a 3-state OR map (`never/earlier/recent` via `q(d)+q(dd)`), and adds the unmatched-prefix length `Math.min(h-a,3)` to the `d` context and selector.
- **Prefix-strip `l` minimum length 1** (`++o<h`): −16 B.
- **childSibOr `y`** (the OR of completed children's masks, already computed in `F`): context `y0=[q(y),j(y>>>U+2)]` −37 B, and selector `yy+y0` −75 B.
- **Vowel/consonant × last letter**: context `xx.slice(-8)+b` −69 B, selector `yy+xx.slice(-4)+b` −89 B.
- **Ruled out** (`b4/*.log`): SSE (+32..+70), non-colliding or count-bucketed bit history, `hist_key` for `m`/`e`, `seen_fd`, split learning rates, count-confidence scaling, several `d`/`f`/`y` keyed selectors, `m_w0_tag`/`m_w0_fallback`, `u8_cap`, bias −4/−6.

## v12l (2026-12-04 cross-entry round): 79,660 -> 79,655

Code-only cross-entry optimizations with an identical 77,563 B payload and zero runtime regression (raw code 3,105 → 3,100 B, packed 2,086 → 2,081 B via `b3/pack_cpp` 5M×2; scripts and intermediates in `b3/cross/`):

- **Deferred `h` division (`h=h/144|0||...`, ported from `../pokemon`, `../oeis`, `../ten-hundred`)** (−4 B raw, −2 B packed): drops trailing `,h=h/144|0` while producing an identical 77,564-digit base-144 stream (`b3/cross/wl_verify_eq.js`).
- **Additive bit shift (`if(u<7)b+=b+!o[l]`, ported from `../oeis`)** (−1 B raw, −3 B additional packed): replaces `if(u<7)b=b*2+!o[l]`; verified identical across all 128 7-bit states and exact RegPack unpack roundtrip (`b3/cross/wl_save.js`).
- **Measured and dropped**: holed 3-byte map (`y+296e3` from `../wordle`; ~47 expected holes on 77.5 KB makes survival probability negligible), radix binding `B=144` (consumes a free uppercase RegPack token slot).

## v12k (2026-12-03): 79,921 -> 79,660 (passed on server)

Data 77,724 -> 77,563 (**−161 B**; ideal 77,563.25 B), packed code 2,186 -> 2,086 (**−100 B**): **−261 B net** (2,105 B under v11b, 1,561 B under the previous #1 of 81,221 B). Runs in **24.0 s** / **2.64 GiB RSS** locally and passed on golf.horse.

- **`sibOr` replaces `prevSibMask`** (`y |= F(...)`, +1 char): bitwise OR of all previous siblings' 27-bit masks under the same parent instead of only the immediately preceding sibling (−23.6 B alone, zero runtime overhead; `b3/wave8*.log`).
- **3 new selectors (22 → 25)**: full-key `sibOr` match `y+[q(e),j(e>>>U+2)]` (−53.7 B), `LCP3` divergent prefix `y+u.b[1]` cached alongside `LCP1` in `u.b=[o,q].map(...)` (−42.8 B), and grandparent bitmask `F+[g&63,Math.min(h,6)]` (−19.7 B).
- **7-bit primary `seen_prim7` & 6-bit history `k[l]&63`**: checking only the 7 primary order-1..7 slots in `U[24]=U[0]+b` and masking bit history to 6 bits saved −6.9 B data, trimmed code, and kept `z` key count at 1.33M (fits in `Float32Array(14e7)`).
- **Round-3 order search & retune (`b3/orders3.log`)**: wider swaps (`b` dist 1..8, `b0` dist 1..12) gave `b0=vctlgsfwhbkjmpadyeirzoqnux`, `b=seyirlnouatgmdcphbwfvqjxzk`, `lr=1/2e4+1/(30n+1600)`, `w_init=-.0013`.
- **Code golf**: restored `.map(x=>F+x)` / `.map(x=>y+x)` and `[...u,...]` in `q` while keeping the fast offset-pool `v`, changed `x=[]`/`w=[]`, cached `u.b=[o,q].map(...)`, and packed 3,105 B → 2,086 B (`20M×8` threads, 58 1-byte + 6 2-byte UTF-8 tokens).

## v12h (2026-12-03): 79,683 (server timeout) -> 79,921 (passed on server)

The initial v12 (`79,683 B`, 31.0 s / 455 G instructions here) failed on the golf.horse 100 s V8 7.0 backend with "Invalid code (or an internal error)", most likely a timeout (`probe.js`, `probe_mem.js` and `probe_early.js` ruled out syntax, allocation and early runtime errors). Rewriting the hot path cut runtime from 31.0 s → **20.9 s**, instructions from 455 G → **289 G** (cycles 134 G → **85.5 G**), peak RSS from 3.42 GB → **2.76 GB**, and JS heap from 474 MB → **~160 MB** with **0 B data loss** (`77,724 B` payload), passing on golf.horse:

- Single flat `Float32Array(13e7)` weight pool `p` with integer offsets `z[e] = r += 98` (eliminates 1.4M `Float32Array(98)` allocations).
- Replaced `C.flatMap`, `x.map`, `x.slice(0,14).map`, `for..of`, and `A(g,...)` calls in `v` with plain `for` loops over reused `Uint32Array(96)`, `Float32Array(97)`, `Uint32Array(22)`, inline 2-char FNV hash (`'e0'`, `'m0'..'m3'`, `'la'..'lz'`), and 14-bit integer seen-order bitmask `b`.
- Pure ES2015 (no `flatMap` dependency at all). Packed 3,232 B → 2,186 B with `pack_cpp` (`dict=65`, 58 1-byte + 7 2-byte UTF-8 tokens).

## v12 (2026-12-03): 81,765 -> 79,683 (local-only, timed out on server)

Data 80,467 -> 77,724 (**−2,743 B**; ideal 77,723.30 B), packed code 1,287 -> 1,948 (+661 B): **−2,082 B net** (1,538 B under the previous #1 of 81,221 B). All experiments, C++ simulators (`sim.cpp`, `wave6.cpp`, `prune*.cpp`, `opt1.cpp`, `micro.cpp`), C++ packer (`pack.cpp`), and logs are stored in `b3/`.

- **Root-anchored prefix-strip & general suffix trie-node match model**: two `Map`s (`l` for every visited prefix `s`, `m` for suffixes `s.slice(-o)` of length `3..9`) store each completed node's 27-bit mask (bit 0 = `E`, bits 1..26 = children in alphabet `b` order). At each node, the longest suffix of `s` found in `l` (`f`, stripped prefix `M`) and in `m` (`d`, length `a`) predict the current `e`/`m`/`l` bit, the remaining children count (`min(popcnt(mask >>> U+2), 4)`), and low-order bitmask (`f&63`). Added 5 contexts and 3 selectors (`S28_mpref`, `S36_MR`, `S37_SR`).
- **Separate root visit order `b0` without root decisions**: the 26 root letters are visited in `b0 = actlfsgwhbkjvpmdyeirzoqnux` (stem-rich letters before prefix-heavy letters like `u, r, d, i, n, o, p, m`, priming `l`, `m`, and CM counters early) with no `M`/`L` decisions emitted at the root.
- **LCP divergent-suffix family**: contexts and selector (`S18_D1f`) built from the longest common prefix (`C(s, t)`) between the current path `s` and the last 3 emitted words (`z.slice(-3)`), capturing parallel morphological branches across nearby words.
- **Node / parent / grandparent / previous-sibling bitmasks**: passing the live 27-bit masks `(n, p, g, e)` down `F` adds exact sibling/parent structure contexts and bitmask selectors (`n&127`, `p&63`, `n&63`, including bit 0 = `E`).
- **6-class phonetic pattern**: incremental phonetic string `x` (`aeiou→0, y→1, sxzc→2, tdnlr→3, pbmfvw→4, gkhjq→5`, indexed via a `b`-ordered 26-char table) gives contexts (`x.slice(-8)`, `x.slice(-5)+b`, `[...x.slice(-10)].map(x=>+!+x)` for vowel/consonant pattern) and selectors (`x.slice(-3)`, `x.slice(-2)`).
- **LOO pruning, order search & retuning**: pruned to 48 contexts / 22 selectors (`b3/loo1.log`, `b3/loo2.log`); two rounds of parallel local search over `b` and `b0` (`b3/orders1.log`, `b3/orders2.log`) moved `y` into the top 3 of `b = seyirlnouagtdmcphbwfvqjxzk`, aligning key suffix letters into the low bitmask selectors (−630 B across order search). Retuned (`b3/tune1-3.log`): `lr = 1/18e3 + 1/(28n+1400)`, `w_init = −.0016`, `cnt_off = .18`, `hist_scale = .5`, `bias = −5`.
- **Speed, memory & packing**:
  - `Float32Array(98).fill(-.0016,0,97)` for mixer weight vectors cuts JS runtime by ~36% and keeps peak RSS at 3.18 GiB (below v11's 3.4 GiB) with 0.00 B data loss (`b3/bench_js.js`).
  - Lowercase decision keys `'e'`, `'m'`, `'l'` preserve the exact XOR distances (`1, 8, 9`) of `'E'`, `'M'`, `'L'` (retaining the `-18 B` cross-history regularization) while freeing capitals `E` and `L`; `k[j]+=k[j]+1+b` frees `~` (126); `b.search(x)` avoids capital `O`; `[...x.slice(-10)].map(x=>+!+x)` replaces `.replace(/[^0]/g,1)` (−10 B packed).
  - Multi-threaded C++ RegPacker (`b3/pack.cpp`) with smart 1-char gap pruning (`[^ !%-?ACFMU[-}]`, 58 1-byte tokens, `$` reclaimed with `${` swap avoidance, `~` reclaimed at zero regex cost) packs 2,854 B → 1,948 B.
- **Tried and dropped**: 4-byte UTF-8 rANS (+33 B net vs Base-144 after decoder overhead), APM/SSE after mixer (−15 to −20 B data vs ~150 B code), cumulative skipped-letter probability (+3.3 B), `sufOr` / `ancMask` / `U0_g` / `V3_psm` (pruned by LOO), non-wrapping bit history (+15 to +140 B), `M=2^27` (+59 B), and hashed `Int32Array` maps (+20 B and slightly higher RSS than `Map`).

## v11b (2026-11-29): 81,772 -> 81,765

Code only; the decision sequence and the data are unchanged (`b2/lp/`).

- The child call and its bookkeeping moved into the update of the `M` loop: `for(r=…;M;F(s+b[c],w),l=c,u=0,k++)for(c=l;++c<25&&!q('L'+b[c]););`. The inner scan starts at `c=l` with a pre-increment: −6 packed (1,288).
- `[...'1234567'].map(j=>s.slice(-j))` written out as `s.slice(-1),…,s.slice(-7)`: −1 packed (1,287), within the packer's seed noise (seeds 1/2/3/5: 1,287/1,289/1,287/1,288 against 1,289/1,288/1,288/1,289).
- Not better: `s.slice(y=-1),s.slice(--y)×6` (the global `y` is dead in `F`), 1,288–1,289; a local `y=0` reset with `u=y=0` and `s.slice(--y)×7`, 1,289–1,290.
- The ten-hundred/pokemon "word end as symbol 0" walker does not carry over directly: here the first `M` is asked at word nodes and at the root, and the last letter is implied.

## v11 (2026-11-29): 82,538 -> 81,772

Data 81,312 -> 80,467 (ideal), code ~1,226 -> 1,294 packed.

- **Seen-order selector**: a new mixer weight set chosen by `U[1]+x.slice(0,14).map(j=>!o[j])`, i.e. depth (`g[0]+Math.min(h,9)`) times which of the order-1..7 suffix slots have been seen before (plus their history slots, below, which are nearly always seen). This tells the mixer how far the known contexts reach, which none of the selectors could see. First as a key-free count (`"E"+count`, −258), then crossed with depth (−155 more), then the pattern instead of the count (−3 and 8 chars shorter). Keying it with the decision key (`g` or `g[0]`) was worse.
- **Coarser keys on three selectors**: `g+t[h]`, `g+s.slice(-2)+l` and `g+s.slice(-5)` now use `g[0]` (the decision type without the letter): −84 together. Tried for the others too, and each was +5 to +40.
- **Bit-history slots**: every context slot keeps an 8-bit history `H` (`H[j]-=~H[j]-b`, i.e. 2H+1+b mod 256; cleared on a tag mismatch). For each context k a second counter is looked up at `A(g[0],k+H[r]*99)>>>4` and fed to the mixer at half scale (`*(k%2||.5)`; at full scale it was +560). Both slots come out of one `flatMap`, interleaved, and share the counter update. −236 data on the v10 model (−182 on top of the selectors). Keying the history slot by the full decision key was worse than by `g[0]`, without any key it was useless, and the last 2–3 bits carry most of it (`H%16`: −215).
- **2^28-slot table** with 4-bit tags: −43, no code (but +0.75 GB memory).
- Retuned (`b2/tune.js`, `b2/tune3-5.log`): weight init −.007 → −.004, weight-set rate `1/(25n+400)` → `1/(28n+622)` with floor 1/7000, counter offset .25 → .15: −110.
- The context `z.slice(-2).map(x=>x.slice(h,h+2))` became useless and was removed (−2 data, −24 chars).
- `b2/build.js` now takes `M` for the `M/k` thresholds from the template (it was fixed at 2^27, so the 2^28 decoder got a different threshold than the encoder and desynced). It also reads the initial range `d=` from the template, but `d>1` is not a valid fix for a payload that cannot be packed: the top of the first interval is then unreachable and the self-check fails. When a model's first digits cannot form a char (all thresholds fail), nudge a constant instead (the counter offset .14 failed, .15 worked).
- Tried and dropped, on the current adaptive-rate mixer (`b2/var.log`): dual-rate counters (+570 at full scale, −78 at scale .3, worse together with the history slots); count-bucketed duplicate inputs (+180); a per-input confidence factor `1-1/(o+K)` (+90 to +400); scaling all inputs (+200); SSE on the output, re-measured with the adaptive mixer rate kept (+160 to +870); history folded into the existing input instead of a separate input (+10 to +3,900); shrinking the count after a surprising bit (+50 to +270); independent weight sets plus a final mixer (+5 KB); per-context counter caps (−11 at best); per-context input scales (−15 per coordinate at best, not finished); further selectors (bit history, a prediction, other count thresholds or subsets as selectors: +0 to +100); and removing any single context or selector from the final model (+2 to +60 data, never paying for its code).

## v10 (2026-11-26): 85,683 -> 82,538

- **Base-144 payload** (ported from `../wordle`): −1,964 B (85,683 → 83,719). A char stands for a number in bijective base 144 (`c+17`, or `c%57344+297361` for a 3-byte char), and its digits are read lowest first: `d*=144,h=h||((y=a.charCodeAt(i++))>>11?y%57344+297361:y+17),f=f*144+--h%144,h=h/144|0`. That gives 7.17 bits per byte instead of 7. `*/` cannot be escaped any more, and a payload has 2–6 of them for any given model. `b2/build.js` therefore tries renormalization thresholds until one gives a clean payload. Besides `1e6`…`1e7`, `M/k` (k = 9…99, `M=2^27`) gives about 90 more choices for at most +1 B. The entry uses `d<M/20`.
- **Hash check**: a 5-bit tag per slot (`Uint8Array`, the low bits that `>>>5` drops). A mismatch resets the counter (`n=.5`, `o=0`): −196 B data, ~+45 B packed. For comparison, a 2^28 table was −167 B and 2^29 was −237 B, so most of the collision loss is recovered without more memory.
- **Per-weight-set adaptive mixer rate**: each weight set keeps its update count in `v[32]`, and its rate is `1/55e2 + 1/(25n+400)`, written `1/(v[32]=v[32]+25||425)`: −1,080 B data, together with the selectors below. Sparse weight sets used to learn far too slowly. This also made high-order selectors pay off (greedy, `b2/greedy.js`, `b2/g/*.log`): `g+s.slice(-4)` −227, `g+t.slice(h,h+2)+s.slice(-1)` −100, `g+s.slice(-5)` −80, `g+p.slice(-3)` −32. Retuned with `b2/tune.js` (`tune*.log`).
- `A` as a loop again (+3 B, −13% instructions). Globals `Y`/`Z` renamed to `c`/`r` (both F-local names, free at the top level), plus the count trick above: −5 B packed.
- Tried and dropped (`b2/var.log`): a 2-layer mixer (independent weight sets + final mixer, +2.3 KB), SSE on the mixer output (+150 to +400), bit-history indirect inputs (+200), counter caps 40/80/160 (+4 to +285), resetting only the count on a tag mismatch (NaN), 14 new contexts (the best was −17, not worth its code or time), 9 more selectors (best −15), and alphabet order (−1 per step).
- Current cost split (bytes): E 9.3 K, M 21.5 K, L 51.5 K (before the adaptive rate).

## Packing (v8)

`build/pack.js` is a RegPack-format packer with its own optimizer:
``for(J=`...`;G=/[^ -FLMU[-~]/.exec(J);)with(J.split(G))J=join(shift());(0,eval)(J)``.
The dictionary is a set of substrings of the code; every string is parsed optimally (DP) into literals and tokens for shorter entries, and the set is chosen by simulated annealing (deterministic, 4M iterations). It beats RegPack 5.0.1 by ~10 B on the same input (1,096 vs 1,102 B for the v6 code with 32 tokens).

- Tokens are control chars, DEL and freed printable chars; the regexp is a negated class. The variables were renamed (`exp/pk/rename.js`, scope-aware merging) so that only `A C F M U` of the capitals remain (they occur in `Float32Array`, `Math` etc.), which frees 17 capitals as tokens for 6 more bytes of class: 49 tokens, ~10 B net.
- `(0,eval)` costs 4 B. A direct `eval` was +22 % instructions (every global lookup in the evaled closures goes through the sloppy-eval scope).
- `with(Math)` around the code saved 1 B packed but made the run 12.5x slower. Tagged templates (``q`E` ``) do not apply: the key reaches `A()`, which needs a real string.

## Representation

The word set as a DFS over a prefix trie (same skeleton as `../ten-hundred`). Every node is coded in three kinds of binary decisions:

- `E`: is this prefix a word? A leaf is always a word, so when E=0 "has a child" is implied.
- `M`: is there another child? The key holds E and whether this is the first child.
- `L`: unary over the alphabet, starting after the previous child: "is it this letter?" The last letter is implied.

The alphabet order `seiarntloudygcmpbhfvkwzxjq` was found by local search. It matters because the unary codes are cheaper when likely letters come early.

## Model

Each decision is predicted by logistic mixing of 32 adaptive bit counters (v6: 24). The counters are hashed into a single 2^27-slot `Float32Array`. Each counter has an adaptive rate `1/(n+1.25)`, with n saturating at 255 (`Uint8ClampedArray`, so `++N[j]` needs no cap test).

Contexts (each combined with the decision key):

- Path suffix of order 0–7 and 9.
- "Suffix since the nearest word ancestor": the letters after the longest proper prefix that is itself a word. This includes a variant with 1–2 stem letters and a variant for the second-nearest ancestor. This is the morphology channel: `-s`, `-ed`, `-ing`, `-ness` and so on.
- The previous sibling's letter. Most contexts include it.
- The previous output word: its letters at and after the current depth, and its last letters.
- Depth, the depth of the nearest word ancestor, and a vowel/consonant pattern.
- The suffixes of the last 3 words already emitted under the current node (the "family" so far).

The mixer output is a sum of 10 weight vectors. Each vector is selected by a small context: the key, depth, suffix-since-word length, last 1–3 letters, previous sibling, and the previous word's next letter. These selectors gave about 3 KB on their own.

v8 changes against v6 (data 86,407 -> 84,595 ideal, code 1,450 -> 1,112 packed):

- Untuned constants: weight init -.03 -> -.007, bias input -.3 -> -5, mixer rate 1/1000 -> 1/2300, counter offset 1.5 -> 1.25: about -550 B.
- The stretch clip `Math.min(Math.max(P,1e-4),1-1e-4)` is gone (+4 B data, -32 B code). Float32 rounding keeps P strictly inside (0,1).
- "No word ancestor" is now ancestor depth 0 (`F('',[0,0])`) instead of a `'#'` marker: +17 B data, -31 B code.
- Removed the order-0, order-9, `o2^l`, `s1cc` contexts and the `K[0]+o1` selector (all were useless with the tuned mixer).
- New "column" contexts from the last 2-3 output words regardless of the current node (`O.slice(-2).map(x=>x.slice(L,L+2))` and variants with the path suffix, the suffix since the word ancestor, and 1-2 letters before the depth), plus the previous-sibling-free variants `D+k`, `o1+k`, `o3+k`, `D+L`, `o5+l`, `w+o1`, and a column selector `K+O.slice(-3).map(x=>x[L])`: about -1,100 B. Found by greedy forward selection (`exp/pk/greedy.js`, logs `greedy*.log`) and pruning (`exp/pk/rm.js`, `rm*.log`).
- Selector/context constants retuned (`exp/pk/tune.js`, `tune*.log`), alphabet order re-searched (`seiarlntoudygmcpbhfvwkzxjq`, -46 B, `ord1.log`).
- v9: `f=0` and `t=''` moved into the top-level call, `F(t='',[f=0,0])`: −5 packed (85,729 → 85,724). `f` is only read inside `v`, which F calls first.
- v9: the output list `m` is merged into the mixer weight table: `z=[]`, with `z.push`/`z.slice`/`z.length` for the output words. The weight keys are `j+selector` and every selector starts with the decision key letter, so they never look like array indices: −5 packed (85,724 → 85,719), +1.3% instructions.
- v9: stretch clip `Math.exp(t<-9?9:t>9?-9:-t)` replaced by `.99999/(1+Math.exp(-t))` plus `y=d*p|1` (p < 1 keeps y < d, `|1` keeps y ≥ 1): −15 packed, data unchanged within 1 B.
- v9: the plain assignments at the start of `v` (`x=`, `q=`, `w=`, `t=0`) moved into its parameter defaults, which also drops their bare names from the list: −7 packed, +0.5% instructions.
- v9: `+(a.charCodeAt(i++)&127)` → `+a.charCodeAt(i++)%128` (char codes are ≤ 175): −2.
- v9: `p=m=…` → `p=…` (`m` was an exact copy of `p`): −4.
- v9: `e=s&&q('E')` moved into a default after `q` (`r` stays declared before `q`, which reads it), and `if(e)…;for(r=z.length;` folded into `for(r=e?(…,z.push(s)):z.length;` (`push` returns the new length): −4.
- v9: `!k&&!e&&s` → `!k&!e&&s`: −1.
- v9: the hash `A` as recursion, `k?A(c,Math.imul(h^c.charCodeAt(--k),16777619),k):h`: −3 packed, +19% instructions (108.7 G → 129.1 G; 7.6 s → 8.4 s here). It was first kept as a separate `entry-slow.js`, passed on the golf.horse server, and then replaced `entry.js`. `build/v9n.tmpl.js` is the faster variant (85,686 B).
- v9, dropped: ``q`E` `` (the hash needs a real string, and the packed code sits in a template literal, so each backtick costs an escape: +2 at best). `d=i=5` (an early decision needs the upper part of the initial range, so the encoder overflows).
- Tried and dropped: APM after the mixer (+27 B data even before code), unbounded counts (+44), other FNV multipliers (+16 to +1,500), other key letters (+13 to +19), vowel pattern variants (+49, +140).

There is no APM stage: v5 had two, but they saved less (167 B of data) than their code cost (244 B).

## Coding

- A binary range coder with 128 digits per char reads the payload back via `g+0`.
- The trailing `*/00` of the source doubles as the last digits.
- A `/` that would follow `*` (which would close the comment) is written as U+00AF instead. The decoder reduces every char with `%128`.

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
- `build/lib.js` runs the decoder template in trace mode: true bits in, probabilities out. Encoder and decoder therefore share one model implementation by construction. Its coder patterns no longer depend on variable names, and the range-coder `for(` may carry an init statement.
- `exp/pk/var.sh` and `exp/pk/tune.js` run template variants through the tracer, 3 at a time (each ~1.1 GB).

## Prior art (strategy only)

The top entries (roller_v6 by Josep del Rio, contraband by dwrensha, Hasegawa Sayuri's notes) were consulted only for their general approach. They model a delete-suffix/append edit stream with bitwise CM, high-order hashed contexts, a column context from the previous word, and APMs. This entry uses a different representation (trie DFS with explicit E/M/L decisions) and its own contexts. No code was taken from them.
