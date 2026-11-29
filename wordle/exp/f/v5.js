module.exports = st => [
  ['1->2', { feats: st.feats.map(f => f.replace(/1/g, '2')) }],
  ['1->0', { feats: st.feats.map(f => f.replace(/1/g, '0')) }],
];
