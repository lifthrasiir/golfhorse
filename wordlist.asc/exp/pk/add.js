// generate addition variants: node add.js base out-prefix  (candidates below; a* -> ^l group, b* -> plain group)
const fs=require('fs');const base=fs.readFileSync(process.argv[2],'utf8');const out=process.argv[3];
const n=+base.match(/j=(\d+);j--/)[1];
const F2='O.slice(-2).map(x=>x.slice(L,L+2))';const C={b_f2s2:F2+'+s.slice(-2)',b_f2s3:F2+'+s.slice(-3)',b_f3s:'O.slice(-3).map(x=>x.slice(L,L+2))+s.slice(-1)',b_f1s2:'O.slice(-1).map(x=>x.slice(L,L+2))+s.slice(-2)',
b_f2D:F2+'+D',b_f3s2:'O.slice(-3).map(x=>x.slice(L,L+3))+s.slice(-2)',b_f4:'O.slice(-4).map(x=>x.slice(L,L+1))+s.slice(-1)',a_f2s:F2+'+s.slice(-1)',
a_o3k:'s.slice(-3)+k',b_s1L:'D+L',b_o5:'s.slice(-5)+l',b_wl:'w+s.slice(-1)'};
for(const k in C){let t;
 if(k[0]=='a')t=base.replace("].map(c=>c+'^'+l)",","+C[k]+"].map(c=>c+'^'+l)");
 else t=base.replace("].map((c,j)=>A(j+c))",","+C[k]+"].map((c,j)=>A(j+c))");
 t=t.replace(/j=\d+;j--/g,'j='+(n+1)+';j--');if(t==base)throw k;fs.writeFileSync(out+k+'.tmpl.js',t);console.log(k);}
