// Proxy-estimate of storing a sequence as data instead of its formula lines. usage: node exp/swapf.js prog.js
// For each code line, find which output line(s) it produces by running the program with that line removed.
const fs=require('fs');const {cost}=require('./fast.js');
const P=fs.readFileSync(process.argv[2],'utf8');const E=fs.readFileSync(__dirname+'/../oeis.txt','utf8').trim().split('\n');
const ci=P.indexOf('console.log(`');const code=P.slice(0,ci).replace(/\n$/,'').split('\n');const rest=P.slice(ci);
function outs(src){const o=[];const log=console.log;console.log=(...a)=>a.forEach(x=>(x+'').split('\n').forEach(w=>o.push(w)));try{new Function(src)()}catch(e){}console.log=log;return o}
const full=new Set(outs(P));const base=cost(P);console.log('base',base.toFixed(1));
const top=code.indexOf('I=R(300).filter(P)');
const res=[];
for(let i=top+1;i<code.length;i++){
  const l=code[i];if(!/^[SFTL$]\(/.test(l))continue;
  const src=[...code.slice(0,i),...code.slice(i+1)].join('\n')+'\n'+rest;
  const o=new Set(outs(src));const lost=E.filter(e=>full.has(e)&&!o.has(e));if(lost.length!==1)continue;
  const q=src.replace('console.log(`','console.log(`'+lost[0]+'\n');
  res.push([cost(q)-base,l]);
}
res.sort((a,b)=>a[0]-b[0]);for(const [d,l] of res.slice(0,25))console.log(d.toFixed(1).padStart(7),l.slice(0,90));
