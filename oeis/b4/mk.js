// usage: node b4/mk.js variants.js label in.tmpl out.tmpl — applies one labelled variant (from a tv/tvi variants file) to a template
const fs=require('fs'),path=require('path');const [,,vf,lab,i,o]=process.argv;
let q=fs.readFileSync(i,'utf8');const v=require(path.resolve(vf)).find(x=>x[0]==lab);if(!v)throw 'no label';
for(const [a,b] of v[1]){if(q.split(a).length!==2)throw 'pattern '+a;q=q.replace(a,()=>b)}fs.writeFileSync(o,q);
