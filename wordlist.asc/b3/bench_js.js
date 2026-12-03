// Benchmark exact JS runtime, peak RSS, and ideal144 of rep_s15_s16 (56 ctx, 24 sel, no sufOr, no APM)
// Usage: node --max-old-space-size=6000 bench_js.js [f32|arr] [map|obj|hash23]
const fs = require('fs');
const modeW = process.argv[2] || 'f32'; // f32 or arr
const modeM = process.argv[3] || 'obj'; // map, obj, or hash23

const ORD = 'seiarlntoudygmcpbhfvwkzxjq';
const B0 = 'stacflghwvebkmyrpdinoujqzx';
const W = fs.readFileSync('/Users/senokay/Works/git/golfhorse/wordlist.asc/wordlist.asc', 'utf8').split('\n').filter(Boolean);

// Build trie + bits
const rank = {}, rank0 = {};
[...ORD].forEach((c, i) => rank[c] = i);
[...B0].forEach((c, i) => rank0[c] = i);
function Node() { return { w: 0, ch: [] }; }
const root = Node();
for (const w of W) {
  let n = root;
  for (const c of w) {
    let k = n.ch.find(x => x[0] == c);
    if (!k) n.ch.push(k = [c, Node()]);
    n = k[1];
  }
  n.w = 1;
}
function srt(n, isR) {
  const rk = isR ? rank0 : rank;
  n.ch.sort((a, b) => rk[a[0]] - rk[b[0]]);
  for (const x of n.ch) srt(x[1], false);
}
srt(root, true);
const bits = [];
(function dfs0(n, s) {
  if (s) bits.push(n.w);
  if (!s) { for (const ch of n.ch) dfs0(ch[1], ch[0]); return; }
  let last = -1, k = 0;
  for (;;) {
    const c = n.ch[k];
    if (!(k === 0 && !n.w && s)) bits.push(c ? 1 : 0);
    if (!c) break;
    const r = rank[c[0]];
    for (let l = last + 1; l < 25; l++) { bits.push(l === r ? 1 : 0); if (l === r) break; }
    dfs0(c[1], s + c[0]);
    last = r; k++;
  }
})(root, '');

const t0 = Date.now();
const M = 1 << 28;
const n = new Float32Array(M).fill(0.5);
const o = new Uint8ClampedArray(M);
const cTag = new Uint8Array(M);
const H = new Uint8Array(M);
const z = Object.create(null);
const out = [];

const A = (c, h, k = c.length) => { for (; k--;) h = Math.imul(h ^ c.charCodeAt(k), 16777619); return h; };
const P6 = s => s.replace(/[aeiou]/g, 0).replace(/y/g, 1).replace(/[sxzc]/g, 2).replace(/[tdnlr]/g, 3).replace(/[pbmfvw]/g, 4).replace(/[gkhjq]/g, 5);
const pc = x => { x -= (x >>> 1) & 0x55555555; x = (x & 0x33333333) + ((x >>> 2) & 0x33333333); return (((x + (x >>> 4)) & 0x0F0F0F0F) * 0x01010101) >>> 24; };
const mbOf = (m, g0, l, ci) => g0 == 'E' ? m >>> 26 : g0 == 'M' ? ((m & 67108863) >>> (l + 1) ? 1 : 0) : (m >>> ci) & 1;

// Match tables
const nmObj = modeM === 'obj' ? Object.create(null) : null;
const smObj = modeM === 'obj' ? Object.create(null) : null;
const nmMap = modeM === 'map' ? new Map() : null;
const smMap = modeM === 'map' ? new Map() : null;
const HM = 1 << 23, HMASK = HM - 1;
const hNM = modeM === 'hash23' ? new Int32Array(HM) : null;
const hNMT = modeM === 'hash23' ? new Uint8Array(HM) : null;
const hSM = modeM === 'hash23' ? new Int32Array(HM) : null;
const hSMT = modeM === 'hash23' ? new Uint8Array(HM) : null;

