// node mkv.js in out  'from=>to' pairs separated by lines from stdin JSON array
const fs=require('fs');let t=fs.readFileSync(process.argv[2],'utf8');
for(const [a,b] of JSON.parse(fs.readFileSync(0,'utf8'))){if(!t.includes(a))throw 'missing '+a;t=t.split(a).join(b)}
fs.writeFileSync(process.argv[3],t);
