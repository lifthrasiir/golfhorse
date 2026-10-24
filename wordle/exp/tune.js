// Coordinate descent over (inc, pri, lr, w0) in the harness for a feature list. node tune.js feats
const {decisions,column,cost}=require('./cm2.js');const {F}=require('./pool.js');const {setClasses}=require('./cm.js');
setClasses('aeiouy');
const D=decisions([0,1,2,3,4],'eaoiuysrltndcpmhgbkfwvzjxq');
const fs=process.argv[2].split(',').map(n=>column(D,F[n]));
const s0=column(D,st=>st.d+''+Math.min(st.k,2));
const ev=p=>cost(D,fs,s0,{a:1/p.inc,a1:p.pri/p.inc,lr:1/p.lr,w0:p.w0})/7;
let P={inc:4,pri:.32,lr:500,w0:.05},best=ev(P);console.log(best.toFixed(1),P);
const steps={inc:[1,.5],pri:[.04,.02],lr:[50,25],w0:[.01,.005]};
for(let it=0;it<2;it++)for(const k of Object.keys(P))for(const st of steps[k]){
  for(let dir of [1,-1]){for(;;){const Q={...P,[k]:+(P[k]+dir*st).toFixed(4)};const c=ev(Q);if(c<best-.05){best=c;P=Q;console.log(best.toFixed(1),JSON.stringify(P))}else break}}}
console.log('final',best.toFixed(1),JSON.stringify(P));
