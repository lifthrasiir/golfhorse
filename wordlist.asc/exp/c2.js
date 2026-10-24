const key = d => d.t + (d.t == 2 ? 'L' + d.l : d.t == 1 ? 'e' + d.e + (d.k > 0) : '');
const sfx = (d, j) => j ? d.p.slice(-j) : '';
const V = process.env.V | 0;
const ctxs = [0, 1, 2, 3, 4, 5, 6, 7, 9].map(j => d => key(d) + ':' + sfx(d, j));
if (V & 1) ctxs.push(d => key(d) + ':' + d.p.slice(-3) + 'n' + d.p.length);
if (V & 2) ctxs.push(d => key(d) + ':' + d.p.slice(-2) + 'l' + d.last);
if (V & 4) ctxs.push(d => key(d) + ':' + d.p.slice(-4) + 'l' + d.last);
if (V & 8) ctxs.push(d => key(d) + ':' + d.p);
module.exports = { ctxs, sel: V & 16 ? d => d.t * 3 + (d.t == 2 ? Math.min(2, d.l >> 3) : 0) : undefined };
