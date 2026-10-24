const {make}=require('./model.js');
const vc=s=>s.replace(/[aeiouy]/g,'1').replace(/[^1]/g,'0');
const base=(s,K)=>[K,1+s.slice(-1)+K,2+s.slice(-2)+K,3+s.slice(-3)+K,'d'+Math.min(s.length,3)+K];
const V={
 base:(s,K)=>base(s,K),
 nod:(s,K)=>base(s,K).slice(0,4),
 no3:(s,K)=>base(s,K).filter((_,i)=>i!=3),
 vc3:(s,K)=>[...base(s,K),'v'+vc(s.slice(-3))+K],
 vc4:(s,K)=>[...base(s,K),'v'+vc(s.slice(-4))+K],
 vc2l1:(s,K)=>[...base(s,K),'w'+vc(s.slice(-3,-1))+s.slice(-1)+K],
 dl1:(s,K)=>[...base(s,K),'e'+Math.min(s.length,4)+s.slice(-1)+K],
 l4:(s,K)=>[...base(s,K),4+s.slice(-4)+K],
 first:(s,K)=>[...base(s,K),'f'+s[0]+K],
 l1skip:(s,K)=>[...base(s,K),'s'+s.slice(-2,-1)+K],
 full:(s,K)=>[...base(s,K),'z'+s+K],
 dfull:(s,K)=>[...base(s,K),'d'+s.length+K],
};
for(const [n,ctx] of Object.entries(V)){make({ctx})();console.log(n,Object.values(ACC).reduce((a,b)=>a+b).toFixed(1),'L',ACC.L.toFixed(0));globalThis.ACC={}}
