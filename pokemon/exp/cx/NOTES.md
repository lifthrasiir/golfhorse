# cx: statistical model of the existing decoder (counts/contexts/mixer/keys)
Units: total = code bytes + ideal data bytes (7-bit units), from exact template trace unless noted "sim".
baseline entry.tmpl.js: data 2352.9 code 400 total 2752.9
array cells `c=F[c=key]=F[c]||[1,1]`, q=c[0]/c[1], c[+b]+=4: identical 2352.9/400 (same code size)
array cells grid a,b,d in 1..9 (one digit each): best [2,1] +=5: data 2345.0 total 2745.0 (-7.9); [2,1]+=6 2745.2, [4,2]+=9 2745.2, [2,1]+=4 2745.7
sim (hook.tmpl.js/hk.js, exact replica, inc normalised to 1): per-input [a0,a1] continuous: 2336.7 data (-8.4 vs 2345.0) params J0..5 = [46,.12],[.66,.12],[.51,.54],[.4,.2],[.042,1.48],[.012,.095]; per-kind (E/M/L) [a0,a1]: 2342.2; per-kind [a0,a1]+zero-side inc: 2336.9 (E .24,.12,.47 M .19,.09,.78 L .51,.2,.61)
sim add 7th input (data, base 2345.0): skip2 2348.9, s[-1]s[-3] 2348.8, depth+o1 2349.1, depth+o2 2348.2, o4 2346.4, first letter 2346.9, child-count l 2345.7, o1 dup 2348.7, whole prefix 2346.0
sim vowel-class pattern (V=first 6 of alphabet): last2 classes as extra input 2326.6, replacing order0 2328.3, replacing ~L 2333.3; last1 2336.9, last3 2331.4, depth x last2 2335.9
real vowel-class: param u, child `u<<1&2|l<6|20`, j=-u in place of 0: 2338.2/417 = 2755.2 (+10.1); as extra input 2751.6 (+6.5); u/-4 key 2752.4; shared weight key for -u via j<-9?..: worse (collides deep depth weights); depth fraction L+(l<6)/2: 2757.9. vowel class does NOT pay (needs ~17 B code for <=11 B data)
sim prior groups {0},{1,2,3},{-L,~L}: 2340.6 (-4.4) [59.4,.12],[.4,.2],[.02,.33]; order0 alone own prior: 2344.0 (-1.0); per-input increment only: 2343.2 (-1.9)
real mixer/key variants on arr21 (2745.0): lr/80 +2.2, /120 +0.8, /150 +2.3; w0 .15 +3.3, .25 +1.3, .3 +3.4; L>4 +0.3, L>6 +2.4, L>7 +6.3; no depth in weight key +15.2; weight key +K>>3 (L candidate group) +11.5, K>>2 +23.9, K>>4 +7.8, +K>5 +9.2; weight key full K +49; M key l>>2 +2.2, l>>4 +1.0, [e,l] +10.9, [e,l<0] +8.2; L key ++l+'L' (separate from M) +43.8
real per-side increment on arr21: c[+b]+=b?5:4 2743.8 (-1.2 even at +4 code) b?5:3 -1.0, b?6:5 -0.3, b?7:5 -0.9; b?3:5 +30.9 => cheap form c[+b]+=4+b (+2 code)
real prior by j: [j<0?.2:2,1] +7.2 (code +7), [j?2:99,1] +6.4, [j<0?.1:j?2:299,j<0?2:1] 2761.2 (data -2.8 for +19 code)
sim per kind x {o0,o1-3,depth} prior + per-kind zero-side inc: 2325.35 (-19.7): E o0 [8810,219] (=almost constant input: a bias) o123 [.4,.2] dep [.0073,.027]; M o0 [.0073,.0008] o123 [2.96,.54] dep [.012,.12]; L o0 [266,1.48] o123 [.4,.2] dep [.147,4.02]; inc0 .607 for all kinds
sim order0 prior per kind only (+global zero-side inc .6): 2332.1 (-12.9): E [3240,29.7] M [.0006,.00135] L [723,133]
BEST so far (best.tmpl.js): arr21 + c[+b]+=4+b: 2339.8/402 = 2741.8 (trace)
real grid [a,b] += d+b (a,b,d 1..9): best [2,1]+=3+b 2741.3 (data 2339.3, code 402); [2,1]+=4+b 2741.8, +=2+b 2742.3
real per-kind order0 prior on b3 (2741.3): ceiling (any code) data 2333.4 (-5.9) for +50 code; order0 [99,9] all kinds +13.4; j?[2,1]:K.map?..: +31.5 => per-kind/per-input priors do not pay in real code (sim overestimated)
on b3: lr/90 -0.2, /80 +0.1, /120 +2.3; w0 .25 -0.4(+1 code) .3 -0.1 .15 +4.8; L>4 -0.3, L>3 +3.6; M l>>4 +0.8; fractional prior/inc forms +2..+4; count decay c[+!b]*=.99 +16.9
on b3: order4 added +1.8, 5 +3.1, orders 1,2,4 +12.1, drop ~L +13.7, drop order3 +14.6, drop order0 +7.3, order1 twice +13.7
b4 = b3 + /90 + L>4: 2339.0/402 = 2741.0. (i-based lr schedules not measurable in trace: i stops in trace mode)
BUILT best.entry.js from best.tmpl.js (b4): 2741 B (402 code + 2339 payload), verifier OK. -12 vs 2753
on b4: weight init j?.2:.1 +6.3, j?.2:.3 +8.4, depth .3 +6.0, depth .1 +14.8, j>2?.3 +9.0; '' bias-like input +2.8; sim: candidate-free extra input for L (prefix/o2/o1/o0/depth): -0..-3.6 data before code => no
on b4: M key e+[l>>3] (string; M word nodes no longer share weight set with L) -1.1 => b5 2337.9/402=2739.9 (new best.tmpl.js); [l>>3,e] +3.3, [e,~l>>3] +1.0, e+[l>>4] -0.4, [e,l>>3,L>4] +4.9
on b5: e+l +150, e+[l>>2] +2.6, e+[l<0] +7.4, lr/80 +0.3 /99 +0.1, w .25 +0.1 .3 +0.7, L>5 +0.2, +=4+b +1.1, L key ++l+e +4.5
on b5: replace ~L by L (exact prefix) +17.3, add L +4.6, ~L->9 +15.1, ~L->order4 +14.8; weight key merges/extra K[1] +4.5..+13.7
BUILT best.entry.js from b5: 2740 B (402 code + 2338 payload), verifier OK (-13 vs 2753)