const getNM = s => {
  if (modeM === 'obj') return nmObj[s];
  if (modeM === 'map') return nmMap.get(s);
  const h = A(s, 0), i = h & HMASK, tg = (h >>> 23) & 255;
  return hNM[i] && hNMT[i] === tg ? hNM[i] & 134217727 : undefined;
};
const setNM = (s, m) => {
  if (modeM === 'obj') { nmObj[s] = m; return; }
  if (modeM === 'map') { nmMap.set(s, m); return; }
  const h = A(s, 0), i = h & HMASK; hNMT[i] = (h >>> 23) & 255; hNM[i] = m | (1 << 27);
};
const getSM = s => {
  if (modeM === 'obj') return smObj[s];
  if (modeM === 'map') return smMap.get(s);
  const h = A(s, 0), i = h & HMASK, tg = (h >>> 23) & 255;
  return hSM[i] && hSMT[i] === tg ? hSM[i] & 134217727 : undefined;
};
const setSM = (s, m) => {
  if (modeM === 'obj') { smObj[s] = m; return; }
  if (modeM === 'map') { smMap.set(s, m); return; }
  const h = A(s, 0), i = h & HMASK; hSMT[i] = (h >>> 23) & 255; hSM[i] = m | (1 << 27);
};

let I = 0, totalBits = 0, t = '';
const NCTX = 56, QLEN = NCTX * 2 + 1;
const xBuf = new Int32Array(NCTX * 2);
const qBuf = new Float64Array(QLEN);
qBuf[QLEN - 1] = -5;

function v(g, C, U) {
  const g0 = g[0];
  for (let k = 0; k < NCTX; k++) {
    let hh = A(g, C[k]);
    const r = hh >>> 4, tag = hh & 15;
    if (cTag[r] !== tag) { cTag[r] = tag; n[r] = 0.5; o[r] = H[r] = 0; }
    const j2 = A(g0, k + H[r] * 99) >>> 4;
    xBuf[k * 2] = j2;
    qBuf[k * 2] = Math.log(1 / n[j2] - 1) * 0.5;
    xBuf[k * 2 + 1] = r;
    qBuf[k * 2 + 1] = Math.log(1 / n[r] - 1);
  }
  let seen = U[1];
  for (let j = 0; j < 14; j++) seen += (j ? ',' : '') + !o[xBuf[j]];
  U.push(seen);

  let logit = 0;
  const ws = [];
  for (let i = 0; i < U.length; i++) {
    const key = i + U[i];
    let wv = z[key];
    if (!wv) {
      if (modeW === 'f32') { wv = new Float32Array(QLEN + 1).fill(-0.0014); wv[QLEN] = 0; }
      else { wv = new Array(QLEN + 1).fill(-0.0014); wv[QLEN] = 0; }
      z[key] = wv;
    }
    ws.push(wv);
    for (let j = QLEN; j--;) logit += wv[j] * qBuf[j];
  }
  const p = 0.99999 / (1 + Math.exp(-logit));
  const b = bits[I++];
  totalBits -= Math.log2(b ? p : 1 - p);

  for (let i = 0; i < ws.length; i++) {
    const wv = ws[i];
    const cnt = wv[QLEN] = wv[QLEN] ? wv[QLEN] + 70 : 1800;
    const e = (b - p) * (1 / 18000 + 1 / cnt);
    for (let j = QLEN; j--;) wv[j] += e * qBuf[j];
  }
  for (let i = 0; i < NCTX * 2; i++) {
    const j = xBuf[i];
    H[j] -= ~H[j] - b;
    n[j] += (b - n[j]) / (++o[j] + 0.15);
  }
  return b;
}

const calcLcp = (a, b) => { let i = 0; while (i < a.length && a[i] === b[i]) i++; return i; };

