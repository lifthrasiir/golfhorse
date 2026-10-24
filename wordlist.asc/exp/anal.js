process.env.ORD='seiarntolcdugpmhbyfvkwzxjq';
const {D,ORD}=require('./h1.js');
const C=new Float32Array(require('fs').readFileSync('cost.bin').buffer.slice(0));
// attribute decision cost to the next word output: word is output at E=1 or leaf.
const words=[];let acc=0,detail=[];
for(let i=0;i<D.length;i++){const d=D[i];acc+=C[i];detail.push((d.t==2?ORD[d.l]:'EM'[d.t])+d.b+':'+C[i].toFixed(1));
 if(d.t==0&&d.b==1){words.push([d.p,acc,detail.join(' ')]);acc=0;detail=[]}}
const tot=words.reduce((a,b)=>a+b[1],0);console.log('words',words.length,'avg bits',(tot/words.length).toFixed(2));
// histogram
const hb={};for(const w of words){const k=Math.min(30,Math.floor(w[1]/2)*2);hb[k]=(hb[k]||0)+w[1]}
console.log(Object.entries(hb).map(([k,v])=>k+':'+(v/8|0)).join(' '));
// sample of words with costs
for(let i=50000;i<50060;i++)console.log(words[i][0].padEnd(20),words[i][1].toFixed(1));
