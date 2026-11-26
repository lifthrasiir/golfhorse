// semantics-preserving rewrites: node b2/golf.js in.tmpl.js out.tmpl.js
const fs=require('fs');let t=fs.readFileSync(process.argv[2],'utf8');
const rep=(a,b)=>{if(!t.includes(a))throw 'missing: '+a;t=t.split(a).join(b)};
rep('Y=new Uint8Array(M);','c=new Uint8Array(M);');
rep('Y[Z=h>>>5]^(h&=31)&&(Y[Z]=h,n[Z]=.5,o[Z]=0),Z)','c[r=h>>>5]^(h&=31)&&(c[r]=h,n[r]=.5,o[r]=0),r)');
t=t.replace(/1\/\((\d+)\*\(v\[(\d+)\]=-~v\[\2\]\)\+(\d+)\)/,(m,a,i,b)=>`1/(v[${i}]=v[${i}]+${a}||${+a+ +b})`);
if(process.env.FAST)rep("A=(c,h,k=c.length)=>k?A(c,Math.imul(h^c.charCodeAt(--k),16777619),k):h;","A=(c,h,k=c.length)=>{for(;k--;)h=Math.imul(h^c.charCodeAt(k),16777619);return h};");
fs.writeFileSync(process.argv[3],t);
