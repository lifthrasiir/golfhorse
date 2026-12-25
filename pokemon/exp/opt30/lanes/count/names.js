const S={};const add=(n,o)=>{S[n]=Object.getOwnPropertyNames(o)};
add('Array',Array.prototype);add('String',String.prototype);add('Math',Math);add('Date',Date.prototype);add('Object',Object);add('ObjP',Object.prototype);add('Reflect',Reflect);add('global',globalThis_());function globalThis_(){return Function('return this')()}
S.global=S.global.filter(x=>!/^(process|Buffer|GLOBAL|root|set|clear|console|global$)/.test(x));
const fs=require('fs');const sp=a=>[...new Set(a.join(' ').replace(/([A-Z])/g,' $1').toLowerCase().split(/[^a-z]+/).filter(x=>x.length>1))];
for(const n in S)fs.writeFileSync('x/'+n,sp(S[n]).join('\n')+'\n');fs.writeFileSync('x/all',sp([].concat(...Object.values(S))).join('\n')+'\n');
fs.writeFileSync('x/rawg',[...new Set(S.global.map(x=>x.toLowerCase().replace(/[^a-z]/g,'')))].join('\n')+'\n');
