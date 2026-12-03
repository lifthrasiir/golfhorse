const fs = require('fs');
const { Worker, isMainThread, workerData, parentPort } = require('worker_threads');

const ORD = 'seiarlntoudygmcpbhfvwkzxjq';
const WORDLIST_PATH = '/Users/senokay/Works/git/golfhorse/wordlist.asc/wordlist.asc';

// Helper to build trie & decision stream for ANY root order b0 and child order b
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

function runExperiment(name) {
  const b0 = name === 'w2_m_b0' || name === 'w2_combo' ? 'lztagvekfhwcqsomrypdinbjux'
           : name === 'w2_m_b0b' ? 'ltagvekfhwcsmrypdinbuoqjzx'
           : ORD;
  const customRoot = (b0 !== ORD);
  const { bits, wordCount } = buildStream(b0, ORD);
  const log144 = Math.log2(144);

  const useMatch = name === 'w2_m_cur' || name === 'w2_m_b0' || name === 'w2_m_b0b' || name === 'w2_combo';
  const useMorph = name === 'w2_morph' || name === 'w2_combo';
  const useCuml  = name === 'w2_cuml'  || name === 'w2_combo';
  const useApm   = name === 'w2_apm'   || name === 'w2_combo';
  const useHistClean = name === 'w2_hist_clean';
  const useHistCap64 = name === 'w2_hist_cap64';

  const M = 1 << 28;
  const n = new Float32Array(M).fill(0.5);
  const o = new Uint8ClampedArray(M);
  const cTag = new Uint8Array(M);
  const H = new Uint8Array(M);
  const z = Object.create(null);
  const out = [];

  const SM_SIZE = 1 << 18;
  const smP = useHistCap64 ? new Float32Array(SM_SIZE).fill(0.5) : null;
  const smO = useHistCap64 ? new Uint8Array(SM_SIZE) : null;

  const A = (str, h = 0) => {
    for (let k = str.length; k--;) h = Math.imul(h ^ str.charCodeAt(k), 16777619);
    return h;
  };

  let I = 0;
  let totalBits = 0;
  let t = '';

  const nodeMask = new Map();
  const sufMask = new Map();
  const sufOr = new Map();

  // Multi-stage APM
  const apmTables = [Object.create(null), Object.create(null), Object.create(null), Object.create(null), Object.create(null)];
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
    const x = [];
    const q = [];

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
      if (useHistCap64) {
        const j2 = (A(g[0], k + H[r] * 99) >>> 0) & (SM_SIZE - 1);
        x.push(-1 - j2, r);
        q.push(Math.log(1 / smP[j2] - 1) * 0.5, Math.log(1 / n[r] - 1));
      } else {
        const j2 = A(g[0], k + H[r] * 99) >>> 4;
        x.push(j2, r);
        q.push(Math.log(1 / n[j2] - 1) * 0.5, Math.log(1 / n[r] - 1));
      }
    }

    if (useCuml) {
      q.push(extra.acc || 0, extra.surp || 0, extra.lastP || 0, extra.pE || 0, extra.pM || 0);
    }

    q.push(-5);
    const QLEN = q.length;

    let seenStr = U[1];
    for (let i = 0; i < 14; i++) {
      const idx = x[i];
      const isZero = idx < 0 ? (smO[-1 - idx] === 0) : (o[idx] === 0);
      seenStr += (i ? ',' : '') + isZero;
    }
    const Uall = [...U, seenStr];
    if (extra.extraSels) {
      for (const es of extra.extraSels) Uall.push(es);
    }

    const ws = new Array(Uall.length);
    let logit = 0;
    for (let i = 0; i < Uall.length; i++) {
      const key = i + Uall[i];
      let wv = z[key];
      if (!wv) {
        wv = new Float64Array(QLEN + 1);
        wv.fill(-0.004, 0, QLEN);
        wv[QLEN] = 0;
        z[key] = wv;
      }
      ws[i] = wv;
      for (let j = 0; j < QLEN; j++) logit += wv[j] * q[j];
    }

    let p = 0.99999 / (1 + Math.exp(-logit));
    let pFinal = p;

    let apmState = null;
    if (useApm) {
      const lg = Math.max(-8, Math.min(7.999, logit));
      const fq = (lg + 8) * 2;
      const qi = fq | 0;
      const frac = fq - qi;
      const keys = [g, U[1], U[2], g[0] + extra.l, g[0] + extra.lastCh];
      const ps = new Array(5);
      const arrs = new Array(5);
      for (let i = 0; i < 5; i++) {
        const a = getApm(apmTables[i], keys[i]);
        arrs[i] = a;
        ps[i] = a[qi] * (1 - frac) + a[qi + 1] * frac;
      }
      // Logit-space blend!
      const toLogit = pr => Math.log(Math.max(1e-6, Math.min(1 - 1e-6, pr)) / (1 - Math.max(1e-6, Math.min(1 - 1e-6, pr))));
      const blendLogit = 0.55 * logit + 0.16 * toLogit(ps[0]) + 0.09 * toLogit(ps[1]) + 0.07 * toLogit(ps[2]) + 0.07 * toLogit(ps[3]) + 0.06 * toLogit(ps[4]);
      pFinal = 0.99999 / (1 + Math.exp(-blendLogit));
      apmState = { qi, frac, arrs };
    }

    const b = bits[I++];
    totalBits -= Math.log2(b ? pFinal : 1 - pFinal);

    if (apmState) {
      const { qi, frac, arrs } = apmState;
      for (let i = 0; i < arrs.length; i++) {
        const a = arrs[i];
        const r0 = (1 - frac) / (Math.min(a[33 + qi], 64) + 12);
        const r1 = frac / (Math.min(a[33 + qi + 1], 64) + 12);
        a[qi] += (b - a[qi]) * r0;
        a[qi + 1] += (b - a[qi + 1]) * r1;
        if (a[33 + qi] < 64) a[33 + qi] += (1 - frac);
        if (a[33 + qi + 1] < 64) a[33 + qi + 1] += frac;
      }
    }

    for (let i = 0; i < ws.length; i++) {
      const wv = ws[i];
      wv[QLEN] = wv[QLEN] ? wv[QLEN] + 28 : 650;
      const e = (b - p) * (1 / 7000 + 1 / wv[QLEN]);
      for (let j = 0; j < QLEN; j++) wv[j] += e * q[j];
    }

    if (useHistCap64) {
      for (let i = 0; i < x.length; i++) {
        const idx = x[i];
        if (idx < 0) {
          const j2 = -1 - idx;
          if (smO[j2] < 64) smO[j2]++;
          smP[j2] += (b - smP[j2]) / (smO[j2] + 0.15);
        } else {
          H[idx] = (H[idx] - (~H[idx] - b)) & 255;
          o[idx]++;
          n[idx] += (b - n[idx]) / (o[idx] + 0.15);
        }
      }
    } else if (useHistClean) {
      for (let i = 0; i < x.length; i++) {
        const j = x[i];
        H[j] = H[j] < 127 ? (H[j] * 2 + 1 + b) : (128 | ((H[j] * 2 + b) & 127));
        o[j]++;
        n[j] += (b - n[j]) / (o[j] + 0.15);
      }
    } else {
      for (let i = 0; i < x.length; i++) {
        const j = x[i];
        H[j] = (H[j] - (~H[j] - b)) & 255;
        o[j]++;
        n[j] += (b - n[j]) / (o[j] + 0.15);
      }
    }

    return { b, p: pFinal };
  }

  function F(s, w, parentMask = 0, ancMask = 0) {
    const h = s.length;
    let l = -1, k = 0, r, u = 0;
    let myMask = 0;
    let p = s.slice(w[0]);

    // Precompute matches
    let matchMask = -1, matchK = -1, matchLen = 0, matchPref = '';
    let sMatchMask = -1, sMatchOr = -1, sMatchLen = 0;
    if (useMatch) {
      for (let kk = 1; kk <= h - 2; kk++) {
        const mm = nodeMask.get(s.slice(kk));
        if (mm !== undefined) {
          matchMask = mm;
          matchK = kk;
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
          sMatchOr = sufOr.get(sub);
          sMatchLen = L;
          break;
        }
      }
    }

    // LCP with previous word t
    let lcp = 0;
    if (useMorph) {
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

      if (useMorph) {
        base.push(
          s.slice(0, 2),
          s.slice(0, 3),
          s.slice(0, 2) + s.slice(-3),
          s.slice(0, 3) + p,
          s.slice(-8),
          s.slice(-9),
          myMask + '^' + p,
          ancMask + '^' + p,
          ancMask + '^' + s.slice(-2),
          parentMask + '^' + s.slice(-2),
          lcp + '^' + t.slice(lcp, lcp + 3) + s.slice(-2)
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
      const extra = { l, lastCh: s.slice(-1) };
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
      for (const ch of b0) {
        F(ch, w, 0, 0);
      }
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
        sufMask.set(sub, myMask);
        sufOr.set(sub, (sufOr.get(sub) || 0) | myMask);
      }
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
