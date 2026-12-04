
const fs = require('fs');
const dir = fs.readdirSync('.').find(x => x.endsWith('.asc'));
const { unpack } = require(process.cwd() + '/' + dir + '/build/pack.js');
const orig = fs.readFileSync(dir + '/entry.js', 'utf8');
const mod = fs.readFileSync('/tmp/wl_entry_new.js', 'utf8');
const k1 = orig.indexOf('*/0;') + 4;
const k2 = mod.indexOf('*/0;') + 4;
console.log('Prefix identical:', orig.slice(0, k1) === mod.slice(0, k2), 'payload len:', Buffer.byteLength(orig.slice(0, k1)));
const u1 = unpack(orig.slice(k1));
const u2 = unpack(mod.slice(k2));
const oldS = 'h=h||((y=a.charCodeAt(i++))>>11?y%57344+297361:y+17),f=f*144+--h%144,h=h/144|0';
const newS = 'h=h/144|0||((y=a.charCodeAt(i++))>>11?y%57344+297361:y+17),f=f*144+--h%144';
console.log('Unpack diff is ONLY the h-update:', u1.replace(oldS, newS) === u2);

// Simulate BOTH digit readers across the ENTIRE 77,563-byte payload and verify 100% identical digit stream!
const a = orig.slice(orig.indexOf('_=>/*'), k1) + '0';
let i1 = 5, h1 = 0, i2 = 5, h2 = 0, count = 0;
while (i1 < a.length - 4) {
  let y;
  h1 = h1 || ((y = a.charCodeAt(i1++)) >> 11 ? y % 57344 + 297361 : y + 17);
  const d1 = --h1 % 144;
  h1 = h1 / 144 | 0;

  h2 = h2 / 144 | 0 || ((y = a.charCodeAt(i2++)) >> 11 ? y % 57344 + 297361 : y + 17);
  const d2 = --h2 % 144;

  if (d1 !== d2 || i1 !== i2) {
    throw new Error(`Mismatch at digit ${count}: d1=${d1} d2=${d2} i1=${i1} i2=${i2}`);
  }
  count++;
}
console.log(`ALL ${count} base-144 digits across the entire payload match 100% identically!`);
