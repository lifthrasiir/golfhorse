// usage: node exp/check.js prog.js — runs prog (as the verifier does) and reports per-line mismatches.
const fs=require('fs');
const E=fs.readFileSync(__dirname+'/../oeis.txt','utf8').trim().split('\n');
const ids=require('./ids.json');
const SRC=fs.readFileSync(process.argv[2],'utf8');
// The official verifier may run V8 7.0 (2018): flag syntax/APIs newer than ES2018+BigInt+flatMap.
for(const [re,what] of [[/\?\?/,'??'],[/\?\.(?!\d)/,'?.'],[/\.at\(/,'.at()'],[/(\|\||&&)=/,'logical assignment'],[/replaceAll|matchAll|globalThis|fromEntries|findLast|structuredClone|hasOwn\b/,'new API'],[/\d_\d/,'numeric separator']])if(re.test(SRC))console.log('COMPAT: uses '+what);
const out=[];const t0=Date.now();
const log=console.log;console.log=(...a)=>a.forEach(x=>(x+'').split('\n').forEach(w=>out.push(w)));
try{new Function('',fs.readFileSync(process.argv[2],'utf8'))()}catch(e){console.log=log;console.log('THROW',e)}
console.log=log;
const set=new Set(E),seen=new Set();let ok=0;
for(const w of out){
  if(set.has(w)&&!seen.has(w)){seen.add(w);ok++;continue}
  if(seen.has(w)){log('DUP  '+w.slice(0,80));continue}
  let best=-1,bl=-1;E.forEach((e,i)=>{let l=0;while(l<e.length&&e[l]==w[l])l++;if(l>bl){bl=l;best=i}});
  const e=E[best],te=e.split(','),tw=w.split(',');let j=0;while(te[j]===tw[j])j++;
  log(`BAD  line ${best+1} ${ids[best].a}: term ${j}: got ${(tw[j]+'').slice(0,30)} want ${(te[j]+'').slice(0,30)} (got ${tw.length} want ${te.length} terms)`);
}
const miss=E.map((e,i)=>i).filter(i=>!seen.has(E[i]));
log(`ok ${ok}/${E.length}, ${Date.now()-t0} ms; missing: ${miss.map(i=>i+1).join(' ')}`);
