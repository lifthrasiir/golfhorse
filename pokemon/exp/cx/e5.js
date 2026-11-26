const {H}=require('./hk.js');
const base={P:()=>[.4,.2],I:()=>1};
const O="aieouyrhlndtwcgbsfmkpqvzxj. é'-♀2♂";
const vc=s=>[...s].map(ch=>O.indexOf(ch)<6?'V':'C').join('');
const pint=s=>{let u;for(const ch of s)u=u<<1|O.indexOf(ch)<6;return u};
const X={
 P2:(s,L)=>'p'+vc(s).slice(-2),
 P3:(s,L)=>'p'+vc(s).slice(-3),
 P2d:(s,L)=>'p'+L+vc(s).slice(-2),
 P1d:(s,L)=>'p'+L+vc(s).slice(-1),
 Pall:(s,L)=>'p'+vc(s),
 Pint:(s,L)=>'p'+pint(s),
 Pint3:(s,L)=>'p'+(pint(s)&3),
 Pint7:(s,L)=>'p'+(pint(s)&7),
 prefix:(s,L)=>'P'+s,
};
const mode=process.argv[2];// add | rep5 (replace ~L) | rep4
for(const [n,x] of Object.entries(X)){
 const o={...base};
 if(mode=='add')o.O=L=>[0,1,2,3,-L,~L,'X'];
 if(mode=='rep5')o.O=L=>[0,1,2,3,-L,'X'];
 if(mode=='rep4')o.O=L=>[0,1,2,3,'X',~L];
 if(mode=='rep0')o.O=L=>['X',1,2,3,-L,~L];
 o.C=(j,s,L,K,l)=>j=='X'?x(s,L)+'|'+K:j+s.slice(L-j)+K;
 console.log(mode,n,H(o).toFixed(1));}
