# nn lane: closed, no gain worth its code
Scale: cnt.cpp replica = 2273.27 B, default alphabet. All predictions causal; hyperparameters and mix constants chosen on the full data.
n.cpp: feed-forward nets (h=act(sum of embeddings), z=W h + optional n-gram skip tables), sigmoid or softmax over letters, L2, dropout, ensembles, frozen input layer, count logit as offset. rn.cpp: + tanh RNN over the path (BPTT). m.cpp: residual net on the count mixer's own 7 logits + confidences. t.js: real JS of the net.
Search: srch.py; every run in A0/A/C/D.log and runs.log (first line of A0/C runs before the implicit L2 fix diverged; that C.log was deleted).
| model | alone | with count mixer (2 constants) |
|---|---|---|
| MLP, best of search A, ens 5 | 2330.6 | 2260.3 |
| MLP + n-gram skip tables (search D), ens 5 | 2311.8 | 2263.7 |
| RNN H=16, ens 4 (hand-tuned, ~9 settings) | 2342.1 | 2259.4 |
| MLP + RNN + count | - | 2257.8 |
| MLP on count offset (search C, cut short) ens 5 | 2268.1 | 2264.1 |
| reservoir H=256 frozen, 13 settings | 2378.8 best | 2269.8 best |
| online linear mixer on count logits+confidences, 3 kinds (m.cpp H=1 Cg=.5) | 2263.3 | - |
| same + hidden layer | 2265.2 best | - |
| linear mixer M + MLP A | - | 2250.6 |
| all 8 models (M,A,R,D,C,lr1,lr2,cnt), 8 in-sample weights | - | 2235.7 |
Softmax vs sigmoid: +6 (one setting). Act: relu +10, lin +11, exp +88, sin +1 vs tanh (one setting). S=2000 node samples per node vs 300: no better.
JS (t.js): net core 275 B without setup, bias, L2; first 8000 decisions with 100 decision samples per node 10.6 s on V8 7.0, alone 712.7 (count 567.9, C++ A 598.8), mix .75/.25 573.4 (worse than count).
C++ net A, 1 seed, at S=16 / 64 node samples: mix 2267.8 / 2265.8.
