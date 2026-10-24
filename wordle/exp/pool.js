// Candidate feature pool and selectors, by name.  st = {w,d,p,c,k,prev,b}
const { L, vc } = require('./cm.js');
const I = [0, 1, 2, 3, 4];
const lets = (st, m) => I.filter(i => m >> i & 1).map(i => L(st, i)).join('');
const vcs = (st, m) => I.filter(i => m >> i & 1).map(i => vc(st.w[i])).join('');
const F = {};
for (let m = 0; m < 32; m++) {
  F['m' + m] = st => (st.t||"")+lets(st, m) + st.p + st.c;
  if (m) F['v' + m] = st => (st.t||"")+vcs(st, m) + st.p + st.c;
  if (m) F['vk' + m] = st => (st.t||"")+vcs(st, m) + st.p + st.c + Math.min(st.k, 3);
  if (m) F['mk' + m] = st => (st.t||"")+lets(st, m) + st.p + st.c + Math.min(st.k, 3);
  if (m) F['mq' + m] = st => (st.t||"")+lets(st, m) + st.p + st.c + st.prev;
}
// mixed: exact letters at m, vc at n
for (let m = 1; m < 32; m++) for (let n = 1; n < 32; n++) if (!(m & n) && (m | n) != 31)
  F['x' + m + '_' + n] = st => (st.t||"")+lets(st, m) + vcs(st, n) + st.p + st.c;
F.k = st => (st.t||"")+st.p + st.c + st.k;
F.kq = st => (st.t||"")+st.p + st.c + st.k + st.prev;
F.q = st => (st.t||"")+st.p + st.c + st.prev;
F.qv = st => (st.t||"")+st.p + st.c + vc(st.prev);

const S = {
  d: st => '' + st.d,
  dk: st => st.d + '' + Math.min(st.k, 4),
  dc: st => st.d + st.c,
  dvc: st => st.d + vc(st.c),
  dkvc: st => st.d + '' + Math.min(st.k, 4) + vc(st.c),
  dk8: st => st.d + '' + Math.min(st.k, 8),
  pk: st => st.p + '' + Math.min(st.k, 4),
  dk2: st => st.d + '' + Math.min(st.k, 2),
};
module.exports = { F, S };
F.set = st => st.p + st.c + st.kids;
F.set4 = st => st.p + st.c + st.kids.slice(0, 4);
F.setv = st => st.p + st.c + [...st.kids].map(vc).join('');
F.set2 = st => st.p + st.c + st.kids.slice(-2);
F.setm8 = st => lets(st, 8) + st.p + st.c + st.kids;
F.setm12 = st => lets(st, 12) + st.p + st.c + st.kids;
// decoder-friendly family: g<m>_<n>[k|q|kq]: exact letters at mask m, class at mask n (positions 0-3), + d + c
const G = {};
for (let m = 0; m < 16; m++) for (let n = 0; n < 16; n++) if (!(m & n))
  for (const f of ['', 'k', 'q']) {
    if (f == 'q' && (m | n) == 15) continue;
    G['g' + m + '_' + n + f] = st => lets(st, m) + '|' + vcs(st, n) + st.d + st.c + (f == 'k' ? Math.min(st.k, 3) : f == 'q' ? st.prev : '');
  }
Object.assign(F, G);
module.exports.G = G;
