const { ctxN } = require('./h.js'); const { rmItem } = require('./ed.js');
const R = { Df1: rmItem('Df', 'b'), S22: rmItem('S', 'x.slice(-5)+b'), D2: rmItem('D', 'y0'), D1: rmItem('D', 'e0'), Df3: rmItem('Df', 'f&63') };
const P = (...ks) => [...ks.map(k => R[k]), ...ctxN(50 - ks.length, 28, 50, 28)];
module.exports = {
  p_Df1: P('Df1'), p_S22: P('S22'), p_2: P('Df1', 'S22'), p_3: P('Df1', 'S22', 'D2'), p_4: P('Df1', 'S22', 'D2', 'D1'), p_5: P('Df1', 'S22', 'D2', 'D1', 'Df3'),
};
