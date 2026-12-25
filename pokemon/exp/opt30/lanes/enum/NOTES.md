# enum lane notes
Evaluators: lib.js (JS exact), m.h/ev.cpp (C++ interpreter of JS exprs, exact incl. key collisions; 2271.556 reproduced). al0 = entry alphabet; numbers below at fixed al0 unless "annealed".
- (a) all semantically distinct increments in b and t (T=1/P1, or u=1/P0), up to 6 chars (47k): best 2271.230 (-0.33) => dead alone at fixed init/weights
- (b) init cells up to 5-char exprs in one of t,k,s,y,A,j x digit (78k): [2,3**!j] 2267.22 (+4 code), [2,1+!j] 2267.85 (+3 code, net -0.70), [2-!j,1] 2268.64 (+3), [2,t**.1] 2269.74 (+4)
- coordinator hints: b/2+~y & b/2-y 2267.486 (+9 code incl b= init) no net; ks s>>(k>5) 2283.7
- GP (jo.cpp) FOUND [2,1+!y]: root-created cells start at p=1/2: with t=1,A-19 swap 2616.93 TOTAL (351 + 2265.93) at al0
- exhaustive init with NaN root: [2,5**!y] = [2,y?1:5] 2263.909 (+4 code, net -3.65); [2,1+!y] 2265.97 (+3)
- mk ~l|7 (4 chars, same partition as ~l>>3, differs by string collisions only): +0.39 data, -1 code => net -0.6. k*.2-.8 stays best weight; no guard +18 ; b/2 depth pair with 5**!y 2258.99 (+9)
- W = k**.2-.8 with an added/multiplied 1-4 char term in s,y,A,p,q,t,j,b: none gains (681 forms, best -0.01)
- increments: b with t,u,s,y,A,l,j,k,p,q,r up to 5 chars over the 5**!y base: best .9*~b -0.18 => dead
- mk enumeration (4.5k exprs of l,y,A): ~l|7 best (net -0.6 at al0). Annealed [2,5**!y] with ~l>>3: 2261.826
- sa.cpp annealed: [2,1] 2269.399; [2,5**!y] mk>>3 2261.826 _yoiaeulrngtdsbkhfmpcwzvxqjé- .♀'2♂ ; same with ~l|7 2262.161 => TOTAL 348+4-1+2262.16=2613.16 vs 348+2269.4=2617.4
- GP 170 s from the new base: only order/A-offset swaps 2613.074 (0,2,~y,t=1,A-21,-y,3)
- VERIFIED REAL BUILD: t/f1t.4e3.out = 2614 B (353 code with `$=i=3;` + 2261 payload), [2,5**!y], ~l|7, both engines. Template t/f1.js (351 code, forced head) ideal on V8 7.0: 2262.074 (matches C++)
- key order variants (s+X.slice+j etc.) no better; root init with s/k/t-dependence: y?t**.1:5 2259.74 (+5 more code, net worse +1.7)
- longer anneals of the old model: 6**!y from another start 2262.037; best stays 2261.826 (>>3) / 2262.07 (|7)
# ---- 08:33 retarget to lr model (331 + 2281.8 = 2612.8) ----
- new model, fixed al2: init single-var exprs 4 chars: [2-!j,2] 2279.25 (+3), [2,2|!y] 2279.61 (+2), [2+!~s,2] 2279.02 (+5)
- GP: guard back (+5) with [9/4,2+!y], 1.7: 341+2270.4; annealed (sa3) 341+2269.41=2610.41, V8 7.0 confirmed (t/g1.js, TEMPLATE.md)
- new model: U in b,t (+1 var) 2100 forms: b||1.7/t best; stretch tweaks best 2268.80 (+.02, +4 code) => dead
- new model class rules (2.7k incl gen<=5): 3*A%9^l<7 best; 2*A%4^l<7 +0.8. mk: ~l|15 best
- ctx scan (12k): adding order 4 => 343+2265.90 at al3; others no
- annealed with order 4: 343+2264.45=2607.45 (t/g2.js)
- merge with lr root prior ([2.6-!y,2], t=1, b||2/t) + guard: 339+2266.49=2605.49; with order 4: 341+2264.54
- GP from the merged base: only 2.7-!y (2605.28)
- exhaustive single-slot scans around g5 (ctx 4020, init 277): nothing better
- REAL: best.js 2606 B verified on both engines (g5, unforced head). s10 anneal from lr alphabet: 2266.281 (al6)
- key variants on new base (k16.js): s+j required (others +120 up); X[y-j] +350; X.slice(j) form 2318+; dead. s11 (order 4) no improvement below 341+2264.34
- s12: 2266.225 (al7, t/g6.js) = best; annealing saturated
