from math import log, exp
from collections import Counter
from array import array

def prefix_len(a, b):
    maxlen = min(len(a), len(b))
    for i in range(maxlen):
        if a[i] != b[i]: return i
    return maxlen

def encode_bits(v, nbits):
    assert (v >> nbits) == 0, (v, nbits)
    return [(v >> i) & 1 for i in range(nbits-1, -1, -1)]

def decode_bits(bits):
    v = 0
    for b in bits:
        assert b == 0 or b == 1, b
        v = (v << 1) | b
    return v

def valid_byte(v):
    # 13 is required due to node.js semantics
    return v not in (13, 36, 92, 96)

def quote(s):
    return '`' + ''.join({'\r': '\\r', '$': '\\$', '`': '\\`', '\\': '\\\\'}.get(c, c) for c in s) + '`'

# the chunk is a unit of atomic read.
# when the chunk spans multiple bytes,
# the required number of bytes are written together such that
# if those bytes are read in the big endian,
# the chunk is encoded as the LEAST SIGNIFICANT bits of them (!).
#
# e.g. [aaaaa] [bbbbbccccccc] .. -> ..aaaaa ..bbbbb ccccccc
#
# this means that there are multiple "holes" yet to be filled.
# the function keep tracks of them, filling them in the reverse order
# except when holes can't contain the chunk,
# then new bytes (as holes) are assigned at the end.
#
# e.g. [aaaaa] [bbbbbccccccc] [d]     -> ..aaaaa .dbbbbb ccccccc
#      [aaaaa] [bbbbbccccccc] [dd]    -> ..aaaaa ddbbbbb ccccccc
#      [aaaaa] [bbbbbccccccc] [dee]   -> .daaaaa eebbbbb ccccccc
#      [aaaaa] [bbbbbccccccc] [ddee]  -> ddaaaaa eebbbbb ccccccc
#      [aaaaa] [bbbbbccccccc] [ddddd] -> ..aaaaa ..bbbbb ccccccc ..ddddd
#
# we also don't have EOF, so we need some extra chunks that is harmless to the stream.
# extra_chunk_func is called (possibly multiple times) with the remaining number of bits;
# the caller can return some chunk, or None if the next possible chunk won't fit there.
#
# nfullbits: normally 10, but one can try 9 to see if code size can be reduced w/o affecting data
def encode_bq_v1(chunks, extra_chunk_func, nfullbits=10):
    # we also have a set of forbidden bytes, that are worked around with
    # "widen" bytes that are actually two-byte UTF-8 seqs U+0400..07FF,
    # encoding 10 full bits instead of almost 7 bits.
    # we need to retry since widening some byte will affect every sequence after that.
    widen_offsets = set()

    def try_once():
        vv = [] # (bits, nbits filled, is this byte widen?)
        holesz = 0

        k = 0
        while True:
            chunk = None
            try:
                chunk = chunks[k]
                k += 1
            except IndexError:
                if holesz > 0: # we are done when holesz = 0
                    chunk = extra_chunk_func(holesz)
                if chunk is None:
                    break

            bits = decode_bits(chunk)
            nbits = len(chunk)
            while holesz < nbits:
                widen = len(vv) in widen_offsets
                vv.append((0, 0, widen))
                holesz += nfullbits if widen else 7
            holesz -= nbits

            i = len(vv) - 1
            while True:
                assert i >= 0
                v, n, widen = vv[i]
                nn = nfullbits if widen else 7
                if n < nn:
                    m = min(nn - n, nbits)
                    v |= (bits & ((1 << m) - 1)) << n
                    n += m
                    if n == nn and not (widen or valid_byte(v)): # check for forbidden bytes
                        assert not widen # widen byte has bit 11 set, so it is safe
                        widen_offsets.add(i)
                        return None # start over
                    vv[i] = v, n, widen
                    bits >>= m
                    nbits -= m
                    if nbits == 0:
                        break
                i -= 1

        return vv

    total_bytes = sum(map(len, chunks)) // 7
    while True:
        print('trying', sorted(widen_offsets)[-10:], 'out of', total_bytes)
        vv = try_once()
        if vv is not None: break

    ret = []
    for v, n, widen in vv:
        if widen:
            ret.append(chr(v | (1 << nfullbits)))
        else:
            # try two kinds of padding, probably should work
            w = v | (0b1111111 >> n << n) # try ones first, for the sake of compatibility
            if not valid_byte(w):
                assert valid_byte(v)
                w = v
            ret.append(chr(w))
    return '`' + ''.join(ret) + '`'

