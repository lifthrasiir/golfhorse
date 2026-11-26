// add a 7th input context; data only (sim). baseline arr [2,1]+5 (P .4,.2 I 1)
const {H}=require('./hk.js');
const base={P:()=>[.4,.2],I:()=>1};
const X={
 none:null,
 skip2:(s,L,K)=>'a'+s[L-2]+K,
 skip13:(s,L,K)=>'b'+s[L-1]+s[L-3]+K,
 dep1:(s,L,K)=>'c'+L+s[L-1]+K,
 dep2:(s,L,K)=>'d'+L+s.slice(L-2)+K,
 o4:(s,L,K)=>'e'+s.slice(L-4)+K,
 first:(s,L,K)=>'f'+s[0]+K,
 nch:(s,L,K,l)=>'g'+l+K,
 o1s:(s,L,K)=>'h'+(s.slice(L-1)+K),
 vc3:(s,L,K)=>'i'+s.slice(-3).replace(/[aeiouy]/g,'V').replace(/[a-z]/g,'C')+K,
 dl:(s,L,K)=>'j'+s.length+K, // dup depth (3rd)
 sfx2:(s,L,K)=>'k'+s.slice(1)+K, // all but first letter
 len_o2:(s,L,K)=>'m'+(L>3)+s.slice(L-2)+K,
};
const which=process.argv.slice(2);
for(const [n,x] of Object.entries(X)){if(which.length&&!which.includes(n))continue;
 const o={...base};
 if(x){o.O=L=>[0,1,2,3,-L,~L,'X'];o.C=(j,s,L,K,l)=>j=='X'?x(s,L,K,l):j+s.slice(L-j)+K;o.M=(K,L,j)=>[K[0],L>5||L,j];}
 console.log(n,H(o).toFixed(1));}
