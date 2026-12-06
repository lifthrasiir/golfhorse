const { ctxN } = require('./h.js'); const { rmItem } = require('./ed.js');
const R = { SU12: rmItem('SU', 'y.map(x=>x.slice(h,h+2))'), S16: rmItem('S', '[h-o,f.slice(0,3),M]'),
  S17: rmItem('S', '[M,t[o]]'), S21: rmItem('S', 'x.slice(-8)'), S19: rmItem('S', '[n,U]') };
const P = (...ks) => [...ks.map(k => R[k]), ...ctxN(49 - ks.length, 31, 49, 31)];
module.exports = { c5: P('SU12', 'S17', 'S19', 'S16', 'S21'), c3: P('SU12', 'S17', 'S19'), c4: P('SU12', 'S17', 'S19', 'S16') };
