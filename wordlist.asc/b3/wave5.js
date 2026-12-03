const fs = require('fs');
const { Worker, isMainThread, workerData, parentPort } = require('worker_threads');

const ORD = 'seiarlntoudygmcpbhfvwkzxjq';
const B0_WARM = 'stacflghwvebkmyrpdinoujqzx';
const B0_WARM2 = 'tacflghwvebkmyrsdpinoujqzx';
const B0_WARM3 = 'catlfghwvebkmyrsdpinoujqzx';
const WORDLIST_PATH = '/Users/senokay/Works/git/golfhorse/wordlist.asc/wordlist.asc';

function buildStream(b0, b) {
  const W = fs.readFileSync(WORDLIST_PATH, 'utf8').split('\n').filter(Boolean);
  const rank = {}; [...b].forEach((c, i) => rank[c] = i);
  const rank0 = {}; [...b0].forEach((c, i) => rank0[c] = i);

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
  function srt(n, isRoot) {
    const rk = isRoot ? rank0 : rank;
    n.ch.sort((a, bb) => rk[a[0]] - rk[bb[0]]);
    for (const x of n.ch) srt(x[1], false);
  }
  srt(root, true);

  const bits = [];
  const customRoot = (b0 !== b);
  function dfs(n, s) {
    if (s) bits.push(n.w);
    if (!s && customRoot) {
      for (const ch of n.ch) dfs(ch[1], ch[0]);
      return;
    }
    let last = -1, k = 0;
    for (;;) {
      const c = n.ch[k];
      if (!(k === 0 && !n.w && s)) bits.push(c ? 1 : 0);
      if (!c) break;
      const r = rank[c[0]];
      for (let l = last + 1; l < 25; l++) {
        bits.push(l === r ? 1 : 0);
        if (l === r) break;
      }
      dfs(c[1], s + c[0]);
      last = r; k++;
    }
  }
  dfs(root, '');
  return { bits: Uint8Array.from(bits), wordCount: W.length };
}

function popcnt(x) {
  x = x - ((x >>> 1) & 0x55555555);
  x = (x & 0x33333333) + ((x >>> 2) & 0x33333333);
  return (((x + (x >>> 4)) & 0x0F0F0F0F) * 0x01010101) >>> 24;
}

const PHON6 = {};
for (const c of 'aeiou') PHON6[c] = '0';
PHON6['y'] = '1';
for (const c of 'sxzc') PHON6[c] = '2';
for (const c of 'tdnlr') PHON6[c] = '3';
for (const c of 'pbmfvw') PHON6[c] = '4';
for (const c of 'gkhjq') PHON6[c] = '5';

const PHON8 = {};
for (const c of 'ie') PHON8[c] = '0';
for (const c of 'aou') PHON8[c] = '1';
PHON8['y'] = '2';
for (const c of 'sxz') PHON8[c] = '3';
for (const c of 'td') PHON8[c] = '4';
for (const c of 'nlr') PHON8[c] = '5';
for (const c of 'pbmfv') PHON8[c] = '6';
for (const c of 'cgkhwjq') PHON8[c] = '7';

function toPhon(s, tbl) { let o = ''; for (let i = 0; i < s.length; i++) o += tbl[s[i]] || '9'; return o; }