function F(s, w, parentMask, ancMask, gpMask, prevSibMask) {
  const h = s.length;
  let l = -1, k = 0, r, u = 0, myMask = 0;

  let matchMask = -1, matchLen = 0, matchPref = '';
  let sMatchMask = -1, sMatchLen = 0;
  for (let kk = 1; kk <= h - 2; kk++) {
    const mm = getNM(s.slice(kk));
    if (mm !== undefined) { matchMask = mm; matchLen = h - kk; matchPref = s.slice(0, kk); break; }
  }
  for (let L = h - 1; L >= 3; L--) {
    const mm = getSM(s.slice(-L));
    if (mm !== undefined) { sMatchMask = mm; sMatchLen = L; break; }
  }

  let lcp1 = 0, lcp2 = 0, lcp3 = 0;
  const C_arr = new Int32Array(NCTX);

  function compStatic() {
    if (u) return;
    u = 1;
    lcp1 = calcLcp(s, t);
    const t2 = out.length >= 2 ? out[out.length - 2] : t;
    const t3 = out.length >= 3 ? out[out.length - 3] : t;
    lcp2 = calcLcp(s, t2);
    lcp3 = calcLcp(s, t3);
    const p = s.slice(w[0]), s1 = s.slice(-1), s2 = s.slice(-2), s3 = s.slice(-3);
    const tl1 = t.slice(lcp1), sl1 = s.slice(lcp1);
    const tl2 = t2.slice(lcp2), sl2 = s.slice(lcp2);
    const tl3 = t3.slice(lcp3), sl3 = s.slice(lcp3);
    const ph8 = P6(s.slice(-8));
    const list = [
      s1, s2, s3, s.slice(-4), s.slice(-5), s.slice(-6), s.slice(-7),
      ...[
        p, s.slice(w[0] - 1), s.slice(w[1]), h + s1, [w[0], h], t[h] + s.slice(-4),
        t.slice(-2) + s1, s.slice(-10).replace(/[aeiou]/g, 0).replace(/[^0]/g, 1),
        out.slice(-3).slice(r - out.length || 9).map(x => x.slice(h)),
        p + k, s3 + k, s1 + k, out.slice(-3).slice(r - out.length || 9).map(x => x.slice(h, h + 2))
      ].map(x => x + '^' + l),
      p, s2 + h, out.slice(-3).map(x => x.slice(h, h + 3)) + s2, s.slice(-5) + l,
      out.slice(-2).map(x => x.slice(h - 1, h + 2)) + p, p + h, out.slice(-3).map(x => x.slice(h - 2, h + 1)),
      w + s1,
      lcp1 + '^' + tl1.slice(0, 3) + s2, tl1 + '^' + sl1, (h - lcp1) + '^' + tl1.slice(0, 3) + '^' + sl1,
      sl1 + '^' + t[lcp1], t.slice(lcp1 - 1, lcp1 + 3) + '^' + s2,
      parentMask + '^' + s2, myMask + '^' + s2, myMask + '^' + l, ancMask + '^' + (h - w[0]) + s1,
      parentMask + '^' + p, gpMask + '^' + s2, prevSibMask + '^' + s2,
      ph8, ph8.slice(-5) + s1,
      tl2 + '^' + sl2, tl3 + '^' + sl3, (h - lcp3) + '^' + tl3.slice(0, 3) + '^' + sl3,
      tl1.slice(0, 2) + ',' + tl2.slice(0, 2) + '^' + sl1
    ];
    for (let j = 0; j < list.length; j++) C_arr[j] = A(j + '_' + list[j], 0);
  }

  function q(g, ci = -1) {
    compStatic();
    const p = s.slice(w[0]), s1 = s.slice(-1), s2 = s.slice(-2), s3 = s.slice(-3), g0 = g[0];
    const mb = matchMask >= 0 ? mbOf(matchMask, g0, l, ci) : 2;
    const smb = sMatchMask >= 0 ? mbOf(sMatchMask, g0, l, ci) : 2;
    const psm = prevSibMask ? mbOf(prevSibMask, g0, l, ci) : 2;
    const mrem = matchMask >= 0 ? Math.min(pc((matchMask & 67108863) >>> (l + 1)), 4) : 0;
    const srem = sMatchMask >= 0 ? Math.min(pc((sMatchMask & 67108863) >>> (l + 1)), 4) : 0;
    const ml = Math.min(matchLen, 9), ml6 = Math.min(matchLen, 6), sl = Math.min(sMatchLen, 10);
    const dyn = [
      matchMask >= 0 ? 'M1' + mb + '_' + matchPref + '_' + ml6 : 'M1N',
      matchMask >= 0 ? 'M3' + mb + '_' + ml + '_' + mrem : 'M3N',
      sMatchMask >= 0 ? 'S1' + smb + '_' + sl + '_' + srem : 'S1N',
      'V3' + psm + '_' + s2,
      matchMask >= 0 ? 'M1b' + mb + '_' + matchPref + '_' + mrem : 'M1bN',
      matchMask >= 0 ? 'M1c' + mb + '_' + matchPref + '_' + s1 : 'M1cN',
      sMatchMask >= 0 ? 'S1c' + smb + '_' + Math.min(sMatchLen, 8) + '_' + srem + '_' + s1 : 'S1cN',
      'V3b' + psm + '_' + (prevSibMask ? Math.min(pc((prevSibMask & 67108863) >>> (l + 1)), 4) : 5),
      matchMask >= 0 ? 'N1' + mb + '_' + matchPref + '_' + ml6 + '_' + mrem : 'N1N',
      matchMask >= 0 ? 'N4' + mb + '_' + matchPref + '_' + (matchMask & 31) : 'N4N'
    ];
    for (let j = 0; j < dyn.length; j++) C_arr[46 + j] = A(dyn[j], 0);

    const U = [
      g, g0 + Math.min(h, 9), g0 + Math.min(p.length, 6), g + s2, g + p.slice(0, 3) + l,
      g + s3, g0 + s2 + l, g + Math.min(h - w[0], 2) + s1, g + out.slice(-3).map(x => x[h]),
      g + s.slice(-4), g + t.slice(h, h + 2) + s1, g0 + s.slice(-5), g + p.slice(-3),
      g + 'D' + Math.min(h - lcp1, 4) + s.slice(lcp1, lcp1 + 2),
      g0 + 'K' + (myMask & 63) + Math.min(k, 4),
      g0 + 'Q' + (ancMask & 31) + Math.min(p.length, 4),
      g0 + 'P' + P6(s3),
      g + 'F' + P6(s2),
      g0 + 'R' + (parentMask & 31) + Math.min(h, 6),
      matchMask >= 0 ? g0 + 'X' + mb + matchPref.slice(0, 2) : g0 + 'XN',
      g + 'K' + (myMask & 31),
      matchMask >= 0 ? g0 + 'MR' + mb + mrem + Math.min(matchLen, 5) : g0 + 'MRN',
      sMatchMask >= 0 ? g0 + 'SR' + smb + srem + Math.min(sMatchLen, 5) : g0 + 'SRN'
    ];
    return v(g, C_arr, U);
  }

  const e = s && q('E');
  if (e) { myMask |= 1 << 26; t = s; w = [h, ...w]; u = 0; out.push(s); }
  r = out.length;

  let nextAnc = e ? myMask : ancMask, psm = 0, c;
  for (; !k & !e && s || q('M' + !!e + !k); l = c, u = 0, k++) {
    for (c = l; ++c < 25 && !q('L' + ORD[c], c););
    myMask |= 1 << c;
    if (e) nextAnc = myMask;
    psm = F(s + ORD[c], w, myMask, nextAnc, parentMask, psm);
  }
  if (h >= 1) {
    setNM(s, myMask);
    for (let L = Math.min(h, 12); L >= 3; L--) setSM(s.slice(-L), myMask);
  }
  return myMask;
}

let psm0 = 0;
for (const ch of B0) psm0 = F(ch, [0, 0], 0, 0, 0, psm0);

const ms = Date.now() - t0;
console.log(`modeW=${modeW} modeM=${modeM} ideal144=${(totalBits / Math.log2(144)).toFixed(2)} ms=${ms} out=${out.length} mem=${(process.memoryUsage().rss / 1e9).toFixed(2)}GB`);
