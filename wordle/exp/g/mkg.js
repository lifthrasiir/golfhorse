// node mkg.js state.json out.tmpl.js : current template form (holed 3-byte map, 1-r**-EPS update, radix in B). st.opt.ri1 `R=i=1` (needs the code value steered, see README), st.opt.O the 3-byte offset. st.opt.w0e init weight, st.opt.lge 1-r**-EPS
const fs = require('fs'); const { code } = require('../e/mk.js');
const mk = st => { const LR = st.lr, W0 = (st.opt && st.opt.w0e) || '.04', LG = st.opt.lge.match(/^1-r\*\*-(.+)$/)[1].replace(/^0\./, '.');
  const A1 = (st.opt.a1e || "3**(5-z/11)").replace(/^0\./, "."), codes = st.feats.map(code), bad = [34, 92, 10, 13];
  if (codes.some(c => bad.includes(c)) || st.Z.some(c => c < 0 || c > 127 || bad.includes(c))) throw 'bad code';
  const T = String.fromCharCode(...codes), P = String.fromCharCode(...st.Z);
  return `${st.opt.ri1 ? "R=i=1;" : st.opt.r3 ? "R=i=3;" : "R=1;i=3;"}F=(/*DATA*/s,k=0,q)=>{for(c of Y="${st.Y}")E=!k+[s.length,t=1],x=[..."${T}"].map((e,j)=>(e+=[q,k,c,...s].map((x,i)=>[x,Y.search(x)<6][e[C="charCodeAt"]()/3**i%3|0]),R<9e6&&(R*=B=144,h=h||(y=(F+0)[C](i++))+(y>>11?${st.opt.O || "296e3"}:17),X=X*B+--h%B,h=h/B|0),z="${P}"[C](j),t*=(F[j]=(~~F[e+0]*${st.opt.ie || "2**(2-z%11)"}+.2)/(~~F[e+1]+${A1}))**(F[E+j]=F[E+j]||${W0}),e)),R=(b=X<(y=R/++t|0))?y:(X-=y,R-y),x.map((e,j)=>F[F[E+j]-=(b-1/t)*(1-F[j]**-${LG})/${LR},e+=+b]=-~F[e]),b&&k++|(s[3]?console.log:F)(s+(q=c))};F(X=h='')`; };
module.exports = { mk };
if (require.main === module) fs.writeFileSync(process.argv[3], mk(JSON.parse(fs.readFileSync(process.argv[2]))));
