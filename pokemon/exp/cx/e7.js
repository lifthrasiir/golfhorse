const {H}=require('./hk.js');const {CD}=require('./cd.js');
const [b,p]=CD(p=>H({P:(J,k)=>[p[6*k+2*(J==0?0:J<4?1:2)],p[6*k+2*(J==0?0:J<4?1:2)+1]],I:(J,k,b)=>b?1:p[18+k]}),[...Array(9).fill([.4,.2]).flat(),1,1,1],{steps:[1,.5]});
console.log('kg3I',b.toFixed(2),p.map(x=>+x.toPrecision(3)).join(','));
