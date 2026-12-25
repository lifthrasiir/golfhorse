# TEMPLATE (enum lane) - best first; code counted with forced head F(X=i=h=""); ideal confirmed on V8 7.0 by gs/trace.js; not built as a file unless stated

## 339 code + 2266.23 = 2605.23: best annealed 6-context model (forced head form, no file yet)
```
F=(H/*DATA*/,y,A,l,D=s=>[3,-y,~l/8-A,~y,t=1,2].map(j=>j>y||(X>3e3?0:X=X*142+(h=-h/142|0||(F+0).charCodeAt(i++)),c=F[c=H.slice(y-j)+s+j]=F[c]||[2.7-!y,2],t*=c[0]/c[1],c)).map(c=>c[+b]+=b||2/t,b=X%++t<1,X=X*!b-X/t^-b)|b)=>D(l)&&!D(~l|15,l?F(H+"_eayiuovnlksbcgdrwhtjfxpéqz' .2-m♂♀"[l],-~y,3*A%9^l<7):console.log(H))||F(H,y,A,-~l);F(X=i=h='')
```

REAL verified file: /home/user/w/enum/best.js = **2606 B** (341 code: X=i=3;F=(/*DATA*/H,... F(h=''), unforced head, T=3e3; payload 2265; both engines). Template t/g5s.js. A forced head F(X=i=h='') would save up to 2 more.

## 339 code + 2266.28 = 2605.28: same, annealed (locally optimal under exhaustive single changes of list, init, update)
```
F=(H/*DATA*/,y,A,l,D=s=>[-y,3,~l/8-A,~y,2,t=1].map(j=>j>y||(X>3e3?0:X=X*142+(h=-h/142|0||(F+0).charCodeAt(i++)),c=F[c=H.slice(y-j)+s+j]=F[c]||[2.7-!y,2],t*=c[0]/c[1],c)).map(c=>c[+b]+=b||2/t,b=X%++t<1,X=X*!b-X/t^-b)|b)=>D(l)&&!D(~l|15,l?F(H+"_eayiuovnlksbcgwdrhtfjxpzq'é .2-m♂♀"[l],-~y,3*A%9^l<7):console.log(H))||F(H,y,A,-~l);F(X=i=h='')
```

## 339 code + 2266.49 = 2605.49: guard + lr's root prior [2.6-!y,2], t=1, b||2/t (not re-annealed yet; adding ,4 to the list ties at 341 + 2264.54)
```
F=(H/*DATA*/,y,A,l,D=s=>[3,-y,~l/8-A,~y,t=1,2].map(j=>j>y||(X>3e3?0:X=X*142+(h=-h/142|0||(F+0).charCodeAt(i++)),c=F[c=H.slice(y-j)+s+j]=F[c]||[2.6-!y,2],t*=c[0]/c[1],c)).map(c=>c[+b]+=b||2/t,b=X%++t<1,X=X*!b-X/t^-b)|b)=>D(l)&&!D(~l|15,l?F(H+"_eayiuovnlksbcgdrhwtfqxpjzé'. -2m♀♂"[l],-~y,3*A%9^l<7):console.log(H))||F(H,y,A,-~l);F(X=i=h='')
```

## 343 code + 2264.45 = 2607.45: adds order-4 context, [2.4,2+!y], 1.6 (V8 7.0 ideal)
```
F=(H/*DATA*/,y,A,l,D=s=>[-y,4,t=2,~l/8-A,~y,1,3].map(j=>j>y||(X>3e3?0:X=X*142+(h=-h/142|0||(F+0).charCodeAt(i++)),c=F[c=H.slice(y-j)+s+j]=F[c]||[2.4,2+!y],t*=c[0]/c[1],c)).map(c=>c[+b]+=b||1.6/t,b=X%++t<1,X=X*!b-X/t^-b)|b)=>D(l)&&!D(~l|15,l?F(H+"_eayiuovnlksbcgdrhwtfqxpjzé'. -2m♀♂"[l],-~y,3*A%9^l<7):console.log(H))||F(H,y,A,-~l);F(X=i=h='')
```

## 341 code + 2269.41 = 2610.41 (baseline 331 + 2281.84 = 2612.84): guard j>y||, init [9/4,2+!y], 1.7
```
F=(H/*DATA*/,y,A,l,D=s=>[3,~y,1,~l/8-A,t=2,-y].map(j=>j>y||(X>3e3?0:X=X*142+(h=-h/142|0||(F+0).charCodeAt(i++)),c=F[c=H.slice(y-j)+s+j]=F[c]||[9/4,2+!y],t*=c[0]/c[1],c)).map(c=>c[+b]+=b||1.7/t,b=X%++t<1,X=X*!b-X/t^-b)|b)=>D(l)&&!D(~l|15,l?F(H+"_eayiuoknlsbcdgvrwhtfzxm.q ép'♂♀j-2"[l],-~y,3*A%9^l<7):console.log(H))||F(H,y,A,-~l);F(X=i=h='')
```