function runExperiment(name) {
  const b0 = name === 'w5_b0_2' ? B0_WARM2 : name === 'w5_b0_3' ? B0_WARM3 : B0_WARM;
  const { bits, wordCount } = buildStream(b0, ORD);
  const log144 = Math.log2(144);

  let wInit = -0.002, lrFloor = 1 / 11000, lrStep = 42, lrBase = 1050;
  if (name === 'w5_lr_6k') { wInit = -0.0025; lrFloor = 1 / 6000; lrStep = 22; lrBase = 550; }
  if (name === 'w5_lr_8k') { wInit = -0.002; lrFloor = 1 / 8000; lrStep = 30; lrBase = 750; }
  if (name === 'w5_lr_14k') { wInit = -0.0015; lrFloor = 1 / 14000; lrStep = 55; lrBase = 1400; }

  const useLcp2 = name === 'w5_lcp2' || name === 'w5_super';
  const usePhon8 = name === 'w5_phon8' || name === 'w5_super';
  const useSelMore = name === 'w5_sel_more' || name === 'w5_super';
  const useSqrtLr = name === 'w5_sqrt_lr';
  const useFastHash = name === 'w5_fast_hash';
  const phonTbl = usePhon8 ? PHON8 : PHON6;

  const M = 1 << 28;
  const n = new Float32Array(M).fill(0.5);
  const o = new Uint8ClampedArray(M);
  const cTag = new Uint8Array(M);
  const H = new Uint8Array(M);
  const z = Object.create(null);
  const out = [];

  const A = (str, h = 0) => {
    for (let k = str.length; k--;) h = Math.imul(h ^ str.charCodeAt(k), 16777619);
    return h;
  };

  let I = 0;
  let totalBits = 0;
  let t = '';

  // Map vs fast Int32Array hash tables
  const nodeMask = useFastHash ? null : new Map();
  const sufMask = useFastHash ? null : new Map();
  const sufMask2 = useFastHash ? null : new Map();
  const sufOr = useFastHash ? null : new Map();

  const HM = 1 << 22, HMASK = HM - 1;
  const hNode = useFastHash ? new Int32Array(HM) : null; // store mask | (1<<27) so 0 = empty; tag in hNodeT
  const hNodeT = useFastHash ? new Uint8Array(HM) : null;
  const hSuf = useFastHash ? new Int32Array(HM) : null;
  const hSuf2 = useFastHash ? new Int32Array(HM) : null;
  const hSufOr = useFastHash ? new Int32Array(HM) : null;
  const hSufT = useFastHash ? new Uint8Array(HM) : null;

  const getNM = s => {
    if (!useFastHash) return nodeMask.get(s);
    const hh = A(s);
    const idx = hh & HMASK;
    const tag = (hh >>> 22) & 255;
    if (hNode[idx] && hNodeT[idx] === tag) return hNode[idx] & ((1 << 27) - 1);
    return undefined;
  };
  const setNM = (s, m) => {
    if (!useFastHash) { nodeMask.set(s, m); return; }
    const hh = A(s);
    const idx = hh & HMASK;
    hNodeT[idx] = (hh >>> 22) & 255;
    hNode[idx] = m | (1 << 27);
  };
  const getSM = s => {
    if (!useFastHash) {
      const m = sufMask.get(s);
      if (m === undefined) return null;
      return [m, sufMask2.get(s) ?? -1, sufOr.get(s)];
    }
    const hh = A(s);
    const idx = hh & HMASK;
    const tag = (hh >>> 22) & 255;
    if (hSuf[idx] && hSufT[idx] === tag) {
      return [hSuf[idx] & ((1 << 27) - 1), hSuf2[idx] ? (hSuf2[idx] & ((1 << 27) - 1)) : -1, hSufOr[idx] & ((1 << 27) - 1)];
    }
    return null;
  };
  const setSM = (s, m) => {
    if (!useFastHash) {
      if (sufMask.has(s)) sufMask2.set(s, sufMask.get(s));
      sufMask.set(s, m);
      sufOr.set(s, (sufOr.get(s) || 0) | m);
      return;
    }
    const hh = A(s);
    const idx = hh & HMASK;
    const tag = (hh >>> 22) & 255;
    if (hSuf[idx] && hSufT[idx] === tag) {
      hSuf2[idx] = hSuf[idx];
      hSufOr[idx] |= m | (1 << 27);
    } else {
      hSuf2[idx] = 0;
      hSufOr[idx] = m | (1 << 27);
    }
    hSufT[idx] = tag;
    hSuf[idx] = m | (1 << 27);
  };

  // Prob-space APM
  const apm1 = Object.create(null), apm2 = Object.create(null), apm3 = Object.create(null), apm4 = Object.create(null);
  const getApm = (tbl, key) => {
    let arr = tbl[key];
    if (!arr) {
      arr = new Float32Array(66);
      for (let i = 0; i < 33; i++) {
        arr[i] = 1 / (1 + Math.exp(-((i - 16) * 0.5)));
        arr[33 + i] = 0;
      }
      tbl[key] = arr;
    }
    return arr;
  };

  const getMatchBit = (mask, g, l, cIdx) => {
    if (g === 'E') return (mask >>> 26) & 1;
    if (g[0] === 'M') return ((mask & ((1 << 26) - 1)) >>> (l + 1)) ? 1 : 0;
    return (mask >>> cIdx) & 1;
  };
  const getRemCnt = (mask, l) => popcnt((mask & ((1 << 26) - 1)) >>> (l + 1));

  const t0 = Date.now();

  function v(g, C, U, extra = {}) {
    const nCtx = C.length;
    const x = new Int32Array(nCtx * 2);
    const q = new Float64Array(nCtx * 2 + 6);
    let qiPtr = 0;

    for (let k = 0; k < nCtx; k++) {
      let hh = A(g, C[k]);
      const r = hh >>> 4;
      const tag = hh & 15;
      if (cTag[r] !== tag) {
        cTag[r] = tag;
        n[r] = 0.5;
        o[r] = 0;
        H[r] = 0;
      }
      const j2 = A(g[0], k + H[r] * 99) >>> 4;
      x[qiPtr] = j2;
      q[qiPtr++] = Math.log(1 / n[j2] - 1) * 0.5;
      x[qiPtr] = r;
      q[qiPtr++] = Math.log(1 / n[r] - 1);
    }

    q[qiPtr++] = extra.acc || 0;
    q[qiPtr++] = extra.surp || 0;
    q[qiPtr++] = extra.lastP || 0;
    q[qiPtr++] = extra.pE || 0;
    q[qiPtr++] = extra.pM || 0;
    q[qiPtr++] = -5;
    const QLEN = qiPtr;

    let seenStr = U[1];
    for (let i = 0; i < 14; i++) {
      seenStr += (i ? ',' : '') + (o[x[i]] === 0);
    }
    const Uall = [...U, seenStr];
    if (extra.extraSels) for (const es of extra.extraSels) Uall.push(es);

    const ws = new Array(Uall.length);
    let logit = 0;
    for (let i = 0; i < Uall.length; i++) {
      const key = i + Uall[i];
      let wv = z[key];
      if (!wv) {
        wv = new Float64Array(QLEN + 1);
        wv.fill(wInit, 0, QLEN);
        wv[QLEN] = 0;
        z[key] = wv;
      }
      ws[i] = wv;
      for (let j = 0; j < QLEN; j++) logit += wv[j] * q[j];
    }

    let p = 0.99999 / (1 + Math.exp(-logit));
    let pFinal = p;

    // APM
    const lg = Math.max(-8, Math.min(7.999, logit));
    const fq = (lg + 8) * 2;
    const qi = fq | 0;
    const frac = fq - qi;
    const a1 = getApm(apm1, g);
    const a2 = getApm(apm2, U[1]);
    const a3 = getApm(apm3, U[2]);
    const a4 = getApm(apm4, g[0] + extra.mbKey);
    const p1 = a1[qi] * (1 - frac) + a1[qi + 1] * frac;
    const p2 = a2[qi] * (1 - frac) + a2[qi + 1] * frac;
    const p3 = a3[qi] * (1 - frac) + a3[qi + 1] * frac;
    const p4 = a4[qi] * (1 - frac) + a4[qi + 1] * frac;
    pFinal = 0.62 * p + 0.14 * p1 + 0.09 * p2 + 0.07 * p3 + 0.08 * p4;
    pFinal = Math.max(1e-5, Math.min(0.99999, pFinal));

    const b = bits[I++];
    totalBits -= Math.log2(b ? pFinal : 1 - pFinal);

    for (const a of [a1, a2, a3, a4]) {
      const r0 = (1 - frac) / (Math.min(a[33 + qi], 96) + 12);
      const r1 = frac / (Math.min(a[33 + qi + 1], 96) + 12);
      a[qi] += (b - a[qi]) * r0;
      a[qi + 1] += (b - a[qi + 1]) * r1;
      if (a[33 + qi] < 96) a[33 + qi] += (1 - frac);
      if (a[33 + qi + 1] < 96) a[33 + qi + 1] += frac;
    }

    for (let i = 0; i < ws.length; i++) {
      const wv = ws[i];
      let lr;
      if (useSqrtLr) {
        wv[QLEN] += 1;
        lr = 1 / 14000 + 1 / (80 * Math.sqrt(wv[QLEN]) + 500);
      } else {
        wv[QLEN] = wv[QLEN] ? wv[QLEN] + lrStep : lrBase;
        lr = lrFloor + 1 / wv[QLEN];
      }
      const e = (b - p) * lr;
      for (let j = 0; j < QLEN; j++) wv[j] += e * q[j];
    }

    for (let i = 0; i < x.length; i++) {
      const j = x[i];
      H[j] = (H[j] - (~H[j] - b)) & 255;
      o[j]++;
      n[j] += (b - n[j]) / (o[j] + 0.15);
    }

    return { b, p: pFinal };
  }

  function F(s, w, parentMask = 0, ancMask = 0, gpMask = 0, prevSibMask = 0) {
    const h = s.length;
    let l = -1, k = 0, r, u = 0;
    let myMask = 0;
    let p = s.slice(w[0]);

    let matchMask = -1, matchLen = 0, matchPref = '';
    let matchMask2 = -1, matchLen2 = 0;
    let sMatchMask = -1, sMatchMask2 = -1, sMatchOr = -1, sMatchLen = 0;
    for (let kk = 1; kk <= h - 2; kk++) {
      const mm = getNM(s.slice(kk));
      if (mm !== undefined) {
        if (matchMask < 0) {
          matchMask = mm;
          matchLen = h - kk;
          matchPref = s.slice(0, kk);
        } else {
          matchMask2 = mm;
          matchLen2 = h - kk;
          break;
        }
      }
    }
    for (let L = h - 1; L >= 3; L--) {
      const res = getSM(s.slice(-L));
      if (res) {
        sMatchMask = res[0];
        sMatchMask2 = res[1];
        sMatchOr = res[2];
        sMatchLen = L;
        break;
      }
    }

    let lcp = 0;
    const calcLcp = () => {
      let i = 0;
      while (i < h && i < t.length && s[i] === t[i]) i++;
      return i;
    };
    lcp = calcLcp();

    function getContexts() {
      if (u) return u;
      p = s.slice(w[0]);
      lcp = calcLcp();
      const tl = t.slice(lcp);
      const sl = s.slice(lcp);
      const ph = toPhon(s.slice(-8), phonTbl);

      const base = [
        s.slice(-1), s.slice(-2), s.slice(-3), s.slice(-4), s.slice(-5), s.slice(-6), s.slice(-7),
        ...[
          p,
          s.slice(w[0] - 1),
          s.slice(w[1]),
          h + s.slice(-1),
          t.substr(h, 3) + s.slice(-2),
          [w[0], h],
          t.slice(h),
          t[h] + s.slice(-4),
          t.slice(-2) + s.slice(-1),
          s.slice(-10).replace(/[aeiou]/g, 0).replace(/[^0]/g, 1),
          out.slice(-3).slice(r - out.length || 9).map(x => x.slice(h)),
          p + k,
          s.slice(-3) + k,
          s.slice(-1) + k,
          out.slice(-3).slice(r - out.length || 9).map(x => x.slice(h, h + 2))
        ].map(x => x + '^' + l),
        p,
        s.slice(-2) + h,
        out.slice(-3).map(x => x.slice(h, h + 3)) + s.slice(-2),
        s.slice(-5) + l,
        out.slice(-2).map(x => x.slice(h - 1, h + 2)) + p,
        p + h,
        out.slice(-3).map(x => x.slice(h - 2, h + 1)),
        w + s.slice(-1),
        // Core masks + lcp
        myMask + '^' + p,
        ancMask + '^' + p,
        ancMask + '^' + s.slice(-2),
        parentMask + '^' + s.slice(-2),
        lcp + '^' + tl.slice(0, 3) + s.slice(-2),
        // Rich LCP
        tl + '^' + sl,
        (h - lcp) + '^' + tl.slice(0, 3) + '^' + sl,
        tl + '^' + l,
        sl + '^' + t[lcp],
        t.slice(lcp - 1, lcp + 3) + '^' + s.slice(-2),
        // Rich Masks
        myMask + '^' + s.slice(-2),
        myMask + '^' + l,
        ancMask + '^' + (h - w[0]) + s.slice(-1),
        parentMask + '^' + p,
        gpMask + '^' + s.slice(-2),
        prevSibMask + '^' + s.slice(-2),
        // Phonetic
        ph,
        ph.slice(-5) + s.slice(-1),
        ph.slice(-4) + '^' + l,
        toPhon(p, phonTbl) + '^' + l,
        toPhon(s.slice(-3), phonTbl) + '^' + toPhon(tl.slice(0, 3), phonTbl)
      ];

      if (useLcp2) {
        base.push(
          out.slice(-2).map(x => x.slice(lcp, lcp + 4)) + '^' + sl,
          out.slice(-3).map(x => x.slice(lcp, lcp + 2)) + '^' + s.slice(-2),
          (lcp === w[0]) + '^' + tl.slice(0, 3) + '^' + sl,
          myMask + '^' + tl.slice(0, 3)
        );
      }

      u = base.map((str, j) => A(j + '' + str));
      return u;
    }

    function callV(g, cIdx = -1, acc = 0, surp = 0, lastP = 0, pE = 0, pM = 0) {
      let C = getContexts();
      p = s.slice(w[0]);
      const U = [
        g,
        g[0] + Math.min(h, 9),
        g[0] + Math.min(p.length, 6),
        g + s.slice(-2),
        g + p.slice(0, 3) + l,
        g + s.slice(-3),
        g[0] + s.slice(-2) + l,
        g[0] + t[h],
        g + Math.min(h - w[0], 2) + s.slice(-1),
        g + out.slice(-3).map(x => x[h]),
        g + s.slice(-4),
        g + t.slice(h, h + 2) + s.slice(-1),
        g[0] + s.slice(-5),
        g + p.slice(-3)
      ];
      const extraSels = [];
      let mbKey = 'N';
      let mbVal = 2, smbVal = 2;

      const C2 = C.slice();
      if (matchMask >= 0) {
        const mb = getMatchBit(matchMask, g, l, cIdx);
        mbVal = mb;
        const ml = Math.min(matchLen, 9);
        const rem = Math.min(getRemCnt(matchMask, l), 4);
        const pm0 = getNM(matchPref);
        const prefIsWord = pm0 !== undefined ? ((pm0 >>> 26) & 1) : 2;
        C2.push(
          A('M0' + mb + '_' + ml),
          A('M1' + mb + '_' + matchPref + '_' + Math.min(matchLen, 6)),
          A('M2' + mb + '_' + prefIsWord + '_' + ml),
          A('M3' + mb + '_' + ml + '_' + rem),
          A('M4' + mb + '_' + ml + '_' + s.slice(-2))
        );
        extraSels.push(g[0] + 'M' + mb + Math.min(matchLen, 7));
        mbKey = 'M' + mb;
      } else {
        C2.push(A('M0N'), A('M1N'), A('M2N'), A('M3N'), A('M4N'));
        extraSels.push(g[0] + 'MN');
      }
      if (sMatchMask >= 0) {
        const smb = getMatchBit(sMatchMask, g, l, cIdx);
        smbVal = smb;
        const somb = getMatchBit(sMatchOr, g, l, cIdx);
        const sl = Math.min(sMatchLen, 10);
        const srem = Math.min(getRemCnt(sMatchMask, l), 4);
        C2.push(
          A('S0' + smb + '_' + somb + '_' + sl),
          A('S1' + smb + '_' + sl + '_' + srem),
          A('S2' + smb + '_' + sl + '_' + l)
        );
        extraSels.push(g[0] + 'S' + smb + somb + Math.min(sMatchLen, 8));
        mbKey += smb;
      } else {
        C2.push(A('S0N'), A('S1N'), A('S2N'));
        extraSels.push(g[0] + 'SN');
      }

      const mb2 = matchMask2 >= 0 ? getMatchBit(matchMask2, g, l, cIdx) : 2;
      const smb2 = sMatchMask2 >= 0 ? getMatchBit(sMatchMask2, g, l, cIdx) : 2;
      const prevAnc = (t.length >= h && h >= 2) ? (getNM(t.slice(0, h)) ?? -1) : -1;
      const amb = prevAnc >= 0 ? getMatchBit(prevAnc, g, l, cIdx) : 2;
      const psm = prevSibMask ? getMatchBit(prevSibMask, g, l, cIdx) : 2;
      C2.push(
        A('V0' + mb2 + '_' + Math.min(matchLen2, 7)),
        A('V1' + smb2 + '_' + Math.min(sMatchLen, 8)),
        A('V2' + amb + '_' + Math.min(h - lcp, 5)),
        A('V3' + psm + '_' + s.slice(-2))
      );

      extraSels.push(g[0] + 'D' + Math.min(h - lcp, 6) + (t[lcp] || ''));
      extraSels.push(g + 'D' + Math.min(h - lcp, 4) + s.slice(lcp, lcp + 2));
      extraSels.push(g[0] + 'K' + (myMask & 31) + Math.min(k, 4));
      extraSels.push(g[0] + 'Q' + (ancMask & 31) + Math.min(p.length, 4));
      if (g[0] === 'L') {
        extraSels.push('LA' + Math.min((acc * 4) | 0, 8) + '_' + Math.min((pM * 4) | 0, 3));
      } else {
        extraSels.push(g[0] + 'A' + Math.min((pE * 4) | 0, 3));
      }

      if (useSelMore) {
        extraSels.push(g[0] + 'P' + toPhon(s.slice(-3), phonTbl));
        extraSels.push(g + 'F' + toPhon(s.slice(-2), phonTbl));
        extraSels.push(g[0] + 'J' + mbVal + smbVal + amb);
        extraSels.push(g + 'B' + (myMask & 15));
      }

      return v(g, C2, U, { acc, surp, lastP, pE, pM, extraSels, mbKey });
    }

    let e = '', pE = 0.5;
    if (s) {
      const resE = callV('E');
      e = !!resE.b;
      pE = resE.p;
    }
    if (e) {
      myMask |= (1 << 26);
      t = s;
      w = [h, ...w];
      u = 0;
      out.push(s);
    }
    r = out.length;

    if (!s) {
      let psm = 0;
      for (const ch of b0) psm = F(ch, w, 0, 0, 0, psm);
      return 0;
    }

    let nextAncMask = e ? myMask : ancMask;
    let childPrevMask = 0;
    for (;;) {
      let pM = 1;
      if (!(!k && !e && s)) {
        const resM = callV('M' + e + !k, -1, 0, 0, 0, pE, 0);
        pM = resM.p;
        if (!resM.b) break;
      }
      let c = l;
      let acc = 0, surp = 0, lastP = 0;
      while (++c < 25) {
        const res = callV('L' + ORD[c], c, acc, surp, lastP, pE, pM);
        if (res.b) break;
        acc += res.p;
        surp -= Math.log(Math.max(1e-6, 1 - res.p));
        lastP = res.p;
      }
      myMask |= (1 << c);
      if (e) nextAncMask = myMask;
      childPrevMask = F(s + ORD[c], w, myMask, nextAncMask, parentMask, childPrevMask);
      l = c;
      u = 0;
      k++;
    }

    if (h >= 1) {
      setNM(s, myMask);
      for (let L = Math.min(h, 12); L >= 3; L--) {
        setSM(s.slice(-L), myMask);
      }
    }
    return myMask;
  }

  F('', [0, 0], 0, 0, 0, 0);
  if (out.length !== wordCount || I !== bits.length) {
    throw new Error(`Mismatch: out=${out.length}/${wordCount}, I=${I}/${bits.length}`);
  }
  return { name, ideal144: totalBits / log144, ms: Date.now() - t0 };
}

if (!isMainThread) {
  parentPort.postMessage(runExperiment(workerData));
} else {
  const exps = process.argv.slice(2);
  const P = 4;
  let idx = 0;
  async function runPool() {
    const workers = [];
    for (let w = 0; w < Math.min(P, exps.length); w++) {
      workers.push((async () => {
        while (idx < exps.length) {
          const name = exps[idx++];
          await new Promise((resolve, reject) => {
            const wk = new Worker(__filename, { workerData: name });
            wk.on('message', msg => {
              console.log(`${msg.name.padEnd(16)} ideal144=${msg.ideal144.toFixed(2)}  ms=${msg.ms}`);
              resolve();
            });
            wk.on('error', reject);
          });
        }
      })());
    }
    await Promise.all(workers);
  }
  runPool();
}
