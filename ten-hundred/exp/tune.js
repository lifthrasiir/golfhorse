const {make}=require('./model.js');
const vc=s=>s.replace(/[aeiouy]/g,'1').replace(/[^1]/g,'0');
const ord='etaoinshrdlucmfwypvbgkjqxz';
const ctx=(s,K)=>[K,1+s.slice(-1)+K,2+s.slice(-2)+K,3+s.slice(-3)+K,'w'+vc(s.slice(-4,-1))+s.slice(-1)+K,'D'+Math.min(s.length,4)+K,'v'+vc(s.slice(-3))+K,4+s.slice(-4)+K];
const ev=o=>(make({ord,bis:(l,h)=>l,ctx,...o})().bits/8).toFixed(1);
for(const lr of [0.004,0.008,0.016])for(const d of [0.1,0.3,0.6])for(const w0 of [0.1,0.2,0.3])console.log(lr,d,w0,ev({lr,d,w0}));
for(const [n,mix] of [['K',K=>K],['K0',K=>K[0]],['K2',K=>K.slice(0,2)],['1',K=>1]])console.log(n,ev({mix}));
