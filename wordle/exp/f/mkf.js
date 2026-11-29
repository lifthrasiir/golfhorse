// node mkf.js state.json out.tmpl.js : current template form (F-hosted payload, inlined tables, lazy weights). st.opt.w0e = init weight expr (default .04)
const fs = require('fs'); const { code } = require('../e/mk.js');
const st = JSON.parse(fs.readFileSync(process.argv[2])); const LR = st.lr || 578, W0 = (st.opt && st.opt.w0e) || '.04';
const codes = st.feats.map(code), bad = [34, 92, 10, 13];
if (codes.some(c => bad.includes(c)) || st.Z.some(c => c < 0 || c > 127 || bad.includes(c))) throw 'bad code';
const T = String.fromCharCode(...codes), P = String.fromCharCode(...st.Z);
fs.writeFileSync(process.argv[3], `R=1;i=3;F=(/*DATA*/s,k=0,q)=>{for(c of Y="${st.Y}")E=!k+[s.length,t=1],x=[..."${T}"].map((e,j)=>(e+=[q,k,c,...s].map((x,i)=>[x,Y.search(x)<6][e[C="charCodeAt"]()/3**i%3|0]),R<9e6&&(R*=144,h=h||((y=(F+0)[C](i++))>>11?y%57344+297361:y+17),X=X*144+--h%144,h=h/144|0),z="${P}"[C](j),t*=(F[j]=(~~F[e+0]*2**(2-z%11)+.2)/(~~F[e+1]+3**(5-z/11)))**(F[E+j]=F[E+j]||${W0}),e)),R=(b=X<(y=R/++t|0))?y:(X-=y,R-y),x.map((e,j)=>F[F[E+j]-=(b-1/t)*Math.log(F[j])/${LR},e+=+b]=-~F[e]),b&&k++|(s[3]?console.log:F)(s+(q=c))};F(X=h='')`);
