# 20190421 "a100000" 18039B
# http://golf.horse/oeis/a100000-Az1D05nHSLsC-y6M78k2du1GQJGJtNopQpbZWy4aZMQ

import re
from lib_v1 import *

with open('oeis.txt', encoding='utf-8') as f:
    seqlist = [list(map(int, s.split(','))) for s in f.read().rstrip('\r\n').splitlines()]

#seqlist = seqlist[:60]

MAXPERIODSIZE = 4
def detect_period(seq):
    best_period = 0
    best_first_cycle = len(seq)
    for period in range(1, 1 << MAXPERIODSIZE):
        if period >= len(seq): continue
        first_cycle = len(seq)
        while first_cycle > period:
            if seq[first_cycle - 1] != seq[first_cycle - period - 1]: break
            first_cycle -= 1
        if best_first_cycle > first_cycle:
            best_first_cycle = first_cycle
            best_period = period
    return seq[:best_first_cycle], best_period

def delta_code_if_increasing(seq):
    dseq = [seq[0]] + [seq[i] - seq[i-1] for i in range(1, len(seq))]
    if all(0 <= i < 255 for i in dseq): # we are also concerned in coding...
        return dseq, True
    else:
        return seq, False

def build_seq_chunks(seq, seq_len, seq_period, sign_encoded):
    # we have four bit widths:
    # bitwidth=2 - 0..2, 3 escape
    #              (read one more bit: zero to next bitwidth, one to quit)
    # bitwidth=4 - 0..14, 15 escape
    # bitwidth=8 - 0..254, 255 escape
    # bitwidth=11 - 0..1999, >=1000 is continuation from the previous,
    #               2047 quit, no delta coding possible
    bitwidth = 2
    ret = []

    def encode(v):
        nonlocal bitwidth
        neg = v < 0
        assert not neg or sign_encoded
        v = abs(v)

        while bitwidth < 11 and v >= (1 << bitwidth) - 1:
            ret.append(((1 << bitwidth) - 1, bitwidth))
            ret.append((0, 1))
            bitwidth = {2: 4, 4: 8, 8: 11}[bitwidth]

        if bitwidth == 11: # decimal mode
            limbs = []
            while v >= 1000:
                v, u = divmod(v, 1000)
                limbs.append(u)
            ret.append((v, bitwidth))
            if sign_encoded:
                ret.append((int(neg), 1))
            for u in reversed(limbs):
                ret.append((1000 + u, bitwidth))
        else:
            ret.append((v, bitwidth))
            if sign_encoded:
                ret.append((int(neg), 1))

    for v in seq: encode(v)

    if bitwidth == 11:
        if seq_period:
            # period detection doesn't work, recover cycles
            while len(seq) < seq_len:
                seq.append(seq[-seq_period])
                encode(seq[-1])
            seq_period = 0
        ret.append(((1 << bitwidth) - 1, bitwidth))
    else:
        ret.append(((1 << bitwidth) - 1, bitwidth))
        ret.append((1, 1))

    return ret, seq_period

def build_bits():
    chunks = []
    for k, seq in enumerate(seqlist):
        sign_encoded = any(i for i in seq)
        if not sign_encoded:
            seq, delta_coded = delta_code_if_increasing(seq)
        else:
            delta_coded = False
        seq_len = len(seq)
        seq, seq_period = detect_period(seq)
        seq_chunks, seq_period = build_seq_chunks(seq, seq_len, seq_period, sign_encoded)
        #if k==8:print(seq_chunks)
        assert 0 < seq_len < 128
        chunks.append(encode_bits(seq_len, 7))
        assert seq_period < 16
        chunks.append(encode_bits(seq_period << 2 | delta_coded << 1 | sign_encoded, 6))
        chunks.extend(encode_bits(v, n) for v, n in seq_chunks)
    chunks.append(encode_bits(0, 7))

    return encode_bq_v1(chunks, lambda nbits: None)

encoded = build_bits()

js = '''
s = <ENCODED>;
i = 0; // bit position
b = 1; // buffered bits
for(
    // bit decoder
    r = v =>
        b >> v ?
            (q = b & (1<<v) - 1,
             b >>= v,
             //console.log('reading', ((1<<v)|q).toString(2).substr(1)),
             q)
        :
            (g = s.charCodeAt(i++),
             b = b << (g>>7 ? 10 : 7) | g & 1023,
             r(v))
;
    l = r(7) // sequence length, zero quits
;
    console.log(a + '') // force toString, console.log does fancy things
)
    for (
        m = r(6), // sequence params
        v = 2, // bitwidth, or 0 when repeating
        a = [],
        e = 0
    ;
        v || e < l
    ;
        v && -~c>>v ? // escape code
            v > 9 || r(1) ?
                v = 0 // this is the end of non-repeating seqs
            :
                v += v%5 // upgrade: 2 -> 4, 4 -> 8, 8 -> 11
        :
            c > 999 ? // decimal mode continuation (no sign)
                a[e-1] += (c + '').substr(1)
            :
                (e++ && m&2 ? c += a[e-2] : 0, // decode delta coding
                a.push(v && m&1 && r(1) ? -c : c)) // decode sign and push as a number
    )
        c = v ? r(v) : a[e-(m>>2)]
'''

js = re.sub(r'\s|//[^\n]*(?:\n|$)', '', js)
js = js.replace('<ENCODED>', encoded)
with open('oeis.js', 'wb') as f:
    f.write(js.encode('utf-8'))

