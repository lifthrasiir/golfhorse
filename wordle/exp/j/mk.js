// node mk.js state.json out.tmpl.js [dexpr]   (dexpr: replacement for d||'q', e.g. "d||c" or "d")
const fs = require('fs'); const { mk2 } = require('../i/mk2.js');
const st = JSON.parse(fs.readFileSync(process.argv[2], 'utf8'));
st.a1c = st.a1c || 225; st.imod = 8; st.ibase = 1; st.a1b = .9;
let t = mk2(st);
if (process.argv[4]) t = t.replace("d||'q'", process.argv[4]);
fs.writeFileSync(process.argv[3], t);
