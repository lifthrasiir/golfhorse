// node sub.js in.tmpl out.tmpl 'from' 'to' ... : literal replacements, then trace
const fs = require('fs'); const a = process.argv.slice(2); let t = fs.readFileSync(a[0], 'utf8');
for (let i = 2; i < a.length; i += 2) { if (!t.includes(a[i])) throw 'missing: ' + a[i]; t = t.replace(a[i], () => a[i + 1]); }
fs.writeFileSync(a[1], t);
const { trace } = require('../../build/lib.js'); const r = trace(t);
console.log((r.ideal / Math.log2(141)).toFixed(1), r.code, (r.ideal / Math.log2(141) + r.code).toFixed(1));
