// Float-exact encoder for the |0-free, R/=8 BFS template.
// node fenc.js q.json [TH] [out.js]
// Decoder ops (all IEEE doubles, the same in V8 and here):
//   read:   X = fl(fl(X*142) + d)          (d = next base-142 digit)
//   weight: R = R/8 (exact); X %= R (exact); weight = fl(fl(m*R)/R)/7-.5
//   decide: y = R/(1+V); b = X<y; b ? R=y : (X=fl(X-y), R=fl(R-y))
// The R/y sequence does not depend on X, so it is traced first; then the set of valid X before every op
// is propagated backwards (each op is monotone in X, so the set is an interval of doubles), and digits are
// chosen forwards.
'use strict';
const fs = require('fs');
const b6 = require('../../build/build6.js');
const WORDS = b6.WORDS, SET = b6.SET, PRE = new Set();
for (const w of WORDS) for (let i = 0; i <= w.length; i++) PRE.add(w.slice(0, i));

const f64 = new Float64Array(1), i64 = new BigInt64Array(f64.buffer);
function nextUp(x) { if (x === Infinity) return x; if (x === 0) return Number.MIN_VALUE; f64[0] = x; i64[0] += x > 0 ? 1n : -1n; return f64[0]; }
function nextDown(x) { return -nextUp(-x); }

const ALPHA = '_oeaiusrylhtnpgwcmkbdqvjfzx';
const TMPL = (th, alpha) => `F=D=>[6,/*DATA*/V=1,2,3].flatMap(j=>[$,A].map(v=>(c=F[c=v.slice(-j)+j+D]=F[c]||[z,z/3],R<${th}&&(R*=B=142,h=h/B|0||(F+0).charCodeAt(i++)+15,X=X*B+--h%B),V*=(c[0]/c[1])**(F[m=[D<0,j,v<$,!A[j]]]=F[m]||(X-(X%=R/=8))/R/7-.5),c))).map(c=>c[+b]+=z,R=(b=X<(y=R/++V|0))?y:(X-=y,R-y))|b;for([$,A,z]of Q=[[X=h="","1",R=i=8]])for(l=-1;F(++l)?F(~l>>3,l?Q.push([$+"${alpha}"[l],A+ +(l>5),z*2]):console.log($)):1;);`;

// trace: ops as flat arrays. type 0 read, 1 weight (m,R'), 2 decide (y,b)
function trace(tmpl, QQ) {
  const alpha = tmpl.match(/"(_[a-z]{26})"/)[1];
  let t = tmpl.replace('/*DATA*/', '');
  const RN = /R<([0-9e.]+)&&\(R\*=B=142,h=h\/B\|0\|\|\(F\+0\)\.charCodeAt\(i\+\+\)\+15,X=X\*B\+--h%B\)/;
  if (!RN.test(t)) throw 'renorm';
  t = t.replace(RN, 'R<$1&&(R*=142,OP(0,0,0))');
  const W = 'F[m]||(X-(X%=R/=8))/R/7-.5'; if (!t.includes(W)) throw 'wread';
  t = t.replace(W, 'F[m]||(R/=8,OP(1,QQ[m],R),QQ[m]*R/R/7-.5)');
  const DC = 'R=(b=X<(y=R/++V|0))?y:(X-=y,R-y)'; if (!t.includes(DC)) throw 'dec';
  t = t.replace(DC, 'R=(b=BIT(D,$,l),y=R/++V|0,OP(2,y,b),b)?y:R-y');
  t = t.replace('[X=h="",', '["",');
  const ty = [], a1 = [], a2 = []; const out = [];
  const fn = new Function('OP', 'QQ', 'BIT', 'console', 'var F,$,A,z,Q,l,c,b,m,V,y,R,i,B,h,X;' + t);
  fn((k, x, y) => { ty.push(k); a1.push(x); a2.push(y); }, new Proxy(QQ, { get: (o, k) => { if (!(k in o)) throw 'no q for ' + String(k); return o[k]; } }),
    (D, $, l) => { if (D >= 0) return D ? PRE.has($ + alpha[D]) : SET.has($); for (let k = l + 1; k <= 26; k++) if (PRE.has($ + alpha[k])) return true; return false; },
    { log: s => out.push(s) });
  return { ty, a1, a2, out };
}
module.exports = { nextUp, nextDown, TMPL, trace };

