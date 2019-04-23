# 20190421 "henry" 637B
# (I don't know why I typed "henry" instead of "harry")
# http://golf.horse/sigbovik/henry-5JNEH7_wS4mupcaHEVezIT2EHC2yHYOA-g3rrEhkscE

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
    return encode_bq_v1(chunks, lambda nbits: None)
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
        b>>4
    ;
        b >>= 4
    )
        w += (b & 15).toString(16),
        w.length % 64 || console.log(w.substr(-64))
'''

js = re.sub(r'\s|//[^\n]*(?:\n|$)', '', js)
js = js.replace('<TOTALLEN-1>', str(sum(map(len, wordlist)) - 1))
js = js.replace('<ENCODED>', encoded)
with open('sigbovik.js', 'wb') as f:
    f.write(js.encode('utf-8'))

