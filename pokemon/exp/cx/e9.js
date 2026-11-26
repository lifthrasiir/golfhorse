const {H}=require('./hk.js');
const base={P:()=>[2,1],I:(J,k,b)=>3+b,M:(K,L,j)=>[K[0],L>4||L,j],LR:()=>1/90};
const X={
 none:null,
 prefL:(s,L,K)=>'x'+s+(typeof K=='number'?'L':K),
 o2L:(s,L,K)=>'x'+s.slice(-2)+(typeof K=='number'?'L':K),
 o1L:(s,L,K)=>'x'+s.slice(-1)+(typeof K=='number'?'L':K),
 o0L:(s,L,K)=>'x'+(typeof K=='number'?'L':K),
 depL:(s,L,K)=>'x'+L+(typeof K=='number'?'L':K),
 prefLg:(s,L,K)=>'x'+s+(typeof K=='number'?'L'+(K>>3):K),
};
for(const [n,x] of Object.entries(X)){const o={...base};
 if(x){o.O=L=>[0,1,2,3,-L,~L,'X'];o.C=(j,s,L,K)=>j=='X'?x(s,L,K):j+s.slice(L-j)+K;}
 console.log(n,H(o).toFixed(1));}
