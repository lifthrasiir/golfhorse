// Benchmark offset-pool (zero subarray objects!), hashed flat pool, and Pareto-trimmed 40-ctx / 19-sel!
const { makeBits } = require('./build.js');
const b0 = 'actlfsgwhbkjvpmdyeirzoqnux';
const b = 'seyirlnouagtdmcphbwfvqjxzk';
const ph = '20103330005334245444455225';
const bits = makeBits(b0, b);

const mode = process.argv[2] || 'off48_22';
const trim = mode === 'off40_19' || mode === 'off38_18';
const trim2 = mode === 'off38_18';

const NCTX = trim2 ? 38 : trim ? 40 : 48;
const NINP = NCTX * 2 + 1;
const STRIDE = NINP + 1; // +1 for update count
const NSEL = trim2 ? 18 : trim ? 19 : 22;

const M = 1 << 28;
const n = new Float32Array(M).fill(0.5);
const o = new Uint8ClampedArray(M);
const c = new Uint8Array(M);
const k = new Uint8Array(M);
const X = new Int32Array(NCTX * 2);
const Q = new Float64Array(NINP);
Q[NINP - 1] = -5;
const W = new Int32Array(NSEL);
const z = [];
const l = new Map();
const m = new Map();

// Offset pool: 1 single Float32Array, zero subarray allocations!
const maxKeys = 1400000;
const P = new Float32Array(maxKeys * STRIDE).fill(-0.0016);
let Ioff = 0;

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

let Ibit = 0;
let ideal = 0;
let tPrev = '';

