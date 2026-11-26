// Find the spec-char layout with the fewest T bytes. node lay.js state.json
// layout: flag digit before/after the position digits, positions forward/reversed, relabelled options and flags.
const fs = require('fs'); const st = JSON.parse(fs.readFileSync(process.argv[2]));
const perms = a => a.length < 2 ? [a] : a.flatMap((x, i) => perms(a.filter((_, j) => j != i)).map(p => [x, ...p]));
const res = [];
for (const flagFirst of [1, 0]) for (const rev of [0, 1]) for (const po of perms([0, 1, 2])) for (const fo of perms([0, 1, 2])) for (const co of [[1, 2], [2, 1]]) {
  // po[o] = digit used for position option o (0 ignored, 1 class, 2 exact); fo[f] = digit for flag f ('' q k); co = digits for [c, no c]
  const codes = st.feats.map(sp => { const [cm, fl, ps] = sp.split('/'); let pd = [...ps].map(o => po[o]); if (rev) pd.reverse();
    const fd = fo[['', 'q', 'k'].indexOf(fl)]; const dg = [cm == 1 ? co[0] : co[1], ...(flagFirst ? [fd, ...pd] : [...pd, fd])]; return parseInt(dg.join(''), 3) - 243; });
  if (codes.some(c => [34, 92, 10, 13].includes(c))) continue;
  res.push({ bytes: codes.reduce((a, c) => a + (c < 128 ? 1 : 2), 0), flagFirst, rev, po, fo, co, codes });
}
res.sort((a, b) => a.bytes - b.bytes);
const cur = res.find(r => r.flagFirst && !r.rev && r.po + '' == '0,1,2' && r.fo + '' == '0,1,2' && r.co + '' == '1,2');
console.log('current', cur && cur.bytes, 'best', res[0].bytes, JSON.stringify({ ...res[0], codes: undefined }));
console.log(res.slice(0, 8).map(r => r.bytes + ' ff' + r.flagFirst + ' rev' + r.rev + ' po' + r.po + ' fo' + r.fo + ' co' + r.co).join('\n'));
module.exports = res;
