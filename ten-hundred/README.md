# golf.horse ten-hundred entry

- `entry.js` — the submission (the payload lives in a comment containing raw 7-bit bytes, NUL/CR included, so upload it as a file).
- `entry.tmpl.js` — the same decoder with `DATA` in place of the payload.
- `build/build.js` — encoder: `node build/build.js entry.tmpl.js entry.js`
- `verifier.js` — copy of gh-verifier-lite: `node verifier.js ten-hundred.txt entry.js`

## Structure

1. **Representation**: the word set as a DFS over a prefix trie. Each node is coded in three kinds of binary decisions:
   - `E`: is this prefix a word? (a leaf is always a word, so when E=0 "has a child" is implied)
   - `M`: is there another child? (context = group of the previous child's index, `l>>3`)
   - `L`: unary over the alphabet order from the previous child + 1 onward: "is it this letter?" (sibling-order exclusion comes for free)
2. **Model**: logistic mixing (a single-layer mixer) of 8 inputs per decision.
   - Inputs: the path's last 1–4 letters, and the last 1–4 entries of the path's vowel/consonant pattern, each combined with the decision key.
   - Each input is stretch(p) = ln((n1+¼)/(n0+¼)) of stationary counts.
   - The mixer weight set is selected by (decision type, order, letter/vowel, whether the path is longer than order+1).
3. **Coding**: a binary range coder with 7 bits/char. The payload is read back through the function source (`g+0`), and the trailing `*/00` of the source is reused as the last digits of the code value.
4. **Alphabet order**: vowels first (`l<6` is the vowel flag), and the order itself was tuned by local search.

The `exp/model.js` reference implementation generates the true bit sequence, and the decoder template is run in trace mode to obtain the probabilities. This guarantees that the encoder and decoder match exactly.
