// morph: pass sibling 'y'/'e' masks from parent as F's 7th param Z
const { ctxN, addCtx } = require('./h.js');
const PH = "x+'20103330003543245444455225'[c])";
const mz = (nc0, ns, cs = "[l.get(s+'y'),l.get(s+'e')]") => [['F=(s,w,p,g,e,x,h=', 'F=(s,w,p,g,e,x,Z,h='], [PH, PH.slice(0, -1) + ',' + cs + ')'],
  ...ctxN(nc0 + 1, ns, nc0, ns), ...addCtx('[Z,b,U]')];
module.exports = { mz };
