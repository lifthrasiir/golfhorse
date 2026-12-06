const b6=require('../../build/build6.js'),fs=require('fs');
const t=fs.readFileSync(process.argv[2]||'../../entry.tmpl.js','utf8');
const P=b6.parse(t),D=b6.dump(P),o=b6.optimizeLevels(P,D);
const W=o.q.map(k=>P.levels[k]);
const PRE=new Set();for(const w of b6.WORDS)for(let i=0;i<=w.length;i++)PRE.add(w.slice(0,i));
const meta=[];(function dfs(s){for(let l=0;l<=26;l++){const b=l?PRE.has(s+P.ORD[l-1]):b6.SET.has(s);meta.push({ty:l?'L':'E',s,l,b:+b});if(!b)continue;if(l)dfs(s+P.ORD[l-1]);let hm=0;for(let k=l;k<26;k++)if(PRE.has(s+P.ORD[k])){hm=1;break}meta.push({ty:'M',s,l,b:hm});if(!hm)break}})('');
console.log(meta.length,D.rows.length);
const c=D.rows.map((r,n)=>{let z=0;for(let i=0;i<r.length;i+=2)z+=W[r[i]]*r[i+1];return (P.bits[n]?Math.log1p(Math.exp(-z)):Math.log1p(Math.exp(z)))/Math.log(2)/8});
const grp=(f)=>{const g={};c.forEach((x,n)=>{const k=f(meta[n],n);g[k]=g[k]||[0,0];g[k][0]+=x;g[k][1]++});for(const k of Object.keys(g).sort())console.log(k.padEnd(12),g[k][0].toFixed(1).padStart(8),String(g[k][1]).padStart(6))};
console.log('total B',c.reduce((a,b)=>a+b).toFixed(1));
grp(m=>m.ty+m.b);
grp(m=>'d'+Math.min(m.s.length,9));
grp((m,n)=>'q'+Math.floor(n*5/c.length));
grp(m=>m.ty=='L'?'L'+(m.l<7?'v':'c')+m.b:'x');
grp(m=>m.ty+'d'+Math.min(m.s.length,6));
grp(m=>m.ty=='M'?'M'+(m.l>>3)+m.b:'x');
// top costly words: attribute decision costs to the word being "built": sum costs inside each node to the word path
const byw={};c.forEach((x,n)=>{const s=meta[n].s.slice(0,3);byw[s]=(byw[s]||0)+x});
console.log(Object.entries(byw).sort((a,b)=>b[1]-a[1]).slice(0,30).map(([k,v])=>k+':'+v.toFixed(1)).join(' '));
