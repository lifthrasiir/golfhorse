// random search over the order of z contexts (and the A= definition site) for packed size
const fs=require('fs');const {pack}=require('../build/pack.js');
const base=fs.readFileSync(process.argv[2],'utf8').replace(/\n$/,'');const N=+process.argv[3]||200;
const m=base.match(/z=\[(.*?)\],o=1/);
// split top-level commas
const parts=[];{let d=0,cur='',inre=false;for(let i=0;i<m[1].length;i++){const c=m[1][i];if(c=='/'&&m[1][i-1]=='(')inre=true;else if(inre&&c=='/'&&m[1][i-1]!='\\')inre=false;
 if(!inre&&'([{'.includes(c))d++;if(!inre&&')]}'.includes(c))d--;if(c==','&&!d&&!inre){parts.push(cur);cur=''}else cur+=c}parts.push(cur)}
const Adef=parts.findIndex(p=>p.includes('(A='));const Aexpr=parts[Adef].match(/\(A=(.*?\))\)/)[0];
const plain=parts.map(p=>p.replace(Aexpr,'A'));
const ps=t=>{t=t.replace(/LEN/g,9113);const k=t.indexOf('*/0;')+4;return pack(t.slice(k),32).length};
function mk(order){const ps2=order.map(i=>plain[i]);const fi=ps2.findIndex(p=>/\bA\b|A\./.test(p));ps2[fi]=ps2[fi].replace(/^A/,Aexpr).replace(/([^.\w])A([.)])/, '$1'+Aexpr+'$2');
 return base.replace(m[1],ps2.join(','))}
let best=[...plain.keys()],bv=ps(mk(best));console.log('base',bv,mk(best).match(/z=\[.*?\],o=1/)[0]);
for(let it=0;it<N;it++){const o=[...best];const a=Math.random()*o.length|0,b=Math.random()*o.length|0;const [x]=o.splice(a,1);o.splice(b,0,x);
 const t=mk(o);if(!t.includes('(A=s'))continue;const v=ps(t);if(v<=bv){if(v<bv)console.log(it,v,t.match(/z=\[.*?\],o=1/)[0]);bv=v;best=o}}
console.log('best',bv,mk(best).match(/z=\[.*?\],o=1/)[0]);
