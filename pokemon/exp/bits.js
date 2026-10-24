// True decision sequence for the trie DFS used by the decoder templates (E/M/L, alphabet ORD).
const {W,SET,PRE}=require('./cm.js');
function bits(ORD,o={}){
  ORD=[...ORD];const A=ORD.length,out=[];
  (function G(s){
    let nc=0,last=-1;const has=c=>PRE.has(s+ORD[c]);
    const e=s&&SET.has(s);if(s||o.rootE)out.push(+e);
    for(;;nc++){
      if(e||nc||!s||o.forceM){let m=0;for(let c=last+1;c<A;c++)if(has(c))m=1;out.push(m);if(!m)break}
      let c=last+1;for(;o.lastAsk||c<A-1;c++){out.push(+has(c));if(has(c))break}
      G(s+ORD[c]);last=c;
    }
  })('');
  return out;
}
module.exports={bits};
