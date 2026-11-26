// node mkn.js feats.json out.tmpl.js : old template + no-c flag ([,c][d[0]]), noc features stored as v+243
const fs = require('fs'); const F = JSON.parse(fs.readFileSync(process.argv[2]));
let t = fs.readFileSync(__dirname + '/../../entry.tmpl.js', 'utf8');
const s = F.map(([v, a]) => String.fromCharCode(a == 'noc' ? v + 243 : v)).join('');
t = t.replace('+c+[,q,k]', '+[,c][d[0]]+[,q,k]').replace(/T=\[\.\.\."([^"]*)"\]/, () => 'T=[..."' + s + '"]');
if (process.env.Y) t = t.replace(/Y="[a-z]+"/, 'Y="' + process.env.Y + '"');
fs.writeFileSync(process.argv[3], t);
const { trace } = require('../../build/lib.js'); const r = trace(t);
console.log((r.ideal / Math.log2(141)).toFixed(1), r.code, (r.ideal / Math.log2(141) + r.code).toFixed(1));
