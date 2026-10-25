// node sweep_rename.js — rename single-letter identifiers in entry's unpacked code to free letters; RegPack each; greedy combine.
const fs=require('fs');const {pack}=require('./build/pack.js');
const e=fs.readFileSync('entry.js','latin1');const k=e.indexOf('*/0;')+4;
const code=new Function('with(this){'+e.slice(k).replace(/eval\((\w)\)$/,'return $1')+'}').call({});
// protect literals
const lits=[];const prot=c=>c.replace(/\/\\w\/g|\/0\*\\D\?0\*\$\/|\/\\w\*\$\/|'[^']*'|String\.fromCharCode|\.\w+/g,m=>'\u0001'+(lits.push(m)-1)+'\u0002');
const unprot=c=>c.replace(/\u0001(\d+)\u0002/g,(m,i)=>lits[i]);
const P=prot(code);
const ids=[...new Set(P.match(/(?<![\w$\u0001\d])[A-Za-z](?![\w$])/g))].filter(x=>x!='g');
const free=[...'abcdefhijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ'].filter(x=>!ids.includes(x)&&!/[EIJ]/.test(''));
console.error('ids',ids.join(''),'free',free.join(''));
const ren=(c,a,b)=>c.replace(new RegExp('(?<![\\w$\\u0001\\d])'+a+'(?![\\w$])','g'),b);
const check=c=>{const u=unprot(c);return u};
let cur=P,curp=pack(code).length;console.log('base',curp);
let improved=true;
while(improved){improved=false;let best=null;
 const idsNow=[...new Set(cur.match(/(?<![\w$\u0001\d])[A-Za-z](?![\w$])/g))].filter(x=>x!='g');
 const freeNow=[...'abcdefhijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ'].filter(x=>!idsNow.includes(x));
 for(const a of idsNow)for(const b of freeNow){const c=ren(cur,a,b);const p=pack(unprot(c)).length;if(p<curp&&(!best||p<best[0]))best=[p,a,b,c]}
 if(best){curp=best[0];cur=best[3];improved=true;console.log('ren',best[1],'->',best[2],curp)}}
fs.writeFileSync(process.argv[2],unprot(cur));console.log('final',curp);
