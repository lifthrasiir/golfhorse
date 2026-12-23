// run an entry with ** perturbed by relative noise, compare with the word list
const fs=require('fs');const s=fs.readFileSync(process.argv[2],'utf8');const W=fs.readFileSync(__dirname+'/../../ten-hundred.txt','utf8').split('\n').filter(Boolean).sort().join();
for(const e of [1e-15,1e-14,1e-13,1e-12,1e-11,1e-10]){let ok=0;for(let q=0;q<6;q++){const i=s.lastIndexOf('*/')+2;let t=s.slice(i).replace('V*=(c[0]/c[1])**(','V*=P(c[0]/c[1],');t='F=D=>'+t;
 // payload reader: keep original source for F+0
 t=t.replace('(F+0)','S');const out=[];try{let n=0;new Function('console','P','S',t)({log:x=>{out.push(x);if(++n>2000)throw 1}},(a,b)=>a**b*(1+e*(2*Math.random()-1)),s.slice(2,s.lastIndexOf('*/')+400));}catch(x){}ok+=out.sort().join()===W}console.log(e,ok+'/6')}
