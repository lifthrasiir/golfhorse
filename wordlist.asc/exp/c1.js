const key = d => d.t + (d.t == 2 ? 'L' + d.l : d.t == 1 ? 'e' + d.e + (d.k > 0) : '');
module.exports = {
  ctxs: [0, 1, 2, 3, 4, 5, 6, 8].map(j => d => key(d) + ':' + d.p.slice(-j) + (j ? '' : d.p.length)),
};
