const { ctxN, addCtx, addY, addF, G } = require('./h.js');
const ctx1 = c => [...ctxN(51, 28, 50, 28), ...addCtx(c)];
const sel1 = ctxN(50, 29, 50, 28);
const Z = (d) => [['y=0,q=(yy,', 'y=0,Z=' + d + ',q=(yy,']];
module.exports = {
  mZye_b: [...Z("[l.get(s.slice(0,-1)+'y'),l.get(s.slice(0,-1)+'e')]"), ...ctx1('[Z,b]')],
  mZye_l: [...Z("[l.get(s.slice(0,-1)+'y'),l.get(s.slice(0,-1)+'e')]"), ...ctx1('[Z,l]')],
  mZye1_i: [...Z("[l.get(s.slice(0,-1)+'y')&1,l.get(s.slice(0,-1)+'e')&1]"), ...ctx1('[Z,i]')],
  mZye1_sF: [...Z("[l.get(s.slice(0,-1)+'y')&1,l.get(s.slice(0,-1)+'e')&1]"), ...sel1, ...addF('[Z,b]')],
  mZye63_sF: [...Z("[l.get(s.slice(0,-1)+'y')&63,l.get(s.slice(0,-1)+'e')&63]"), ...sel1, ...addF('[Z,b]')],
};
