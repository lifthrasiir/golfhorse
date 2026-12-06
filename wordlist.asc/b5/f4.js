const { ctxN, addCtx, addY, addF, G } = require('./h.js');
module.exports = {
  cap30: [['++o[l]+.18)', 'Math.min(++o[l],30)+.18)']],
  cap80: [['++o[l]+.18)', 'Math.min(++o[l],80)+.18)']],
  cap160: [['++o[l]+.18)', 'Math.min(++o[l],160)+.18)']],
  g4h: [[',m=g.charCodeAt(1),v=g.charCodeAt(0))', ',m,v)'], ['s=Math.imul(Math.imul(C[u]^m,16777619)^v,16777619)', 's=A(g,C[u])'],
        ['Math.imul(u+(k[l]&63)*99^v,16777619)>>>4', 'A(g,u+(k[l]&63)*99)>>>4']],
  hist31: [['(k[l]&63)*99', '(k[l]&31)*99']],
  hist127: [['(k[l]&63)*99', '(k[l]&127)*99']],
};
