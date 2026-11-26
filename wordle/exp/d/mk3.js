// node mk3.js state.json out.tmpl.js : folded-digit template. state feats are "c q k pppp" digit strings in mapping B (0 ex,1 cls,2 ign)
// or old "cm/fl/pppp" specs (converted). env BASE (default 122), LR (700)
const fs = require('fs');
const st = JSON.parse(fs.readFileSync(process.argv[2]));
const BASE = +(process.env.BASE || 122), LR = process.env.LR || 650;
const toB = sp => { if (!sp.includes('/')) return sp; const [cm, fl, ps] = sp.split('/'); return (cm == 1 ? '0' : '2') + (fl == 'q' ? '0' : '2') + (fl == 'k' ? '0' : '2') + [...ps].map(x => 2 - x).join(''); };
const codes = st.feats.map(toB).map(d => parseInt(d, 3) - BASE);
if (codes.some(c => c < 0 || [34, 92, 10, 13].includes(c))) throw 'bad code ' + codes;
const T = String.fromCharCode(...codes), P = String.fromCharCode(...st.Z);
const t = `g=_=>/*DATA*/0;C="charCodeAt";R=1;i=5;Y="${st.Y}";T=[..."${T}"];P="${P}";F=(s,k=0,q)=>[...Y].map(c=>(w=g[e=!k+[s.length]]=g[e]||T.map(_=>.04),t=1,x=T.map((e,j)=>(d=(e[C]()+${2187 + BASE}).toString(3),e+=[,c,q,k,...s].map((x,i)=>[x,Y.search(x)<6][d[i]]),R<9e6&&(R*=144,h=h||((y=(g+0)[C](i++))>>11?y%57344+297361:y+17),X=X*144+--h%144,h=h/144|0),z=P[C](j),t*=(g[j]=(~~g[e+0]*2**(2-z%11)+.2)/(~~g[e+1]+3**(5-z/11)))**w[j],e)),p=1/++t,R=(b=X<(y=R*p|0))?y:(X-=y,R-y),x.map((e,j)=>g[w[j]-=(b-p)*Math.log(g[j])/${LR},e+=+b]=-~g[e]),b)&&((s[3]?console.log:F)(s+c),k++,q=c));F(X=h='')`;
fs.writeFileSync(process.argv[3], t);
