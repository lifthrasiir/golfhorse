module.exports = st => [
  ['sel b+depth', { opt: { ...st.opt, sel: "d.pb+'_'+d.s.length" } }],
  ['sel !k,b,depth', { opt: { ...st.opt, sel: "!d.k+'_'+d.pb+'_'+d.s.length" } }],
  ['hist 1', { opt: { ...st.opt, hist: 1 } }], ['hist 2', { opt: { ...st.opt, hist: 2 } }], ['hist 3', { opt: { ...st.opt, hist: 3 } }],
];
