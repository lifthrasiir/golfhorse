// node build4.js tmpl ansout headlen_to_skip(0) out : put char codes into DATA
const fs=require('fs');const[,,tp,df,out]=process.argv;const L=fs.readFileSync(df,'utf8').split('\n').filter(x=>x&&!/^(starts|tail|i |work)/.test(x));const s=String.fromCharCode(...L[1].trim().split(' ').map(Number));
if(s.includes('*/')||s[0]=='/'&&0)console.log('WARNING: payload contains */');const t=fs.readFileSync(tp,'utf8').trim();const p=t.replace('DATA',()=>s);const b=Buffer.from(p);if(b.toString()!==p)throw 'utf8';fs.writeFileSync(out,b);console.log(L[0],'bytes',b.length);
