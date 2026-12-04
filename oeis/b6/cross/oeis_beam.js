const fs = require('fs');
const { pack } = require(process.cwd() + '/oeis/build/pack.js');
const P = fs.readFileSync('oeis/src/prog.js', 'utf8');
const tmpl = fs.readFileSync('oeis/entry.tmpl.js', 'utf8').trim();
const code = tmpl.slice(tmpl.indexOf('*/0;') + 4).replace(/LEN/g, P.length - 1);
const pc32 = pack(code, 32);
const pc128 = pack(code, 128);
console.log(`oeis pack.js: beam32=${pc32.length}, beam128=${pc128.length}`);
// Also test B=142 with oeis/build/pack.js
const codeB = code.replace('for(e=i=5,', 'for(e=i=5,B=142,').replace('e*=142)h=h/142|0||15+(g+0).charCodeAt(i++),X=X*142+--h%142', 'e*=B)h=h/B|0||15+(g+0).charCodeAt(i++),X=X*B+--h%B');
const pcB = pack(codeB, 64);
console.log(`oeis B=142 pack.js: beam64=${pcB.length}`);
