const { ctxN, addY, addF, addCtx } = require('./h.js');
const s1 = ctxN(49, 31, 49, 30);
const R = (a, b) => [[a, b]];
module.exports = {
  b3_ynb: R(',n&63,', ',[n&63,b],'),
  b3_yeb: [...s1, ...addY('[e&63,b]')],
  b3_yyb: [...s1, ...addY('[y&63,b]')],
  b3_yfb: [...s1, ...addY('[f&63,b]')],
  b3_ydb: [...s1, ...addY('[d&63,b]')],
};
