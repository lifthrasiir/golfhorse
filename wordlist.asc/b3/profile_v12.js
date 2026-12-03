// Profile where the 330G instructions / 25s go in v12 fast, and test pure-JS optimizations!
const fs = require('fs');
const path = require('path');

// Test pure-JS speedups on exact 48-ctx / 22-sel model in trace-like mode (using true bits from makeBits)
const { makeBits } = require('./build.js');
const b0 = 'actlfsgwhbkjvpmdyeirzoqnux';
const b = 'seyirlnouagtdmcphbwfvqjxzk';
const ph = '20103330005334245444455225';
const bits = makeBits(b0, b);

const mode = process.argv[2] || 'fast2';

// Shared setup
const M = 1 << 28;
const n = new Float32Array(M).fill(0.5);
const o = new Uint8ClampedArray(M);
const c = new Uint8Array(M);
const k = new Uint8Array(M);
const X = new Int32Array(96);
const Q = new Float64Array(97);
Q[96] = -5;
const W = new Array(22);
const z = [];
const Z = Object.create(null); // separate null-proto dict vs z=[]
const l = new Map();
const m = new Map();

function A(s, h) {
  for (let i = s.length; i--;) h = Math.imul(h ^ s.charCodeAt(i), 16777619);
  return h;
}
function C(a, b, i = 0) {
  while (a[i] && a[i] === b[i]) i++;
  return i;
}
function pop4(x) {
  let r = 0;
  while (x && r < 4) { x &= x - 1; r++; }
  return r;
}

// Optional: Flat 32-bit float pool for mixer weights (1 ArrayBuffer instead of 1.4M!)
// Or hashed flat Float32Array? Let's test mode === 'fast2' (Object.create(null) + inline 2-char hash + bitmask S + cached U bases)
// vs mode === 'pool' (same + single Float32Array pool subarray)
// vs mode === 'flat' (same + direct flat Float32Array(1<<21 * 98) indexed by hash!)
const usePool = mode === 'pool';
const POOL = usePool ? new Float32Array(1450000 * 98) : null;
let poolOff = 0;
if (usePool) {
  // fill -0.0016 lazily per slice or upfront? Upfront 1.45M*98 = 568MB!
  POOL.fill(-0.0016);
}

let I = 0;
let ideal = 0;
let tPrev = '';

function v(g, g0, g1, C_arr, U_arr) {
  let t = 0, S = 0;
  for (let u = 0; u < 48; u++) {
    let r = Math.imul(Math.imul(C_arr[u] ^ g1, 16777619) ^ g0, 16777619);
    const p = r >>> 4;
    r &= 15;
    if (c[p] !== r) { c[p] = r; n[p] = 0.5; o[p] = k[p] = 0; }
    const j = u * 2 + 1;
    X[j] = p;
    Q[j] = Math.log(1 / n[p] - 1);
    const h = Math.imul((u + k[p] * 99) ^ g0, 16777619) >>> 4;
    X[j - 1] = h;
    Q[j - 1] = Math.log(1 / n[h] - 1) * 0.5;
    if (u < 7) S = S * 4 + (!o[h] ? 2 : 0) + (!o[p] ? 1 : 0);
  }
  U_arr[21] = U_arr[0] + '^' + S;
  for (let u = 0; u < 22; u++) {
    const key = u + U_arr[u];
    let w = Z[key];
    if (!w) {
      if (usePool) {
        w = POOL.subarray(poolOff, poolOff += 98);
        w[97] = 0;
      } else {
        w = new Float32Array(98);
        w.fill(-0.0016, 0, 97);
      }
      Z[key] = w;
    }
    W[u] = w;
    for (let j = 97; j--;) t += w[j] * Q[j];
  }
  const prob = 0.99999 / (1 + Math.exp(-t));
  const bit = bits[I++];
  ideal -= Math.log2(bit ? prob : 1 - prob);
  const err = bit - prob;
  for (let u = 0; u < 22; u++) {
    const w = W[u];
    const lr = err * (1 / 18e3 + 1 / (w[97] = (w[97] || 1372) + 28));
    for (let j = 97; j--;) w[j] += lr * Q[j];
  }
  for (let u = 0; u < 96; u++) {
    const p = X[u];
    k[p] = (k[p] * 2 + 1 + bit) & 255;
    n[p] += (bit - n[p]) / (++o[p] + 0.18);
  }
  return bit;
}

const Ubuf = new Array(22);

