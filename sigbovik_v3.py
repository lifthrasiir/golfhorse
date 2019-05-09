# 20190509 "bovine" 592B (BigInt required)
# http://golf.horse/sigbovik/bovine-8AmV8CJTL2ZyxtmXOMRYXdlDACWzgW8J2Dn_rG7UjKU

import re
from lib_v1 import *

with open('sigbovik.txt', encoding='utf-8') as f:
    wordlist = list(f.read().rstrip('\r\n').splitlines())

#print(wordlist)

bestsep = None
bestencoded = None

def build_bits(sep):
    v = sep.join(wordlist)
    assert not v.startswith('0'), 'leading zero should not occur'
    v = int(v, 16)
    buf = []
    for i in reversed(range(0, v.bit_length(), 7)):
        buf.append((v >> i) & 127)
    return encode_bq_v3(buf)

for seplen in range(1, 3):
    for i in range(16**seplen):
        sep = '%%0%dx' % seplen % i
        if sep.join(wordlist).split(sep) == wordlist:
            encoded = build_bits(sep)
            if bestencoded is None or len(bestencoded) > len(encoded):
                bestsep = sep
                bestencoded = encoded

print(bestsep, len(bestencoded))

js = '''
b = 0n;
for (c<SPACE>of `<ENCODED>`)
    b = b << 7n ^ BigInt(c.charCodeAt());
console.log(b.toString(16).replace(/<SEP>/g, `<NEWLINE>`))
'''

js = re.sub(r'\s|//[^\n]*(?:\n|$)', '', js)
js = js.replace('<SPACE>', ' ')
js = js.replace('<NEWLINE>', '\n')
js = js.replace('<SEP>', bestsep)
js = js.replace('<ENCODED>', bestencoded)
with open('sigbovik.js', 'wb') as f:
    f.write(js.encode('utf-8'))

