// cost by depth & type, using the dump keys: key "type,j,v<s,!s[j]" + we need depth: we use key of j=5 s-input? Instead rerun with a depth-logging template hack.
const fs=require('fs');const sb=require('../../build/sb.js');
let src=fs.readFileSync(process.argv[2],'utf8');const P=sb.parse(src);const D=sb.dump(P);
const r=sb.optimize(D,P,{full:1,passes:4,iters:300});const w=D.keys.map(k=>P.lev(r.levels[k]));
// depth trace: run oracle template with a hook recording s.length per decision
const t=src.replace(sb.RN,'0').replace(sb.WR,'(1)').replace(sb.DEC,'(DL.push([s.length,K%1]),b=!!T[I++])');
const DL=[];new Function('T','DL','console','var I=0;'+t)(P.bits,DL,{log(){}});
const tab={};D.rows.forEach((row,n)=>{let dot=P.bias;for(let i=0;i<row.length;i+=2)dot+=w[row[i]]*row[i+1];const c=(P.bits[n]?Math.log1p(Math.exp(-dot)):Math.log1p(Math.exp(dot)))/Math.LN2/7;
 const [d,ty]=DL[n];const k=(isNaN(ty)?'E':ty?'L':'M')+Math.min(d,8);tab[k]=tab[k]||[0,0];tab[k][0]+=c;tab[k][1]++});
for(const k of Object.keys(tab).sort())console.log(k,tab[k][0].toFixed(1),tab[k][1]);
