const { ctxN, addCtx, addY, addF } = require('./h.js');
module.exports = {
  sel_vc5: [['u.c=xx.slice(-4)+b', 'u.c=xx.slice(-5)+b']],
  sel_vc6: [['u.c=xx.slice(-4)+b', 'u.c=xx.slice(-6)+b']],
  sel_vc3: [['u.c=xx.slice(-4)+b', 'u.c=xx.slice(-3)+b']],
  ctx_vc9: [['xx.slice(-8)+b]', 'xx.slice(-9)+b]']],
  ctx_vc7: [['xx.slice(-8)+b]', 'xx.slice(-7)+b]']],
  sel_y63: [...ctxN(50, 28), ...addY('y&63')],
  sel_Fy63U: [...ctxN(50, 28), ...addF('[y&63,U]')],
  sel_yh6b: [...ctxN(50, 28), ...addY('Math.min(h,6)+b')],
  ctx_yU: [...ctxN(51), ...addCtx('[y,U]')],
  ctx_yl: [...ctxN(51), ...addCtx('[y,l]')],
  ctx_pnb: [...ctxN(51), ...addCtx('[p&63,n&63,b]')],
  ctx_morph: [...ctxN(51), ...addCtx("[globalThis.l.get(s.slice(0,-1)+'y'),globalThis.l.get(s.slice(0,-1)+'e'),b]")],
  ctx_morph2: [...ctxN(51), ...addCtx("[globalThis.l.get(s.slice(0,-1)+'y')&1,globalThis.l.get(s.slice(0,-1)+'e')&1,globalThis.l.get(s.slice(0,-2)+'y')&1,globalThis.l.get(s.slice(0,-2)+'e')&1,i]")],
  sel_morph: [...ctxN(50, 28), ...addF("[globalThis.l.get(s.slice(0,-1)+'y')&1,globalThis.l.get(s.slice(0,-1)+'e')&1,globalThis.l.get(s.slice(0,-2)+'y')&1,globalThis.l.get(s.slice(0,-2)+'e')&1,b]")],
};
