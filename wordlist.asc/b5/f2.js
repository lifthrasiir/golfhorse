const { ctxN, addCtx, addY, addF } = require('./h.js');
const Y3 = [['dd,o,a,y=0,q=', 'dd,o,a,y=0,Y,q='], ['y|=F(', 'y|=Y=F('], ['y0=[q(y),', 'y0=[y&&q(Y)+q(y),']];
const E3 = [['F=(s,w,p,g,e,x,h=', 'F=(s,w,p,g,e,x,P,h='], ['dd,o,a,y=0,q=', 'dd,o,a,y=0,Y,q='], ['y|=F(', 'y|=Y=F('],
  ["x+'20103330003543245444455225'[c])", "x+'20103330003543245444455225'[c],Y)"], ['e0=[q(e),', 'e0=[e&&q(P)+q(e),']];
module.exports = {
  y3: Y3,
  e3: E3,
  e3root: [...E3, ["[b.search(y)])", "[b.search(y)],u)"]],
  sel_morph1: [...ctxN(50, 28), ...addF("[globalThis.l.get(s.slice(0,-1)+'y')&1,globalThis.l.get(s.slice(0,-1)+'e')&1,b]")],
  ctx_dbl: [...ctxN(51), ...addCtx("[s[h-1]==s[h-2]&p,s[h-2]==s[h-3]&g&1,l]")],
};
