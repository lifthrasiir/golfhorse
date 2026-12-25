const n=require('./nt.js');const al="_eayiuovnlksbcgdrhwtfqxpjzé'. -2m♀♂",f="3,-y,~l/8-A,~y,1,2";
const go=(tag,o,ed)=>{try{let s=n.tpl({al,f,h:"0",u:"c[+b]+=b||2/t",t:1,init:"2.6-!y,2",ms:4,gd:1,...o});if(ed){const z=s;s=ed(s);if(s==z)throw 'noedit'}const d=n.score(s,al),b=Buffer.byteLength(s)-4;console.log((b+d).toFixed(2),b,d.toFixed(2),tag)}catch(e){console.log('ERR',tag,(''+e).slice(0,50))}};
for(const u of ["c[+b]+=c[+!b]*=.98,b","c[+b]+=b||2/t,c[+!b]*=.98","c[+b]+=b||2/t,c[+!b]*=.95","c[+b]+=b||2/t,c[+!b]*=.99","c[+b]+=b||2/t,c[+!b]*=1.02","c[+b]=c[+b]*.99+(b||2/t)","c[+b]=c[+b]*.98+(b||2/t)"])go('u '+u,{u});
for(const e of ["t*=c[0]/c[1]","t*=(c[0]/c[1])**.95","t*=(c[0]/c[1])**1.05"])go(e,{},s=>e=="t*=c[0]/c[1]"?s+' ':s.replace("t*=c[0]/c[1]",e));
for(const e of ["X%++t<1","X%(t=t**.98+1)<1","X%(t=t**1.02+1)<1"])go(e,{},s=>e=="X%++t<1"?s+' ':s);
for(const x of ["3,-y,~l/8-A,~y,1,2,A/9+~l","3,-y,~l/8-A,~y,1,2,~A","3,-y,~l/8-A,~y,1,2,-y/9","3,-y,~l/8-A,~y,1,2,y","3,-y,~l/8-A,~y,1,2,~l","3,-y,~l/8-A,~y,1,2,5","3,-y,~l/8-A,1,2","3,-y,~l/8-A,~y,1","4,-y,~l/8-A,~y,1,2"])go('f '+x,{f:x});
