// node build/build6.js tmpl.js [out.js] -- encoder for the base-142 `.some` templates (2026-12 rounds)
// Template fragments it understands (exact text):
//   renorm  R<TH&&(R*=B=142,h=h/B|0||(F+0).charCodeAt(i++)+15,X=X*B+--h%B)
//   weight  F[m=KEY]=F[m]||LEVEL  where LEVEL contains (X-(X%=R/=N))/R
//   decode  R=(b=X<(y=R/++t|0))?y:(X-=y,R-y)
//   input   t*=(BASE)**(EXP)
//   start   F(X=h='',[R=i=N])   payload: F=(/*DATA*/IDENTS...
// Env: TH=list of thresholds, NOREN=1 disables tail identifier renaming, SEARCH=seconds of level perturbation search.
'use strict';
const fs = require('fs');
const WORDS = fs.readFileSync(__dirname + '/../ten-hundred.txt', 'utf8').split('\n').filter(Boolean);
const SET = new Set(WORDS), PRE = new Set();
for (const w of WORDS) for (let i = 0; i <= w.length; i++) PRE.add(w.slice(0, i));

function bitsFor(ord, MINV) {
  const bits = [];
  (function dfs(s) {
    for (let l = 0; l <= 26; l++) {
      const b = l ? PRE.has(s + ord[l - 1]) : SET.has(s); bits.push(+b); if (!b) continue;
      if (l) dfs(s + ord[l - 1]);
      let hm = 0; for (let k = l; k < 26; k++) if (PRE.has(s + ord[k])) { hm = 1; break; }
      bits.push(MINV ? 1 - hm : hm); if (!hm) break;
    }
  })('');
  return bits;
}
function bal(s, i) { let d = 0; for (let j = i; j < s.length; j++) { if (s[j] == '(' || s[j] == '[') d++; else if ((s[j] == ')' || s[j] == ']') && --d == 0) return j; } throw 'unbalanced'; }

const RN = /R<(\d+e\d)&&\(R\*=B=(\d+),h=h\/B\|0\|\|\(F\+0\)\.charCodeAt\(i\+\+\)\+(\d+),X=X\*B\+--h%B\)/;
const RD = /\(X-\(X%=R\/=(\d+)\)\)\/R/;
const DEC = 'R=(b=X<(y=R/++t|0))?y:(X-=y,R-y)';
const KEY = /F\[m=(.*?)\]=F\[m\]\|\|/;

function parse(tmpl) {
  tmpl = tmpl.replace(/\n$/, '');
  const ORD = tmpl.match(/'_([a-z]{26})'/)[1];
  const rn = tmpl.match(RN); if (!rn) throw 'no renorm';
  const B = +rn[2], off = +rn[3];
  const N = +tmpl.match(RD)[1];
  const R0 = +tmpl.match(/\[R=i=(\d+)\]/)[1], I0 = R0;
  if (!tmpl.includes(DEC)) throw 'no decode';
  // level expression: text after F[m]|| up to the end of the exponent paren
  const ki = tmpl.search(KEY), km = tmpl.match(KEY);
  const lvStart = ki + km[0].length;
  // the exponent paren opens before F[m=
  const ePar = tmpl.lastIndexOf('(', ki), eEnd = bal(tmpl, ePar);
  const levExpr = tmpl.slice(lvStart, eEnd);
  const lev = k => new Function('return ' + levExpr.replace(RD, '(' + k + ')'))();
  const levels = [...Array(N)].map((_, k) => lev(k));
  if (levels.some(x => !x)) throw 'zero level';
  const fsrc = tmpl.slice(tmpl.indexOf('F=(') + 2); // F+0 starts with '('
  const di = fsrc.indexOf('DATA');
  const head = fsrc.slice(I0, di);
  return { tmpl, ORD, B, off, N, R0, I0, levels, keyExpr: km[1], head, bits: bitsFor(ORD, !tmpl.includes('&&!C(')), TH0: rn[1] };
}

