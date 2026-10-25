// Real-model estimate of storing a sequence as data instead of its formula line. usage: node exp/swapr.js prog.js [tmpl]
// For each code line producing exactly one output line, drop it and put the data line at the start/end of the literal.
const fs=require('fs');const {trace}=require('../build/lib.js');
const P=fs.readFileSync(process.argv[2],'utf8');const TM=fs.readFileSync(process.argv[3]||__dirname+'/../entry.tmpl.js','utf8');
const E=fs.readFileSync(__dirname+'/../oeis.txt','utf8').trim().split('\n');
const cost=s=>trace(TM,s).ideal7;
const ci=P.indexOf('console.log(`');const code=P.slice(0,ci).replace(/\n$/,'').split('\n');const rest=P.slice(ci);
function outs(src){const o=[];const log=console.log;console.log=(...a)=>a.forEach(x=>(x+'').split('\n').forEach(w=>o.push(w)));try{new Function(src)()}catch(e){}console.log=log;return o}
const full=new Set(outs(P));const base=cost(P);console.log('base',base.toFixed(1));
const res=[];
for(let i=0;i<code.length;i++){
  const l=code[i];if(!/^[SFTL]\(/.test(l))continue;
  const src=[...code.slice(0,i),...code.slice(i+1)].join('\n')+'\n'+rest;
  const o=new Set(outs(src));const lost=E.filter(e=>full.has(e)&&!o.has(e));if(lost.length!==1)continue;
  const a=cost(src.replace('console.log(`','console.log(`'+lost[0]+'\n')),b=cost(src.replace('`)','\n'+lost[0]+'`)'));
  res.push([Math.min(a,b)-base,l]);console.error((Math.min(a,b)-base).toFixed(1),l.slice(0,60));
}
res.sort((a,b)=>a[0]-b[0]);for(const [d,l] of res.slice(0,30))console.log(d.toFixed(1).padStart(7),l.slice(0,90));
