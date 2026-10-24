const { famAt } = require('./h1.js');
const key = d => d.t + (d.t == 2 ? 'L' + d.l : d.t == 1 ? 'e' + d.e + (d.k > 0) : '');
const X = (process.env.X || '').split(',');
const s1 = d => d.wa.length ? d.p.slice(d.wa[0]) : '#' + d.p;
const s2 = d => d.wa.length > 1 ? d.p.slice(d.wa[1]) : '#' + d.p;
const C = {
  o0: d => '', o1: d => d.p.slice(-1), o2: d => d.p.slice(-2), o3: d => d.p.slice(-3), o4: d => d.p.slice(-4),
  o5: d => d.p.slice(-5), o6: d => d.p.slice(-6), o7: d => d.p.slice(-7), o9: d => d.p.slice(-9),
  o2l: d => d.p.slice(-2) + 'l' + d.last,
  s1l: d => s1(d) + 'l' + d.last, s1cl: d => d.p.slice(d.wa[0] - 1) + 'l' + d.last,
  s2l: d => s2(d) + 'l' + d.last, s1ccl: d => d.p.slice(d.wa[0] - 2) + 'l' + d.last, s1: d => s1(d),
  // extras
  o0l: d => 'l' + d.last, o1l: d => d.p.slice(-1) + 'l' + d.last, o3l: d => d.p.slice(-3) + 'l' + d.last,
  o4l: d => d.p.slice(-4) + 'l' + d.last, o6l: d => d.p.slice(-6) + 'l' + d.last,
  full: d => d.p + 'l' + d.last,
  len: d => d.p.length + 'l' + d.last + d.p.slice(-1),
  s1n: d => s1(d) + 'n' + (d.wa[0] | 0) + 'l' + d.last,
  s1k: d => s1(d) + 'k' + d.k,
  s2s1: d => s2(d) + '/' + s1(d).length + 'l' + d.last,
  nw: d => d.wa.length + 'l' + d.last + d.p.slice(-2),
  o12: d => d.p.slice(-3, -1) + 'l' + d.last,
  len2: d => d.p.length + 'l' + d.last, len3: d => d.p.length + 'l' + d.last + d.p.slice(-2),
  lens1: d => d.p.length + 'l' + d.last + '/' + s1(d).length,
  vc: d => d.p.slice(-6).replace(/[aeiou]/g, '0').replace(/[^0]/g, '1') + 'l' + d.last,
  vc2: d => d.p.slice(-4).replace(/[aeiou]/g, '0').replace(/[^0]/g, '1') + d.p.slice(-1) + 'l' + d.last,
  pw1: d => d.pw.slice(d.p.length, d.p.length + 2) + 'l' + d.last,
  pw2: d => d.pw.slice(d.p.length, d.p.length + 3) + d.p.slice(-2) + 'l' + d.last,
  pwl: d => (d.pw.length - d.p.length) + 'l' + d.last + d.p.slice(-1),
  wa0: d => (d.wa[0] | 0) + ',' + d.p.length + 'l' + d.last,
  pw3: d => d.pw.slice(d.p.length) + 'l' + d.last,
  pw4: d => d.pw.slice(d.p.length, d.p.length + 2) + s1(d) + 'l' + d.last,
  pw5: d => d.pw.slice(d.p.length, d.p.length + 1) + d.p.slice(-4) + 'l' + d.last,
  pwe: d => d.pw.slice(-3) + 'l' + d.last + d.p.slice(-1),
  o5l: d => d.p.slice(-5) + 'l' + d.last,
  s2c: d => d.p.slice(d.wa[1] - 1) + 'l' + d.last,
  s1len: d => s1(d) + 'n' + d.p.length,
  o2len: d => d.p.slice(-2) + 'n' + d.p.length,
  fam1: d => s1(d) + 'l' + d.last + '/' + famAt(d, d.p.slice(0, d.wa[0] | 0), 4).join(','),
  fam2: d => s1(d) + 'l' + d.last + '/' + famAt(d, d.p.slice(0, d.wa[0] | 0), 2).map(x => x.slice(0, 3)).join(','),
  fam3: d => 'l' + d.last + '/' + famAt(d, d.p, 3).join(','),
  fam4: d => s1(d) + 'l' + d.last + '/' + famAt(d, d.p.slice(0, d.wa[1] | 0), 3).join(','),
  s1c3l: d => d.p.slice(d.wa[0] - 3) + 'l' + d.last,
  o23: d => d.p.slice(-4, -2) + d.p.slice(-1),
};
const base = 'o0,o1,o2,o3,o4,o5,o6,o7,o9,o2l,s1l,s1cl,s2l,s1ccl,s1'.split(',');
const names = base.concat(X.filter(x => x && x[0] != '-')).filter(x => !X.includes('-' + x));
const AL = process.env.AL; const ctxs = names.map(n => AL ? d => key(d) + ':' + C[n](d) + '^' + d.last : d => key(d) + ':' + C[n](d));
const sels = [d => key(d), d => d.t + 'n' + Math.min(d.p.length, 12), d => d.t + 's' + Math.min(s1(d).length, 6), d => d.t + 'c' + d.p.slice(-1)];
const SX = (process.env.SX || '').split(',');
const SC = { kl: d => key(d) + 'l' + d.last, ko2: d => key(d) + d.p.slice(-2), ks1: d => key(d) + s1(d).slice(0, 3), kpw: d => key(d) + 'w' + d.pw.slice(d.p.length, d.p.length + 1),
  tl: d => d.t + 'l' + d.last, ko4: d => key(d) + d.p.slice(-4), kfam: d => key(d) + famAt(d, d.p, 1).join(), kwa: d => key(d) + 'a' + Math.min(d.p.length - (d.wa[0] | 0), 5) + d.p.slice(-1), kpw2: d => key(d) + 'w' + d.pw.slice(d.p.length, d.p.length + 2) + d.p.slice(-1), ko1: d => key(d) + d.p.slice(-1), ko3: d => key(d) + d.p.slice(-3), ko2l: d => key(d) + d.p.slice(-2) + 'l' + d.last, ks1l: d => key(d) + s1(d).slice(0, 2) + 'l' + d.last, kvc: d => key(d) + d.p.slice(-4).replace(/[aeiou]/g, '0').replace(/[^0]/g, '1'), kn: d => key(d) + 'n' + Math.min(d.p.length, 12), tk: d => d.t + 'k' + Math.min(d.k, 5) + 'e' + d.e };
for (const x of SX) if (x) sels.push(SC[x]);
const apms = [d => key(d), d => key(d) + d.p.slice(-1)];
module.exports = { ctxs, sels, apms, lr: 0.002 };