// ---- backward intervals. forced: Map readIndex -> digit (for the tail). returns {lo,hi} Float64Arrays (before op k)
function backward(T, forced) {
  const { ty, a1, a2 } = T, n = ty.length;
  const lo = new Float64Array(n + 1), hi = new Float64Array(n + 1);
  lo[n] = -Infinity; hi[n] = Infinity;
  let r = 0; for (let k = 0; k < n; k++) if (ty[k] == 0) r++;
  for (let k = n - 1; k >= 0; k--) {
    const L = lo[k + 1], H = hi[k + 1];
    let a, b;
    if (ty[k] == 2) {
      const y = a1[k];
      if (a2[k]) { a = L; b = Math.min(H, nextDown(y)); }
      else {
        if (L == -Infinity) a = y; else { a = Math.max(y, L + y); while (a > y && nextDown(a) - y >= L) a = nextDown(a); while (a - y < L) a = nextUp(a); }
        if (H == Infinity) b = Infinity; else { b = H + y; while (nextUp(b) - y <= H) b = nextUp(b); while (b - y > H) b = nextDown(b); }
      }
    } else if (ty[k] == 1) {
      const m = a1[k], Rp = a2[k], mR = m * Rp;
      const P = x => { const q = x % Rp; return q >= L && q <= H && x - q === mR; };
      a = m * Rp + Math.max(L, 0); for (let s = 0; s < 8 && P(nextDown(a)); s++) a = nextDown(a); for (let s = 0; s < 64 && !P(a); s++) a = nextUp(a);
      b = m * Rp + Math.min(H, Rp); for (let s = 0; s < 8 && P(nextUp(b)); s++) b = nextUp(b); for (let s = 0; s < 64 && !P(b); s++) b = nextDown(b);
      if (!P(a) || !P(b)) { a = 1; b = 0; }
    } else {
      r--;
      const fd = forced && forced.has(r) ? forced.get(r) : -1;
      const dlo = fd >= 0 ? fd : 141, dhi = fd >= 0 ? fd : 0;
      const f = (x, d) => x * 142 + d;
      if (L == -Infinity) a = -Infinity; else { a = (L - dlo) / 142; while (f(nextDown(a), dlo) >= L) a = nextDown(a); while (f(a, dlo) < L) a = nextUp(a); }
      if (H == Infinity) b = Infinity; else { b = (H - dhi) / 142; while (f(nextUp(b), dhi) <= H) b = nextUp(b); while (f(b, dhi) > H) b = nextDown(b); }
    }
    lo[k] = a; hi[k] = b;
    if (!(a <= b)) return { fail: k, lo, hi };
  }
  return { lo, hi };
}
// forward: choose digits. pick(dmin,dmax,readIdx) -> digit. returns digits or null
function forward(T, B, forced, pick) {
  const { ty, a1, a2 } = T, n = ty.length, { lo, hi } = B; const dg = [];
  let X = 0;
  if (!(X >= lo[0] && X <= hi[0])) { forward.fail = -1; return null; }
  for (let k = 0; k < n; k++) {
    if (ty[k] == 0) {
      const r = dg.length, L = lo[k + 1], H = hi[k + 1];
      let d;
      if (forced && forced.has(r)) d = forced.get(r);
      else {
        let dmin = 0, dmax = 141; while (dmin <= 141 && X * 142 + dmin < L) dmin++; while (dmax >= 0 && X * 142 + dmax > H) dmax--;
        if (dmin > dmax) { forward.fail = k; return null; } d = pick(dmin, dmax, r);
      }
      dg.push(d); X = X * 142 + d;
    } else if (ty[k] == 1) { const q = X % a2[k]; if (X - q !== a1[k] * a2[k]) { forward.fail = k; return null; } X = q; }
    else { const b = X < a1[k]; if (b != !!a2[k]) { forward.fail = k; return null; } if (!b) X -= a1[k]; }
    if (!(X >= lo[k + 1] && X <= hi[k + 1])) { forward.fail = k; return null; }
  }
  return dg;
}
// ---- UTF-8 DP packer (port of work/opt30/lottery.cpp dp_pack_base142): digits -> code points, min bytes
const c3 = (d0, d1, d2) => ((d2 + 1) * 142 + d1 + 1) * 142 + d0 + 1 - 15;
function pack(V) {
  const n = V.length, INF = 1e9, dp0 = new Array(n + 1).fill(INF), dp1 = new Array(n + 1).fill(INF), p0 = [], p1 = [];
  dp0[0] = 0;
  for (let i = 0; i < n; i++) {
    const c0 = dp0[i], c1 = dp1[i]; if (c0 >= INF && c1 >= INF) continue;
    if (V[i] >= 14) {
      const ch = V[i] - 14, star = ch == 42, slash = ch == 47;
      const upd = (c, st) => { if (star) { if (c + 1 < dp1[i + 1]) { dp1[i + 1] = c + 1; p1[i + 1] = [1, st]; } } else if (c + 1 < dp0[i + 1]) { dp0[i + 1] = c + 1; p0[i + 1] = [1, st]; } };
      upd(c0, 0); if (!slash) upd(c1, 1);
    }
    const bp = Math.min(c0, c1), ps = c0 <= c1 ? 0 : 1;
    if (i + 2 <= n) { const ch = 142 * V[i + 1] + V[i] + 128, cost = ch <= 2047 ? 2 : 3; if (!(ch >= 55296 && ch <= 57343) && bp + cost < dp0[i + 2]) { dp0[i + 2] = bp + cost; p0[i + 2] = [2, ps]; } }
    if (i + 3 <= n && V[i + 2] <= 2) { const ch = c3(V[i], V[i + 1], V[i + 2]); if (ch >= 2048 && ch <= 65535 && !(ch >= 55296 && ch <= 57343) && bp + 3 < dp0[i + 3]) { dp0[i + 3] = bp + 3; p0[i + 3] = [3, ps]; } }
    if (i + 6 <= n && V[i + 2] == 1 && V[i + 5] == 1) { const h = c3(V[i], V[i + 1], 1), l = c3(V[i + 3], V[i + 4], 1); if (h >= 55296 && h <= 56319 && l >= 56320 && l <= 57343 && bp + 4 < dp0[i + 6]) { dp0[i + 6] = bp + 4; p0[i + 6] = [6, ps]; } }
  }
  if (dp0[n] >= INF) { forward.fail = k; return null; }
  const cps = []; let cur = n, st = 0;
  while (cur > 0) { const [step, pst] = st ? p1[cur] : p0[cur]; const s = cur - step;
    if (step == 1) cps.push(V[s] - 14); else if (step == 2) cps.push(142 * V[s + 1] + V[s] + 128); else if (step == 3) cps.push(c3(V[s], V[s + 1], V[s + 2]));
    else { const h = c3(V[s], V[s + 1], 1), l = c3(V[s + 3], V[s + 4], 1); cps.push(0x10000 + ((h - 0xD800) << 10) + (l - 0xDC00)); }
    cur = s; st = pst; }
  cps.reverse(); const str = String.fromCodePoint(...cps);
  return { bytes: Buffer.byteLength(str), str };
}
module.exports.backward = backward; module.exports.forward = forward; module.exports.pack = pack;
// ideal information of a trace in base-142 digits (decisions + 3 bits per weight read)
function info(T) { let s = 0, Rc = 8; const { ty, a1, a2 } = T;
  for (let k = 0; k < ty.length; k++) { if (ty[k] == 0) Rc *= 142; else if (ty[k] == 1) { Rc /= 8; s += Math.log(8); } else { const y = a1[k]; s -= Math.log(a2[k] ? y / Rc : 1 - y / Rc); Rc = a2[k] ? y : Rc - y; } }
  return s / Math.log(142); }