// instrumented runner. mode 'dump' records inputs; mode 'enc' encodes with level table LV (key->k)
function instrument(P, mode) {
  let t = P.tmpl.replace(/\/\*DATA\*\//, '');
  t = t.replace(RN, 'R<TH&&(R*=' + P.B + ',RNM(R))');
  t = t.split(DEC).join('R=(b=BIT(y=R/++t|0,R))?y:R-y');
  if (mode == 'dump') {
    const a = t.indexOf('t*=') + 3; const ae = bal(t, a) + 1; if (t.slice(ae, ae + 2) != '**') throw 'no **';
    const be = bal(t, ae + 2) + 1;
    t = t.slice(0, a) + 'LOG(' + t.slice(a, ae) + ',' + P.keyExpr + ')' + t.slice(be);
  } else {
    t = t.replace(RD, '(R/=' + P.N + ',WRD(m,R))');
  }
  const st = t.match(/F\(X=h='',\[R=i=\d+\]/); if (!st) throw 'no start call';
  t = t.slice(0, st.index) + "X=h='';R=" + P.R0 + ";F('',[" + P.R0 + "]" + t.slice(st.index + st[0].length);
  return t;
}
function dump(P) {
  const rows = [], keys = [], kid = new Map(), bases = [], kseq = []; let cur = [];
  let I = 0; const out = [];
  const code = instrument(P, 'dump');
  const fn = new Function('BIT', 'LADD', 'RNM', 'LOG', 'TH', 'console', 'var R,X,h,i,t,c,m,b,y,B,F;' + code);
  fn(() => { const b = P.bits[I++]; rows.push(cur); cur = []; return b; }, () => 0, () => 0,
    (base, key) => { key = key + ''; let id = kid.get(key); if (id === undefined) { kid.set(key, id = keys.length); keys.push(key); } cur.push(id, -Math.log(base)); bases.push(base); kseq.push(id); return 1; },
    0, { log: s => out.push(s) });
  checkOut(out);
  // per-decision input counts, then merge duplicate keys within a row
  const nin = rows.map(r => r.length / 2);
  for (let n = 0; n < rows.length; n++) { const r = rows[n], m = new Map(); for (let i = 0; i < r.length; i += 2) m.set(r[i], (m.get(r[i]) || 0) + r[i + 1]); rows[n] = [].concat(...m); }
  return { rows, keys, bases: Float64Array.from(bases), kseq: Int32Array.from(kseq), nin };
}
function checkOut(out) {
  if (out.length != WORDS.length || new Set(out).size != WORDS.length || !out.every(w => SET.has(w))) throw 'output mismatch ' + out.length;
}
// cost in base-142 digits; x stored as -log(base): t = prod base^w = exp(-sum w x); p1 = 1/(1+t)
function cost(D, bits, w) {
  let tot = 0; const { rows } = D;
  for (let n = 0; n < rows.length; n++) { const r = rows[n]; let z = 0; for (let i = 0; i < r.length; i += 2) z += w[r[i]] * r[i + 1];
    // P(b=1)=1/(1+e^-z)
    tot += bits[n] ? Math.log1p(Math.exp(-z)) : Math.log1p(Math.exp(z)); }
  return tot / Math.log(142);
}
function fitCont(D, bits, iters = 300) {
  const nk = D.keys.length, { rows } = D; const w = new Float64Array(nk).fill(.2), m = new Float64Array(nk), v = new Float64Array(nk);
  for (let it = 1; it <= iters; it++) { const g = new Float64Array(nk);
    for (let n = 0; n < rows.length; n++) { const r = rows[n]; let z = 0; for (let i = 0; i < r.length; i += 2) z += w[r[i]] * r[i + 1]; const d = 1 / (1 + Math.exp(-z)) - bits[n]; for (let i = 0; i < r.length; i += 2) g[r[i]] += d * r[i + 1]; }
    for (let k = 0; k < nk; k++) { m[k] = .9 * m[k] + .1 * g[k]; v[k] = .999 * v[k] + .001 * g[k] * g[k]; w[k] -= .01 * (m[k] / (1 - .9 ** it)) / (Math.sqrt(v[k] / (1 - .999 ** it)) + 1e-8); } }
  return w;
}
// coordinate descent on level indices (incremental); fixed: set of key indices not to move
function rl(b, z) { const v = b ? -z : z; return v > 0 ? v + Math.log1p(Math.exp(-v)) : Math.log1p(Math.exp(v)); }
function quantCD(D, bits, L, q, fixed = new Set(), pair = true) {
  const nk = q.length, { rows } = D, N = rows.length;
  const z = new Float64Array(N), kr = [...Array(nk)].map(() => []);
  for (let n = 0; n < N; n++) { const r = rows[n]; for (let i = 0; i < r.length; i += 2) { z[n] += L[q[r[i]]] * r[i + 1]; kr[r[i]].push(n, r[i + 1]); } }
  const delta = (k, dw) => { let d = 0; const a = kr[k]; for (let i = 0; i < a.length; i += 2) { const n = a[i]; d += rl(bits[n], z[n] + dw * a[i + 1]) - rl(bits[n], z[n]); } return d; };
  const apply = (k, dw) => { const a = kr[k]; for (let i = 0; i < a.length; i += 2) z[a[i]] += dw * a[i + 1]; };
  for (let pass = 0; pass < 20; pass++) { let imp = 0;
    for (let k = 0; k < nk; k++) { if (fixed.has(k)) continue; let bk = q[k], bd = -1e-12;
      for (let ni = 0; ni < L.length; ni++) { if (ni == q[k]) continue; const d = delta(k, L[ni] - L[q[k]]); if (d < bd) { bd = d; bk = ni; } }
      if (bk != q[k]) { apply(k, L[bk] - L[q[k]]); q[k] = bk; imp = 1; } }
    if (!imp) break; }
  if (pair) for (let pass = 0; pass < 4; pass++) { let imp = 0;
    for (let a = 0; a < nk; a++) for (let b = a + 1; b < nk; b++) { if (fixed.has(a) || fixed.has(b)) continue;
      for (const da of [-1, 1]) for (const db of [-1, 1]) { const x = q[a] + da, y = q[b] + db; if (x < 0 || y < 0 || x >= L.length || y >= L.length) continue;
        const dA = L[x] - L[q[a]]; const d1 = delta(a, dA); apply(a, dA); const d2 = delta(b, L[y] - L[q[b]]);
        if (d1 + d2 < -1e-12) { apply(b, L[y] - L[q[b]]); q[a] = x; q[b] = y; imp = 1; } else apply(a, -dA); } }
    if (!imp) break; }
  let tot = 0; for (let n = 0; n < N; n++) tot += rl(bits[n], z[n]); return tot / Math.log(142);
}
const SC = 90n; // fixed-point fraction bits for exact arithmetic
const ONE = 1n << SC;
function d2b(x) { // exact double -> scaled BigInt
  const r = x * 2 ** 90; if (!Number.isInteger(r)) throw 'inexact ' + x; return BigInt(r);
}
// encode run: exact interval tracking. returns {L, Rb, Dn, order, out} (L, Rb scaled by 2^SC) or {err}
function encodeRun(P, code, LV, TH, opts = {}) {
  let L = 0n, Rb = BigInt(P.R0) << SC, Dn = 0, I = 0; const order = [], out = [];
  const Bn = BigInt(P.B), Nn = BigInt(P.N);
  const chk = R => { if (d2b(R) !== Rb) throw 'R drift'; };
  const fn = new Function('BIT', 'RNM', 'WRD', 'TH', 'console', 'var R,X,h,i,t,c,m,b,y,B,F;' + code);
  try {
    fn((y, R) => { if (y < 1 || y >= R) throw 'bad y'; const b = P.bits[I++];
        if (b) Rb = BigInt(y) << SC; else { L += BigInt(y) << SC; Rb -= BigInt(y) << SC; } return b; },
      R => { L *= Bn; Rb *= Bn; Dn++; if (opts.onRN) opts.onRN(L, Rb, Dn); },
      (m, R) => { m = m + ''; const k = LV.get(m); if (k === undefined) throw 'no level for ' + m;
        if (Rb % Nn) throw 'inexact read'; Rb /= Nn; if (opts.chk) chk(R); L += BigInt(k) * Rb; order.push(m);
        if (opts.onRead && !opts.onRead(L, Rb, Dn, order.length)) throw 'abort'; return k; },
      TH, { log: s => out.push(s) });
  } catch (e) { if (typeof e == 'string') return { err: e }; throw e; }
  checkOut(out);
  return { L, Rb, Dn, order };
}

// fast exact replay of the encoder (same float ops as the template, cells precomputed)
function replay(P, D, q, TH) {
  const W = q.map(k => P.levels[k]), seen = new Uint8Array(q.length), { bases, kseq, nin } = D, bits = P.bits;
  const Bn = BigInt(P.B), Nn = BigInt(P.N), B = P.B, N = P.N;
  let R = P.R0, L = 0n, Dn = 0, p = 0; const order = [];
  // L accumulates in exact rationals: L = Lint (BigInt, scaled 2^SC)
  for (let n = 0; n < nin.length; n++) {
    let t = 1;
    for (let i = 0; i < nin[n]; i++, p++) {
      if (R < TH) { R *= B; L *= Bn; Dn++; }
      const k = kseq[p];
      if (!seen[k]) { seen[k] = 1; R /= N; const r = R * 2 ** 90; if (!Number.isInteger(r)) return { err: 'inexact' }; L += BigInt(q[k]) * BigInt(r); order.push(k); }
      t *= bases[p] ** W[k];
    }
    const y = R / ++t | 0; if (y < 1 || y >= R) return { err: 'bad y' };
    if (bits[n]) R = y; else { L += BigInt(y) << SC; R -= y; }
  }
  const r = R * 2 ** 90; if (!Number.isInteger(r)) return { err: 'inexact R' };
  return { L, Rb: BigInt(r), Dn, order };
}
const B2 = n => 1n << n;
function pack(dg, P) { // digits -> string (decoder order), or null
  const cs = [], lo = P.off - 1;
  for (let j = dg.length - 1; j >= 0;) {
    const d = dg[j--];
    if (d >= lo) cs.push(d - lo);
    else { if (j < 0) return null; cs.push(P.B * d + dg[j--] + 128); }
  }
  return String.fromCharCode(...cs.reverse());
}
function digitsOf(V, Dn, B) { // big-endian base-B digits, fixed length
  const K = 7, BK = BigInt(B) ** BigInt(K), out = [];
  let x = V; const chunks = []; for (let j = 0; j < Dn; j += K) { chunks.push(Number(x % BK)); x /= BK; }
  for (const c of chunks) { let y = c; for (let k = 0; k < K; k++) { out.push(y % B); y = Math.floor(y / B); } }
  out.length = Dn; return out.reverse();
}
function identsOf(code) { const s = new Set(); for (const m of code.matchAll(/'[^']*'|\d[\w.]*|\.?[A-Za-z_$][\w$]*/g)) if (/^[A-Za-z_$]/.test(m[0])) s.add(m[0]); return s; }
function rename(code, map) { return code.replace(/'[^']*'|\d[\w.]*|\.?[A-Za-z_$][\w$]*/g, m => map[m] !== undefined ? map[m] : m); }

// pack size in bytes of digits dg[from..to) (decoder order), Infinity if impossible or contains */
function packBytes(dg, from, to, P) {
  const lo = P.off - 1; let n = 0, prevStar = false; // scanning backwards: track if next char is '/'
  let nextSlash = false;
  for (let j = to - 1; j >= from;) {
    const d = dg[j--];
    if (d >= lo) { const c = d - lo; if (c == 42 && nextSlash) return Infinity; nextSlash = c == 47; n++; }
    else { if (j < from) return Infinity; const c = P.B * d + dg[j--] + 128; n += c < 2048 ? 2 : 3; nextSlash = false; }
  }
  return n;
}
function tailInfo(P, o = {}) {
  const fsrc = P.tmpl.slice(P.tmpl.indexOf('F=(') + 2);
  const tail = fsrc.slice(fsrc.indexOf('DATA') + 4 + 2); // after */
  const pm = tail.match(/^([^=]*)=([A-Za-z_$])=>/);
  const ren = o.noren ? [] : [...pm[1].split(','), pm[2]];
  const used = identsOf(P.tmpl.replace('DATA', ''));
  const free = [];
  for (let c = 0; c < 128; c++) { const ch = String.fromCharCode(c); if (/[A-Za-z_$]/.test(ch) && (!used.has(ch) || ren.includes(ch))) free.push(ch); }
  const Bn = BigInt(P.B), tailFull = '*/' + tail, maxTl = o.maxTl || 7;
  // per tl: list of {Tv (BigInt), map}
  const lists = [];
  for (let tl = 0; tl <= maxTl; tl++) {
    const tstr = tailFull.slice(0, tl), rn = ren.filter(x => tstr.includes(x)), L = [];
    (function rec(i, map, usedN) {
      if (L.length > 5000) return;
      if (i == rn.length) { let Tv = 0n; for (const c of tstr) Tv = Tv * Bn + BigInt((map[c] || c).charCodeAt() + P.off - 1); L.push({ Tv, map: { ...map } }); return; }
      for (const ch of free) { if (usedN.has(ch)) continue; map[rn[i]] = ch; usedN.add(ch); rec(i + 1, map, usedN); usedN.delete(ch); }
      delete map[rn[i]];
    })(0, {}, new Set(ren.filter(x => !rn.includes(x))));
    lists.push(L);
  }
  const hd = [...P.head].map(c => c.charCodeAt() + P.off - 1); let Hv = 0n; for (const d of hd) Hv = Hv * Bn + BigInt(d);
  return { ren, lists, maxTl, hd, Hv };
}
// score one replay result: best {n, tl, V, map}
function scoreInterval(P, T, r, o = {}) {
  const { B } = P, Bn = BigInt(B), h = T.hd.length, Dn = r.Dn;
  let lo = (r.L + (ONE - 1n)) >> SC, hi = (r.L + r.Rb - 1n) >> SC;
  if (h) { const s = Bn ** BigInt(Dn - h); const a = T.Hv * s, b = (T.Hv + 1n) * s - 1n; if (a > lo) lo = a; if (b < hi) hi = b; }
  else { const top = Bn ** BigInt(Dn) - 1n; if (top < hi) hi = top; }
  if (lo > hi) return null;
  const dgLo = digitsOf(lo, Dn, B), width = hi - lo;
  let best = null;
  for (let tl = Math.min(T.maxTl, Dn - h); tl >= 0; tl--) {
    if (best && best.tl > tl + 2) break;
    const M = Bn ** BigInt(tl), loM = lo % M;
    for (const { Tv, map } of T.lists[tl]) {
      let off = ((Tv - loM) % M + M) % M;
      for (let cnt = 0; off <= width && cnt < (o.vcand || 16); cnt++, off += M) {
        const dg = dgLo.slice(Dn - 12); let carry = off; // adjust only the low digits (carry rarely goes further)
        for (let j = dg.length - 1; j >= 0 && carry; j--) { carry += BigInt(dg[j]); dg[j] = Number(carry % Bn); carry /= Bn; }
        if (carry) continue;
        const full = dgLo.slice(0, Dn - 12).concat(dg);
        const n = packBytes(full, h, Dn - tl, P);
        if (n < Infinity && (!best || n < best.n)) best = { n, tl, V: lo + off, map, th: r.th };
      }
    }
  }
  return best;
}
function finish(P, D, q, ths, o = {}) {
  const T = o.T || tailInfo(P, o);
  let best = null;
  for (const th of ths) {
    const r = replay(P, D, q, +th); if (r.err) continue; r.th = th;
    const s = scoreInterval(P, T, r, o);
    if (s && (!best || s.n < best.n)) { best = s; best.Dn = r.Dn; }
  }
  if (!best || o.scoreOnly) return best;
  return makeProg(P, T, best);
}
function makeProg(P, T, best) {
  const Bn = BigInt(P.B), dg = digitsOf(best.V, best.Dn, P.B);
  const payload = pack(dg.slice(T.hd.length, best.Dn - best.tl), P);
  let prog = P.tmpl.replace(RN, m => m.replace(/R<\d+e\d/, 'R<' + best.th));
  const mp = {}; for (const k of T.ren) mp[k] = best.map[k] || k;
  const di = prog.indexOf('DATA');
  prog = prog.slice(0, di) + 'DATA' + rename(prog.slice(di + 4), mp);
  prog = prog.replace('DATA', () => payload);
  const got = []; new Function('console', prog)({ log: s => got.push(s) }); checkOut(got);
  return { prog, bytes: Buffer.byteLength(prog), payload: Buffer.byteLength(payload), th: best.th, tl: best.tl };
}

function optimizeLevels(P, D, o = {}) {
  const w = fitCont(D, P.bits, o.iters || 300);
  const L = P.levels; const cont = cost(D, P.bits, w);
  const q = Array.from(w, x => { let b = 0; for (let i = 1; i < L.length; i++) if (Math.abs(L[i] - x) < Math.abs(L[b] - x)) b = i; return b; });
  const qc = quantCD(D, P.bits, L, q, new Set(), o.pair !== false);
  return { w, cont, q, qc };
}
// pick levels for the first nH read keys so that the head digits are reachable
function fixHead(P, D, q, nH = 3) {
  if (!P.head.length) return { q, fixed: new Set() };
  const L = P.levels; const T = tailInfo(P, { maxTl: 0 });
  const r0 = replay(P, D, q, 4e5); if (r0.err) throw r0.err;
  const first = r0.order.slice(0, nH);
  const combos = [];
  for (let c = 0; c < L.length ** nH; c++) { const qq = q.slice(); let x = c; for (const k of first) { qq[k] = x % L.length; x = Math.floor(x / L.length); }
    combos.push([cost(D, P.bits, qq.map(i => L[i])), qq]); }
  combos.sort((a, b) => a[0] - b[0]);
  const fixed = new Set(first);
  for (const [c, qq] of combos) {
    const r = replay(P, D, qq, 4e5); if (r.err) continue; r.th = '4e5';
    if (!scoreInterval(P, T, r)) continue;
    quantCD(D, P.bits, L, qq, fixed, true);
    return { q: qq, fixed };
  }
  throw 'head unreachable';
}
const ALLTH = []; for (let e = 5; e <= 6; e++) for (let m = 1; m <= 9; m++) ALLTH.push(m + 'e' + e);
function build(tmpl, o = {}) {
  const P = parse(tmpl); const D = dump(P);
  const opt = optimizeLevels(P, D, o);
  const { q, fixed } = fixHead(P, D, opt.q);
  const est = cost(D, P.bits, q.map(i => P.levels[i]));
  const res = finish(P, D, q, o.ths || ALLTH, o);
  return { ...res, cont: opt.cont, est, nk: D.keys.length, P, D, q, fixed };
}
if (require.main === module) {
  const r = build(fs.readFileSync(process.argv[2], 'utf8'), { verbose: !!process.env.V });
  if (!r.prog) { console.error('no encoding'); process.exit(1); }
  if (process.argv[3]) fs.writeFileSync(process.argv[3], r.prog);
  console.error('cont', r.cont.toFixed(2), 'quant', r.est.toFixed(2), 'nk', r.nk, 'payload', r.payload, 'code', r.bytes - r.payload, 'total', r.bytes, 'th', r.th, 'tl', r.tl);
}
module.exports = { tailInfo, makeProg, scoreInterval, replay, build, finish, optimizeLevels, fixHead, encodeRun, pack, parse, dump, cost, fitCont, quantCD, bitsFor, instrument, WORDS, SET };
