// from wordle/: node exp/u/mkf.js exp/u/w9880.json old 1; node exp/v/mki.js exp/u/w9880.json old.js out
// rewrites the exp/u decoder as the closure decoder (same decisions and rounding) around the payload of old.js
const fs=require('fs'),{make}=require('./mkh.js');const [,,st,src,out]=process.argv;
const w=JSON.parse(fs.readFileSync(st))[0];let t=make(w).t;
const r=(a,b)=>{if(t.split(a).length!=2)throw a;t=t.replace(a,()=>b)};
r("R/=++t),X<R||","R-=y=R/++t"+w.rmstr+"),X<y?R=y:");r("e(X<R)","e(X<y)");r("X+=~R,R*=t-1,","X-=y,");
const P=fs.readFileSync(src,'latin1').match(/\/\*([^]*?)\*\//)[1];
const o=Buffer.from(t).toString('latin1').replace('DATA',()=>P);fs.writeFileSync(out+'.tmpl.js',t);fs.writeFileSync(out+'.js',o,'latin1');console.log(o.length,'code',Buffer.byteLength(t)-4);
