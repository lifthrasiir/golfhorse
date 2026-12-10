// tail-flag variant: per child of a non-tail node, decision T "subtree has exactly 1 word"; in tails no M.
const { Rec, WORDS, SET, PRE, CNT, fmt } = require('./lib.js');
const AL = "_oeaiusrylhtnpgwcmkbdqvjfzx";
const mode = process.argv[2] || 'a';
const rec = Rec(); let F = {}, Q, out = [];
function dec(D, $, A, z, b, tag, wk) {
  const cs = [];
  for (const j of [6, 1, 2, 3]) for (const v of [$, A]) { const k = v.slice(-j) + j + D; const c = F[k] = F[k] || [z, z / 3]; rec.log(c[0] / c[1], [wk === undefined ? D < 0 : wk, j, v < $, !A[j]]); cs.push(c); }
  rec.bit(b, tag); for (const c of cs) c[+b] += z; return b;
}
Q = [["", "1", 8, 0]];
for (const [$, A, z, t] of Q) {
  const n = CNT.get($); let seen = 0, e = SET.has($);
  dec(0, $, A, z, e, 'E' + t, mode.includes('w') ? (mode.includes('W')?'E':'L')+t : undefined); if (e) { out.push($); seen = 1; if (t) continue; }
  // M after E: if non-tail, n>=2 => forced 1; (in tail: ended)
  for (let l = 1; l <= 26; l++) {
    const ch = $ + AL[l], p = PRE.has(ch);
    dec(l, $, A, z, p, 'L' + +p + t, mode.includes('w') ? 'L'+t : undefined); if (!p) continue;
    const c = CNT.get(ch); let ct = t;
    if (!t) { // T decision unless forced
      const A2 = A + +(l > 5);
      ct = +(c == 1);
      if (mode.includes('p')) dec('T' + (mode.includes('b') ? ~l >> 3 : ''), $, A, z, ct, 'T', 'T');
      else dec('T', ch, A2, z, ct, 'T', 'T');
    }
    Q.push([ch, A + +(l > 5), z * 2, ct]);
    seen += c;
    if (t) break;
    // M: forced 1 if seen<2 (non-tail must have >=2 words) ; else ask
    if (seen < 2) continue;
    let more = seen < n;
    dec(~l >> 3, $, A, z, more, 'M'); if (!more) break;
  }
}
if (out.length != 963) throw out.length;
const r = rec.score(415, { brk: 1 }); console.log(fmt('tail ' + mode, r));
for (const k of Object.keys(r.by).sort()) console.log(k, r.by[k][0], r.by[k][1].toFixed(1));
