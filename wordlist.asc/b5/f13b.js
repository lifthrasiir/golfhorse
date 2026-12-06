const { addY } = require('./h.js');
const s1 = [['U[30]=U[0]+b;for(u=31;', 'U[31]=U[0]+b;for(u=32;'], ['1e-5&&31;', '1e-5&&32;'], ['Float32Array(14e7)', 'Float32Array(15e7)']];
module.exports = {
  b4_yeb: [...s1, ...addY('[e&63,b]')],
  b4_yg63b: [...s1, ...addY('[g&63,b]')],
};