# this version is suited for larger applications where the decoder can use more code bytes.
# it is a strict seven-bit encoder with invalid bytes escaped as U+0080..027F w/ next 7 bits.
INVALID_OFFSETS_V2 = {13: 0x80, 36: 0x100, 92: 0x180, 96: 0x200}
def encode_bq_v2(buf):
    ret = []
    offset = 0
    for v in buf:
        assert 0 <= v < 128, v
        if offset:
            ret.append(offset + v)
            offset = 0
        elif valid_byte(v):
            ret.append(v)
        else:
            offset = INVALID_OFFSETS_V2[v]
    assert offset == 0, 'suboptimal encoding, put more padding bits to solve this issue'
    return ''.join(map(chr, ret))

# for the debugging
def encode_bq_v2_escape(buf):
    return ''.join('\\u%04x' % ord(c) for c in encode_bq_v2(buf))

# this version is suited for smaller applications with the previous byte is always buffered.
# it is a strict seven-bit encoder with invalid bytes _altering_ the previous byte,
# so that `bits = (bits << 7) ^ current_char` can be used in the decoding loop.
def encode_bq_v3(buf):
    ret = []
    for v in buf:
        assert 0 <= v < 128, v
        if valid_byte(v):
            ret.append(v)
        else:
            assert buf, 'first byte should be valid'
            found = False
            for excess in range(1, 128):
                if valid_byte(excess ^ ret[-1]):
                    ret[-1] ^= excess
                    ret.append((excess << 7) | v)
                    found = True
                    break
            assert found, 'no valid byte pair possible? this should be impossible'
    return ''.join(map(chr, ret))

# this version is suited when optimal encoding (7 bit per byte) is desired.
# wide byte encodes invalid_byte[xx] yyyyyyyy to a bit pattern of 1yyyyyyyyxx
# in order to easily packed to the bit reader where the LSB is extracted each time.
# note that in this way, wide byte has more information than two narrow bytes unlike others.
#
# it receives chunks of bits like encode_bq_v1, but no atomic decoding is expected.
# extra_chunk_func is same to encode_bq_v1, but should not return None.
# invalid_order can be used to toy with different invalid byte encodings.
def encode_bq_v4(chunks, extra_chunk_func, invalid_order=(13, 36, 92, 96)):
    ret = []
    k = 0
    v = 0
    n = 0
    wide = -1 # if non-negative, n can go to 8 instead of normal 7

    while True:
        chunk = None
        try:
            chunk = chunks[k]
            k += 1
        except IndexError:
            if n > 0 or wide >= 0: # we are done at the char boundary
                chunk = extra_chunk_func((7 + (wide >= 0)) - n)
                assert chunk is not None, 'extra chunk should be given'
            else:
                break

        for b in chunk:
            assert 0 <= b < 2, b
            v |= b << n
            n += 1
            if n == 7 + (wide >= 0):
                if wide >= 0:
                    ret.append(0x400 | v << 2 | wide)
                    v = n = 0
                    wide = -1
                elif valid_byte(v):
                    ret.append(v)
                    v = n = 0
                    wide = -1
                else:
                    wide = invalid_order.index(v)
                    v = n = 0

    return ''.join(map(chr, ret))

