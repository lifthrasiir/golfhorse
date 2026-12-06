const { ctxN, addY, addF } = require('./h.js');
const s1 = ctxN(49, 30, 49, 29);
module.exports = {
  yp63b: [...s1, ...addY('[p&63,b]')],
  yp127b: [...s1, ...addY('[p&127,b]')],
  ypb: [...s1, ...addY('[p,b]')],
  yp63l: [...s1, ...addY('[p&63,l]')],
  yp31b: [...s1, ...addY('[p&31,b]')],
  yp63bk: [...s1, ...addY('[p&63,b,k]')],
  yg63b: [...s1, ...addY('[g&63,b]')],
  Fp63b: [...s1, ...addF('[p&63,b]')],
};
