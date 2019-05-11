# 20190512 "" 3223B (!)
# (testing a simple rANS + order 1 compression out,
# it turned out to be almost on par but no smaller)

import re
from lib_v1 import *

with open('pokemon.txt', encoding='utf-8') as f:
    wordlist = list(f.read().rstrip('\r\n').splitlines())

#print(wordlist)

MAXPREFIXLEN = 4
def prefix_code(wordlist):
    s = ''
    prev = ''
    for w in wordlist:
        prefixlen = min(prefix_len(prev, w), MAXPREFIXLEN)
        s += chr(prefixlen) + w[prefixlen:]
        prev = w
    return s[1:] + '\0'

# 0..4 (newline, will preserve 0.. first characters)
# 5 (print specials in the implicitly stored order)
# 6..31 (alphabet)
def token_to_bit(c):
    if '\0' <= c <= '\x1f':
        return ord(c), ''
    elif 'a' <= c <= 'z':
        return ord(c) - ord('a') + MAXPREFIXLEN + 2, ''
    else:
        return MAXPREFIXLEN + 1, c

CODEBITS = 5
model = lambda: charwise_model_v1(CODEBITS)
model = context_model_v1(model, CODEBITS, 1) # order 1 (0)

def reset_context():
    model.reset()

def update_context(words, k, c):
    model.context = c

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

tokens = []
specials = ''
for c in prefix_code(wordlist):
    token, special = token_to_bit(c)
    tokens.append(token)
    specials += special

st, buf = compress(tokens)
print('encoded size', len(buf), 'with specials', list(map(ord, specials)))
if not False:
    tokens2 = decompress(st, buf, len(tokens))
    print(tokens[:10], tokens[-10:])
    print(tokens2[:10], tokens2[-10:])
    assert tokens == tokens2

encoded = encode_bq_v2(buf)
assert len(encoded.encode('utf-8')) == len(buf)

js = '''
r = -1; // -1 or next 7 bits to read, used for handling wide "bytes"
t = <INITIALSTATE>; // rANS state

M = <2^(MODELPREC+1)>;

// initialize model
A = Array;
m = A(<2^(CODEBITS*2)>).fill(1); // count
p = A(<2^(CODEBITS*2)>).fill(M/4); // predictions

w = ""; // current word

for (
    i =   // read position
    j =   // specials position
    c = 0 // context (i.e. previous byte)
;
    i < <ENCODEDLEN+1>
;
    // update context and use it as a decoded value
    c = v - <2^CODEBITS>,

    c > <MAXPREFIXLEN> ?
        w += c - <MAXPREFIXLEN+1> ?
            // alphabets
            String.fromCharCode(<95-MAXPREFIXLEN> + c)
        :
            // specials (output in the prespecified order)
            <SPECIALS>[j++]
    :
        // newlines and delta encoding
        w = w.slice(console.log(w), c)
)
    for (
        v = 1;
        v < <2^CODEBITS>;

        // update contexts and weights with b and d (which is now the bit context)
        p[d] +=
            ((b << <MODELPREC>) - p[d]) *
                // to be compatible with int ops
                (M / (m[d] += 2 * (m[d] < <2*MODELMAXCOUNT>)) | 0)
            >> <MODELPREC>, // >> is fine, we have already verified during encoding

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
js = js.replace('<MAXPREFIXLEN>', str(MAXPREFIXLEN))
js = js.replace('<MAXPREFIXLEN+1>', str(MAXPREFIXLEN + 1))
js = js.replace('<95-MAXPREFIXLEN>', str(95 - MAXPREFIXLEN))
js = js.replace('<INITIALSTATE>', str(st)) # since st < 2^28, decimal suffices
js = js.replace('<ENCODEDLEN+1>', str(len(encoded) + 1))
js = js.replace('<CODEBITS>', str(CODEBITS))
js = js.replace('<2^CODEBITS>', str(1 << CODEBITS))
js = js.replace('<2^(CODEBITS*2)>', str(1 << (CODEBITS * 2)))
js = js.replace('<MODELPREC>', str(MODELPREC))
js = js.replace('<MODELPREC+1>', str(MODELPREC + 1))
js = js.replace('<20-MODELPREC>', str(20 - MODELPREC))
js = js.replace('<2^(MODELPREC+1)>', str(2 << MODELPREC) if MODELPREC < 16 else '2<<%d' % MODELPREC)
js = js.replace('<MODELMAXCOUNT>', str(MODELMAXCOUNT))
js = js.replace('<2*MODELMAXCOUNT>', str(2*MODELMAXCOUNT))
js = js.replace('<ENCODED>', encoded)
js = js.replace('<SPECIALS>', quote(specials))
with open('pokemon.js', 'wb') as f:
    f.write(js.encode('utf-8'))

