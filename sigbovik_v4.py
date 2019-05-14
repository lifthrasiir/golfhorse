# 20190514 "" 591B (not yet submitted)

import re
import random
from lib_v1 import *

with open('sigbovik.txt', encoding='utf-8') as f:
    wordlist = list(f.read().rstrip('\r\n').splitlines())

#print(wordlist)

bestsep = None
bestencoded = None
bestencodedlen = 9999

def build_bits(sep):
    v = sep.join(wordlist)
    assert not v.startswith('0'), 'leading zero should not occur'
    v = int(v, 16)
    buf = []
    for i in reversed(range(0, v.bit_length(), 7)):
        buf.append((v >> i) & 127)
    return encode_bq_v3(buf)

# TODO: try shuffling hashes
for seplen in range(1, 3):
    for i in range(16**seplen):
        sep = '%%0%dx' % seplen % i
        if sep.join(wordlist).split(sep) == wordlist:
            encoded = build_bits(sep)
            encodedlen = len(encoded.encode('u8'))
            if bestencodedlen >= encodedlen:
                updated = bestencodedlen > encodedlen
                bestsep = sep
                bestencoded = encoded
                bestencodedlen = encodedlen

print(bestsep, bestencodedlen)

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

