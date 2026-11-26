const {fit}=require('./an.js');
const r=fit((k,L,j)=>[k,L>7?8:L,j]);console.log(r.cont.toFixed(1));
const tab={};Object.keys(r.levels).forEach((key,i)=>{const [k,L,j]=key.split(',');(tab[k+'|'+j]=tab[k+'|'+j]||{})[L]=r.wc[i].toFixed(2)});
for(const [a,b] of Object.entries(tab).sort())console.log(a.padEnd(14),Object.entries(b).sort().map(x=>x.join(':')).join(' '));
