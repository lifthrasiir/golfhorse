// helpers for variant definitions against v13-shaped templates
const SL = "].map((c,j)=>A(j+'^'+c))";           // end of static ctx list
const YL = '].map(x=>yy+x)';                      // end of yy selector list
const FL = '].map(x=>F+x)';                       // end of F selector list
function ctxN(nc, ns = 27, nc0 = 50, ns0 = 27) { // edits to go from nc0 ctx to nc ctx, ns0 sel to ns sel
  const e = [];
  if (nc !== nc0) {
    e.push([`for(u=${nc0};u--;)`, `for(u=${nc};u--;)`], [`Float32Array(${2*nc0+1})`, `Float32Array(${2*nc+1})`], t => t.replace(`q[${2*nc0}]=`, `q[${2*nc}]=`),
      [`ALL:j=${2*nc0+1};j--;`, `j=${2*nc+1};j--;`], [`r+=${2*nc0+2}`, `r+=${2*nc+2}`], [`ALL:p[s+${2*nc0+1}]`, `p[s+${2*nc+1}]`],
      [`for(u=${2*nc0};u--;)n[`, `for(u=${2*nc};u--;)n[`]);
    if (nc > 50) e.push(['Float32Array(14e7)', 'Float32Array(15e7)']);
  }
  if (ns !== ns0) e.push([`U[${ns0-1}]=U[0]+b;for(u=${ns0};`, `U[${ns-1}]=U[0]+b;for(u=${ns};`], [`for(u=${ns0};u--;)for(s=w[u],`, `for(u=${ns};u--;)for(s=w[u],`]);
  return e;
}
const addCtx = (...c) => [[SL, ',' + c.join(',') + SL]];
const addY = (...c) => [[YL, ',' + c.join(',') + YL]];
const addF = (...c) => [[FL, ',' + c.join(',') + FL]];
const G = s => s.replace(/l\.get\(/g, 'globalThis.l.get(');
module.exports = { SL, YL, FL, ctxN, addCtx, addY, addF, G };
