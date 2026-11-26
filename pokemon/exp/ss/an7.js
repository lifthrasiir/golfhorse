// coordinate descent over per-(kind,j) block depth/confidence bucketing -> lower bound for key structures
const {fit,info}=require('./an.js');const n=x=>x===''?-1:+x;
const kinds=['E','false',''],js=['0','1','2','3','dep'];
const DB=[L=>0,L=>L>2,L=>L>3,L=>L>5||L,L=>[L>2,L>5],L=>L>3||L,L=>L>7?8:L,L=>L>1,L=>[L>1,L>4]];
const choice={};for(const k of kinds)for(const j of js)choice[k+'|'+j]=[3,0];
const g=(k,L,j,a)=>{const jj=+j<0||j=='NaN'?'dep':j;const [d,c]=choice[k+'|'+jj];L=n(L);return [k,jj,DB[d](L),c&&a]};
let best=fit(g,{iters:200,passes:2}).total;console.log('start',best.toFixed(1));
for(let pass=0;pass<2;pass++)for(const key of Object.keys(choice)){const old=choice[key];
  for(let d=0;d<DB.length;d++)for(const c of [0,1]){if(d==old[0]&&c==old[1])continue;choice[key]=[d,c];const t=fit(g,{iters:200,passes:2}).total;if(t<best-.05){best=t;old[0]=d;old[1]=c;console.log(key,d,c,best.toFixed(1))}choice[key]=old}
  choice[key]=old}
console.log(JSON.stringify(choice));const r=fit(g);console.log('final',r.data.toFixed(1),r.nk,r.total.toFixed(1));
