// True decision sequence for pokemon-style templates over ten-hundred (E/M/L, alphabet ORD).
const fs=require('fs');
const W=fs.readFileSync(__dirname+'/../ten-hundred.txt','utf8').split('\n').filter(x=>x);
const SET=new Set(W);const PRE=new Set();for(const w of W)for(let i=0;i<=w.length;i++)PRE.add(w.slice(0,i));
// o.forceM: M always asked; else asked iff e||nc. o.lastAsk: L asked for the last symbol too.
function bits(ORD,o={}){
  ORD=[...ORD];const A=ORD.length,out=[];
  (function G(s){
    let nc=0,last=-1;const has=c=>PRE.has(s+ORD[c]);
    const e=SET.has(s);out.push(+e);
    for(;;nc++){
      if(e||nc||o.forceM){let m=0;for(let c=last+1;c<A;c++)if(has(c))m=1;out.push(m);if(!m)break}
      let c=last+1;for(;o.lastAsk||c<A-1;c++){out.push(+(has(c)!=!!o.invL));if(has(c))break}
      G(s+ORD[c]);last=c;
    }
  })('');
  return out;
}
module.exports={bits,W,SET,PRE};
