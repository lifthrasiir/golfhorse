const { ctxN, addCtx, addY, addF, G } = require('./h.js');
const FY = ',[y&63,U]].map(x=>F+x)';
const ctx1 = c => [...ctxN(51, 28, 50, 28), ...addCtx(c)];
const sel1 = ctxN(50, 29, 50, 28);
module.exports = {
  b1: [],
  fy_full: [[FY, ',[y,U]].map(x=>F+x)']],
  fy_127: [[FY, ',[y&127,U]].map(x=>F+x)']],
  fy_31: [[FY, ',[y&31,U]].map(x=>F+x)']],
  fy_63h: [[FY, ',[y&63,Math.min(h,6)]].map(x=>F+x)']],
  fy_63k: [[FY, ',[y&63,k]].map(x=>F+x)']],
  fy_y0U: [[FY, ',[y0,U]].map(x=>F+x)']],
  b1_ysel: [...sel1, ...addY('y&63')],
  b1_ysel_U: [...sel1, ...addY('[y&63,U]')],
  b1_pnb: ctx1('[p&63,n&63,b]'),
  b1_morph: ctx1(G("[l.get(s.slice(0,-1)+'y'),l.get(s.slice(0,-1)+'e'),b]")),
  b1_morph2: ctx1(G("[l.get(s.slice(0,-1)+'y')&1,l.get(s.slice(0,-1)+'e')&1,l.get(s.slice(0,-2)+'y')&1,l.get(s.slice(0,-2)+'e')&1,i]")),
  b1_ctx_yU: ctx1('[y,U]'),
  b1_ctx_y63l: ctx1('[y&63,l]'),
};
