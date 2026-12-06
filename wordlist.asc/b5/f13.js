const { addY } = require('./h.js');
const s1 = [['U[30]=U[0]+b;for(u=31;', 'U[31]=U[0]+b;for(u=32;'], ['1e-5&&31;', '1e-5&&32;']];
module.exports = {
  b4_yeb: [...s1, ...addY('[e&63,b]')],
  b4_yg63b: [...s1, ...addY('[g&63,b]')],
  b4_ynb: [[',n&63,', ',[n&63,b],']],
  b4_sk2: [['1e-5&&', '2e-5&&']],
  b4_sk05: [['1e-5&&', '5e-6&&']],
};
