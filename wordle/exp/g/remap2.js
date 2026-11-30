// node remap2.js in.json out.json : from the a9t state (I=2**(2-z%11), a1=.9**z*250) to I=1/2**(z%11), a0 .05, same a1 expr
const fs = require('fs'); const st = JSON.parse(fs.readFileSync(process.argv[2]));
const BADZ = z => z < 0 || z > 126 || [34, 92, 10, 13].includes(z);
st.Z = st.Z.map(z => { const a = .9 ** z * 250, I = 2 ** (2 - z % 11) / 4; let b = -1, bc = 1e9;
  for (let y = 0; y < 127; y++) if (!BADZ(y)) { const c = Math.abs(Math.log(.9 ** y * 250 / a)) + 3 * Math.abs(Math.log(1 / 2 ** (y % 11) / I)); if (c < bc) bc = c, b = y; } return b; });
st.opt = { ...st.opt, ie: '1/2**(z%11)', a0e: '.05' };
fs.writeFileSync(process.argv[3], JSON.stringify(st)); console.log(st.Z.join(','));
