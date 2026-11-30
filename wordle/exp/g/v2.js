module.exports = st => {
  const L = [];
  for (const e of [.03, .05, .07, .1, .13]) for (const m of [.8, 1, 1.2]) L.push([`1-r**-${e} lr*${m}`, { lr: Math.round(st.lr * e * m), opt: { lge: `1-r**-${e}` } }]);
  return L;
};
