# 20190515 "boviner" 585B
# http://golf.horse/sigbovik/boviner-wyNM-It8IED2vGt8kbtyowv_6OxeM89F9kJWQfzaUbE

import re
import random
from lib_v1 import *

with open('sigbovik.txt', encoding='utf-8') as f:
    wordlist = list(f.read().rstrip('\r\n').splitlines())

#print(wordlist)

bestsep = None
bestencoded = None
bestencodedlen = 9999

def build_bits(v):
    assert not v.startswith('0'), 'leading zero should not occur'
    v = int(v, 16)
    buf = []
    for i in reversed(range(0, v.bit_length(), 7)):
        buf.append((v >> i) & 127)
    return encode_bq_v3(buf)

searchorder = list(range(len(wordlist)))
random.shuffle(searchorder)

# TODO model skipping due to invalid bytes

# precalculation for backtracking
# inherent[i][k] = # of whole invalid bytes in wordlist[i], shifted left by k bits
# remainder[i][k] = fractional bytes in wordlist[i] not counted in inherent[i][k]
# nremainder[i][k] = # bits in fractional bytes
inherent = []
remainder = []
nremainder = []
for w in wordlist:
    assert len(w) == 64
    v = int(w, 16)
    inh = []
    rem = []
    nrem = []
    for k in range(7):
        # determine the number of bits in fractional bytes
        #
        #                       least=7-k  k
        #                            <---> |
        # [012][3456789abcdef0123456][789]00
        #  rem          whole         rem
        # <---><--------------------><----->
        #  most<7        7n             7
        least = (7 - k) % 7
        most = (256 - least) % 7
        inh.append(sum(not valid_byte(v >> i & 127) for i in range(least, 256, 7)))
        rem.append(v >> (256 - most) << least | v & ((1 << least) - 1))
        nrem.append(least + most)
    inherent.append(inh)
    remainder.append(rem)
    nremainder.append(nrem)

if False:
    print(inherent)
    print(remainder)
    print(nremainder)

# try to find the optimal order by branch & bound
bestsep = None
bestscore = None
bestorder = None
bestencodedlen = None
def recur(score, sep, nsep, bits, nbits, skip, avail, order=[]):
    global bestsep, bestscore, bestorder, bestencodedlen

    if not avail:
        # we can safely ignore the last fractional byte, which can always be made valid
        if bestscore is None or bestscore >= score:
            # check if this actually is fine
            if wordlist[order[-1]].startswith('0'): return # leading zero is not permitted
            sep = '%%0%dx' % (nsep // 4) % sep
            shuffled = [wordlist[i] for i in reversed(order)]
            v = sep.join(shuffled)
            if v.split(sep) != shuffled: return
            encoded = build_bits(v)
            encodedlen = len(encoded.encode('u8'))
            if bestencodedlen is None or bestencodedlen > encodedlen:
                bestsep = sep
                bestscore = score
                bestorder = order[::-1]
                bestencodedlen = encodedlen
                print(encodedlen, bestscore, sep, nsep, bestorder)
        return

    for i in searchorder:
        if avail >> i & 1:
            iavail = avail & ~(1 << i)
            remoff = (nsep + nbits) % 7
            ibits = bits | (sep << nbits) | (remainder[i][remoff] << (nsep + nbits))
            inbits = nbits + nsep + nremainder[i][remoff]
            iscore = score + inherent[i][remoff]
            while inbits >= 7:
                iscore += not valid_byte(ibits & 127)
                ibits >>= 7
                inbits -= 7
            order.append(i)
            recur(iscore, sep, nsep, ibits, inbits, skip, iavail, order)
            order.pop()

# exploration only
if False:
    try:
        seps = list(range(0x100))
        random.shuffle(seps)
        for i in seps:
            sep = '%02x' % i
            if all(sep not in w for w in wordlist): # quickly filter impossible seps out
                recur(0, i, 8, 0, 0, False, (1 << len(wordlist)) - 1)
    except KeyboardInterrupt:
        pass
else:
    # bestencodedlen=492
    bestsep = '6a'
    bestorder = [7, 5, 0, 8, 11, 2, 10, 1, 6, 3, 4, 9, 12]

print('search ended, using', bestsep, bestorder)
shuffled = [wordlist[i] for i in bestorder]
assert bestsep.join(shuffled).split(bestsep) == shuffled

bestencoded = build_bits(bestsep.join(shuffled))
print('encoded', len(bestencoded.encode('u8')))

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

