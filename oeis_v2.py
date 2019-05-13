# 20190513 "" 14035B (not yet submitted)

import re
from lib_v1 import *

with open('oeis.txt', encoding='utf-8') as f:
    seqlist = [list(map(int, s.split(','))) for s in f.read().rstrip('\r\n').splitlines()]

#seqlist = seqlist[:8]

# 0..endcode-1: add a new entry 0..endcode-1
# endcode: signals the end of sequence
# endcode+1..127: add a new entry -(127-endcode)..-1
# 128..255: append 7 more bits to previous

CODEBITS = 8
ENDCODE = 97

def seq_to_codes(seq):
    ret = []
    prev = 0
    MINNUM = -((1 << (CODEBITS - 1)) - 1 - ENDCODE)
    for v in seq:
        prev, v = v, v - prev
        vv = []
        while not (MINNUM <= v < ENDCODE):
            vv.append((1 << (CODEBITS - 1)) | (v & ((1 << (CODEBITS - 1)) - 1)))
            v >>= CODEBITS - 1
        if v < 0:
            vv.append(v + (1 << (CODEBITS - 1)))
        else:
            vv.append(v)
        ret.extend(reversed(vv))
    ret.append(ENDCODE)
    return ret

codes = []
for seq in seqlist:
    codes.extend(seq_to_codes(seq))

model = lambda: charwise_model_v2(CODEBITS)
model = context_model_v1(model, CODEBITS, 2) # order 2 (0,1)

def reset_context():
    model.reset()

def update_context(words, k, c):
    c1 = words[k-1] if k > 0 else 0
    model.context = c1 << CODEBITS | c

def compress(words):
    reset_context()
    enc = rans_encoder_v1()
    for k, c in enumerate(words):
        for i in range(CODEBITS - 1, -1, -1):
            bit = c >> i & 1
            #print(bit, model.pred, [i.pred for i in model.models], model.weights)
            enc.put_bit(bit, model.pred, MODELPREC)
            model.update(bit)
        update_context(words, k, c)
    return enc.done()

def decompress(st, buf, nwords):
    reset_context()
    dec = rans_decoder_v1(st, buf)
    words = []
    for k in range(nwords):
        c = 0
        for i in range(CODEBITS - 1, -1, -1):
            bit = dec.get_bit(model.pred, MODELPREC)
            c = (c << 1) | bit
            model.update(bit)
        words.append(c)
        update_context(words, k, c)
    return words

st, buf = compress(codes)
print('encoded size', len(buf))
if not False:
    codes2 = decompress(st, buf, len(codes))
    print(codes[:10], codes[-10:])
    print(codes2[:10], codes2[-10:])
    assert codes == codes2

encoded = encode_bq_v2(buf)
assert len(encoded.encode('utf-8')) == len(buf)

js = '''
j =     // sequence cursor
r = -1; // -1 or next 7 bits to read, used for handling wide "bytes"
t = <INITIALSTATE>; // rANS state

M = <2^(MODELPREC+1)>;

// initialize model
A = x => Array(M << <3*CODEBITS-MODELPREC-1>).fill(x);
m = A(1); // count
p = A(M/4); // predictions

s = [
    B = BigInt
]; // current sequence

for (
    i =   // read position
    c = 0 // context (i.e. previous byte)
;
    i < <ENCODEDLEN>
;
    // update context and use it as a decoded value
    v -= <2^CODEBITS>,
    c = c % <2^CODEBITS> << <CODEBITS> | v,

    v >> <CODEBITS-1> ?
        // append to current value
        s[j] = s[j] << <CODEBITS-1>n | B(v & <2^(CODEBITS-1)-1>)
    : v - <ENDCODE> ?
        // add new element
        s[++j] = B(v -= (v > <ENDCODE>) << <CODEBITS-1>)
    :
        // flush and reset the sequence
        s = [
            // equivalent to j = -1
            j = ~console.log(
                // force toString, console.log does fancy things
                s.map(v => w += v, w = 0n) + ''
            )
        ]
)
    for (
        v = 1;
        v < <2^CODEBITS>;

        // update contexts and weights with b and d (which is now the bit context)
        p[d] +=
            (b * M / 2 - p[d] << <30-MODELPREC>) /
                (m[d] += 2 * (m[d] < <2*MODELMAXCOUNT>))
            >> <29-MODELPREC>, // >> is fine, we have already verified during encoding

        v = v * 2 + b
    )
        for (
            // get the current prediction, and store the model index to d
            q = p[d = c << <CODEBITS> | v] * 2 + 1,

            // decode the bit b
            b = t % M < q,
            t = (b ? q : M-q) * (t >> <MODELPREC+1>) + t % M - !b * q
        ;
            // renormalize if needed
            t < M << <20-MODELPREC>
        ;
            r = r ? y & 127 : -1
        )
            y = ~r ? r : `<ENCODED>`.charCodeAt(i++),
            // if wide, consult the lookup table.
            // if narrow, the lookup table evaluates to undefined so y is used instead.
            t = t << 7 | ([,13,36,92,96][r = y >> 7] || y)
'''

js = re.sub(r'\s|//[^\n]*(?:\n|$)', '', js)
js = js.replace('<SPACE>', ' ')
js = js.replace('<ENDCODE>', str(ENDCODE))
js = js.replace('<INITIALSTATE>', str(st)) # since st < 2^28, decimal suffices
js = js.replace('<ENCODEDLEN>', str(len(encoded)))
js = js.replace('<CODEBITS>', str(CODEBITS))
js = js.replace('<CODEBITS-1>', str(CODEBITS - 1))
js = js.replace('<2^CODEBITS>', str(1 << CODEBITS))
js = js.replace('<2^(CODEBITS-1)-1>', str((1 << (CODEBITS - 1)) - 1))
js = js.replace('<3*CODEBITS-MODELPREC-1>', str(3 * CODEBITS - MODELPREC - 1))
js = js.replace('<MODELPREC>', str(MODELPREC))
js = js.replace('<MODELPREC+1>', str(MODELPREC + 1))
js = js.replace('<20-MODELPREC>', str(20 - MODELPREC))
js = js.replace('<29-MODELPREC>', str(29 - MODELPREC))
js = js.replace('<30-MODELPREC>', str(30 - MODELPREC))
js = js.replace('<2^(MODELPREC+1)>', str(2 << MODELPREC) if MODELPREC < 16 else '2<<%d' % MODELPREC)
js = js.replace('<MODELMAXCOUNT>', str(MODELMAXCOUNT))
js = js.replace('<2*MODELMAXCOUNT>', str(2*MODELMAXCOUNT))
js = js.replace('<ENCODED>', encoded)
with open('oeis.js', 'wb') as f:
    f.write(js.encode('utf-8'))

