# 20190421 "relationship" 2650B (not submitted)

import re
from lib_v1 import *

with open('ten-hundred.txt', encoding='utf-8') as f:
    wordlist = list(f.read().rstrip('\r\n').splitlines())

#print(wordlist)

def print_shared_prefix():
    prev = ''
    for w in wordlist:
        print(prefix_len(prev, w), end=',')
        #print(len(prev) - prefix_len(prev, w), end=',')
        prev = w
#print_shared_prefix()

# 0..5 (newline, will preserve 0..5 first characters)
# 6..31 (alphabet)
def build_bits():
    chunks = []
    prev = ''
    for w in wordlist:
        prefixlen = min(prefix_len(prev, w), 6)
        if prev: chunks.append(encode_bits(prefixlen, 5))
        for c in w[prefixlen:]:
            chunks.append(encode_bits(ord(c) - ord('a') + 6, 5))
        prev = w
    chunks.append(encode_bits(0, 5))
    return encode_bq_v1(chunks, lambda nbits: [1]*5 if nbits >= 5 else None)
encoded = build_bits()

js = '''
s = <ENCODED>;
w = ""; // current word
b = 1; // bits
for (i = 0; s[i]; ++i)
    for (
        c = s.charCodeAt(i),
        b = b << (c>>7 ? 10 : 7) | c & 1023
    ;
        b>>5
    ;
        d > 5 ?
            // alphabets
            w += String.fromCharCode(91 + d)
        :
            // newlines and delta encoding
            w = w.substr(console.log(w), d)
    )
        d = b & 31,
        b >>= 5
'''

js = re.sub(r'\s|//[^\n]*(?:\n|$)', '', js)
js = js.replace('<SPACE>', ' ')
js = js.replace('<ENCODED>', encoded)
with open('ten-hundred.js', 'wb') as f:
    f.write(js.encode('utf-8'))

