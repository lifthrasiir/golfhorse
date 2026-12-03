const fs = require('fs');
const { Worker, isMainThread, workerData, parentPort } = require('worker_threads');

const ORD = 'seiarlntoudygmcpbhfvwkzxjq';
const B0_OPT = 'lztagvekfhwcqsomrypdinbjux';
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

// Phonetic class map: 0=aeiou, 1=y, 2=sxzch, 3=tdnlr, 4=pbmfvw, 5=gkjq
const PHON = {};
for (const c of 'aeiou') PHON[c] = '0';
PHON['y'] = '1';
for (const c of 'sxzc') PHON[c] = '2';
for (const c of 'tdnlr') PHON[c] = '3';
for (const c of 'pbmfvw') PHON[c] = '4';
for (const c of 'gkhjq') PHON[c] = '5';
const toPhon = s => { let o = ''; for (let i = 0; i < s.length; i++) o += PHON[s[i]] || '9'; return o; };

function runExperiment(name) {
  const isCombo = name.startsWith('c_') || name === 'x_match_plus';
  const useB0 = name === 'b0_only' || isCombo;
  const b0 = useB0 ? B0_OPT : ORD;
  const customRoot = (b0 !== ORD);
  const { bits, wordCount } = buildStream(b0, ORD);
  const log144 = Math.log2(144);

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

  const nodeMask = new Map();
  const sufMask = new Map();
  const sufMask2 = new Map();
  const sufOr = new Map();
  const pMask = new Map();

  // Prob-space APM for x_prob_apm
  const apm1 = Object.create(null), apm2 = Object.create(null), apm3 = Object.create(null);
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

  const useMatch = isCombo;
  const useMatchPlus = name === 'x_match_plus';
  const useCuml = isCombo;
  const useProbApm = name === 'x_prob_apm';
  const wInit = name === 'c_lr' ? -0.002 : -0.004;
  const lrFloor = name === 'c_lr' ? 1 / 11000 : 1 / 7000;
  const lrStep = name === 'c_lr' ? 45 : 28;
  const lrBase = name === 'c_lr' ? 1100 : 650;

  const t0 = Date.now();

  function v(g, C, U, extra = {}) {
    const nCtx = C.length;
    const x = new Int32Array(nCtx * 2);
    const q = new Float64Array(nCtx * 2 + (useCuml ? 6 : 1));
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

    if (useCuml) {
      q[qiPtr++] = extra.acc || 0;
      q[qiPtr++] = extra.surp || 0;
      q[qiPtr++] = extra.lastP || 0;
      q[qiPtr++] = extra.pE || 0;
      q[qiPtr++] = extra.pM || 0;
    }
    q[qiPtr++] = -5;
    const QLEN = qiPtr;

    let seenStr = U[1];
    if (name === 'c_seen') {
      // Main slots of first 10 contexts + buckets (0, 1, 2-5, 6+)
      for (let i = 0; i < 9; i++) {
        const cnt = o[x[i * 2 + 1]];
        seenStr += cnt === 0 ? '0' : cnt === 1 ? '1' : cnt < 6 ? '2' : '3';
      }
    } else {
      for (let i = 0; i < 14; i++) {
        seenStr += (i ? ',' : '') + (o[x[i]] === 0);
      }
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

    let apmState = null;
    if (useProbApm) {
      const lg = Math.max(-8, Math.min(7.999, logit));
      const fq = (lg + 8) * 2;
      const qi = fq | 0;
      const frac = fq - qi;
      const a1 = getApm(apm1, g);
      const a2 = getApm(apm2, U[1]);
      const a3 = getApm(apm3, U[2]);
      const p1 = a1[qi] * (1 - frac) + a1[qi + 1] * frac;
      const p2 = a2[qi] * (1 - frac) + a2[qi + 1] * frac;
      const p3 = a3[qi] * (1 - frac) + a3[qi + 1] * frac;
      pFinal = 0.65 * p + 0.17 * p1 + 0.10 * p2 + 0.08 * p3;
      pFinal = Math.max(1e-5, Math.min(0.99999, pFinal));
      apmState = { qi, frac, a1, a2, a3 };
    }

    const b = bits[I++];
    totalBits -= Math.log2(b ? pFinal : 1 - pFinal);

    if (apmState) {
      const { qi, frac, a1, a2, a3 } = apmState;
      for (const a of [a1, a2, a3]) {
        const r0 = (1 - frac) / (Math.min(a[33 + qi], 96) + 12);
        const r1 = frac / (Math.min(a[33 + qi + 1], 96) + 12);
        a[qi] += (b - a[qi]) * r0;
        a[qi + 1] += (b - a[qi + 1]) * r1;
        if (a[33 + qi] < 96) a[33 + qi] += (1 - frac);
        if (a[33 + qi + 1] < 96) a[33 + qi + 1] += frac;
      }
    }

    let normFactor = 1;
    if (name === 'c_nlms') {
      let sq = 0;
      for (let j = 0; j < QLEN; j++) sq += q[j] * q[j];
      normFactor = 280 / (sq + 140);
    }

    for (let i = 0; i < ws.length; i++) {
      const wv = ws[i];
      wv[QLEN] = wv[QLEN] ? wv[QLEN] + lrStep : lrBase;
      const e = (b - p) * (lrFloor + 1 / wv[QLEN]) * normFactor;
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

  function F(s, w, parentMask = 0, ancMask = 0) {
    const h = s.length;
    let l = -1, k = 0, r, u = 0;
    let myMask = 0;
    let p = s.slice(w[0]);

    let matchMask = -1, matchLen = 0, matchPref = '';
    let sMatchMask = -1, sMatchMask2 = -1, sMatchOr = -1, sMatchLen = 0;
    let pMatchMask = -1, prevAncMask = -1;
    if (useMatch) {
      for (let kk = 1; kk <= h - 2; kk++) {
        const mm = nodeMask.get(s.slice(kk));
        if (mm !== undefined) {
          matchMask = mm;
          matchLen = h - kk;
          matchPref = s.slice(0, kk);
          break;
        }
      }
      for (let L = h - 1; L >= 3; L--) {
        const sub = s.slice(-L);
        const mm = sufMask.get(sub);
        if (mm !== undefined) {
          sMatchMask = mm;
          sMatchMask2 = sufMask2.get(sub) ?? -1;
          sMatchOr = sufOr.get(sub);
          sMatchLen = L;
          break;
        }
      }
      if (useMatchPlus) {
        if (p.length >= 2) {
          const pm = pMask.get(p);
          if (pm !== undefined) pMatchMask = pm;
        }
        if (t.length >= h && h >= 2) {
          const am = nodeMask.get(t.slice(0, h));
          if (am !== undefined) prevAncMask = am;
        }
      }
    }

    let lcp = 0;
    if (name === 'm_lcp' || isCombo) {
      while (lcp < h && lcp < t.length && s[lcp] === t[lcp]) lcp++;
    }

    function getContexts() {
      if (u) return u;
      p = s.slice(w[0]);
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
        w + s.slice(-1)
      ];

      if (name === 'm_pref' || isCombo) {
        base.push(s.slice(0, 2), s.slice(0, 3), s.slice(0, 2) + s.slice(-3), s.slice(0, 3) + p);
      }
      if (name === 'm_ho' || isCombo) {
        base.push(s.slice(-8), s.slice(-9));
      }
      if (name === 'm_masks' || isCombo) {
        base.push(myMask + '^' + p, ancMask + '^' + p, ancMask + '^' + s.slice(-2), parentMask + '^' + s.slice(-2));
      }
      if (name === 'm_lcp' || isCombo) {
        base.push(lcp + '^' + t.slice(lcp, lcp + 3) + s.slice(-2));
      }
      if (name === 'x_phonetic') {
        const ph = toPhon(s.slice(-8));
        base.push(ph, ph.slice(-5) + s.slice(-1), ph.slice(-4) + '^' + l, toPhon(p) + '^' + l);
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
      const extra = {};
      const extraSels = [];

      if (useMatch) {
        const C2 = C.slice();
        if (matchMask >= 0) {
          const mb = getMatchBit(matchMask, g, l, cIdx);
          const ml = Math.min(matchLen, 9);
          const rem = Math.min(getRemCnt(matchMask, l), 4);
          const prefIsWord = nodeMask.has(matchPref) ? ((nodeMask.get(matchPref) >>> 26) & 1) : 2;
          C2.push(
            A('M0' + mb + '_' + ml),
            A('M1' + mb + '_' + matchPref + '_' + Math.min(matchLen, 6)),
            A('M2' + mb + '_' + prefIsWord + '_' + ml),
            A('M3' + mb + '_' + ml + '_' + rem),
            A('M4' + mb + '_' + ml + '_' + s.slice(-2))
          );
          extraSels.push(g[0] + 'M' + mb + Math.min(matchLen, 7));
        } else {
          C2.push(A('M0N'), A('M1N'), A('M2N'), A('M3N'), A('M4N'));
          extraSels.push(g[0] + 'MN');
        }
        if (sMatchMask >= 0) {
          const smb = getMatchBit(sMatchMask, g, l, cIdx);
          const somb = getMatchBit(sMatchOr, g, l, cIdx);
          const sl = Math.min(sMatchLen, 10);
          const srem = Math.min(getRemCnt(sMatchMask, l), 4);
          C2.push(
            A('S0' + smb + '_' + somb + '_' + sl),
            A('S1' + smb + '_' + sl + '_' + srem),
            A('S2' + smb + '_' + sl + '_' + l)
          );
          extraSels.push(g[0] + 'S' + smb + somb + Math.min(sMatchLen, 8));
        } else {
          C2.push(A('S0N'), A('S1N'), A('S2N'));
          extraSels.push(g[0] + 'SN');
        }
        if (useMatchPlus) {
          const smb2 = sMatchMask2 >= 0 ? getMatchBit(sMatchMask2, g, l, cIdx) : 2;
          const pmb = pMatchMask >= 0 ? getMatchBit(pMatchMask, g, l, cIdx) : 2;
          const amb = prevAncMask >= 0 ? getMatchBit(prevAncMask, g, l, cIdx) : 2;
          C2.push(
            A('P0' + smb2 + '_' + Math.min(sMatchLen, 8)),
            A('P1' + pmb + '_' + p.slice(-3)),
            A('P2' + amb + '_' + Math.min(h - lcp, 5))
          );
        }
        C = C2;
      }

      if (useCuml) {
        extra.acc = acc;
        extra.surp = surp;
        extra.lastP = lastP;
        extra.pE = pE;
        extra.pM = pM;
        if (g[0] === 'L') {
          extraSels.push('LA' + Math.min((acc * 4) | 0, 8) + '_' + Math.min((pM * 4) | 0, 3));
        } else {
          extraSels.push(g[0] + 'A' + Math.min((pE * 4) | 0, 3));
        }
      }

      if (extraSels.length) extra.extraSels = extraSels;
      return v(g, C, U, extra);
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

    if (!s && customRoot) {
      for (const ch of b0) F(ch, w, 0, 0);
      return;
    }

    let nextAncMask = e ? myMask : ancMask;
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
      F(s + ORD[c], w, myMask, nextAncMask);
      l = c;
      u = 0;
      k++;
    }

    if (useMatch && h >= 1) {
      nodeMask.set(s, myMask);
      for (let L = Math.min(h, 12); L >= 3; L--) {
        const sub = s.slice(-L);
        if (sufMask.has(sub)) sufMask2.set(sub, sufMask.get(sub));
        sufMask.set(sub, myMask);
        sufOr.set(sub, (sufOr.get(sub) || 0) | myMask);
      }
      if (useMatchPlus && p.length >= 2) pMask.set(p, myMask);
    }
  }

  F('', [0, 0], 0, 0);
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
