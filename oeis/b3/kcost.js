// usage: node b3/kcost.js prog.js tmpl — model cost of the term-count arguments of S/T/F/L calls.
const fs=require('fs');const {trace}=require('../build/lib3.js');
const PROG=fs.readFileSync(process.argv[2],'utf8');const TR=trace(fs.readFileSync(process.argv[3],'utf8'),PROG);
const cc=[];for(let ii=0;ii<PROG.length;ii++){let sb=0;for(let kk=0;kk<7;kk++){const jj=ii*7+kk;sb-=Math.log2(TR.bits[jj]?TR.Q[jj]:1-TR.Q[jj])}cc.push(sb)}
const ci=PROG.indexOf('console.log(`');let tot=0,cnt=0;const ks=[];const re=/(^|\n)[STFL]\((\d+),/g;let mm;
while((mm=re.exec(PROG))&&mm.index<ci){const st=mm.index+mm[1].length+2;for(let ii=st;ii<st+mm[2].length+1;ii++)tot+=cc[ii];cnt++;ks.push(+mm[2])}
console.log('count args',cnt,'cost',(tot/8).toFixed(1),'B; per arg',(tot/cnt).toFixed(1),'bits (digits+comma)');
const so=[...ks].sort((a,b)=>a-b);console.log('distinct',new Set(ks).size,'range',so[0],so[so.length-1]);
