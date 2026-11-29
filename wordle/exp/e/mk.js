// node mk.js state.json out.tmpl.js : template for a state {feats (7-digit "cqkpppp", 0 ex,1 cls,2 ign), Z, Y, lr?}.
// T chars hold the digits least significant first in the element order q,k,c,p0..p3 (no offset).
const fs = require('fs');
const code = f => [f[1], f[2], f[0], ...f.slice(3)].reduce((a, x, i) => a + x * 3 ** i, 0);
module.exports = { code };
if (require.main === module) {
const st = JSON.parse(fs.readFileSync(process.argv[2]));
const LR = st.lr || 650;
const codes = st.feats.map(code);
if (codes.some(c => c < 0 || [34, 92, 10, 13].includes(c))) throw 'bad code ' + codes;
const T = String.fromCharCode(...codes), P = String.fromCharCode(...st.Z);
const t = `g=_=>/*DATA*/0;C="charCodeAt";R=1;i=5;Y="${st.Y}";T=[..."${T}"];P="${P}";F=(s,k=0,q)=>{for(c of Y)w=g[e=!k+[s.length]]=g[e]||T.map(_=>.04),t=1,x=T.map((e,j)=>(e+=[q,k,c,...s].map((x,i)=>[x,Y.search(x)<6][e[C]()/3**i%3|0]),R<9e6&&(R*=144,h=h||((y=(g+0)[C](i++))>>11?y%57344+297361:y+17),X=X*144+--h%144,h=h/144|0),z=P[C](j),t*=(g[j]=(~~g[e+0]*2**(2-z%11)+.2)/(~~g[e+1]+3**(5-z/11)))**w[j],e)),R=(b=X<(y=R/++t|0))?y:(X-=y,R-y),x.map((e,j)=>g[w[j]-=(b-1/t)*Math.log(g[j])/${LR},e+=+b]=-~g[e]),b&&k++|(s[3]?console.log:F)(s+(q=c))};F(X=h='')`;
fs.writeFileSync(process.argv[3], t);
}
