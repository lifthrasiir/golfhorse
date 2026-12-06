const { ctxN, addCtx, addY, addF, G } = require('./h.js');
const ctx1 = c => [...ctxN(51, 28, 50, 28), ...addCtx(c)];
const ctx2 = (a, b) => [...ctxN(52, 28, 50, 28), ...addCtx(a, b)];
const Z = (d) => [['y=0,q=(yy,', 'y=0,Z=' + d + ',q=(yy,']];
const ZM = cs => Z(`[...'${cs}'].map(c=>l.get(s.slice(0,-1)+c))`);
module.exports = {
  mz_ye_b: [...ZM('ye'), ...ctx1('[Z,b]')],
  mz_e_b: [...ZM('e'), ...ctx1('[Z,b]')],
  mz_y_b: [...ZM('y'), ...ctx1('[Z,b]')],
  mz_yes_b: [...ZM('yes'), ...ctx1('[Z,b]')],
  mz_yea_b: [...ZM('yea'), ...ctx1('[Z,b]')],
  mz_ye_Z: [...ZM('ye'), ...ctx1('Z')],
  mz_ye_bU: [...ZM('ye'), ...ctx1('[Z,b,U]')],
  mz_ye2_b: [...Z(`[...'ye'].map(c=>l.get(s.slice(0,-2)+c))`), ...ctx1('[Z,l]')],
  mz_ye_b_pnb: [...ZM('ye'), ...ctx2('[Z,b]', '[p&63,n&63,b]')],
};
