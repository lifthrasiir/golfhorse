// template for the d||c model, optionally with the 9th element c==s[d+3] (FEAT=5) and per-context rate /(a+j)/3 (LRM, st.lr = a)
const { mk2 } = require('../i/mk2.js');
function mk9(st, o = {}) {
  let t = mk2(st);
  const r = (a, b) => { if (!t.includes(a)) throw 'mk9: ' + a; t = t.replace(a, b); };
  r("d||'q',k]", o.feat5 ? 'd||c,k,c==s[d+3]]' : o.feat6 ? 'd||c,k,/(.)\\1/.test(s+c)]' : 'd||c,k]');
  if (o.lrm == 2) r(`**-.1)/${st.lr},e+=+b`, `**-.03)/(${st.lr}+j),e+=+b`);
  else if (o.lrm) r(`/${st.lr},e+=+b`, `/(${st.lr}+j)/3,e+=+b`);
  return t;
}
module.exports = { mk9 };
