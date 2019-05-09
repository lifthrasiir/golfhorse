# 20190509 "" 613B

import re
from lib_v1 import *

with open('sigbovik.txt', encoding='utf-8') as f:
    wordlist = list(f.read().rstrip('\r\n').splitlines())

#print(wordlist)

def build_bits():
    chunks = []
    for w in wordlist:
        for c in w:
            chunks.append(encode_bits(int(c, 16), 4))
    return encode_bq_v1(chunks, lambda nbits: None, nfullbits=7)
encoded = build_bits()

js = '''
w = ""; // current word
b = 1; // bits
for (c<SPACE>of <ENCODED>)
    for (
        b = b << 7 | c.charCodeAt() & 127
    ;
        b>>4
    ;
        b >>= 4
    )
        w += (b & 15).toString(16),
        w.length % 64 || console.log(w.substr(-64))
'''

js = re.sub(r'\s|//[^\n]*(?:\n|$)', '', js)
js = js.replace('<SPACE>', ' ')
js = js.replace('<ENCODED>', encoded)
with open('sigbovik.js', 'wb') as f:
    f.write(js.encode('utf-8'))

