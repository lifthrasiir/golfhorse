const {make}=require('./model.js');
const S=[9,-1,-2,-3,-4];
const U=s=>{let u=1;for(const c of s)u=u*2+('aeiouy'.includes(c)?1:0);return u};
const Bv=s=>s.replace(/[aeiouy]/g,1).replace(/\D/g,0);
const V={
 B3wd:(s,K)=>{const u=Bv(s);return [...S.map(j=>j+s.slice(j)+K),'v'+u.slice(-3)+K,'w'+u.slice(-4,-1)+s.slice(-1)+K,'d'+s.length+K]},
 N7:(s,K)=>{const u=U(s);return [...S.map(j=>j+s.slice(j)+K),'v'+(u&7)+K,'w'+(u>>1&7)+s.slice(-1)+K,'d'+s.length+K]},
 N15:(s,K)=>{const u=U(s);return [...S.map(j=>j+s.slice(j)+K),'v'+(u&15)+K,'w'+(u>>1&7)+s.slice(-1)+K,'d'+s.length+K]},
 N15b:(s,K)=>{const u=U(s);return [...S.map(j=>j+s.slice(j)+K),'v'+(u&15)+K,'w'+(u>>1&15)+s.slice(-1)+K,'d'+s.length+K]},
 N7s:(s,K)=>{const u=U(s);return [...S.map(j=>j+s.slice(j)+K),'v'+(u&7)+K,'w'+(u&14)+s.slice(-1)+K,'d'+s.length+K]},
 Nf:(s,K)=>{const u=U(s);return [...S.map(j=>j+s.slice(j)+K),'v'+(u&15)+K,'w'+(u&30)+s.slice(-1)+K,'d'+s.length+K]},
};
for(const ord of ['eaiouytnsrhldcmpgwfbkvxjqz','eaiouytsrnlhdcumpgwfbkvxjqz'.replace('u','').replace('eaioy','eaiouy').slice(0,26),'aeiouytnsrhldcmpgwfbkvxjqz','eioauytnsrhldcmpgwfbkvxjqz'])
for(const [n,ctx] of Object.entries(V)){const r=make({ord,bis:(l,h)=>l,ctx,mix:K=>K.slice(0,2),efirst:1,mk:(n,e)=>(n>0)+''+e})();console.log(ord,n,(r.bits/8).toFixed(1))}
