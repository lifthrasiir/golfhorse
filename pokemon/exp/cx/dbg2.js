const {H}=require('./hk.js');
const O="aieouyrhlndtwcgbsfmkpqvzxj. é'-♀2♂";
const pu=s=>{let u;for(const ch of s)u=u<<1&2|O.indexOf(ch)<6|20;return u};
const base={P:()=>[.4,.2],I:()=>1};
let A=[],B=[];
H({...base,O:L=>['X',1,2,3,-L,~L],C:(j,s,L,K)=>{const c=j=='X'?-pu(s)+s.slice(L+pu(s))+K:j+s.slice(L-j)+K;A.push(c);return c}});
H({...base,O:(L,s)=>[-pu(s),1,2,3,-L,~L],C:(j,s,L,K)=>{const c=j+s.slice(L-j)+K;B.push(c);return c},M:(K,L,j)=>[K[0],L>5||L,j<-9?'X':j]});
for(let i=0;i<A.length;i++)if(A[i]!==B[i]){console.log(i,A[i],B[i]);break}
console.log(A.length,B.length);
