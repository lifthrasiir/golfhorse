// node remap3.js in.json out.json newA1 : remap z under a new a1 expr keeping I=2**(2-z%11) as close as possible (state already in .9**z*250 form or any opt.a1e)
const fs = require('fs'); const st = JSON.parse(fs.readFileSync(process.argv[2]));
const old = new Function('z', 'return ' + (st.opt.a1e || '3**(5-z/11)')), nw = new Function('z', 'return ' + process.argv[4]);
const BADZ = z => z < 0 || z > 126 || [34, 92, 10, 13].includes(z);
st.Z = st.Z.map(z => { const a = old(z), I = 2 ** (2 - z % 11); let b = -1, bc = 1e9;
  for (let y = 0; y < 127; y++) if (!BADZ(y)) { const c = Math.abs(Math.log(nw(y) / a)) + 3 * Math.abs(Math.log(2 ** (2 - y % 11) / I)); if (c < bc) bc = c, b = y; } return b; });
st.opt = { ...st.opt, a1e: process.argv[4] }; fs.writeFileSync(process.argv[3], JSON.stringify(st)); console.log(st.Z.join(','));
