// node remap.js in.json out.json a1expr [ieexpr] : map each z to the z' (same z%11 unless ie given) whose new a1 is closest to the old a1, I from ie
const fs = require('fs'); const st = JSON.parse(fs.readFileSync(process.argv[2]));
const a1n = new Function('z', 'return ' + process.argv[4]), ien = new Function('z', 'return ' + (process.argv[5] || '2**(2-z%11)'));
const BADZ = z => z < 0 || z > 126 || [34, 92, 10, 13].includes(z);
st.Z = st.Z.map(z => { const a = 3 ** (5 - z / 11), I = 2 ** (2 - z % 11); let b = -1, bc = 1e9;
  for (let y = 0; y < 127; y++) if (!BADZ(y)) { const c = Math.abs(Math.log(a1n(y) / a)) + 3 * Math.abs(Math.log(ien(y) / I)); if (c < bc) bc = c, b = y; } return b; });
st.opt = { ...st.opt, a1e: process.argv[4], ...(process.argv[5] ? { ie: process.argv[5] } : {}) };
fs.writeFileSync(process.argv[3], JSON.stringify(st)); console.log(st.Z.join(','));
