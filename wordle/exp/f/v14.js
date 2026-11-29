module.exports = st => [
  ...[[1,.005],[2,.005],[2,.0001],[3,.0001]].map(([h,w]) => ['hist ' + h + ' w0 ' + w, { opt: { ...st.opt, hist: h, hw0: w } }]),
  ...st.feats.map((f, j) => ['seen ' + j + ' ' + f, { opt: { ...st.opt, seen: [j] } }]),
];
