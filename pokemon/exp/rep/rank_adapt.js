// adaptive ranking: at node entry order symbols by count of (prev ctx -> symbol) seen so far (stable, ties by base order)
const fs=require('fs');const {trace,trieP,W}=require('./lib.js');
const base=fs.readFileSync('base.tmpl.js','utf8');const Y0=process.argv[3]||"aieouyrhlndtwcgbsfmkpqvzxj. é'-♀2♂";
const mode=process.argv[2]||'1';
const ctxs=s=>{const a=['^',...s];const c1=a[a.length-1],c2=a.slice(-2).join('');return mode=='1'?[c1]:mode=='0'?['']:mode=='21'?[c2,c1]:[c2]};
const rec={};
function mk(){const cnt={};const ordFn=s=>{const cs=ctxs(s);const sc=x=>cs.reduce((v,c,i)=>v+((cnt[c]||{})[x]||0)*(i?1:100),0);
  const o=[...Y0].sort((x,y)=>sc(y)-sc(x));rec[s]=o.join('');
  // hook: count each child as chosen -> emulate by counting all children here (decoder learns child only when chosen; children chosen before recursion)
  return o};
 return {cnt,ordFn}}
// need counts updated at child choice: wrap trieP via PRE checks -> reimplement
const {cnt,ordFn}=mk();
function gen(){const out=[];const SET=new Set(W),PRE=new Set();for(const w of W){const a=[...w];for(let i=0;i<=a.length;i++)PRE.add(a.slice(0,i).join(''))}
  (function G(s){const ORD=ordFn(s),A=ORD.length;let last=-1;const has=c=>PRE.has(s+ORD[c]);out.push(+SET.has(s));
    for(;;){let m=0;for(let c=last+1;c<A;c++)if(has(c))m=1;out.push(m);if(!m)break;let c=last+1;for(;;c++){out.push(+has(c));if(has(c))break}
      for(const k of ctxs(s))(cnt[k]=cnt[k]||{})[ORD[c]]=(cnt[k][ORD[c]]||0)+1;
      G(s+ORD[c]);last=c}})('');return out}
const bits=gen();global.YF=s=>rec[s];
const t=base.replace(/F\(s\+"[^"]*"\[l\]/,'F(s+Z[l]').replace('s,L,l=-1,','s,L,l=-1,Z=YF(s),');
const r=trace(t,()=>bits,Y0);console.log(mode,'rankkey',r.ideal7.toFixed(1));
const t2=t.replace('!D(++l)','!D(Z[++l])');const r2=trace(t2,()=>bits,Y0);console.log(mode,'symkey',r2.ideal7.toFixed(1));
