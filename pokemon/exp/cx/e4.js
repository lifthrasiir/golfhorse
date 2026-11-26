const {H}=require('./hk.js');
const base={P:()=>[.4,.2],I:()=>1};
const O="aieouyrhlndtwcgbsfmkpqvzxj. é'-♀2♂";
const cls=f=>s=>[...s].map(ch=>f(O.indexOf(ch))).join('');
const v2=cls(i=>i<6?'V':'C'), vS=cls(i=>i<6?'V':i<26?'C':O[i]), v3=cls(i=>i<6?'V':i<26?'C':'S');
const X={};
for(const [cn,c] of Object.entries({v2,vS,v3}))for(const k of [1,2,3])X[cn+'_'+k]=(s,L,K)=>'i'+c(s).slice(-k)+K;
const which=process.argv.slice(2);
for(const [n,x] of Object.entries(X)){if(which.length&&!which.includes(n))continue;
 const o={...base};
 o.O=L=>[0,1,2,3,-L,~L,'X'];o.C=(j,s,L,K,l)=>j=='X'?x(s,L,K,l):j+s.slice(L-j)+K;
 console.log(n,H(o).toFixed(1));}
