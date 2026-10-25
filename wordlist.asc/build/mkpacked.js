// usage: node build/mkpacked.js tmpl.js built.js packed.js out.js
// built.js = build.js output of tmpl.js (unpacked); packed.js = pack.js output for tmpl's code.
// Checks that packed.js expands to exactly the template's code, then swaps it in.
const fs = require('fs'); const { unpack } = require('./pack.js');
const [tmpl, built, packed] = process.argv.slice(2, 5).map(f => fs.readFileSync(f, 'utf8'));
const PRE = 'g=_=>/*DATA*/0;';
const t = tmpl.replace(/\n$/, '');
if (!t.startsWith(PRE)) throw 'template prefix';
const code = t.slice(PRE.length);
if (!built.endsWith('*/0;' + code)) throw 'built.js does not match template';
if (unpack(packed) !== code) throw 'packed code does not expand to the template code';
const out = built.slice(0, built.length - code.length) + packed;
fs.writeFileSync(process.argv[5], out);
console.error('code', code.length, '-> packed', Buffer.byteLength(packed), 'total', Buffer.byteLength(out));
