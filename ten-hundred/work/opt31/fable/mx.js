// M-key / child-count experiments in the baseline structure.  node mk.js "<Mkey expr of l,k,e,sib>" ["<wk expr>"]
const { Rec, WORDS, SET, PRE, CNT, fmt } = require('./lib.js');
const AL = "_oeaiusrylhtnpgwcmkbdqvjfzx";
const mkey = new Function('l', 'k', 'e', 'sib', '$', 'return ' + (process.argv[2] || '~l>>3'));
const wkf = new Function('D', 'j', 's', 'd', 'l', 'k', 'e', 'sib', '$', 'return ' + (process.argv[3] || '[D<0,j,s,d]'));
const lkey = new Function('l', 'k', 'e', 'sib', '$', 'return ' + (process.argv[4] || 'l'));
const xf = new Function('D','l','k','e','sib','$','PRE','SET','AL','A', 'return ' + (process.argv[5] || '[]'));
const rec = Rec(); let F = {}, $, A, z, Q, l, k, e, sib, out = [];
function dec(D, b, tag) {
  const cs = [];
  for (const j of [6, 1, 2, 3]) for (const v of [$, A]) { const key = v.slice(-j) + j + D; const c = F[key] = F[key] || [z, z / 3]; rec.log(c[0] / c[1], wkf(D, j, v < $, !A[j], l, k, e, sib, $)); cs.push(c); }
  xf(D,l,k,e,sib,$,PRE,SET,AL,A).forEach((key,i)=>{ if(key===undefined)return; const c = F[key] = F[key] || [z, z / 3]; rec.log(c[0] / c[1], [D<0,'x'+i]); cs.push(c); });
  rec.bit(b, tag); for (const c of cs) c[+b] += z; return b;
}
Q = [["", "1", 8, 0]];
for ([$, A, z, sib] of Q) {
  k = 0; e = 0; const q0 = Q.length;
  for (l = 0; l <= 26; l++) {
    const p = l ? PRE.has($ + AL[l]) : SET.has($);
    dec(lkey(l, k, e, sib, $), p, l ? 'L' + +p : 'E'); if (!p) continue;
    if (l) { Q.push([$ + AL[l], A + +(l > 5), z * 2, 0]); k++; } else { out.push($); e = 1; }
    let more = false; for (let x = l + 1; x <= 26; x++) if (PRE.has($ + AL[x])) more = true;
    dec(mkey(l, k, e, sib, $), more, 'M'); if (!more) break;
  }
  for (let i = q0; i < Q.length; i++) Q[i][3] = k;
}
if (out.length != 963) throw out.length;
const r = rec.score(415, { brk: 1 }); console.log(fmt((process.argv[2] || 'base') + ' | ' + (process.argv[3] || ''), r), Object.keys(r.by).sort().map(k => k + ' ' + r.by[k][1].toFixed(1)).join(' '));
