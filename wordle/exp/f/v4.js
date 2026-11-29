// duplicate contexts with shared counts (same T char), different z
module.exports = st => { const L = [];
  st.feats.forEach((f, j) => { for (const z of [4, 28, 46, 57, 69, 81, 93, 115, 126]) L.push(['dup ' + j + ' ' + f + ' z' + z, { feats: [...st.feats, f], Z: [...st.Z, z], opt: { share: 1 } }]); });
  return L; };
