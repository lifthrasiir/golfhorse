// static class-conditional order (2-3 orders from frequencies): test data with per-node order, symbol key or rank key
const fs=require('fs');const {trace,trieP,W}=require('./lib.js');
const base=fs.readFileSync('base.tmpl.js','utf8');const Y0="aieouyrhlndtwcgbsfmkpqvzxj. é'-♀2♂";
const cl=process.argv[2]=='3'?(s=>s==''?2:/[aeiouy]$/.test(s)?1:0):(s=>/[aeiouy]$/.test(s)?1:0);
const f={};for(const w of W){const a=[...w];for(let i=0;i<a.length;i++){const k=cl(a.slice(0,i).join(''));(f[k]=f[k]||{})[a[i]]=(f[k][a[i]]||0)+1}}
const ords={};for(const k in f)ords[k]=[...Y0].sort((x,y)=>(f[k][y]||0)-(f[k][x]||0)||Y0.indexOf(x)-Y0.indexOf(y)).join('');
console.log(ords);
const ordFn=s=>ords[cl(s)];global.YF=ordFn;
const t=base.replace(/F\(s\+"[^"]*"\[l\]/,'F(s+YF(s)[l]');
console.log('rankkey',trace(t,()=>trieP(W,ordFn),Y0).ideal7.toFixed(1));
console.log('symkey',trace(t.replace('!D(++l)','!D(YF(s)[++l])'),()=>trieP(W,ordFn),Y0).ideal7.toFixed(1));
// freq-sorted single order baseline for comparison
const fa={};for(const k in f)for(const c in f[k])fa[c]=(fa[c]||0)+f[k][c];const o1=[...Y0].sort((x,y)=>(fa[y]||0)-(fa[x]||0)).join('');
global.YF=_=>o1;console.log('single freq order',o1,trace(t,()=>trieP(W,_=>o1),Y0).ideal7.toFixed(1));