module.exports.info = info;

// ---- fast replay: record per-decision inputs (base, key) once; replay the coder arithmetic for any q/TH
function prep(alpha) {
  let t = TMPL('5e4', alpha).replace('/*DATA*/', '');
  const IN = /R<5e4&&\(R\*=B=142,h=h\/B\|0\|\|\(F\+0\)\.charCodeAt\(i\+\+\)\+15,X=X\*B\+--h%B\),V\*=\(c\[0\]\/c\[1\]\)\*\*\(F\[m=(\[D<0,j,v<\$,!A\[j\]\])\]=F\[m\]\|\|\(X-\(X%=R\/=8\)\)\/R\/7-\.5\)/;
  if (!IN.test(t)) throw 'prep';
  t = t.replace(IN, 'REC(c[0]/c[1],$1)');
  t = t.replace('R=(b=X<(y=R/++V|0))?y:(X-=y,R-y)', 'b=BIT(D,$,l)').replace('[X=h="",', '["",');
  const keys = [], kid = new Map(), base = [], kix = [], first = [], bits = []; const out = [];
  const fn = new Function('REC', 'BIT', 'console', 'var F,$,A,z,Q,l,c,b,m,V,y,R,i,B,h,X;' + t);
  fn((bs, key) => { key = key + ''; let id = kid.get(key), fu = 0; if (id === undefined) { kid.set(key, id = keys.length); keys.push(key); fu = 1; } base.push(bs); kix.push(id); first.push(fu); },
    (D, $, l) => { let b; if (D >= 0) b = D ? PRE.has($ + alpha[D]) : SET.has($); else { b = false; for (let k = l + 1; k <= 26; k++) if (PRE.has($ + alpha[k])) { b = true; break; } } bits.push(b); return b; },
    { log: s => out.push(s) });
  if (out.length != WORDS.length) throw 'prep out';
  return { keys, base: Float64Array.from(base), kix: Int32Array.from(kix), first: Uint8Array.from(first), bits: Uint8Array.from(bits) };
}
function replay(P, q, TH) {
  const { keys, base, kix, first, bits } = P, w = new Float64Array(keys.length), qm = keys.map(k => q[k]);
  const ty = [], a1 = [], a2 = []; let R = 8, j = 0;
  for (let d = 0; d < bits.length; d++) {
    let V = 1;
    for (let e = 0; e < 8; e++, j++) {
      if (R < TH) { R *= 142; ty.push(0); a1.push(0); a2.push(0); }
      const k = kix[j];
      if (first[j]) { R /= 8; const m = qm[k]; ty.push(1); a1.push(m); a2.push(R); w[k] = m * R / R / 7 - .5; }
      V *= base[j] ** w[k];
    }
    const y = R / ++V | 0; ty.push(2); a1.push(y); a2.push(bits[d]); R = bits[d] ? y : R - y;
  }
  return { ty, a1, a2 };
}
module.exports.prep = prep; module.exports.replay = replay;
