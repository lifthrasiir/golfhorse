const b6=require('../../build/build6.js'),fs=require('fs');
const P=b6.parse(fs.readFileSync(process.argv[2],'utf8')),D=b6.dump(P),o=b6.optimizeLevels(P,D);
const h=Array(P.N).fill(0);o.q.forEach(k=>h[k]++);console.log('levels',P.levels.map(x=>x.toFixed(3)).join(' '));console.log('hist',h.join(' '));
D.keys.forEach((k,i)=>console.log(k.padEnd(28),o.w[i].toFixed(3),P.levels[o.q[i]].toFixed(3)));
