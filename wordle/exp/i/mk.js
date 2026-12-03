// node wordle/exp/i/mk.js state.json out.tmpl.js
const fs = require('fs');

function mk(st) {
  const bad = [10, 13, 34, 92];
  if (st.codes.some(c => bad.includes(c)) || st.Z.some(c => c < 0 || c > 127 || bad.includes(c)))
    throw new Error('bad char in T or P');
  const T = String.fromCharCode(...st.codes);
  const P = String.fromCharCode(...st.Z);
  const LR = st.lr, W0D = st.w0d;
  const a1c = st.a1c || 227;
  const ibase = st.ibase != null ? st.ibase : 1;
  const O = st.O || '296e3';
  const hdr = st.ri1 ? 'R=i=1;' : 'R=1;i=3;';
  const flrDiv = st.flr_mul === 1 ? '' : ('/' + st.flr_mul);

  if (st.mode === 0) {
    return `${hdr}F=(/*DATA*/s,k=0,q)=>{for(c of Y="${st.Y}")E=!k+[d=s.length,t=1],x=[..."${T}"].map((e,j)=>(e+=[q,k,d-4?d:'q',...s.padStart(4),c].map((x,i)=>[x,Y.search(x)<6][e[C="charCodeAt"]()/3**i%3|0]),R<5e6&&(R*=B=144,h=h||(y=(F+0)[C](i++))+(y>>11?${O}:17),X=X*B+--h%B,h=h/B|0),z="${P}"[C](j),t*=(F[j]=(~~F[e+0]*2**(${ibase}-z%11)+.2)/(~~F[e+1]+.9**z*${a1c}))**(F[E+j]=F[E+j]||j/${W0D}),e)),R=(b=X<(y=R/++t|0))?y:(X-=y,R-y),x.map((e,j)=>F[F[E+j]-=(b-1/t)*(1-F[j]**-.1)/${LR},e+=+b]=-~F[e]),b&&k++|(d-4?F:console.log)(s+(q=c))};F(X=h='')`;
  } else if (st.mode === 1) {
    return `${hdr}F=(/*DATA*/s,k=0,q)=>{for(c of Y="${st.Y}")E=!k+[d=s.length,t=1],x=[..."${T}"].map((e,j)=>(e+=[q,k,d-4?d:'q',...s.padStart(4),c].map((x,i)=>[x,Y.search(x)<6][e[C="charCodeAt"]()/3**i%3|0]),R<5e6&&(R*=B=144,h=h||(y=(F+0)[C](i++))+(y>>11?${O}:17),X=X*B+--h%B,h=h/B|0),z="${P}"[C](j),t*=(F[j]=(~~F[e+0]*2**(${ibase}-z%11)+.2)/(~~F[e+1]+.9**z*${a1c}))**((F[E+j]=F[E+j]||j/${W0D})+(F[c+j]=F[c+j]||0)),e)),R=(b=X<(y=R/++t|0))?y:(X-=y,R-y),x.map((e,j)=>F[F[E+j]-=u=(b-1/t)*(1-F[j]**-.1)/${LR},F[c+j]-=u${flrDiv},e+=+b]=-~F[e]),b&&k++|(d-4?F:console.log)(s+(q=c))};F(X=h='')`;
  } else if (st.mode === 2) {
    return `${hdr}F=(/*DATA*/s,k=0,q)=>{for(c of Y="${st.Y}")E=!k+[d=s.length,t=1],G=!k+c,x=[..."${T}"].map((e,j)=>(e+=[q,k,d-4?d:'q',...s.padStart(4),c].map((x,i)=>[x,Y.search(x)<6][e[C="charCodeAt"]()/3**i%3|0]),R<5e6&&(R*=B=144,h=h||(y=(F+0)[C](i++))+(y>>11?${O}:17),X=X*B+--h%B,h=h/B|0),z="${P}"[C](j),t*=(F[j]=(~~F[e+0]*2**(${ibase}-z%11)+.2)/(~~F[e+1]+.9**z*${a1c}))**((F[E+j]=F[E+j]||j/${W0D})+(F[G+j]=F[G+j]||0)),e)),R=(b=X<(y=R/++t|0))?y:(X-=y,R-y),x.map((e,j)=>F[F[E+j]-=u=(b-1/t)*(1-F[j]**-.1)/${LR},F[G+j]-=u${flrDiv},e+=+b]=-~F[e]),b&&k++|(d-4?F:console.log)(s+(q=c))};F(X=h='')`;
  }
  throw new Error('unknown mode ' + st.mode);
}

module.exports = { mk };
if (require.main === module) {
  const st = JSON.parse(fs.readFileSync(process.argv[2], 'utf8'));
  const tmpl = mk(st);
  fs.writeFileSync(process.argv[3], tmpl);
  console.error('Wrote', process.argv[3], 'code bytes:', Buffer.byteLength(tmpl) - 4);
}
