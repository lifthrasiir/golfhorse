const {make}=require('./model.js');
const ord=process.env.ORD||'etaoinshrdlucmfwypvbgkjqxz';
const A=s=>s.replace(/[^aeiouy]/g,0), Bv=s=>s.replace(/[aeiouy]/g,1).replace(/\D/g,0), Cv=s=>s.replace(/[aeiouy]/g,1);
const S=[9,-1,-2,-3,-4];
const mk=(f)=>(s,K)=>f(s,K);
const V={
 sOnly:(s,K)=>S.map(j=>j+s.slice(j)+K),
 A3:(s,K)=>{const u=A(s);return [...S.map(j=>j+s.slice(j)+K),'v'+u.slice(-3)+K]},
 A34:(s,K)=>{const u=A(s);return [...S.map(j=>j+s.slice(j)+K),'v'+u.slice(-3)+K,'w'+u.slice(-4)+K]},
 A3w:(s,K)=>{const u=A(s);return [...S.map(j=>j+s.slice(j)+K),'v'+u.slice(-3)+K,'w'+u.slice(-4,-1)+s.slice(-1)+K]},
 B3w:(s,K)=>{const u=Bv(s);return [...S.map(j=>j+s.slice(j)+K),'v'+u.slice(-3)+K,'w'+u.slice(-4,-1)+s.slice(-1)+K]},
 B3wd:(s,K)=>{const u=Bv(s);return [...S.map(j=>j+s.slice(j)+K),'v'+u.slice(-3)+K,'w'+u.slice(-4,-1)+s.slice(-1)+K,'d'+s.length+K]},
 A3wd:(s,K)=>{const u=A(s);return [...S.map(j=>j+s.slice(j)+K),'v'+u.slice(-3)+K,'w'+u.slice(-4,-1)+s.slice(-1)+K,'d'+s.length+K]},
 C3wd:(s,K)=>{const u=Cv(s);return [...S.map(j=>j+s.slice(j)+K),'v'+u.slice(-3)+K,'w'+u.slice(-4,-1)+s.slice(-1)+K,'d'+s.length+K]},
 Bmapd:(s,K)=>{const u=Bv(s);return [...S.map(j=>j+s.slice(j)+K),...[-3,-4,-5].map(j=>'v'+j+u.slice(j)+K),'d'+s.length+K]},
 Bmapd2:(s,K)=>{const u=Bv(s);return [...S.map(j=>j+s.slice(j)+K),...[-3,-4].map(j=>'v'+j+u.slice(j)+K),'d'+s.length+K]},
 Bmapd3:(s,K)=>{const u=Bv(s)+s.slice(-1);return [...S.map(j=>j+s.slice(j)+K),...[-2,-4,-5].map(j=>'v'+j+u.slice(j)+K),'d'+s.length+K]},
};
for(const [n,ctx] of Object.entries(V)){const r=make({ord,bis:(l,h)=>l,ctx,mix:K=>K.slice(0,2),efirst:1,mk:(n,e)=>(n>0)+''+e})();console.log(n,(r.bits/8).toFixed(1))}
