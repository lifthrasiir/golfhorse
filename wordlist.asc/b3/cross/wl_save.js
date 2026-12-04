const fs = require('fs');
const dir = fs.readdirSync('.').find(x => x.endsWith('.asc'));
const { unpack } = require(process.cwd() + '/' + dir + '/build/pack.js');

// Verify b+=b+!o[l] === b=b*2+!o[l] for all 128 7-bit combinations
for (let m = 0; m < 128; m++) {
  let b1 = 0, b2 = 0;
  for (let u = 6; u >= 0; u--) {
    const bit = (m >> u) & 1;
    b1 = b1 * 2 + !bit;
    b2 += b2 + !bit;
  }
  if (b1 !== b2) throw new Error('b mismatch at ' + m);
}

const orig = fs.readFileSync(dir + '/entry.js');
const k = orig.indexOf('*/0;') + 4;
const p2 = fs.readFileSync('/tmp/wl_new2_packed.js');
const expected = fs.readFileSync('/tmp/wl_new2.js', 'utf8');
const unpacked = unpack(p2.toString('utf8'));
if (unpacked !== expected) throw new Error('UNPACK MISMATCH!');
const out = Buffer.concat([orig.subarray(0, k), p2]);
fs.writeFileSync(dir + '/entry.js', out);
const tmpl = fs.readFileSync(dir + '/entry.tmpl.js', 'utf8');
const tmpl2 = tmpl
  .replace('h=h||((y=a.charCodeAt(i++))>>11?y%57344+297361:y+17),f=f*144+--h%144,h=h/144|0',
           'h=h/144|0||((y=a.charCodeAt(i++))>>11?y%57344+297361:y+17),f=f*144+--h%144')
  .replace('if(u<7)b=b*2+!o[l]', 'if(u<7)b+=b+!o[l]');
fs.writeFileSync(dir + '/entry.tmpl.js', tmpl2);
console.log(`Saved ${dir}/entry.js: ${orig.length} -> ${out.length} B (diff ${out.length - orig.length}), unpack verified!`);