# for strict bitstreams, we can put guard bits (here, 1) with simpler code:
# (c|128) if c is narrow, c if c is wide (because it is always guard bit set).
# it would be great if we don't need this branch though...
def adjust_bq_for_bitstream(s):
    return ''.join(chr(ord(c) ^ 128) if '\u0400' <= c <= '\u07ff' else c for c in s)

# XXX this is currently unpredictable
def encode_huff_v1(s):
    counter = Counter(s)
    freqlist = counter.most_common()
    while len(freqlist) > 1:
        last2, freq2 = freqlist.pop()
        last1, freq1 = freqlist.pop()
        freqlist.append(((last1, last2), freq1 + freq2))
        freqlist.sort(key=lambda e: e[1], reverse=True)

    # exact code doesn't matter, sort by code length
    tab = []
    def recur(e, codelen):
        if isinstance(e, tuple):
            recur(e[0], codelen + 1)
            recur(e[1], codelen + 1)
        else:
            while len(tab) <= codelen: tab.append([])
            tab[codelen].append(e)
    recur(freqlist[0][0], 0)

    # reassign codes
    code = 0
    codes = {}
    for i in range(len(tab)):
        code <<= 1
        a = []
        tab[i].sort(key=lambda c: (isinstance(c, str), c))
        for c in tab[i]:
            a.append((c, code, counter[c]))
            codes[c] = (i, code)
            code += 1
        tab[i] = a

    return tab, codes

# token_to_bit should return non-zero value, zero is used as a length separator
def encode_huff_codetab_v1(codetab, token_to_bit):
    arr = []
    for codes in codetab:
        if not codes:
            arr.append('')
        else:
            arr.append(''.join(chr(token_to_bit(c)) for c, _, _ in codes))
    return quote('\0'.join(arr))

# XXX probably broken.
def encode_lzw_v1(s, max_dict_size):
    forward = []
    backward = {}
    i = 0
    ret = []
    while i < len(s):
        c = s[i]
        j = i + 1
        while j < len(s):
            try: c = ~backward[s[i:j+1]]
            except KeyError: break
            j += 1
        # we now know that s[i:j] maps to c in the dictionary
        ret.append((c, len(forward))) # XXX not sure this is correct, probably off by one
        if j < len(s):
            k = s[i:j+1]
            backward[k] = len(forward)
            forward.append(k)
        i = j
        if len(forward) > max_dict_size:
            break
    return ret, forward, backward, s[i:]

def extract_bigram(s, newtoken=None, combine=lambda x,y: x+y):
    counter = Counter()
    i = 0
    while i + 1 < len(s):
        counter[combine(s[i], s[i+1])] += 1
        i += 1

    (newbigram, freq), = counter.most_common(1)
    if newtoken is None:
        newtoken = newbigram

    tokens = []
    i = 0
    while i < len(s):
        if i + 1 < len(s) and combine(s[i], s[i+1]) == newbigram:
            tokens.append(newtoken)
            i += 2
        else:
            tokens.append(s[i])
            i += 1

    return tokens, newbigram

# https://en.wikipedia.org/wiki/Burrows%E2%80%93Wheeler_transform
def bwt(s):
    """Apply Burrows-Wheeler transform to input string. Not indicated by a unique byte but use index list"""
    # Table of rotations of string
    table = [s[i:] + s[:i] for i in range(len(s))]
    # Sorted table
    table_sorted = table[:]
    table_sorted.sort()
    # Get index list of ((every string in sorted table)'s next string in unsorted table)'s index in sorted table
    indexlist = []
    for t in table_sorted:
        index1 = table.index(t)
        index1 = index1+1 if index1 < len(s)-1 else 0
        index2 = table_sorted.index(table[index1])
        indexlist.append(index2)
    # Join last characters of each row into string
    r = ''.join([row[-1] for row in table_sorted])
    return r, indexlist

