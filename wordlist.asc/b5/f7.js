const { ctxN, addCtx, addY, addF, G } = require('./h.js');
const ctx1 = c => [...ctxN(51, 28, 50, 28), ...addCtx(c)];
const sel1 = ctxN(50, 29, 50, 28);
module.exports = {
  s_FkU: [...sel1, ...addF('[k,U]')],
  s_yx3b: [...sel1, ...addY('x.slice(-3)+b')],
  s_ye63: [...sel1, ...addY('e&63')],
  s_yp63b: [...sel1, ...addY('[p&63,b]')],
  c_ynU: ctx1('[y&63,n&63,U]'),
  c_yn: ctx1('[y,n]'),
};
