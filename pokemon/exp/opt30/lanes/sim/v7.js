// run entry in a bare vm context with only console.log, under V8 7.0
const fs=require('fs'),vm=require('vm');const src=fs.readFileSync(process.argv[2],'utf8');const o=[];const t=Date.now();
vm.runInNewContext(src,{console:{log:x=>{o.push(...(x+'').toLowerCase().split('\n'))}}});
const w=fs.readFileSync('/home/user/entry2/pokemon/pokemon.txt','utf8').split('\n').filter(x=>x);
const ok=o.length==w.length&&new Set(o).size==o.length&&w.every(x=>o.includes(x));console.log(process.versions.v8,ok?'OK':'BAD',o.length,Buffer.byteLength(src)+'B',(Date.now()-t)+'ms',Buffer.from(src).equals(fs.readFileSync(process.argv[2]))?'utf8 ok':'utf8 BAD');
