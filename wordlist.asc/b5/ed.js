// list-item editing helpers: lists identified by a unique anchor string whose last char is '['
function items(t, open) {
  const r = []; let dep = 0, st = open + 1, q = null;
  for (let i = open; i < t.length; i++) {
    const ch = t[i];
    if (q) { if (ch === q) q = null; continue; }
    if (ch === "'") { q = ch; continue; }
    if ('([{'.includes(ch)) { dep++; continue; }
    if (')]}'.includes(ch)) { dep--; if (dep === 0) { r.push([st, i]); return r; } continue; }
    if (ch === ',' && dep === 1) { r.push([st, i]); st = i + 1; }
  }
  throw 'unbalanced';
}
const ANCH = { S: ['u=[b,', 2], SU: ['...[i=s.slice(w[0])', 3], Sx: ['...[p,n,g,e,', 3], D: ['[...u,...[', 9], Df: ['...[r,', 3], F: ['[...[Math.min(h,9)', 4], Y: ['...[l,i.slice(0,3)+U', 3] };
function open(t, L) { const [a, o] = ANCH[L]; const ix = t.indexOf(a); if (ix < 0 || t.indexOf(a, ix + 1) >= 0) throw 'anchor ' + L; if (t[ix + o] !== '[') throw 'bad off ' + L; return ix + o; }
// remove items given as list of exact item texts in list L
const rmItem = (L, txt) => t => {
  const it = items(t, open(t, L)); const k = it.findIndex(([s, e]) => t.slice(s, e) === txt);
  if (k < 0) throw 'item not found ' + L + ':' + txt;
  const [s, e] = it[k];
  return k === it.length - 1 ? t.slice(0, s - 1) + t.slice(e) : t.slice(0, s) + t.slice(e + 1);
};
module.exports = { items, open, rmItem };