function F(s, w, p, g, e, x) {
  const h = s.length;
  const s1 = s.slice(-1), s2 = s.slice(-2), s3 = s.slice(-3), s4 = s.slice(-4), s5 = s.slice(-5);
  const x2 = x.slice(-2), x3 = x.slice(-3);
  const x10 = x.slice(-10);
  let vc10 = '';
  for (let q = 0; q < x10.length; q++) vc10 += x10[q] === '0' ? '0' : '1';
  const mh9 = Math.min(h, 9), mh6 = Math.min(h, 6);
  const p63 = p & 63;

  let oL = 0, f;
  for (; ++oL < h - 1 && !(f = l.get(s.slice(oL))););
  const pref = s.slice(0, oL);
  const pref2 = pref.slice(0, 2);
  const mlen6 = Math.min(h - pref.length, 6);
  const mlen5 = Math.min(h - pref.length, 5);

  let aL = Math.min(h, 10), d;
  for (; --aL > 2 && !(d = m.get(s.slice(-aL))););
  const a10 = Math.min(aL, 10), a5 = Math.min(aL, 5);

  let U = -1, chCnt = 0, rIdx, cIdx = 0, u = null, myM = 0, ySib = 0;
  let iStr = '', lcp1 = 0, z3col = '', d1f = '', t2s1 = '', i3 = '', im3 = '', hw6 = 0, hw2s1 = '';

  function recompute() {
    lcp1 = C(s, tPrev);
    const zn = z.length;
    const z1 = zn >= 2 ? z[zn - 2] : tPrev;
    const z0 = zn >= 3 ? z[zn - 3] : tPrev;
    const tl1 = tPrev.slice(lcp1), sl1 = s.slice(lcp1);
    const lcp2 = C(s, z1), lcp3 = C(s, z0);
    iStr = s.slice(w[0]);
    const sw0m1 = s.slice(w[0] - 1), sw1 = s.slice(w[1]);
    // family words: last 3 words emitted under this node (indices >= rIdx)
    const famSt = rIdx === undefined ? zn : Math.max(rIdx, zn - 3);
    let fam1 = '', fam2 = '';
    for (let q = famSt; q < zn; q++) {
      if (q > famSt) { fam1 += ','; fam2 += ','; }
      fam1 += z[q].slice(h);
      fam2 += z[q].slice(h, h + 2);
    }
    const z3St = Math.max(0, zn - 3);
    let z3h3 = '';
    z3col = '';
    for (let q = z3St; q < zn; q++) {
      if (q > z3St) { z3h3 += ','; z3col += ','; }
      z3h3 += z[q].slice(h, h + 3);
      if (h < z[q].length) z3col += z[q][h];
    }
    const Ustr = '^' + U;
    const tl1_3 = tl1.slice(0, 3);
    const arr = [
      s1, s2, s3, s4, s5, s.slice(-6), s.slice(-7),
      iStr + Ustr, sw0m1 + Ustr, sw1 + Ustr, h + s1 + Ustr, w[0] + ',' + h + Ustr,
      tPrev[h] + s4 + Ustr, tPrev.slice(-2) + s1 + Ustr, vc10 + Ustr, fam1 + Ustr,
      iStr + chCnt + Ustr, s3 + chCnt + Ustr, s1 + chCnt + Ustr, fam2 + Ustr,
      iStr, s2 + h, z3h3 + s2, s5 + U, iStr + h, w + s1,
      lcp1 + ',' + tl1_3 + s2, tl1 + ',' + sl1, (h - lcp1) + ',' + tl1_3 + ',' + sl1, sl1 + ',' + tPrev[lcp1],
      p + ',' + s2, myM + ',' + s2, g + ',' + s2, e + ',' + s2, tPrev.slice(lcp1 - 1, lcp1 + 3) + ',' + s2,
      myM + ',' + U, p + ',' + iStr, x.slice(-8), x.slice(-5) + s1,
      z1.slice(lcp2) + ',' + s.slice(lcp2), (h - lcp3) + ',' + z0.slice(lcp3, lcp3 + 3) + ',' + s.slice(lcp3),
      tl1.slice(0, 2) + ',' + z1.slice(lcp2, lcp2 + 2) + ',' + sl1
    ];
    if (!u) u = new Int32Array(48);
    for (let q = 0; q < 42; q++) u[q] = A(q + '^' + arr[q], 0);
    // cache invariant selector bases!
    hw6 = Math.min(h - w[0], 6);
    hw2s1 = Math.min(h - w[0], 2) + s1;
    i3 = iStr.slice(0, 3) + U;
    im3 = iStr.slice(-3);
    t2s1 = tPrev.slice(h, h + 2) + s1;
    d1f = Math.min(h - lcp1, 4) + s.slice(lcp1, lcp1 + 2);
  }

  function ask(gStr, g0, g1, gType) {
    if (!u) recompute();
    const qb = mask => mask ? (gType === 0 ? mask & 1 : gType === 1 ? (mask >>> (U + 2) ? 1 : 0) : (mask >>> (cIdx + 1) & 1)) : 2;
    const mb = qb(f), smb = qb(d);
    const mrem = pop4(f >>> (U + 2)), srem = pop4(d >>> (U + 2));
    u[42] = A('50^' + (d ? smb + ',' + srem + ',' + a10 : ''), 0);
    u[43] = A('51^' + qb(e) + ',' + pop4(e >>> (U + 2)), 0);
    if (f) {
      const pfx = mb + ',' + pref + ',';
      u[44] = A('52^' + pfx + mrem, 0);
      u[45] = A('53^' + pfx + s1, 0);
      u[46] = A('54^' + pfx + mrem + ',' + mlen6, 0);
      u[47] = A('55^' + pfx + (f & 63), 0);
    } else {
      u[44] = 1; u[45] = 2; u[46] = 3; u[47] = 4;
    }
    const Fch = gStr[0];
    Ubuf[0] = Fch + mh9;
    Ubuf[1] = Fch + hw6;
    Ubuf[2] = Fch + s2 + U;
    Ubuf[3] = Fch + s5;
    Ubuf[4] = Fch + ((myM & 127) * 8 + Math.min(chCnt, 4));
    Ubuf[5] = Fch + x3;
    Ubuf[6] = Fch + (p63 * 8 + mh6);
    Ubuf[7] = f ? Fch + mb + pref2 : Fch;
    Ubuf[8] = f ? Fch + (mb * 64 + mrem * 8 + mlen5) : Fch;
    Ubuf[9] = d ? Fch + (smb * 64 + srem * 8 + a5) : Fch;
    Ubuf[10] = gStr + s2;
    Ubuf[11] = gStr + i3;
    Ubuf[12] = gStr + s3;
    Ubuf[13] = gStr + hw2s1;
    Ubuf[14] = gStr + z3col;
    Ubuf[15] = gStr + s4;
    Ubuf[16] = gStr + t2s1;
    Ubuf[17] = gStr + im3;
    Ubuf[18] = gStr + d1f;
    Ubuf[19] = gStr + x2;
    Ubuf[20] = gStr + (myM & 63);
    return v(gStr, g0, g1, u, Ubuf);
  }

  if (ask('e0', 101, 48, 0)) {
    myM = 1;
    tPrev = s;
    w = [h, ...w];
    u = null;
    z.push(s);
  }
  rIdx = z.length;
  for (;;) {
    if (!(!chCnt && !myM)) {
      const mCode = 48 + (myM & 1) + (!chCnt ? 2 : 0);
      if (!ask('m' + String.fromCharCode(mCode), 109, mCode, 1)) break;
    }
    for (cIdx = U; ++cIdx < 25;) {
      const chCode = b.charCodeAt(cIdx);
      if (ask('l' + b[cIdx], 108, chCode, 2)) break;
    }
    myM |= 2 << cIdx;
    ySib = F(s + b[cIdx], w, myM, p, ySib, x + ph[cIdx]);
    U = cIdx;
    u = null;
    chCnt++;
  }
  l.set(s, myM);
  for (let q = Math.min(h, 9); q > 2; q--) m.set(s.slice(-q), myM);
  return myM;
}

const t0 = Date.now();
let prevRoot = 0;
for (const ch of b0) {
  prevRoot = F(ch, [0, 0], 0, 0, prevRoot, ph[b.indexOf(ch)]);
}
const ms = Date.now() - t0;
const mu = process.memoryUsage();
console.log(mode, 'words:', z.length, 'decisions:', I, 'ideal144:', (ideal / Math.log2(144)).toFixed(2),
  'ms:', ms, 'rss:', (mu.rss / 1048576).toFixed(0) + 'MB',
  'heap:', (mu.heapUsed / 1048576).toFixed(0) + 'MB',
  'ab:', (mu.arrayBuffers / 1048576).toFixed(0) + 'MB',
  'zKeys:', Object.keys(Z).length);
