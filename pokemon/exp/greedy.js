const {run}=require('./cm.js');
const vow=c=>/[aeiouy]/.test(c)?0:1;
const C={
  o0:(s,K)=>K, o1:(s,K)=>1+s.slice(-1)+K, o2:(s,K)=>2+s.slice(-2)+K, o3:(s,K)=>3+s.slice(-3)+K, o4:(s,K)=>4+s.slice(-4)+K, o5:(s,K)=>5+s.slice(-5)+K, o6:(s,K)=>6+s.slice(-6)+K,
  vr:(s,K,t)=>'v'+t.V.slice(s.length)+K, v1:(s,K,t)=>'w'+t.V.substr(s.length,1)+K, v2:(s,K,t)=>'x'+t.V.substr(s.length,2)+K,
  v1o1:(s,K,t)=>'y'+t.V.substr(s.length,1)+s.slice(-1)+K, v1o2:(s,K,t)=>'z'+t.V.substr(s.length,1)+s.slice(-2)+K,
  vro1:(s,K,t)=>'u'+t.V.slice(s.length)+s.slice(-1)+K,
  d:(s,K)=>'d'+s.length+K, do1:(s,K)=>'e'+s.length+s.slice(-1)+K, do2:(s,K)=>'f'+s.length+s.slice(-2)+K,
  sk:(s,K)=>'k'+s.slice(-2,-1)+K, sk2:(s,K)=>'l'+s.slice(-3,-2)+s.slice(-1)+K,
  cv:(s,K)=>'c'+[...s.slice(-4)].map(vow).join('')+K, cvo1:(s,K)=>'g'+[...s.slice(-4,-1)].map(vow).join('')+s.slice(-1)+K,
  vl:(s,K,t)=>'h'+(t.V.length-s.length)+K, vlo1:(s,K,t)=>'i'+(t.V.length-s.length)+s.slice(-1)+K,
  fst:(s,K)=>'j'+s[0]+s.length+K,
};
let sel=process.argv[2]?process.argv[2].split(','):['o0','o1','o2','o3','o4'];
const ev=ks=>run({ctx:(s,K,t)=>ks.map(k=>C[k](s,K,t))}).bytes;
let best=ev(sel);console.log('start',best.toFixed(1),sel.join());
for(let it=0;it<12;it++){
  let cand=null;
  for(const k of Object.keys(C)){const ks=sel.includes(k)?sel.filter(x=>x!==k):[...sel,k];if(!ks.length)continue;const b=ev(ks);if(b<best-0.5){best=b;cand=ks}}
  if(!cand)break;sel=cand;console.log(it,best.toFixed(1),sel.join());
}
