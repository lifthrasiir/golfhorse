const n=require('./nt.js');const al="_eayiuovknlsbcdgrwhftxpzéj'2-q .m♀♂";
for(const t of [1,2,3])for(const i of ["2.6-!y,2","2-!y,2","2,2.6-!y","2,2"]){let s=n.tpl({al,f:"3,-y,~l/9-A,~y,1,2",h:"0",u:"c[+b]+=b||2/t",t,init:i,ms:4});const a=n.score(s,al);
s=s.replace('&&!D(','&&D(');let e;const src=require('fs').readFileSync('nt.js','utf8').replace('ks.some(k=>k>q)','!ks.some(k=>k>q)');const m={exports:{}};new Function('require','module','exports',src.replace(/if\(require\.main[\s\S]*/,''))(require,m,m.exports);e=m.exports.score(s,al);console.log(t,i,a.toFixed(2),e.toFixed(2))}
