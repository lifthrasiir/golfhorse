# 20190513 "contextually" 120282B
# http://golf.horse/wordlist.asc/contextually-F81hkL3e5HgGOj4bhaSfXIGSI0DSTkb5n58Qqc6NFmc

import re
import math
from collections import Counter
from lib_v1 import *

with open('wordlist.txt', encoding='utf-8') as f:
    wordlist = list(f.read().rstrip('\r\n').splitlines())

CODEBITS = 7

# 0..NUMNLCODE-1: newline + backup 0..NUMNLCODE-1
# NUMNLCODE..NUMNLCODE+25: alphabet
# NUMNLCODE+26..: bigrams (this DOES improve compression!)
NUMNLCODE = 24
def prefix_code(wordlist):
    s = []
    prev = ''
    for w in wordlist:
        assert prev != w
        prefixlen = prefix_len(prev, w)
        backup = len(prev) - prefixlen
        assert 0 <= backup < NUMNLCODE, backup
        if prev: s.append(backup)
        s.extend(NUMNLCODE + (ord(c) - ord('a')) for c in w[prefixlen:])
        prev = w
    s.append(0)
    return s

words = prefix_code(wordlist)
bigrams = []
for i in range(26 + NUMNLCODE, 1 << CODEBITS):
    words, newbigram = extract_bigram(words, i, lambda x,y: (x,y))
    assert newbigram != (0, 0) # this takes code
    bigrams.append(newbigram)
print(len(words))
print(bigrams)

model = lambda: charwise_model_v2(CODEBITS)
context = model() # order 0 ()
context0 = context_model_v1(model, CODEBITS, 1) # order 1 (0)
context1 = context_model_v1(model, CODEBITS, 1) # order 1 (1)
context01 = context_model_v1(model, CODEBITS, 2) # order 2 (0,1)
context02 = context_model_v1(model, CODEBITS, 2) # order 2 (0,2)
context03 = context_model_v1(model, CODEBITS, 2) # order 2 (0,3)
context04 = context_model_v1(model, CODEBITS, 2) # order 2 (0,4)
context12 = context_model_v1(model, CODEBITS, 2) # order 2 (1,2)
context23 = context_model_v1(model, CODEBITS, 2) # order 2 (2,3)
backup = context_model_v1(model, CODEBITS, 1) # order 1 (last_backup+1), for the same column
last_backup = 0

model = logistic_mixing_v1(context, context0, context1, context01, context02, context03, context12, context23, learning_rate=1/1024)

def reset_context():
    global last_backup
    last_backup = 0
    model.reset()

def update_context(words, k, c):
    global last_backup
    c1 = words[k-1] if k > 0 else 0
    c2 = words[k-2] if k > 1 else 0
    c3 = words[k-3] if k > 2 else 0
    c4 = words[k-4] if k > 3 else 0
    context0.context = c
    context1.context = c1
    context01.context = c1 << CODEBITS | c
    context02.context = c2 << CODEBITS | c
    context03.context = c3 << CODEBITS | c
    #context04.context = c4 << CODEBITS | c
    context12.context = c2 << CODEBITS | c1
    context23.context = c3 << CODEBITS | c2
    #if c < NUMNLCODE: last_backup = c
    #backup.context = (words[k-last_backup-1] if k > last_backup else 0)

def compress():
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

#words = words[:40]
st, buf = compress()
print('encoded size', len(buf))
#print(words)
#print(buf)
if False:
    words2 = decompress(st, buf, len(words))
    print(words[:10], words[-10:])
    print(words2[:10], words2[-10:])
    assert words == words2

#encoded = encode_bq_v2_escape(buf)
encoded = encode_bq_v2(buf)
assert len(encoded.encode('utf-8')) == len(buf)

def encode_bigrams(bigrams):
    return quote(''.join(chr((a << CODEBITS) | b) for a, b in bigrams))
encoded_bigrams = encode_bigrams(bigrams)

