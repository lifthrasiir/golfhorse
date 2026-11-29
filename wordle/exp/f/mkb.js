// node mkb.js state.json out.tmpl.js : binary-family template (feats "cqkpppp" digits 0 exact / 2 ignored), F-hosted payload
const fs = require('fs');
const code = f => [f[1], f[2], f[0], ...f.slice(3)].reduce((a, x, i) => a + (x == '2' ? 1 << i : 0), 0);
module.exports = { code };
if (require.main === module) {
  const st = JSON.parse(fs.readFileSync(process.argv[2])); const LR = st.lr || 578;
  const codes = st.feats.map(code); const bad = [34, 92, 10, 13];
  if (codes.some(c => bad.includes(c)) || st.Z.some(c => bad.includes(c))) throw 'bad code ' + codes;
  const T = String.fromCharCode(...codes), P = String.fromCharCode(...st.Z);
  const t = `R=1;i=3;T=[..."${T}"];F=(/*DATA*/s,k=0,q)=>{for(c of Y="${st.Y}")w=F[e=!k+[s.length]]=F[e]||T.map(_=>.04),t=1,x=T.map((e,j)=>(e+=[q,k,c,...s].map((x,i)=>e[C="charCodeAt"]()>>i&1?'':x),R<9e6&&(R*=144,h=h||((y=(F+0)[C](i++))>>11?y%57344+297361:y+17),X=X*144+--h%144,h=h/144|0),z="${P}"[C](j),t*=(F[j]=(~~F[e+0]*2**(2-z%11)+.2)/(~~F[e+1]+3**(5-z/11)))**w[j],e)),R=(b=X<(y=R/++t|0))?y:(X-=y,R-y),x.map((e,j)=>F[w[j]-=(b-1/t)*Math.log(F[j])/${LR},e+=+b]=-~F[e]),b&&k++|(s[3]?console.log:F)(s+(q=c))};F(X=h='')`;
  fs.writeFileSync(process.argv[3], t);
}
