// usage: node b4/inst.js tmpl-with-$N 'v0,v1,..' out — fills tune placeholders
const fs=require('fs');const [,,t,v,o]=process.argv;const V=v.split(',');fs.writeFileSync(o,fs.readFileSync(t,'utf8').replace(/\$(\d)/g,(m,i)=>V[i]));