################################################################################
# rANS
# heavily borrowed from https://github.com/rygorous/ryg_rans/blob/master/rans_byte.h

RANS_L = 1 << (28 - 7)

class rans_encoder_v1:
    def __init__(self):
        self.st = RANS_L # note: this is 28 bits long, unlike ryg's impl
        self.buf = [] # written in the reverse order!
        self.reqs = [] # ...but we queue encode calls to reverse them at the very end
    def put(self, start, freq, scale):
        #print('put', start, freq, scale)
        self.reqs.append((start, freq, scale))
    def put_bit(self, bit, pred, scale):
        pred = pred * 2 + 1 # to avoid probability 0 or 1 (breaks coder)
        scale += 1
        if bit: self.put(0, pred, scale)
        else: self.put(pred, (1 << scale) - pred, scale)
    def put_back(self, start, freq, scale): # prob = freq * 2^-scale
        assert freq > 0
        # renormalize
        st = self.st
        stmax = (RANS_L >> scale << 7) * freq
        while st >= stmax:
            self.buf.append(st & 0x7f)
            st >>= 7
        # add to the state
        self.st = ((st // freq) << scale) + (st % freq) + start
    def done(self):
        for start, freq, scale in reversed(self.reqs):
            self.put_back(start, freq, scale)
        buf = self.buf
        st = self.st
        self.buf = self.st = None
        return st, buf[::-1]

# same to rans_encoder_v1 but has no support for put(), thus saving memory
class rans_encoder_v2:
    def __init__(self, scale):
        self.scale = scale
        self.st = RANS_L
        self.buf = []
        self.reqs = array('I')
    def put_bit(self, bit, pred):
        assert 0 <= bit <= 1, bit
        self.reqs.append((pred << 1) | bit)
    def put_back(self, start, freq, scale): # prob = freq * 2^-scale
        assert freq > 0
        # renormalize
        st = self.st
        stmax = (RANS_L >> scale << 7) * freq
        while st >= stmax:
            self.buf.append(st & 0x7f)
            st >>= 7
        # add to the state
        self.st = ((st // freq) << scale) + (st % freq) + start
    def done(self):
        scale = self.scale + 1
        for req in reversed(self.reqs):
            pred = req | 1
            if req & 1: self.put_back(0, pred, scale)
            else: self.put_back(pred, (1 << scale) - pred, scale)
        buf = self.buf
        st = self.st
        self.buf = self.st = None
        return st, buf[::-1]

class rans_decoder_v1:
    def __init__(self, st, buf):
        self.st = st
        self.buf = buf
        self.i = 0
    def peek(self, scale):
        return self.st & ((1 << scale) - 1)
    def advance(self, start, freq, scale): # should match with put_back above
        # extract from the state
        st = self.st
        st = freq * (st >> scale) + (st & ((1 << scale) - 1)) - start
        # renormalize
        while st < RANS_L:
            assert self.buf[self.i] < 0x80
            st = (st << 7) | self.buf[self.i]
            self.i += 1
        self.st = st
    def get_bit(self, pred, scale):
        pred = pred * 2 + 1
        scale += 1
        bit = int(self.peek(scale) < pred)
        if bit: self.advance(0, pred, scale)
        else: self.advance(pred, (1 << scale) - pred, scale)
        #print('get', 0 if bit else pred, pred if bit else (1<<scale)-pred, scale, ';', self.i, hex(self.st), pred)
        return bit

if not True: # usage
    e = rans_encoder_v1()
    a = 30; b = 100; c = 128
    for i in range(10):
        e.put(0, a - 0, 7) # A
        e.put(a, b - a, 7) # B
        e.put(b, c - b, 7) # C
        e.put(0, a - 0, 7) # A
    st, buf = e.done()
    print(st, buf)

    d = rans_decoder_v1(st, buf)
    def tok(v):
        if v < a: return 'A'
        if v < b: return 'B'
        return 'C'
    q = []
    for i in range(10):
        q.append(tok(d.peek(7))) # A
        d.advance(0, a - 0, 7)
        q.append(tok(d.peek(7))) # B
        d.advance(a, b - a, 7)
        q.append(tok(d.peek(7))) # C
        d.advance(b, c - b, 7)
        q.append(tok(d.peek(7))) # A
        d.advance(0, a - 0, 7)
    print(''.join(q))
    assert q == ['A', 'B', 'C', 'A'] * 10

################################################################################
# context models & mixing

MODELPREC = 16
MODELMAXCOUNT = 63

DIVCOUNT = [(2 << MODELPREC) // (2 * count + 1) for count in range(MODELMAXCOUNT + 1)]

class bitwise_model_v1:
    def __init__(self):
        self.pred = 1 << (MODELPREC - 1)
        self.count = 0
    reset = __init__
    def update(self, bit):
        if self.count < MODELMAXCOUNT: self.count += 1
        delta = ((bit << MODELPREC) - self.pred) * DIVCOUNT[self.count]
        assert -0x80000000 <= delta <= 0x7fffffff, hex(delta) # required for JS
        self.pred += delta >> MODELPREC
    def __repr__(self):
        return '<bitwise pred=%#04x count=%d>' % (self.pred, self.count)

# does not use DIVCOUNT, it turned out that division is not too expensive in JS
class bitwise_model_v2:
    def __init__(self):
        self.pred = 1 << (MODELPREC - 1)
        self.count = 0
    reset = __init__
    def update(self, bit):
        if self.count < MODELMAXCOUNT: self.count += 1
        delta = ((bit << MODELPREC) - self.pred) << (30-MODELPREC)
        assert -0x80000000 <= delta <= 0x7fffffff, hex(delta) # required for JS
        self.pred += (delta // (2 * self.count + 1)) >> (29-MODELPREC)
    def __repr__(self):
        return '<bitwise pred=%#04x count=%d>' % (self.pred, self.count)

class charwise_model_v1:
    def __init__(self, charbits):
        # model 0 is unused
        # model 1 is used for the most-significant bit
        # model 2..3 are used for the second-significant bit, using the MSB as a context
        # model 4..7 are used for the third-significant bit, using first 2 bits as a context
        # ...
        self.models = [bitwise_model_v1() for i in range(1 << charbits)]
        self.bit_context = 1
    def reset(self):
        for model in self.models: model.reset()
        self.bit_context = 1
    pred = property(lambda self: self.models[self.bit_context].pred)
    def update(self, bit): # should be called from the MSB to the LSB in the order
        self.models[self.bit_context].update(bit)
        self.bit_context = (self.bit_context << 1) | bit
        if self.bit_context >= len(self.models):
            self.bit_context = 1
    def __repr__(self):
        return '<charwise models=%r bit_context=%#x>' % (self.models, self.bit_context)

class charwise_model_v2(charwise_model_v1):
    def __init__(self, charbits):
        self.models = [bitwise_model_v2() for i in range(1 << charbits)]
        self.bit_context = 1

class context_model_v1:
    def __init__(self, model_class, charbits, order):
        # TODO not practical for orders >= 3, should switch to hashtables
        self.models = [model_class() for i in range(1 << (charbits * order))]
        self.context = 0 # can change from the outside
    def reset(self):
        for model in self.models: model.reset()
        self.context = 0
    pred = property(lambda self: self.models[self.context].pred)
    def update(self, bit):
        assert 0 <= self.context < len(self.models), self.context
        self.models[self.context].update(bit)
    def __repr__(self):
        return '<context models=%r context=%#x>' % (self.models, self.context)

# combines bitwise_model_v2, charwise_model_v2 and context_model_v1
class context_model_v2:
    def __init__(self, charbits, order):
        self.charbits = charbits
        self.order = order
        # TODO not practical for orders >= 3, should switch to hashtables
        self.preds = array('I', [1 << (MODELPREC - 1)]) * (1 << (charbits * (order + 1)))
        self.counts = array('B', [0]) * (1 << (charbits * (order + 1)))
        self.bit_context = 1
        self.context = 0 # can change from the outside
    def reset(self):
        self.__init__(self.charbits, self.order)
    pred = property(lambda self: self.preds[(self.context << self.charbits) | self.bit_context])
    def update(self, bit):
        assert (self.context >> (self.charbits * self.order)) == 0, self.context
        context = (self.context << self.charbits) | self.bit_context
        if self.counts[context] < MODELMAXCOUNT: self.counts[context] += 1
        delta = ((bit << MODELPREC) - self.preds[context]) << (30-MODELPREC)
        assert -0x80000000 <= delta <= 0x7fffffff, hex(delta) # required for JS
        self.preds[context] += (delta // (2 * self.counts[context] + 1)) >> (29-MODELPREC)
        self.bit_context = (self.bit_context << 1) | bit
        if self.bit_context >> self.charbits:
            self.bit_context = 1
    def __repr__(self):
        return '<context charbits=%d order=%d bit_context=%#x context=%#x>' % (self.charbits, self.order, self.bit_context, self.context)

class fixed_mixing_v1:
    def __init__(self, *models_and_weights):
        self.models = models_and_weights
        self.total_weight = sum(w for m, w in models_and_weights)
    def reset(self):
        for model, _ in self.models: model.reset()
    pred = property(lambda self: sum(m.pred * w for m, w in self.models) // self.total_weight)
    def update(self, bit):
        for m, w in self.models: m.update(bit)
    def __repr__(self):
        return '<fixed models=[%s]>' % ', '.join('%r*%d/%d' % (m, w, self.total_weight) for m, w in self.models)

class logistic_mixing_v1:
    def __init__(self, *models, learning_rate=0.01):
        self.models = models
        self.learning_rate = learning_rate
        self.weights = [0.0] * len(self.models)
        self.mixed_pred = self.stretched_preds = None
    def reset(self):
        for model in self.models: model.reset()
        self.weights = [0.0] * len(self.models)
        self.mixed_pred = self.stretched_preds = None
    @property
    def pred(self):
        if self.mixed_pred is None:
            self.stretched_preds = []
            total = 0
            for model, weight in zip(self.models, self.weights):
                pred = model.pred * 2 + 1
                stretched_pred = log(pred / ((2 << MODELPREC) - pred))
                self.stretched_preds.append(stretched_pred)
                total += weight * stretched_pred
            # while we internally store predictions as
            # [0, 1, ..., (1<<MODELPREC)-1] >> MODELPREC,
            # the external (coded) probability should be neither 0 nor 1
            # so we offset it as [1, 3, ..., (2<<MODELPREC)-1] >> (MODELPREC+1).
            # since CM is the last model and predictions are not stored,
            # we can just compute the external probability directly.
            try: pred = (2 << MODELPREC) / (1 + exp(-total))
            except OverflowError: pred = 0 # 1 / (1 + inf) ~> 0
            assert pred < (2 << MODELPREC) # should never overflow
            self.mixed_pred = int(pred) | 1 # in JS bitwise OR automatically does int()!
        return self.mixed_pred // 2 # in reality we even don't need this adjustment
    def update(self, bit):
        self.pred # ensure self.mixed_pred etc. are computed
        mixed_pred = self.mixed_pred / (2 << MODELPREC)
        for i, (model, stretched_pred) in enumerate(zip(self.models, self.stretched_preds)):
            model.update(bit)
            self.weights[i] += (self.learning_rate * stretched_pred) * (bit - mixed_pred)
        self.mixed_pred = self.stretched_preds = None
    def __repr__(self):
        return '<logistic models=[%s] learning_rate=%f>' % (', '.join('%r*%f' % (m, w) for m, w in zip(self.models, self.weights)), self.learning_rate)

