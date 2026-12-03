const fs = require('fs');
const { Worker, isMainThread, workerData, parentPort } = require('worker_threads');

const ORD = 'seiarlntoudygmcpbhfvwkzxjq';
const BITS_PATH = '/Users/senokay/Works/git/golfhorse/wordlist.asc/build/bits-' + ORD + '.bin';
const WORDLIST_PATH = '/Users/senokay/Works/git/golfhorse/wordlist.asc/wordlist.asc';

function runExperiment(name) {
  const bits = fs.readFileSync(BITS_PATH);
  const W = fs.readFileSync(WORDLIST_PATH, 'utf8').split('\n').filter(Boolean);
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
  const bStr = ORD;
  const rank = {};
  for (let i = 0; i < 26; i++) rank[bStr[i]] = i;

  // Extra state depending on experiment
  const nodeMask = new Map(); // s -> 27-bit mask (bit26=E, bits0..25=children)
  const sufMask = new Map();  // suffix -> 27-bit mask (for v_match2)

  // Separate StateMap for v_hist_fix and v_paq_sm
  const SM_SIZE = 1 << 18;
  const smP = new Float32Array(SM_SIZE).fill(0.5);
  const smO = new Uint16Array(SM_SIZE);

  // Separate counts for v_asym
  const gPriorP = Object.create(null);
  const gPriorO = Object.create(null);

  // APM tables for v_apm
  const apm1 = Object.create(null);
  const apm2 = Object.create(null);
  const apm3 = Object.create(null);
  const getApm = (tbl, key) => {
    let arr = tbl[key];
    if (!arr) {
      arr = new Float32Array(66); // 33 probs + 33 counts
      for (let i = 0; i < 33; i++) {
        const lg = (i - 16) * 0.5;
        arr[i] = 1 / (1 + Math.exp(-lg));
        arr[33 + i] = 2;
      }
      tbl[key] = arr;
    }
    return arr;
  };

  // For v_paq_sm: exact (n0, n1) in Uint8ClampedArray? Wait: 2*256MB extra is totally fine!
  const n0Arr = name === 'v_paq_sm' ? new Uint8ClampedArray(M) : null;
  const n1Arr = name === 'v_paq_sm' ? new Uint8ClampedArray(M) : null;

  // Helper to get match bit from a 27-bit mask given g, l, cIdx
  const getMatchBit = (mask, g, l, cIdx) => {
    if (g === 'E') return (mask >>> 26) & 1;
    if (g[0] === 'M') return ((mask & ((1 << 26) - 1)) >>> (l + 1)) ? 1 : 0;
    return (mask >>> cIdx) & 1;
  };

  const t0 = Date.now();

  function v(g, C, U, extra = {}) {
    const nCtx = C.length;
    const x = [];
    const q = [];

    // Default baseline prior or asymmetric prior
    let pInit = 0.5;
    if (name === 'v_asym') {
      pInit = gPriorP[g] || 0.5;
    }

    for (let k = 0; k < nCtx; k++) {
      let hh = A(g, C[k]);
      const r = hh >>> 4;
      const tag = hh & 15;
      if (cTag[r] !== tag) {
        cTag[r] = tag;
        n[r] = pInit;
        o[r] = 0;
        H[r] = 0;
        if (n0Arr) { n0Arr[r] = 0; n1Arr[r] = 0; }
      }

      if (name === 'v_hist_fix') {
        const j2 = (A(g[0], k + H[r] * 99) >>> 0) & (SM_SIZE - 1);
        x.push(-1 - j2, r); // negative index means StateMap
        q.push(Math.log(1 / smP[j2] - 1) * 0.5, Math.log(1 / n[r] - 1));
      } else if (name === 'v_paq_sm') {
        // State from (n0, n1, last2bits)
        const c0 = n0Arr[r], c1 = n1Arr[r];
        const b0 = c0 < 4 ? c0 : c0 < 8 ? 4 : c0 < 16 ? 5 : c0 < 32 ? 6 : 7;
        const b1 = c1 < 4 ? c1 : c1 < 8 ? 4 : c1 < 16 ? 5 : c1 < 32 ? 6 : 7;
        const st = (b0 << 5) | (b1 << 2) | (H[r] & 3);
        const j2 = (A(g[0], k * 1024 + st) >>> 0) & (SM_SIZE - 1);
        x.push(-1 - j2, r);
        q.push(Math.log(1 / smP[j2] - 1) * 0.5, Math.log(1 / n[r] - 1));
      } else {
        const j2 = A(g[0], k + H[r] * 99) >>> 4;
        x.push(j2, r);
        q.push(Math.log(1 / n[j2] - 1) * 0.5, Math.log(1 / n[r] - 1));
      }
    }

    // Extra direct inputs for v_cuml
    if (name === 'v_cuml') {
      q.push(extra.acc || 0, extra.surp || 0, (extra.skip || 0) * 0.1);
    }

    q.push(-5); // bias
    const QLEN = q.length;

    // Build seen-order selector (same as baseline: first 14 entries of x -> 7 main + 7 hist)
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

    // APM stage for v_apm
    let apmState = null;
    if (name === 'v_apm') {
      const lg = Math.max(-8, Math.min(7.999, logit));
      const fq = (lg + 8) * 2;
      const qi = fq | 0;
      const frac = fq - qi;

      const a1 = getApm(apm1, g);
      const p1 = a1[qi] * (1 - frac) + a1[qi + 1] * frac;

      const a2 = getApm(apm2, U[1]);
      const p2 = a2[qi] * (1 - frac) + a2[qi + 1] * frac;

      const a3 = getApm(apm3, U[2]);
      const p3 = a3[qi] * (1 - frac) + a3[qi + 1] * frac;

      // Blend in prob space
      pFinal = 0.60 * p + 0.20 * p1 + 0.12 * p2 + 0.08 * p3;
      pFinal = Math.max(1e-5, Math.min(0.99999, pFinal));
      apmState = { qi, frac, a1, a2, a3 };
    }

    const b = bits[I++];
    totalBits -= Math.log2(b ? pFinal : 1 - pFinal);

    // Update APM
    if (apmState) {
      const { qi, frac, a1, a2, a3 } = apmState;
      for (const a of [a1, a2, a3]) {
        const r0 = (1 - frac) / (Math.min(a[33 + qi], 128) + 8);
        const r1 = frac / (Math.min(a[33 + qi + 1], 128) + 8);
        a[qi] += (b - a[qi]) * r0;
        a[qi + 1] += (b - a[qi + 1]) * r1;
        if (a[33 + qi] < 128) a[33 + qi] += (1 - frac);
        if (a[33 + qi + 1] < 128) a[33 + qi + 1] += frac;
      }
    }

    // Update mixer weights
    for (let i = 0; i < ws.length; i++) {
      const wv = ws[i];
      wv[QLEN] = wv[QLEN] ? wv[QLEN] + 28 : 650;
      const e = (b - p) * (1 / 7000 + 1 / wv[QLEN]);
      for (let j = 0; j < QLEN; j++) wv[j] += e * q[j];
    }

    // Update counters & histories
    if (name === 'v_hist_fix' || name === 'v_paq_sm') {
      for (let i = 0; i < x.length; i++) {
        const idx = x[i];
        if (idx < 0) {
          const j2 = -1 - idx;
          if (smO[j2] < 1024) smO[j2]++;
          smP[j2] += (b - smP[j2]) / (smO[j2] + 0.5);
        } else {
          if (name === 'v_hist_fix') {
            H[idx] = H[idx] < 127 ? (H[idx] * 2 + 1 + b) : (128 | ((H[idx] * 2 + b) & 127));
          } else {
            H[idx] = ((H[idx] << 1) | b) & 255;
            if (b) n1Arr[idx]++; else n0Arr[idx]++;
          }
          o[idx]++;
          n[idx] += (b - n[idx]) / (o[idx] + 0.15);
        }
      }
    } else {
      for (let i = 0; i < x.length; i++) {
        const j = x[i];
        H[j] = (H[j] - (~H[j] - b)) & 255;
        o[j]++;
        n[j] += (b - n[j]) / (o[j] + 0.15);
      }
    }

    if (name === 'v_asym') {
      gPriorO[g] = (gPriorO[g] || 0) + 1;
      gPriorP[g] = (gPriorP[g] || 0.5) + (b - (gPriorP[g] || 0.5)) / (Math.min(gPriorO[g], 512) + 2);
    }

    return { b, p: pFinal };
  }

  function F(s, w, parentMask = 0, ancMask = 0) {
    const h = s.length;
    let l = -1, k = 0, r, u = 0;
    let myMask = 0;
    const p = s.slice(w[0]);

    // Precompute root-anchored match for v_match1 / v_match2
    let matchMask = -1, matchK = -1, matchLen = 0, matchPref = '';
    if (name === 'v_match1' || name === 'v_match2') {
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
    }
    let sMatchMask = -1, sMatchLen = 0;
    if (name === 'v_match2') {
      for (let L = Math.min(h, 9); L >= 3; L--) {
        const mm = sufMask.get(s.slice(-L));
        if (mm !== undefined) {
          sMatchMask = mm;
          sMatchLen = L;
          break;
        }
      }
    }

    function getContexts() {
      if (u) return u;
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

      if (name === 'v_morph') {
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
          parentMask + '^' + s.slice(-2)
        );
      }

      u = base.map((str, j) => A(j + '' + str));
      return u;
    }

    function callV(g, cIdx = -1, acc = 0, surp = 0, skip = 0) {
      let C = getContexts();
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

      if (name === 'v_match1' || name === 'v_match2') {
        const C2 = C.slice();
        const extraSels = [];
        if (matchMask >= 0) {
          const mb = getMatchBit(matchMask, g, l, cIdx);
          const ml = Math.min(matchLen, 8);
          const prefIsWord = nodeMask.has(matchPref) ? ((nodeMask.get(matchPref) >>> 26) & 1) : 2;
          C2.push(
            A('M0' + mb + '_' + ml),
            A('M1' + mb + '_' + matchPref + '_' + Math.min(matchLen, 6)),
            A('M2' + mb + '_' + prefIsWord + '_' + ml),
            A('M3' + mb + '_' + ml + '_' + s.slice(-2))
          );
          extraSels.push(g[0] + 'M' + mb + Math.min(matchLen, 6));
        } else {
          C2.push(A('M0N'), A('M1N'), A('M2N'), A('M3N'));
          extraSels.push(g[0] + 'MN');
        }
        if (name === 'v_match2') {
          if (sMatchMask >= 0) {
            const smb = getMatchBit(sMatchMask, g, l, cIdx);
            C2.push(A('S0' + smb + '_' + sMatchLen), A('S1' + smb + '_' + sMatchLen + '_' + l));
            extraSels.push(g[0] + 'S' + smb + sMatchLen);
          } else {
            C2.push(A('S0N'), A('S1N'));
            extraSels.push(g[0] + 'SN');
          }
        }
        C = C2;
        extra.extraSels = extraSels;
      }

      if (name === 'v_cuml') {
        extra.acc = acc;
        extra.surp = surp;
        extra.skip = skip;
        if (g[0] === 'L') {
          extra.extraSels = ['LA' + Math.min((acc * 4) | 0, 8) + '_' + Math.min(skip, 8)];
        } else {
          extra.extraSels = [g[0] + 'A0'];
        }
      }

      return v(g, C, U, extra);
    }

    const e = s ? callV('E').b : 0;
    if (e) {
      myMask |= (1 << 26);
      t = s;
      w = [h, ...w];
      u = 0;
      out.push(s);
    }
    r = out.length;

    let nextAncMask = e ? myMask : ancMask;
    for (; (!k && !e && s) || callV('M' + !!e + !k).b; k++) {
      let c = l;
      let acc = 0, surp = 0, skip = 0;
      while (++c < 25) {
        const res = callV('L' + bStr[c], c, acc, surp, skip);
        if (res.b) break;
        acc += res.p;
        surp -= Math.log(Math.max(1e-6, 1 - res.p));
        skip++;
      }
      myMask |= (1 << c);
      if (e) nextAncMask = myMask;
      F(s + bStr[c], w, myMask, nextAncMask);
      l = c;
      u = 0;
    }

    if (name === 'v_match1' || name === 'v_match2') {
      if (s.length >= 1) nodeMask.set(s, myMask);
      if (name === 'v_match2') {
        for (let L = Math.min(h, 9); L >= 3; L--) {
          sufMask.set(s.slice(-L), myMask);
        }
      }
    }
  }

  F('', [0, 0], 0, 0);
  if (out.length !== W.length || I !== bits.length) {
    throw new Error(`Mismatch: out=${out.length}/${W.length}, I=${I}/${bits.length}`);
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
              console.log(`${msg.name.padEnd(14)} ideal144=${msg.ideal144.toFixed(2)}  ms=${msg.ms}`);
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
