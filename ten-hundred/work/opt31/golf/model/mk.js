// node mk.js name '["from","to"]' ... -> writes name.tmpl.js from base and runs check
const fs=require('fs'),cp=require('child_process'),p=require('path');
let t=fs.readFileSync(p.join(__dirname,'../base.tmpl.js'),'latin1').replace(/\r?\n$/,'');
const [name,...subs]=process.argv.slice(2);
for(const a of subs){const[x,y]=JSON.parse(a);if(!t.includes(x)){console.log(name,'missing',x);process.exit(1)}t=t.replace(x,()=>y);}
const f=p.join(__dirname,name+'.tmpl.js');fs.writeFileSync(f,t,'latin1');
const r=cp.spawnSync(process.execPath,[p.join(__dirname,'../check.js'),f],{encoding:'utf8'});
console.log(name,(r.stdout||'').split('\n')[0]);
