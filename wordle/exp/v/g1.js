// node g1.js in.js(utf8 or latin1 template/entry of the 599/598 form) out : closures -> recursion over contexts
const fs=require('fs');let s=fs.readFileSync(process.argv[2],'latin1');
const r=(a,b)=>{if(s.split(a).length!=2)throw 'miss '+s.split(a).length+' '+a;s=s.replace(a,()=>b)};
const code=s.slice(s.indexOf('*/'));const T=code.match(/\[\.\.\.("[^"]*")\]\.map\(\(e,s,z,/);
r(T[0],`(G=(s,z,e=${T[1]}[s],`);r(')=>(R<',')=>e?(R<');r('**w,a=>e[','**w,G(++s),e[');r('/++s,+a]','/s,+a]');
const m=code.match(/\)\)\.map\(e=>e\(X<y\),R-=y=(R\/\+\+t[|^]\d)\),X<y\?R=y:k\+\+\|\(X-=y,/);
if(m)r(m[0],`):a=X<(y=${m[1]}))(0),a?R=y:k++|(X-=y,R-=y,`);
else r(')).map(e=>e(X<R),R/=++t),X<R||','):a=X<(R/=++t))(0),a||');
fs.writeFileSync(process.argv[3],s,'latin1');console.log(process.argv[3],s.length);
