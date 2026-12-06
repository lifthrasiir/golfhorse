// T bytes of the current contexts under every block order of the key elements
const st = JSON.parse(require('fs').readFileSync(process.argv[2]));
const blocks = [[0], [1, 2, 3, 4], [5], [6], [7], [8]];
const len = c => c < 128 ? 1 : c < 2048 ? 2 : 3;
const bad = c => c == 10 || c == 13 || c == 34 || c == 92;
function perms(a) { if (a.length < 2) return [a]; return a.flatMap((x, i) => perms([...a.slice(0, i), ...a.slice(i + 1)]).map(p => [x, ...p])); }
const res = [];
for (const p of perms([0, 1, 2, 3, 4, 5])) {
  const order = p.flatMap(b => blocks[b]); // new position i holds old element order[i]
  let tot = 0, badc = 0;
  for (const c of st.codes) {
    const dig = []; let t = c; for (let i = 0; i < 9; i++) { dig.push(t % 3); t = Math.floor(t / 3); }
    let nc = 0; order.forEach((old, i) => nc += dig[old] * 3 ** i);
    tot += len(nc); if (bad(nc)) badc++;
  }
  res.push([tot, badc, p.join('')]);
}
res.sort((a, b) => a[0] - b[0]); console.log(res.slice(0, 8), res.find(r => r[2] == '012345'));
