const {H}=require('./hk.js');
const base={P:()=>[.4,.2],I:()=>1};
const v=s=>s.replace(/[aeiouy]/g,1).replace(/[^1]/g,0);
const X={
 vc1:(s,L,K)=>'i'+v(s).slice(-1)+K,
 vc2:(s,L,K)=>'i'+v(s).slice(-2)+K,
 vc3:(s,L,K)=>'i'+v(s).slice(-3)+K,
 vc4:(s,L,K)=>'i'+v(s).slice(-4)+K,
 vc5:(s,L,K)=>'i'+v(s).slice(-5)+K,
 vcall:(s,L,K)=>'i'+v(s)+K,
 vc2c:(s,L,K)=>'i'+v(s.slice(0,-1)).slice(-2)+s.slice(-1)+K,
 vc3c:(s,L,K)=>'i'+v(s.slice(0,-1)).slice(-3)+s.slice(-1)+K,
 vc2c2:(s,L,K)=>'i'+v(s.slice(0,-2)).slice(-2)+s.slice(-2)+K,
};
const which=process.argv.slice(2);
for(const [n,x] of Object.entries(X)){if(which.length&&!which.includes(n))continue;
 const o={...base};
 o.O=L=>[0,1,2,3,-L,~L,'X'];o.C=(j,s,L,K,l)=>j=='X'?x(s,L,K,l):j+s.slice(L-j)+K;
 console.log(n,H(o).toFixed(1));}
