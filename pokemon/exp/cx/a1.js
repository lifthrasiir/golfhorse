const fs=require('fs');const {S,A,f}=require('./sc.js');
const base=fs.readFileSync('base.tmpl.js','utf8');
const arr=A(base,[["c=j+s.slice(L-j)+K,m=[K[0],L>5||L,j],q=-~F[c+!1]/-~F[c+!0]","c=F[c=j+s.slice(L-j)+K]=F[c]||[1,1],m=[K[0],L>5||L,j],q=c[0]/c[1]"],["F[c+=b]=3-~F[c]","c[+b]+=4"]]);
fs.writeFileSync('arr.tmpl.js',arr);
console.log('base',f(S(base)),'arr',f(S(arr)));
