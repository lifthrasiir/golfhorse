// node mkt.js feats.json Z.json out.tmpl.js [formula] : template with per-feature count parameters (string P)
// feats are "cm/flag/pppp" specs of the old family (cm 0/1, flag ''/q/k, p in 0..2)
const fs = require('fs');
const F = process.argv[2] == '-' ? require('./m2.js').T0 : JSON.parse(fs.readFileSync(process.argv[2]));
const Z = JSON.parse(fs.readFileSync(process.argv[3]));
const form = process.argv[5] || '(~~g[e+0]*2**(2-z%11)+.2)/(~~g[e+1]+3**(5-z/11))';
const code = sp => { const [cm, fl, ps] = sp.split('/'); return parseInt((cm == 1 ? '1' : '2') + ['', 'q', 'k'].indexOf(fl) + ps, 3) - 243; };
const T = F.map(sp => String.fromCharCode(code(sp))).join(''), P = Z.map(z => String.fromCharCode(z)).join('');
if (/["\\\n\r]/.test(T + P)) throw 'bad char';
const Y = process.env.Y || 'uoaieysbdrnltcfmphxwgkzjvq';
const t = `g=_=>/*DATA*/0;C="charCodeAt";R=i=5;Y="${Y}";T=[..."${T}"];P="${P}";F=(s,k=0,q)=>[...Y].map(c=>(w=g[e=!k+[s.length]]=g[e]||T.map(_=>.04),t=1,x=T.map((e,j)=>(d=(e[C]()+243).toString(3),e+=[...s].map((x,i)=>[,Y.search(x)<6,x][d[i+2]])+[,c][d[0]]+[,q,k][d[1]],R<9e6&&(R*=144,h=h||((y=(g+0)[C](i++))>>11?y%57344+297361:y+17),X=X*144+--h%144,h=h/144|0),z=P[C](j),g[j]=Math.log(y=${form}),t*=y**w[j],e)),p=1/++t,R=(b=X<(y=R*p|0))?y:(X-=y,R-y),x.map((e,j)=>g[w[j]-=(b-p)*g[j]/800,e+=+b]=-~g[e]),b)&&((s[3]?console.log:F)(s+c),k++,q=c));F(X=h='')`;
fs.writeFileSync(process.argv[4], t);
const { trace } = require('../../build/lib.js'); const r = trace(t);
console.log('data', (r.ideal / Math.log2(144)).toFixed(1), 'code', r.code, 'total', (r.ideal / Math.log2(144) + r.code).toFixed(1));
