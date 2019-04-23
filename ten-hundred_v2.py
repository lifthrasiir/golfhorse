# 20190421 "relationship" 2531B
# http://golf.horse/ten-hundred/relationship-k4-X5nN8AEerWLvW_y9CETE0tjqxVod_fVrSGCU4ANA

import re
from collections import Counter
from lib_v1 import *

with open('ten-hundred.txt', encoding='utf-8') as f:
    wordlist = list(f.read().rstrip('\r\n').splitlines())

#print(wordlist)
#wordlist = wordlist[:100]

TOKENWIDTH = 6
MAXPREFIXLEN = 3
assert 27 + MAXPREFIXLEN <= 32

def build_tokens():
    s = ''
    prev = ''
    for w in wordlist:
        prefixlen = min(prefix_len(prev, w), MAXPREFIXLEN)
        s += str(prefixlen) + w[prefixlen:]
        prev = w
    s = s[1:] + '0'

    nbigrams = (1 << TOKENWIDTH) - 27 - MAXPREFIXLEN
    bigrams = []
    bigram_map = {}
    tokens = list(s)
    for bigramidx in range(nbigrams):
        newtokens = []
        counter = Counter()

        i = 0
        while i < len(tokens):
            tok1 = tokens[i]
            if isinstance(tok1, str) and i + 1 < len(tokens):
                tok2 = tokens[i+1]
                if isinstance(tok2, str):
                    try:
                        newtokens.append(bigram_map[tok1 + tok2])
                        i += 2
                        continue
                    except (KeyError, ValueError):
                        counter[tok1 + tok2] += 1
            newtokens.append(tok1)
            i += 1

        (newbigram, freq), = counter.most_common(1)
        #print(newbigram, freq)
        bigrams.append(newbigram)
        bigram_map[newbigram] = bigramidx
        tokens = newtokens

    tokens = []
    i = 0
    while i < len(s):
        if i + 1 < len(s):
            try:
                tokens.append(bigram_map[s[i:i+2]])
                i += 2
                continue
            except KeyError:
                pass
        tokens.append(s[i])
        i += 1
    #print((len(tokens)*TOKENWIDTH + len(bigrams)*5*2)/8)

    return tokens, bigrams

tokens, bigrams = build_tokens()

# 0..3 (newline, will preserve 0..3 first characters)
# 4..29 (alphabet)
# 30..63 (extended bigrams)
#
# first (64-30) sub-tokens are bigram maps, using only newlines and alphabets.
def build_bits():
    def token_to_bit(tok):
        if isinstance(tok, str):
            if '0' <= tok <= str(MAXPREFIXLEN):
                return ord(tok) - ord('0')
            assert 'a' <= tok <= 'z'
            return ord(tok) - ord('a') + MAXPREFIXLEN + 1
        else:
            assert tok < (1 << TOKENWIDTH) - 27 - MAXPREFIXLEN
            return 27 + MAXPREFIXLEN + tok

    chunks = []
    for c1, c2 in bigrams:
        chunks.append(encode_bits(token_to_bit(c1), 5))
    for c1, c2 in bigrams:
        chunks.append(encode_bits(token_to_bit(c2), 5))
    for tok in tokens:
        chunks.append(encode_bits(token_to_bit(tok), TOKENWIDTH))
    return encode_bq_v1(chunks, lambda nbits: encode_bits(MAXPREFIXLEN + 1, TOKENWIDTH) if nbits >= TOKENWIDTH else None)
encoded = build_bits()

js = '''
s = <ENCODED>;
w = ""; // current word
b = 1; // bits
v = 5; // bitwidth
m = []; // bigram list
p = d =>
    d > <MAXPREFIXLEN> ?
        // alphabets
        w += String.fromCharCode(<96-MAXPREFIXLEN> + d)
    :
        // newlines and delta encoding
        w = w.substr(console.log(w), d);
for (i = 0; s[i]; ++i)
    for (
        c = s.charCodeAt(i),
        b = b << (c>>7 ? 10 : 7) | c & 1023
    ;
        b>>v
    ;
        v = m[<2*BIGRAMSIZE-1>] ? <TOKENWIDTH> : 5
    )
        d = b & <2^TOKENWIDTH-1>,
        b >>= v,
        v - 5 ?
            p(d < <27+MAXPREFIXLEN> ? d : p(m[d-=<27+MAXPREFIXLEN>]) && m[d+<BIGRAMSIZE>]) :
            m.push(d & 31)
'''

js = re.sub(r'\s|//[^\n]*(?:\n|$)', '', js)
js = js.replace('<SPACE>', ' ')
js = js.replace('<BIGRAMSIZE>', str(len(bigrams)))
js = js.replace('<2*BIGRAMSIZE-1>', str(2*len(bigrams) - 1))
assert len(bigrams) > 5, 'will be suboptimal, check your code'
js = js.replace('<TOKENWIDTH>', str(TOKENWIDTH))
js = js.replace('<2^TOKENWIDTH-1>', str((1<<TOKENWIDTH) - 1))
js = js.replace('<MAXPREFIXLEN>', str(MAXPREFIXLEN))
js = js.replace('<96-MAXPREFIXLEN>', str(96 - MAXPREFIXLEN))
js = js.replace('<27+MAXPREFIXLEN>', str(27 + MAXPREFIXLEN))
js = js.replace('<ENCODED>', encoded)
with open('ten-hundred.js', 'wb') as f:
    f.write(js.encode('utf-8'))

