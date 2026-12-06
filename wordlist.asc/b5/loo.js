// usage: node b5/loo.js base.tmpl.js prefix  -> writes b5/v/<prefix>_<list>_<i>.tmpl.js with item replaced by 0
const fs = require('fs'), path = require('path');
const t = fs.readFileSync(process.argv[2], 'utf8').replace(/\n$/, '');
const pre = process.argv[3] || 'loo';
function items(open) { // open: index of '[' ; returns [[s,e],...] top-level items
  const r = []; let dep = 0, st = open + 1, q = null;
  for (let i = open; i < t.length; i++) {
    const ch = t[i];
    if (q) { if (ch === q) q = null; continue; }
    if (ch === "'" ) { q = ch; continue; }
    if ('([{'.includes(ch)) { dep++; continue; }
    if (')]}'.includes(ch)) { dep--; if (dep === 0) { r.push([st, i]); return r; } continue; }
    if (ch === ',' && dep === 1) { r.push([st, i]); st = i + 1; }
  }
  throw 'unbalanced';
}
const lists = {
  S: t.indexOf('u=[b,l,m') + 2,
  SU: t.indexOf('...[i=s.slice(w[0])') + 3,
  Sx: t.indexOf('...[p,n,g,e,') + 3,
  D: t.indexOf('[...u,...[') + 9,
  Df: t.indexOf('...[r,b,[r,') + 3,
  F: t.indexOf('[...[Math.min(h,9)') + 4,
  Y: t.indexOf('...[l,i.slice(0,3)+U') + 3,
};
const out = [];
for (const [nm, ix] of Object.entries(lists)) {
  if (ix < 3) throw 'list not found ' + nm;
  items(ix).forEach(([s, e], i) => {
    const it = t.slice(s, e);
    if (it.startsWith('...') || /^[a-z]=/.test(it)) return;
    const name = `${pre}_${nm}_${i}`;
    fs.writeFileSync(path.join(__dirname, 'v', name + '.tmpl.js'), t.slice(0, s) + '0' + t.slice(e));
    out.push(name + '\t' + it);
  });
}
console.log(out.join('\n'));
