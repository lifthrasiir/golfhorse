// node mk.js name 'from' 'to' ['from' 'to'...]  -> writes name.tmpl.js from base and checks
const fs=require('fs'),cp=require('child_process');
let b=fs.readFileSync(__dirname+'/../base.tmpl.js','latin1').replace(/\r?\n$/,'');
const [n,...r]=process.argv.slice(2);
for(let k=0;k<r.length;k+=2){if(!b.includes(r[k]))throw 'missing '+r[k];b=b.split(r[k]).join(r[k+1]);}
fs.writeFileSync(__dirname+'/'+n+'.tmpl.js',b);
const o=cp.spawnSync(process.execPath,[__dirname+'/../check.js',__dirname+'/'+n+'.tmpl.js'],{encoding:'utf8'});
console.log(n,(o.stdout||'').split('\n')[0]);
