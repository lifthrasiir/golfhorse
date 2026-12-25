const n=require('./nt.js');const [,,al,f,ms]=process.argv;const N={};
const go=(tag,o,ed)=>{try{let s=n.tpl({al,f,h:"0",u:"c[+b]+=b||2/t",t:1,init:"2.6-!y,2",ms:4,gd:1,...o});if(ed){const z=s;s=ed(s);if(s==z)throw 'noedit'}const d=n.score(s,al),b=Buffer.byteLength(s)-4;console.log((b+d).toFixed(2),b,d.toFixed(2),tag)}catch(e){console.log('ERR',tag,(''+e).slice(0,50))}};
go('base',{});
for(const i of ["2.6-!y,2","2.5-!y,2","2.4-!y,2","2.7-!y,2","3-!y,2","9/4,2+!y","2,2+!y","2,2|!y","y?2.6:1,2","2.4,2+!y","5/2-!y,2"])go('init '+i,{init:i});
for(const g of ["j>=y||","j>y+1||","j>y&&j||"])go('guard '+g,{},s=>s.replace('j>y||',g));
for(const c of ["l<7^A%2*2","2*A&2|l<7","3*A%9^l<6","3*A%9^l<8","3*A%27^l<7","A*3&7^l<7","5*A%9^l<7"])go('cls '+c,{cls:c});
for(const k of ["[H.slice(y-j),s,j]","[H.slice(y-j)]+s+j"])go('key '+k,{},s=>s.replace('$.slice(y-j)+s+j',k.replace('H','$')));
