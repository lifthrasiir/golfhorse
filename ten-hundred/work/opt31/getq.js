// node getq.js entry.js -> prints JSON {key: m} of the weight levels decoded from an entry
const fs=require('fs');let s=fs.readFileSync(process.argv[2],'utf8');
const k='F[m]||(X-(X%=R>>=3))/R/7-.5';if(!s.includes(k))throw 'no wread';
s=s.replace(k,'F[m]||(QQ[m]=(X-(X%=R>>=3))/R)/7-.5');
const QQ={},out=[];new Function('QQ','console','var F,$,A,z,Q,l,c,b,m,V,y,X,h,R,i,B;'+s)(QQ,{log:w=>out.push(w)});
console.error('words',out.length);console.log(JSON.stringify(QQ));
