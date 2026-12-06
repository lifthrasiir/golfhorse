// usage: node b5/gen.js base.tmpl.js variants.js [only-names...] -> writes b5/v/<name>.tmpl.js
// variants.js: module.exports = { name: [edit,...] }; edit = [from,to] (exactly once; 'ALL:'from = all) or t=>t'
const fs = require('fs'), path = require('path');
const base = fs.readFileSync(process.argv[2], 'utf8').replace(/\n$/, '');
const V = require(path.resolve(process.argv[3]));
const only = process.argv.slice(4);
for (const [name, edits] of Object.entries(V)) {
  if (only.length && !only.includes(name)) continue;
  let t = base;
  for (const ed of edits) {
    if (typeof ed === 'function') { t = ed(t); continue; }
    let [a, b] = ed;
    if (a.startsWith('ALL:')) { a = a.slice(4); if (!t.includes(a)) throw name + ': missing ' + a; t = t.split(a).join(b); continue; }
    const n = t.split(a).length - 1;
    if (n !== 1) throw name + ': ' + n + ' occurrences of ' + a;
    t = t.replace(a, () => b);
  }
  const f = path.join(__dirname, 'v', name + '.tmpl.js');
  fs.writeFileSync(f, t);
  console.log(f);
}
