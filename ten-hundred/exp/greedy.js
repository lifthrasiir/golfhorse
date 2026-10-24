const {make}=require('./model.js');
const vc=s=>s.replace(/[aeiouy]/g,'1').replace(/[^1]/g,'0');
const ord=process.env.ORD||'etaoinshrdlucmfwypvbgkjqxz';
const pool={
 l4:(s,K)=>4+s.slice(-4)+K, d3:(s,K)=>'d'+Math.min(s.length,3)+K, d4:(s,K)=>'D'+Math.min(s.length,4)+K, dn:(s,K)=>'n'+s.length+K,
 vc3:(s,K)=>'v'+vc(s.slice(-3))+K, vc4:(s,K)=>'V'+vc(s.slice(-4))+K, vc5:(s,K)=>'u'+vc(s.slice(-5))+K, vcall:(s,K)=>'U'+vc(s)+K,
 dl1:(s,K)=>'e'+Math.min(s.length,4)+s.slice(-1)+K, f:(s,K)=>'f'+s[0]+K, vl1:(s,K)=>'w'+vc(s.slice(-4,-1))+s.slice(-1)+K,
 vl2:(s,K)=>'W'+vc(s.slice(-4,-2))+s.slice(-2)+K, sk:(s,K)=>'s'+s.slice(-2,-1)+K, dl2:(s,K)=>'E'+s.length+s.slice(-2)+K,
};
let cur=['K','l1','l2','l3'];
const basef={K:(s,K)=>K,l1:(s,K)=>1+s.slice(-1)+K,l2:(s,K)=>2+s.slice(-2)+K,l3:(s,K)=>3+s.slice(-3)+K,...pool};
function ev(names){globalThis.ACC={};const fs_=names.map(n=>basef[n]);return make({ord,bis:(l,h)=>l,ctx:(s,K)=>fs_.map(f=>f(s,K))})().bits/8}
let best=ev(cur);console.log(cur.join(),best.toFixed(1));
for(;;){let bn=null,bv=best;
 for(const n of Object.keys(basef))if(!cur.includes(n)){const v=ev([...cur,n]);if(v<bv){bv=v;bn=n}}
 for(const n of cur){const v=ev(cur.filter(x=>x!=n));if(v<bv){bv=v;bn='-'+n}}
 if(!bn)break;cur=bn[0]=='-'?cur.filter(x=>x!=bn.slice(1)):[...cur,bn];best=bv;console.log(cur.join(),best.toFixed(1));}
