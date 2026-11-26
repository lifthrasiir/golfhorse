// score helpers: S(tmpl) -> {d:data ideal7, c:code, t:total}; R(base, [[from,to]..])
const {trace}=require('./lib2.js');
function S(t){try{const r=trace(t);return {d:r.ideal7,c:r.code,t:r.total}}catch(e){return {d:NaN,c:NaN,t:NaN,err:e+''}}}
function A(base,reps){let t=base;for(const [x,y] of reps){if(!t.includes(x))throw 'MISSING '+x;t=t.split(x).join(y)}return t}
const f=r=>r.d.toFixed(1)+' '+r.c+' '+r.t.toFixed(1);
module.exports={S,A,f};
