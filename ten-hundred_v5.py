# 20190513 "immediately" 2399B
# http://golf.horse/ten-hundred/immediately-ga__4h55blcdSKLVQ3U0wbK_t-GY8-02Eo4yFZAliME

import re
from collections import Counter
from lib_v1 import *

with open('ten-hundred.txt', encoding='utf-8') as f:
    wordlist = list(f.read().rstrip('\r\n').splitlines())

#print(wordlist)

def prefix_code(wordlist, maxprefixlen):
    s = ''
    prev = ''
    for w in wordlist:
        prefixlen = min(prefix_len(prev, w), maxprefixlen)
        s += str(prefixlen) + w[prefixlen:]
        prev = w
    return s[1:] + '0'

MAXPREFIXLEN = max(int(c) for c in prefix_code(wordlist, 9) if '0' <= c <= '9')

# token can consist of multiple characters in radix (maxprefixlen+28)
#
# 0 (stop, not used for intermediate digits)
# 1..maxprefixlen+1 (newline, will preserve 0.. first characters)
# maxprefixlen+2..maxprefixlen+27 (alphabet)
def token_to_bit(tok, maxprefixlen):
    vv = 0
    for c in tok[::-1]:
        if '0' <= c <= '9':
            v = ord(c) - ord('0') + 1
        else:
            assert 'a' <= c <= 'z'
            v = ord(c) - ord('a') + maxprefixlen + 2
        vv = vv * (28 + maxprefixlen) + v
    return vv

bestsize = 9e9
bestmaxprefixlen = None
besttokens = None
bestcodetab = None
bestcodes = None

if True: bestmaxprefixlen = 4 # to speed the iteration up

GUARDBITS = 9000
GUARDBITSSTR = '9e3'
assert int(float(GUARDBITSSTR)) == GUARDBITS

for maxprefixlen in [bestmaxprefixlen] if bestmaxprefixlen is not None else range(MAXPREFIXLEN + 1):
    tokens = list(prefix_code(wordlist, maxprefixlen))
    bigrams = []
    for i in range(70):
        tokens, bigram = extract_bigram(tokens)
        bigrams.append(bigram)
        codetab, codes = encode_huff_v1(tokens)
        assert (GUARDBITS >> len(codetab)) > 0 # do not confuse with guard bits
        codesize = (sum(sum(f for _, _, f in a) * l for l, a in enumerate(codetab)) + 6) // 7
        codetab = encode_huff_codetab_v1(codetab, lambda c: token_to_bit(c, maxprefixlen))
        codetabsize = len(codetab.encode('utf-8'))
        #print(codesize + codetabsize, maxprefixlen, len(bigrams))
        if bestsize > codesize + codetabsize:
            bestsize = codesize + codetabsize
            bestmaxprefixlen = maxprefixlen
            besttokens = tokens
            bestcodetab = codetab
            bestcodes = codes

print(bestsize, bestmaxprefixlen, len(besttokens), len(bestcodetab))
for k, (vlen, v) in sorted(bestcodes.items(), key=lambda kv: kv[1]):
    print('\t', k, token_to_bit(k, bestmaxprefixlen), bin(v)[2:].zfill(vlen))

def build_bits(tokens, codes):
    chunks = []
    for k, tok in enumerate(tokens):
        codelen, code = codes[tok]
        #if k < 20: print(bin(code)[2:].zfill(codelen))
        chunks.extend([b] for b in encode_bits(code, codelen))
    return encode_bq_v4(chunks, lambda nbits: [1] * nbits)
encoded = build_bits(besttokens, bestcodes)

js = '''
k = [
    b = u = <GUARDBITS> // u: currently read bits
];      // codes; k[bits_with_guard] -> tokenbits
        // it will result in a rather large array (up to 18M),
        // should be fine for V8 however

// build huffman mapping k
for (c<SPACE>of <CODETAB>)
    b += (
        k[b] = c[C = "charCodeAt"](
            w = "" // current word (coerced to 0)
        )
    ) ? 1 : b;
//console.log(k);

for (c<SPACE>of `<ENCODED>`)
    // bit reading loop
    for (
        c = c[C](),
        // 1xxxxxxxx00 -> 1xxxxxxxx00 01101
        // 1xxxxxxxx01 -> 1xxxxxxxx01 00100
        // 1xxxxxxxx10 -> 1xxxxxxxx10 11100
        // 1xxxxxxxx11 -> 1xxxxxxxx11 00000
        c = c >> 7 ? c << 5 | [13,4,28][c & 3] : c ^ 128
    ;
        c>1
    ;
        c >>= 1
    )
        // huffman decoding loop
        for (
            v = k[u = u*2 + c%2];
            v |= 0; // complete `v/=x`; also works for undefined
            u = <GUARDBITS> // once the loop is entered, u is reset
        )
            d = v % <28+MAXPREFIXLEN>,
            v /= <28+MAXPREFIXLEN>,
            d > <1+MAXPREFIXLEN> ?
                // alphabets
                w += String.fromCharCode(<95-MAXPREFIXLEN> + d)
            :
                // newlines and delta encoding
                w = w.slice(console.log(w), d - 1)
'''

js = re.sub(r'\s|//[^\n]*(?:\n|$)', '', js)
js = js.replace('<SPACE>', ' ')
js = js.replace('<GUARDBITS>', GUARDBITSSTR)
js = js.replace('<1+MAXPREFIXLEN>', str(1 + bestmaxprefixlen))
js = js.replace('<95-MAXPREFIXLEN>', str(95 - bestmaxprefixlen))
js = js.replace('<28+MAXPREFIXLEN>', str(28 + bestmaxprefixlen))
js = js.replace('<ENCODED>', encoded)
js = js.replace('<CODETAB>', bestcodetab)
with open('ten-hundred.js', 'wb') as f:
    f.write(js.encode('utf-8'))

