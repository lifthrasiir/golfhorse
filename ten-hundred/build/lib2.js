// Trace mode for pokemon-style templates (any renorm placement). Options detected from template.
const {bits:mk,W}=require('../exp/bits2.js');
const DEC=/R=\(b=X<\(y=R([*/])(p|\(p=[^|]*\)|\+\+t|\(1\+t\))\|0\)\)\?y:\(X-=y,R-y\)/;
const cache={};
function trace(tmpl){
  tmpl=tmpl.replace(/\n$/,'');
  const ORD=tmpl.match(/(["'])([a-z]{26})\1/)[2];
  const o={forceM:!/l<0>e|l<0&&1>/.test(tmpl),lastAsk:!/\+\+l<25/.test(tmpl)};
  const key=ORD+JSON.stringify(o);const bits=cache[key]||(cache[key]=mk(ORD,o));
  if(!DEC.test(tmpl))throw 'pattern not found';
  const traced=tmpl.replace(DEC,(m,o,a)=>o=="*"?"(b=!!T[I++],DV.push(0),Q.push("+a+"))":"(b=!!T[I++],DV.push(__d="+a+"),Q.push(1/__d))");
  const out=[],Q=[],DV=[];
  new Function("T","Q","DV","console","var I=0,__d;"+traced)(bits,Q,DV,{log:s=>{out.push(s)}});
  if(out.length!==W.length||new Set(out).size!==W.length||!out.every(w=>W.includes(w))||Q.length!==bits.length)throw 'trace output mismatch '+out.length+' '+Q.length+'/'+bits.length;
  let ideal=0;Q.forEach((p,j)=>ideal-=Math.log2(bits[j]?p:1-p));
  return {tmpl,bits,Q,DV,ideal7:ideal/7,code:Buffer.byteLength(tmpl)-4,total:ideal/7+Buffer.byteLength(tmpl)-4};
}
module.exports={trace,W,DEC};