js = '''
r = -1; // -1 or next 7 bits to read, used for handling wide "bytes"
t = <INITIALSTATE>; // rANS state

M = <2^(MODELPREC+1)>;

// initialize models
A = Array;
m = [...'12233333'] // context orders plus one (for bitwise contexts)
    .map(i => [
        A(i = 1 << <CODEBITS> * i).fill(M/4), // predictions
        [0], // weight
        A(i).fill(1) // count
    ]);

z = [ // decoded data (required for context)
    a = "" // current word
];

// decode and print word
e = d =>
    // bigram? (never zero; NaN is considered falsy)
    (x = <ENCODEDBIGRAMS>[K](d - <26+NUMNLCODE>)) ? // K is initialized below
        // "bigrams" can be recursively decoded
        e(x % <2^CODEBITS>, e(x >> <CODEBITS>))
    : d < <NUMNLCODE> ?
        // newlines and delta encoding
        a = a.slice(console.log(a), a.length - d)
    :
        // alphabets
        a += String.fromCharCode(<97-NUMNLCODE> + d);

for (
    i = k = 0 // i: read position (in encoded), k: write position (in z)
;
    k < <DECODEDLEN>
;
    e(z[k++] = v - <2^CODEBITS>)
)
    for (
        v = 1;
        v < <2^CODEBITS>;

        //console.log('get', !b * q, (b ? q : M-q), <MODELPREC+1>, ';', i, t.toString(16), q),
        //console.log(b | 0, (q - 1) / 2, m.map((c,i) => c[0][u[i]<<6|v]), m.map(c => c[1][0])),
    
        // update contexts and weights with b and v (which is now the bit context)
        m.map(([p, w, c], i) => (
            // update the bitwise context (we haven't updated v yet, so this is fine)
            y = p[j = u[i] << <CODEBITS> | v] +=
                (b * M / 2 - p[j] << <30-MODELPREC>) /
                    (c[j] += 2 * (c[j] < <2*MODELMAXCOUNT>))
                >> <29-MODELPREC>, // >> is fine, we have already verified during encoding

            // update the weight
            w[0] += x[i] * (b - q / M)
        )),

        v = v * 2 + b
    )
        for (
            // contexts
            B = z[k-3],
            C = z[k-4],
            u = [
                q = 0, // sum of the weighted preds, used later
                u = z[k-1],
                A = z[k-2],
                A << <CODEBITS> | u,
                B << <CODEBITS> | u,
                C << <CODEBITS> | u,
                B << <CODEBITS> | A,
                C << <CODEBITS> | B
            ],

            // calculate the mixed prediction q
            x = m.map(([p, [w]], i) => (
                x = p[u[i] << <CODEBITS> | v] * 2 + 1,
                x = Math.log(x / (M - x)), // stretch(pred), needed for updates
                q -= w * x,
                x/1024 // premultiply with learning rate ;-)
            )),
            // squash(sum of weighted preds) followed by adjustment (see logistic_mixing_v1.pred)
            q = M / (1 + Math.exp(q)) | 1,

            // decode the bit b
            b = t % M < q,
            t = (b ? q : M-q) * (t >> <MODELPREC+1>) + t % M - !b * q
        ;
            // renormalize if needed
            t < M << <20-MODELPREC>
        ;
            r = r ? y & 127 : -1
        )
            y = ~r ? r : `<ENCODED>`[K = 'charCodeAt'](i++),
            // if wide, consult the lookup table.
            // if narrow, the lookup table evaluates to undefined so y is used instead.
            t = t << 7 | ([,13,36,92,96][r = y >> 7] || y)
'''

js = re.sub(r'\s|//[^\n]*(?:\n|$)', '', js)
js = js.replace('<ENCODED>', encoded)
js = js.replace('<INITIALSTATE>', str(st)) # since st < 2^28, decimal suffices
js = js.replace('<ENCODEDBIGRAMS>', encoded_bigrams)
js = js.replace('<DECODEDLEN>', str(len(words)))
js = js.replace('<CODEBITS>', str(CODEBITS))
js = js.replace('<2^CODEBITS>', str(1 << CODEBITS))
js = js.replace('<MODELPREC>', str(MODELPREC))
js = js.replace('<MODELPREC+1>', str(MODELPREC + 1))
js = js.replace('<20-MODELPREC>', str(20 - MODELPREC))
js = js.replace('<29-MODELPREC>', str(29 - MODELPREC))
js = js.replace('<30-MODELPREC>', str(30 - MODELPREC))
js = js.replace('<2^(MODELPREC+1)>', str(2 << MODELPREC) if MODELPREC < 16 else '2<<%d' % MODELPREC)
js = js.replace('<MODELMAXCOUNT>', str(MODELMAXCOUNT))
js = js.replace('<2*MODELMAXCOUNT>', str(2 * MODELMAXCOUNT))
js = js.replace('<2*MODELMAXCOUNT+2>', str(2 * MODELMAXCOUNT + 2))
js = js.replace('<NUMNLCODE>', str(NUMNLCODE))
js = js.replace('<26+NUMNLCODE>', str(26 + NUMNLCODE))
js = js.replace('<97-NUMNLCODE>', str(97 - NUMNLCODE))
with open('wordlist.js', 'wb') as f:
    f.write(js.encode('utf-8'))

