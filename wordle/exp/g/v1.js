module.exports = st => {
  const L = [];
  for (const e of [.05, .1, .2, .3, .5]) for (const m of [.7, 1, 1.4]) L.push([`lge r**${e}-1 lr*${m}`, { lr: Math.round(st.lr * e * m), opt: { lge: `r**${e}-1` } }]);
  for (const e of [.1, .2, .3]) L.push([`lge 1-r**-${e}`, { lr: Math.round(st.lr * e), opt: { lge: `1-r**-${e}` } }]);
  return L;
};
