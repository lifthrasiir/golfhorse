module.exports = st => {
  const L = [];
  for (const inc of [1.5, 2, 3]) L.push(['inc1 ' + inc, { opt: { inc1: inc } }]);
  L.push(['upd (b-p)^3*4', { opt: { upd: '4*(b-p)**3' } }]);
  L.push(['upd (b-p)*|b-p|*2', { opt: { upd: '2*(b-p)*Math.abs(b-p)' } }]);
  L.push(['upd cbrt', { opt: { upd: '.5*Math.cbrt(b-p)' } }]);
  L.push(['upd sqrt', { opt: { upd: '.7*Math.sign(b-p)*Math.abs(b-p)**.5' } }]);
  L.push(['upd *(1+k)', { opt: { upd: '(b-p)*(1+d.k)/3' } }]);
  L.push(['upd *depth+1', { opt: { upd: '(b-p)*(1+d.s.length)/3' } }]);
  L.push(['sel depth', { opt: { sel: 'd.s.length' } }]);
  L.push(['sel !k+depth', { opt: { sel: '!d.k+d.s.length' } }]);
  return L;
};
