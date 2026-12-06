const { ctxN } = require('./h.js'); const { rmItem } = require('./ed.js');
const R = { SU12: rmItem('SU', 'y.map(x=>x.slice(h,h+2))'), Df2: rmItem('Df', '[r,Math.min(h-M.length,6)]'), S16: rmItem('S', '[h-o,f.slice(0,3),M]'),
  S17: rmItem('S', '[M,t[o]]'), S21: rmItem('S', 'x.slice(-8)'), S19: rmItem('S', '[n,U]') };
const P = (...ks) => [...ks.map(k => R[k]), ...ctxN(49 - ks.length, 31, 49, 31)];
module.exports = { r_SU12: P('SU12'), r_Df2: P('Df2'), r_S16: P('S16'), r_S17: P('S17'), r_S21: P('S21'), r_S19: P('S19') };
