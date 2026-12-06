const { ctxN, addCtx, addY, addF, G } = require('./h.js');
const ctx1 = c => [...ctxN(51, 28, 50, 28), ...addCtx(c)];
const sel1 = ctxN(50, 29, 50, 28);
// dynamic ctx: add to D list (after y0)
const dctx1 = c => [...ctxN(51, 28, 50, 28), ['e0,y0,...[r,', 'e0,y0,' + c + ',...[r,']];
module.exports = {
  s_yq4: [...sel1, ...addY('[C,q(d),q(e),q(y)]')],
  s_Fq4: [...sel1, ...addF('[C,q(d),q(e),q(y)]')],
  s_Fq4h: [...sel1, ...addF('[C,q(d),q(e),q(y),Math.min(h,6)]')],
  s_yq3: [...sel1, ...addY('[C,q(d),q(e)]')],
  d_q4b: dctx1('[C,q(d),q(e),q(y),b]'),
  d_q4l: dctx1('[C,q(d),q(e),q(y),l]'),
};
