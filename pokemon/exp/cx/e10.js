const {H}=require('./hk.js');
const base={P:()=>[2,1],I:(J,k,b)=>3+b,M:(K,L,j)=>[K[0],L>4||L,j],LR:()=>1/90};
const kL=K=>typeof K=='number'?'L':K;
const V={
 repLnoK:{C:(j,s,L,K)=>j===~L?j+s.slice(L-j)+kL(K):j+s.slice(L-j)+K},
 repLgrp:{C:(j,s,L,K)=>j===~L?j+s.slice(L-j)+(typeof K=='number'?K>>3:K):j+s.slice(L-j)+K},
 rep0noK:{C:(j,s,L,K)=>j===0?j+s.slice(L-j)+kL(K):j+s.slice(L-j)+K},
 allneg:{C:(j,s,L,K)=>j<0?j+s.slice(L-j)+kL(K):j+s.slice(L-j)+K},
};
for(const [n,x] of Object.entries(V))console.log(n,H({...base,...x}).toFixed(1));
