const { ctxN, addY, addF, addCtx } = require('./h.js'); const { mz } = require('./mz.js');
const s1 = ctxN(49, 31, 49, 30);
const P15 = [['Float32Array(14e7)', 'Float32Array(15e7)']];
module.exports = {
  b3_mz: mz(49, 30),
  b3_yg63b: [...s1, ...addY('[g&63,b]')],
  b3_ypb: [...P15, [',[p&63,b]].map(x=>yy+x)', ',[p,b]].map(x=>yy+x)']],
  b3_yp63l: [...P15, [',[p&63,b]].map(x=>yy+x)', ',[p&63,l]].map(x=>yy+x)']],
  b3_pnb: [...ctxN(50, 30, 49, 30), ...addCtx('[p&63,n&63,b]')],
};
