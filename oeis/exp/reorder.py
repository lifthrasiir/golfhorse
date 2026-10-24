# usage: python3 exp/reorder.py in.js out.js mode
# Moves "independent" sequence lines (S/F/T calls using only top-level helpers) into one block sorted by a key.
import re,sys
src=open(sys.argv[1]).read()
code,data=src[:src.index('console.log(`')],src[src.index('console.log(`'):]
lines=code.rstrip('\n').split('\n')
top=lines.index('I=R(300).filter(P)')
helpers=set()
for l in lines[:top+1]:
    m=re.match(r'^([A-Za-z$_]\w*)=',l)
    if m: helpers.add(m.group(1))
helpers|={'console','Math','BigInt','Array'}
def free(l):
    # identifiers referenced, minus lambda params (rough): drop names followed by => or in (a,b)=>
    params=set(re.findall(r'([A-Za-z_$]\w*)\s*=>',l))|set(x for g in re.findall(r'\(([\w,\s=\[\]]*)\)\s*=>',l) for x in re.findall(r'[A-Za-z_$]\w*',g))
    ids=set(re.findall(r'(?<![\w.$])([A-Za-z_$]\w*)',l))
    return ids-params-{'n'}
mov=[];rest=[]
for i,l in enumerate(lines):
    if i>top and re.match(r'^[SFT$]\(\d+,',l) and free(l)<=helpers|{'o'} and not re.search(r'(?<![\w.])(x|v|e|l|t|k|m|q|s|u|j|r|i)=',l):
        mov.append(l)
    else: rest.append(l)
mode=sys.argv[3]
body=lambda l:l[l.index(',')+1:]
import re as _r
key={'nodig':lambda l:(_r.sub(r'\d+','#',body(l)),body(l)),'tail':lambda l:(body(l)[4:],body(l)),'fn':lambda l:(sorted(set(_r.findall(r'([A-Za-z]\w*)\(',body(l)))),body(l)),'body':body,'rbody':lambda l:body(l)[::-1],'len':lambda l:(len(body(l)),body(l))}[mode]
mov.sort(key=key)
out=rest[:top+1]+mov+rest[top+1:]
open(sys.argv[2],'w').write('\n'.join(out)+'\n'+data)
print(len(mov),'moved')
