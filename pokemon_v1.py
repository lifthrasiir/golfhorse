# 20190421 "bulbasaur" 3420B
# http://golf.horse/pokemon/bulbasaur-qh-0ygBZc8T014-TImbpxAY_7PSBHKD2Jg6a2Itcjyg

import re
from lib_v1 import *

with open('pokemon.txt', encoding='utf-8') as f:
    wordlist = list(f.read().rstrip('\r\n').splitlines())

#print(wordlist)
#wordlist = wordlist[80:81]

def print_shared_prefix():
    prev = ''
    for w in wordlist:
        print(prefix_len(prev, w), end=',')
        #print(len(prev) - prefix_len(prev, w), end=',')
        prev = w
#print_shared_prefix()

# 0 (specials, following 3 more bits)
#   sp  '  -  .  2  'e   ♀  ♂  
#   32 39 45 46 50 233 9792 9794
# 1..26 (alphabet)
# 27..31 (newline, will preserve 0..4 first characters)
def build_bits():
    chunks = []
    prev = ''
    for w in wordlist:
        prefixlen = min(prefix_len(prev, w), 4)
        if prev: chunks.append(encode_bits(27 + prefixlen, 5))
        for c in w[prefixlen:]:
            if 'a' <= c <= 'z':
                chunks.append(encode_bits(ord(c) - ord('a') + 1, 5))
            else:
                chunks.append([0] * 5)
                chunks.append(encode_bits(" '-.2\xe9♀♂".index(c), 3))
        prev = w
    chunks.append(encode_bits(27, 5))
    return encode_bq_v1(chunks, lambda nbits: [0]*5 if nbits >= 5 else None)
encoded = build_bits()

js = '''
s = <ENCODED>;
w = ""; // current word
b = 1; // bits
v = 5; // bit shift count, 5=normal, 3=specials
for (i = 0; s[i]; ++i)
    for (
        c = s.charCodeAt(i),
        b = b << (c>>7 ? 10 : 7) | c & 1023
            //,console.log(`|<SPACE>c=${c.toString(2)}<SPACE>b=${b.toString(2).substring(1)}`)
    ;
        b>>v // can we shift at least v bits?
    ;
        // d is the current unit (and some more)
        v - 5 ?
            // specials
            w += "<SPACE>'-.2\xe9♀♂"[v = 5, d & 7]
        :
            d ?
                d < 27 ?
                    // alphabets
                    w += String.fromCharCode(96 + d)
                :
                    // newlines and delta encoding
                    w = w.substr(console.log(w), d - 27)
            :
                // switch to specials (for once)
                v = 3
    )
        d = b & 31, // will have some garbages when v < 5
            //console.log(`|<SPACE>read=${(d|32).toString(2).substring(1)}=${String.fromCharCode(96+d)}`),
        b >>= v // really shift them out
'''

js = re.sub(r'\s|//[^\n]*(?:\n|$)', '', js)
js = js.replace('<SPACE>', ' ')
js = js.replace('<ENCODED>', encoded)
with open('pokemon.js', 'wb') as f:
    f.write(js.encode('utf-8'))

