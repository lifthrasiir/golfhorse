// runs best.js in a bare vm context with only console.log; compares the word multiset
const vm=require('vm'),fs=require('fs');const o=[];vm.runInNewContext(fs.readFileSync(__dirname+'/../best.js','utf8'),{console:{log:x=>o.push(x)}});const w=fs.readFileSync(__dirname+'/../pokemon.txt','utf8').trim().split('\n');console.log(o.length,o.sort().join()===w.sort().join());
