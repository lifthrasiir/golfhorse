// usage: node b2/build.js tmpl.js out.js [Qcache]
// Base-144 range encoder for the wordlist template (see b2/lib.js for the reader). The digits of a char come out
// least significant first, so the digit list is parsed from its end:
//   last digit d>=16: 1-byte char d-16;  d<=12, or d=13 after a digit <48: 2-byte char;  otherwise 3-byte char.
// Tries renormalization thresholds until the payload has no `*/`.
const fs = require('fs'); const { trace } = require('./lib.js');
const tmpl0 = fs.readFileSync(process.argv[2], 'utf8').replace(/\n$/, '');
let r;
const qc = process.argv[4];
if (qc && fs.existsSync(qc) && fs.existsSync(qc + '.key') && fs.readFileSync(qc + '.key', 'utf8') === tmpl0.replace(/d<[^;]+;/, '').replace(/;d=\d+;/, ';')) {
  const b = fs.readFileSync(qc); const Q = new Float64Array(b.buffer, b.byteOffset, b.length / 8);
  const ORD = tmpl0.match(/'([a-z]{26})'/)[1];
  r = { tmpl: tmpl0, Q, bits: fs.readFileSync(__dirname + '/../build/bits-' + ORD + '.bin') };
} else {
  r = trace(tmpl0);
  if (qc) { fs.writeFileSync(qc, Buffer.from(new Float64Array(r.Q).buffer)); fs.writeFileSync(qc + '.key', tmpl0.replace(/d<[^;]+;/, '').replace(/;d=\d+;/, ';')); }
}
const { bits, Q } = r;
const B = 144;
const val = c => c >> 11 ? c % 57344 + 297361 : c + 17;
const digits = c => { const o = []; for (let h = val(c); h; h = h / 144 | 0) o.push(--h % 144); return o; };
const TAIL = [...'*/00'].flatMap(c => digits(c.charCodeAt())); // all single digits
function pack(pd) {
  const cs = [];
  for (let k = pd.length - 1; k >= 0;) {
    const x = pd[k];
    if (x >= 16) { cs.push(x - 16); k--; }
    else if (x <= 12 || x == 13 && pd[k - 1] < 48) { if (k < 1) return null; cs.push(144 * x + pd[k - 1] + 128); k -= 2; }
    else { if (k < 2) return null; const t = ((x + 1) * 144 + pd[k - 1] + 1) * 144 + pd[k - 2] + 1 - 297361; cs.push(t < 2048 ? t + 57344 : t); k -= 3; }
  }
  return String.fromCharCode(...cs.reverse());
}
function encode(TH) {
  const L = []; let R = +(tmpl0.match(/;d=(\d+);/) || [0, 1])[1];
  const add = y => { for (let j = L.length - 1; y; j--) { y += L[j]; L[j] = y % B; y = Math.floor(y / B); } };
  for (let j = 0; j < Q.length; j++) {
    for (; R < TH;) { R *= B; L.push(0); }
    const y = R * Q[j] | 1;
    if (y < 1 || y >= R) return null;
    if (bits[j]) R = y; else { add(y); R -= y; }
  }
  const D = L.length;
  const lowN = n => { let v = 0; for (let j = D - n; j < D; j++) v = v * B + L[j]; return v; };
  for (let tl = Math.min(TAIL.length, 4); tl >= 0; tl--) {
    let tv = 0; for (const c of TAIL.slice(0, tl)) tv = tv * B + c;
    const M = B ** tl, lo = lowN(tl), dd = ((tv - lo) % M + M) % M;
    if (dd >= R) continue;
    const V = L.slice(); let y = dd; let ov = false;
    for (let j = V.length - 1; y; j--) { if (j < 0) { ov = true; break; } y += V[j]; V[j] = y % B; y = Math.floor(y / B); }
    if (ov) continue;
    const s = pack(V.slice(0, D - tl));
    if (s == null) continue;
    if (s.includes("*/")) return { bad: s.split("*/").length - 1 };
    return { s, tl };
  }
  return null;
}
const THS = (process.env.THS || '9e6,8e6,7e6,6e6,5e6,4e6,3e6,2e6,1e7,1e6').split(',');
let best = null;
for (const th of THS) {
  const tm = tmpl0.replace(/d<[^;]+;/, 'd<' + th + ';');
  const MM = 2 ** +(tmpl0.match(/M=1<<(\d+)/) || [0, 27])[1], thv = th.startsWith("M/") ? MM / +th.slice(2) : +th; const e = encode(thv);
  if (!e || e.bad) { console.error('th', th, e ? "has */ x" + e.bad : "fail"); continue; }
  const prog = tm.replace('DATA', () => e.s);
  const sz = Buffer.byteLength(prog);
  console.error('th', th, 'total', sz);
  if (!best || sz < best.sz) best = { prog, sz, th: thv, s: e.s };
  if (!process.env.ALL) break;
}
if (!best) { console.error('no encoding'); process.exit(2); }
if (Buffer.from(best.prog).toString() !== best.prog) throw 'not valid UTF-8';
fs.writeFileSync(process.argv[3], best.prog);
{ // self-check
  const S = '_=>/*' + best.s + '*/00'; let i = 5, R = +(tmpl0.match(/;d=(\d+);/) || [0, 1])[1], X = 0, h = 0;
  for (let j = 0; j < Q.length; j++) {
    for (; R < +best.th;) { R *= B; h = h || val(S.charCodeAt(i++)); X = X * B + --h % B; h = h / B | 0; }
    const y = R * Q[j] | 1, b = X < y;
    if (+b !== bits[j]) throw 'selfcheck failed at ' + j;
    R = b ? y : (X -= y, R - y);
  }
}
const n = [0, 0, 0]; for (const c of best.s) n[Buffer.byteLength(c) - 1]++;
console.error('payload', Buffer.byteLength(best.s), 'chars', n.join('/'), 'th', best.th, 'total', best.sz);