function v(g0, g1, C_arr, U_arr) {
  let t = 0, S = 0;
  for (let u = 0; u < NCTX; u++) {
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
  U_arr[NSEL - 1] = U_arr[0] + '^' + S;
  for (let u = 0; u < NSEL; u++) {
    const key = u + U_arr[u];
    const off = W[u] = z[key] || (z[key] = Ioff += STRIDE);
    for (let j = NINP; j--;) t += P[off + j] * Q[j];
  }
  const prob = 0.99999 / (1 + Math.exp(-t));
  const bit = bits[Ibit++];
  ideal -= Math.log2(bit ? prob : 1 - prob);
  const err = bit - prob;
  for (let u = 0; u < NSEL; u++) {
    const off = W[u];
    const cnt = P[off + NINP] = (P[off + NINP] < 1 ? 1372 : P[off + NINP]) + 28;
    const lr = err * (1 / 18e3 + 1 / cnt);
    for (let j = NINP; j--;) P[off + j] += lr * Q[j];
  }
  for (let u = NCTX * 2; u--;) {
    const p = X[u];
    k[p] = (k[p] * 2 + 1 + bit) & 255;
    n[p] += (bit - n[p]) / (++o[p] + 0.18);
  }
  return bit;
}

const Ubuf = new Array(NSEL);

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
    let arr;
    if (!trim) {
      arr = [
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
    } else if (!trim2) {
      // 40 contexts: 37 static (dropped 7 p^l, 18 pk^l, 39 parM_s2, 34 lcp1_sltc, 32 lcp1_dt3sl) + 3 dynamic (dropped 57 S1, 81 M1d, 73 M1c)
      arr = [
        s1, s2, s3, s4, s5, s.slice(-6), s.slice(-7),
        sw0m1 + Ustr, sw1 + Ustr, h + s1 + Ustr, w[0] + ',' + h + Ustr,
        tPrev[h] + s4 + Ustr, tPrev.slice(-2) + s1 + Ustr, vc10 + Ustr, fam1 + Ustr,
        s3 + chCnt + Ustr, s1 + chCnt + Ustr, fam2 + Ustr,
        iStr, s2 + h, z3h3 + s2, s5 + U, iStr + h, w + s1,
        lcp1 + ',' + tl1_3 + s2, tl1 + ',' + sl1,
        myM + ',' + s2, g + ',' + s2, e + ',' + s2, tPrev.slice(lcp1 - 1, lcp1 + 3) + ',' + s2,
        myM + ',' + U, p + ',' + iStr, x.slice(-8), x.slice(-5) + s1,
        z1.slice(lcp2) + ',' + s.slice(lcp2), (h - lcp3) + ',' + z0.slice(lcp3, lcp3 + 3) + ',' + s.slice(lcp3),
        tl1.slice(0, 2) + ',' + z1.slice(lcp2, lcp2 + 2) + ',' + sl1
      ];
    } else {
      // 38 contexts: 35 static (also drop 41 myM_l, 44 gpM_s2) + 3 dynamic
      arr = [
        s1, s2, s3, s4, s5, s.slice(-6), s.slice(-7),
        sw0m1 + Ustr, sw1 + Ustr, h + s1 + Ustr, w[0] + ',' + h + Ustr,
        tPrev[h] + s4 + Ustr, tPrev.slice(-2) + s1 + Ustr, vc10 + Ustr, fam1 + Ustr,
        s3 + chCnt + Ustr, s1 + chCnt + Ustr, fam2 + Ustr,
        iStr, s2 + h, z3h3 + s2, s5 + U, iStr + h, w + s1,
        lcp1 + ',' + tl1_3 + s2, tl1 + ',' + sl1,
        myM + ',' + s2, e + ',' + s2, tPrev.slice(lcp1 - 1, lcp1 + 3) + ',' + s2,
        p + ',' + iStr, x.slice(-8), x.slice(-5) + s1,
        z1.slice(lcp2) + ',' + s.slice(lcp2), (h - lcp3) + ',' + z0.slice(lcp3, lcp3 + 3) + ',' + s.slice(lcp3),
        tl1.slice(0, 2) + ',' + z1.slice(lcp2, lcp2 + 2) + ',' + sl1
      ];
    }
    if (!u) u = new Int32Array(NCTX);
    for (let q = 0; q < arr.length; q++) u[q] = A(q + '^' + arr[q], 0);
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
    if (!trim) {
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
    } else {
      const off = NCTX - 3;
      u[off] = A('51^' + qb(e) + ',' + pop4(e >>> (U + 2)), 0);
      if (f) {
        const pfx = mb + ',' + pref + ',';
        u[off + 1] = A('52^' + pfx + mrem, 0);
        u[off + 2] = A('55^' + pfx + (f & 63), 0);
      } else {
        u[off + 1] = 1; u[off + 2] = 4;
      }
    }
    const Fch = gStr[0];
    let si = 0;
    Ubuf[si++] = Fch + mh9;
    Ubuf[si++] = Fch + hw6;
    Ubuf[si++] = Fch + s2 + U;
    Ubuf[si++] = Fch + s5;
    Ubuf[si++] = Fch + ((myM & 127) * 8 + Math.min(chCnt, 4));
    if (!trim2) Ubuf[si++] = Fch + x3;
    Ubuf[si++] = Fch + (p63 * 8 + mh6);
    if (!trim) {
      Ubuf[si++] = f ? Fch + mb + pref2 : Fch;
      Ubuf[si++] = f ? Fch + (mb * 64 + mrem * 8 + mlen5) : Fch;
    }
    Ubuf[si++] = d ? Fch + (smb * 64 + srem * 8 + a5) : Fch;
    Ubuf[si++] = gStr + s2;
    Ubuf[si++] = gStr + i3;
    Ubuf[si++] = gStr + s3;
    Ubuf[si++] = gStr + hw2s1;
    Ubuf[si++] = gStr + z3col;
    Ubuf[si++] = gStr + s4;
    Ubuf[si++] = gStr + t2s1;
    Ubuf[si++] = gStr + im3;
    Ubuf[si++] = gStr + d1f;
    Ubuf[si++] = gStr + x2;
    if (!trim) Ubuf[si++] = gStr + (myM & 63);
    return v(g0, g1, u, Ubuf);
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
console.log(mode, 'ideal144:', (ideal / Math.log2(144)).toFixed(2),
  'ms:', ms, 'rss:', (mu.rss / 1048576).toFixed(0) + 'MB',
  'heap:', (mu.heapUsed / 1048576).toFixed(0) + 'MB',
  'ab:', (mu.arrayBuffers / 1048576).toFixed(0) + 'MB',
  'zKeys:', Ioff / STRIDE);
