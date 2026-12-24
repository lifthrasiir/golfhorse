// node b8/mkt.js in.tmpl.js lr wa lm dec th round(|1 or ^1) out.tmpl.js : set the constants of a decaying-rate template
const fs=require('fs');const [,,I,lr,wa,lm,dec,th,rd,O]=process.argv;let t=fs.readFileSync(I,'utf8').trim();const f=x=>(''+x).replace(/^0\./,'.');
const r=(re,to)=>{if(!re.test(t))throw 'missing '+re;t=t.replace(re,to)};
r(/(\(\w-1\/\w\)\*\w\[\w\]|\w\[\w\]\*\(\w-1\/\w\)|\(\w-1\/\w\))\/\d+/,(_,a)=>a+'/'+lr);r(/=\d-~\(/,`=${wa}-~(`);
r(/(\[\w\]-=\w\*=)\.\d+/,(_,a)=>a+f(dec));r(/(\+!\w\]\*=)\.\d+/,(_,a)=>a+f(lm));r(/<\d+e\d+;/,`<${th};`);r(/(\/\+\+\w)[|^]1/,(_,a)=>a+rd);fs.writeFileSync(O,t+'\n');
