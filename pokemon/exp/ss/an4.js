const {fit}=require('./an.js');
const r=fit((k,L,j)=>[k,L>5||L,j]);const h=Array(8).fill(0);for(const v of Object.values(r.levels))h[v]++;console.log(h, r.wc.map(x=>x.toFixed(2)).join(' '));
let H=0;const n=r.nk;for(const c of h)if(c)H-=c*Math.log2(c/n);console.log('entropy B',H/8,'vs',n*3/8);
