// node ev.js P A sel feats(comma) [U] [a w0 lr]
const {decisions,column,cost}=require('./cm2.js');const {decisionsU}=require('./cm.js');const {F,S}=require('./pool.js');
const [P,A,sel,fs,U,a=.5,w0=.08,lr=1/400]=process.argv.slice(2);
const D=(U==='U'?decisionsU:decisions)([...P].map(Number),A);
console.log(D.length,(cost(D,fs.split(',').map(n=>column(D,F[n])),column(D,S[sel]),{a:+a,w0:+w0,lr:+eval(lr)})/7).toFixed(1));
