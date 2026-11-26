// indirect (bit-history) inputs: node b2/mkind.js base out RATE NB
const fs=require('fs');let [,, base, out, RATE, KEYED]=process.argv;
let t=fs.readFileSync(base,'utf8');
const rep=(a,b)=>{if(!t.includes(a))throw a;t=t.replace(a,b)};
rep('Y=new Uint8Array(M);','Y=new Uint8Array(M);H=new Uint8Array(M);B=new Float32Array(1<<16).fill(.5);');
rep('(Y[Z]=h,n[Z]=.5,o[Z]=0)','(Y[Z]=h,n[Z]=.5,o[Z]=0,H[Z]=0)');
const kk = KEYED=='1' ? "(k*4+'EML'.indexOf(g[0]))*256+H[j]" : "k*256+H[j]";
rep('q=[...x.map(j=>Math.log(1/n[j]-1)),-5]',`X=x.map((j,k)=>${kk}),q=[...x.map(j=>Math.log(1/n[j]-1)),...X.map(j=>Math.log(1/B[j]-1)),-5]`);
t=t.replace(/j=32;j--/g,'j=63;j--');
rep('x.map(j=>n[j]+=(b-n[j])/(++o[j]+.25))',`X.map(j=>B[j]+=(b-B[j])/${RATE}),x.map(j=>(n[j]+=(b-n[j])/(++o[j]+.25),H[j]=H[j]<127?2*H[j]+1+b:(2*H[j]+1+b)%128+128))`);
fs.writeFileSync(out,t);
