// Generic trace harness: template + named bit generator -> exact probabilities.
const fs=require('fs');
const W=fs.readFileSync(process.env.WL||__dirname+'/../../pokemon.txt','utf8').split('\n').filter(x=>x);
const DEC=/R=\(b=X<\(y=R([*/])(p|\(p=[^|]*\)|\+\+t|\(1\+t\))\|0\)\)\?y:\(X-=y,R-y\)/;
const rev=w=>[...w].reverse().join('');
// prefix-trie DFS, E/M/L (as ../../exp/bits.js), over word list ws
function trie(ws,ORD,o={}){
  ORD=[...ORD];const A=ORD.length,out=[];const SET=new Set(ws),PRE=new Set();
  for(const w of ws){const a=[...w];for(let i=0;i<=a.length;i++)PRE.add(a.slice(0,i).join(''))}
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
const O={forceM:1,rootE:1,lastAsk:1};
// fold E: marker '!' in ORD = end of word; no E decisions; marker child prints instead of recursing
function foldE(ws,ORD){
  ORD=[...ORD];const A=ORD.length,out=[];const PRE=new Set();
  for(const w of ws){const a=[...w,'!'];for(let i=0;i<=a.length;i++)PRE.add(a.slice(0,i).join(''))}
  (function G(s){
    let last=-1;const has=c=>PRE.has(s+ORD[c]);
    for(;;){
      let m=0;for(let c=last+1;c<A;c++)if(has(c))m=1;out.push(m);if(!m)break;
      let c=last+1;for(;;c++){out.push(+has(c));if(has(c))break}
      if(ORD[c]!='!')G(s+ORD[c]);last=c;
    }
  })('');
  return out;
}
// class-first: before each child's unary scan, if l<NV-1 ask "is it in the remaining first-NV class?"; no -> jump to NV
function cls(ws,ORD,NV){
  ORD=[...ORD];const A=ORD.length,out=[];const SET=new Set(ws),PRE=new Set();
  for(const w of ws){const a=[...w];for(let i=0;i<=a.length;i++)PRE.add(a.slice(0,i).join(''))}
  (function G(s){
    let last=-1;const has=c=>PRE.has(s+ORD[c]);
    out.push(+SET.has(s));
    for(;;){
      let m=0;for(let c=last+1;c<A;c++)if(has(c))m=1;out.push(m);if(!m)break;
      let c=last+1;
      if(last<NV-1){let v=0;for(let k=last+1;k<NV;k++)if(has(k))v=1;out.push(v);if(!v)c=NV}
      for(;;c++){out.push(+has(c));if(has(c))break}
      G(s+ORD[c]);last=c;
    }
  })('');
  return out;
}
// bitmap: E, then one bit per symbol (no M); option leaf-skip none
function bmp(ws,ORD,o={}){
  ORD=[...ORD];const A=ORD.length,out=[];const SET=new Set(ws),PRE=new Set();
  for(const w of ws){const a=[...w];for(let i=0;i<=a.length;i++)PRE.add(a.slice(0,i).join(''))}
  (function G(s){
    const e=SET.has(s);out.push(+e);
    if(o.M){let m=0;for(let c=0;c<A;c++)if(PRE.has(s+ORD[c]))m=1;if(e||o.M>1)out.push(m);else m=1;if(!m)return}
    for(let c=0;c<A;c++){const h=PRE.has(s+ORD[c]);out.push(+h);if(h)G(s+ORD[c])}
  })('');
  return out;
}
// plain per-word coding: W(more words?) then per letter E=0 + unary, then E=1
function plain(ws,ORD){
  ORD=[...ORD];const out=[];
  for(const w of ws){out.push(1);for(const ch of w){out.push(0);const c=ORD.indexOf(ch);for(let k=0;k<=c;k++)out.push(+(k==c))}out.push(1)}
  out.push(0);return out;
}
// E after children (only at internal nodes; leaf => word); o.first: E asked right after the first M=1 instead
function eLast(ws,ORD,o={}){
  ORD=[...ORD];const A=ORD.length,out=[];const SET=new Set(ws),PRE=new Set();
  for(const w of ws){const a=[...w];for(let i=0;i<=a.length;i++)PRE.add(a.slice(0,i).join(''))}
  (function G(s){
    let last=-1;const has=c=>PRE.has(s+ORD[c]);
    for(;;){
      let m=0;for(let c=last+1;c<A;c++)if(has(c))m=1;out.push(m);if(!m)break;
      if(o.first&&last<0)out.push(+SET.has(s));
      let c=last+1;for(;;c++){out.push(+has(c));if(has(c))break}
      G(s+ORD[c]);last=c;
    }
    if(last>=0&&!o.first)out.push(+SET.has(s));
  })('');
  return out;
}
// per-node order: ordFn(s) -> array of symbols (E/M/L as fwd)
function trieP(ws,ordFn){
  const out=[];const SET=new Set(ws),PRE=new Set();
  for(const w of ws){const a=[...w];for(let i=0;i<=a.length;i++)PRE.add(a.slice(0,i).join(''))}
  (function G(s){
    const ORD=[...ordFn(s)],A=ORD.length;
    let last=-1;const has=c=>PRE.has(s+ORD[c]);
    out.push(+SET.has(s));
    for(;;){
      let m=0;for(let c=last+1;c<A;c++)if(has(c))m=1;out.push(m);if(!m)break;
      let c=last+1;for(;;c++){out.push(+has(c));if(has(c))break}
      G(s+ORD[c]);last=c;
    }
  })('');
  return out;
}
// two orders: node order = v?Y1:Y0, v = (child index in parent's order) < K; root v undefined -> Y0
const TWO=/\(v\?"([^"]*)":"([^"]*)"\)\[l\],-~L,l<(\d+)\)/;
function two(ws,t){
  const [,Y1,Y0,K]=t.match(TWO);const out=[];const SET=new Set(ws),PRE=new Set();
  for(const w of ws){const a=[...w];for(let i=0;i<=a.length;i++)PRE.add(a.slice(0,i).join(''))}
  (function G(s,v){
    const ORD=[...(v?Y1:Y0)],A=ORD.length;
    let last=-1;const has=c=>PRE.has(s+ORD[c]);
    out.push(+SET.has(s));
    for(;;){
      let m=0;for(let c=last+1;c<A;c++)if(has(c))m=1;out.push(m);if(!m)break;
      let c=last+1;for(;;c++){if(c>=A)throw 'missing symbol';out.push(+has(c));if(has(c))break}
      G(s+ORD[c],c<+K);last=c;
    }
  })('');
  if(PRE.size){/* check all words emitted is done by trace */}
  return out;
}
// two orders by class of the node's last symbol (regex in template: /[...]/.test(c))
const TWOV=/\(v\?"([^"]*)":"([^"]*)"\)\[l\]\),-~L,(\/[^\/]*\/)\.test\(c\)\)/;
function twoV(ws,t){
  const [,Y1,Y0,re]=t.match(TWOV);const RE=eval(re);const out=[];const SET=new Set(ws),PRE=new Set();
  for(const w of ws){const a=[...w];for(let i=0;i<=a.length;i++)PRE.add(a.slice(0,i).join(''))}
  (function G(s,v){
    const ORD=[...(v?Y1:Y0)],A=ORD.length;
    let last=-1;const has=c=>PRE.has(s+ORD[c]);
    out.push(+SET.has(s));
    for(;;){
      let m=0;for(let c=last+1;c<A;c++)if(has(c))m=1;out.push(m);if(!m)break;
      let c=last+1;for(;;c++){if(c>=A)throw 'missing symbol';out.push(+has(c));if(has(c))break}
      G(s+ORD[c],RE.test(ORD[c]));last=c;
    }
  })('');
  return out;
}
// child count first (unary, key [e,k]), then the children by unary scan (no M)
function cnt(ws,ORD){
  ORD=[...ORD];const A=ORD.length,out=[];const SET=new Set(ws),PRE=new Set();
  for(const w of ws){const a=[...w];for(let i=0;i<=a.length;i++)PRE.add(a.slice(0,i).join(''))}
  (function G(s){
    const has=c=>PRE.has(s+ORD[c]);out.push(+SET.has(s));
    let n=0;for(let c=0;c<A;c++)if(has(c))n++;for(let k=0;k<n;k++)out.push(1);out.push(0);
    let last=-1;for(let k=0;k<n;k++){let c=last+1;for(;;c++){out.push(+has(c));if(has(c))break}G(s+ORD[c]);last=c}
  })('');
  return out;
}
const G={
  cnt:ORD=>cnt(W,ORD),
  twoV:(ORD,t)=>twoV(W,t),
  two:(ORD,t)=>two(W,t),
  eLast:ORD=>eLast(W,ORD),eFirst:ORD=>eLast(W,ORD,{first:1}),
  plain:ORD=>plain(W,ORD),plainS:ORD=>plain(W.slice().sort(),ORD),
  bmp:ORD=>bmp(W,ORD),bmpM:ORD=>bmp(W,ORD,{M:1}),bmpM2:ORD=>bmp(W,ORD,{M:2}),
  cls:(ORD,t)=>cls(W,ORD,+t.match(/l>(\d+)\|\|D`V`/)[1]+2),
  foldE:ORD=>foldE(W,ORD),
  foldEr:ORD=>foldE(W.map(rev),ORD),
  fwd:ORD=>trie(W,ORD,O),
  rev:ORD=>trie(W.map(rev),ORD,O),
};
function ordOf(tmpl){const m=tmpl.match(/Y=(["'])((?:\\.|(?!\1).)*)\1/)||tmpl.match(/(")([^"]{20,})"/);return m?m[2].replace(/\\(.)/g,"$1"):''}
function trace(tmpl,gen,ORD){
  tmpl=tmpl.replace(/\n$/,'');ORD=ORD||ordOf(tmpl);
  if(ORD.includes('!'))tmpl=tmpl.replace(/l([-<>=]+)\d+([?)])/g,(m,a,b)=>'l'+a+ORD.indexOf('!')+b);
  const bits=typeof gen=='function'?gen(ORD,tmpl):G[gen](ORD,tmpl);
  if(!DEC.test(tmpl))throw 'pattern not found';
  const traced=tmpl.replace(DEC,(m,o,a)=>o=="*"?"(b=!!T[I++],DV.push(0),Q.push("+a+"))":"(b=!!T[I++],DV.push(__d="+a+"),Q.push(1/__d))");
  const out=[],Q=[],DV=[];
  new Function("T","Q","DV","console","var I=0,__d;"+traced)(bits,Q,DV,{log:s=>{out.push(s)}});
  if(out.length!==W.length||new Set(out).size!==W.length||!out.every(w=>W.includes(w))||Q.length!==bits.length)throw 'trace output mismatch '+out.length+' '+Q.length+'/'+bits.length;
  let ideal=0;Q.forEach((p,j)=>ideal-=Math.log2(bits[j]?p:1-p));
  return {tmpl,bits,Q,DV,ideal7:ideal/7,code:Buffer.byteLength(tmpl)-4,total:ideal/7+Buffer.byteLength(tmpl)-4};
}
module.exports={TWOV,TWO,trieP,trace,W,G,trie,rev,ordOf,DEC};
