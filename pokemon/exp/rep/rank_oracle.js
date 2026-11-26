// upper-bound test: static (cheating) bigram-ranked alphabet per previous letter
const fs=require('fs');const {trace,trieP,W}=require('./lib.js');
const base=fs.readFileSync('base.tmpl.js','utf8');const Y0="aieouyrhlndtwcgbsfmkpqvzxj. é'-♀2♂";
const big={};for(const w of W){const a=['^',...w];for(let i=1;i<a.length;i++){const k=process.argv[2]=='2'?a.slice(Math.max(0,i-2),i).join(''):a[i-1];(big[k]=big[k]||{})[a[i]]=(big[k][a[i]]||0)+1}}
const key=s=>{const a=['^',...s];return process.argv[2]=='2'?a.slice(-2).join(''):a[a.length-1]};
const ordFn=s=>{const b=big[key(s)]||{};return [...Y0].sort((x,y)=>(b[y]||0)-(b[x]||0)||Y0.indexOf(x)-Y0.indexOf(y))};
global.YF=s=>ordFn(s).join('');
for(const [n,t] of [['rankkey',base.replace(/F\(s\+"[^"]*"\[l\]/,'F(s+YF(s)[l]')],['symkey',base.replace(/F\(s\+"[^"]*"\[l\]/,'F(s+YF(s)[l]').replace('!D(++l)','!D(YF(s)[++l])')]]){
  const r=trace(t,()=>trieP(W,ordFn),Y0);console.log(n,r.ideal7.toFixed(1));}
