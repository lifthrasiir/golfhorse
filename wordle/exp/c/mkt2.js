// node mkt2.js state.json out.tmpl.js : extended-family template (bit-field specs, class of c, pq flag, "equals c" positions)
const fs = require('fs'); const { code, bad } = require('./spec.js');
const st = JSON.parse(fs.readFileSync(process.argv[2]));
const cs = st.feats.map(code); if (cs.some(bad) || st.Z.some(bad)) throw 'bad char';
const T = String.fromCharCode(...cs), P = String.fromCharCode(...st.Z);
const Y = st.Y || 'uoaieysbdrnltcfmphxwgkzjvq', A = st.A || '1/6', lr = st.lr || 900;
const t = `g=_=>/*DATA*/0;C="charCodeAt";R=i=5;Y="${Y}";T=[..."${T}"];P="${P}";F=(s,r,k=0,q)=>[...Y].map((c,n)=>(w=g[e=!k+[s.length]]=g[e]||T.map(_=>.04),t=1,x=T.map((e,j)=>(d=e[C](),e+=[...s].map((x,i)=>[,Y.search(x)<6,x,x==c][d>>2*i&3])+[c,,n<6][d>>10]+[,q,k,r][d>>8&3],R<9e6&&(R*=144,h=h||((y=(g+0)[C](i++))>>11?y%57344+297361:y+17),X=X*144+--h%144,h=h/144|0),z=P[C](j),g[j]=Math.log(y=(~~g[e+0]*2**(2-z%11)+${A})/(~~g[e+1]+3**(5-z/11))),t*=y**w[j],e)),p=1/++t,R=(b=X<(y=R*p|0))?y:(X-=y,R-y),x.map((e,j)=>g[w[j]-=(b-p)*g[j]/${lr},e+=+b]=-~g[e]),b)&&(s[3]?console.log(s+c):F(s+c,q),k++,q=c));F(X=h='')`;
fs.writeFileSync(process.argv[3], t);
const { trace } = require('../../build/lib.js'); const r = trace(t);
console.log('data', (r.ideal / Math.log2(144)).toFixed(1), 'code', r.code, 'total', (r.ideal / Math.log2(144) + r.code).toFixed(1));
