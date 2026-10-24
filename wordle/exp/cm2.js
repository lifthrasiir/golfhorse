// Fast harness: features are precomputed into integer columns, cost() is a tight loop.
const { decisions, L, vc, W } = require('./cm.js');

function column(D, f) {
  const m = new Map(), col = new Int32Array(D.length);
  for (let i = 0; i < D.length; i++) {
    const k = f(D[i]);
    let v = m.get(k); if (v === undefined) m.set(k, v = m.size);
    col[i] = v;
  }
  col.n = m.size;
  return col;
}

// cols: feature columns; sels: selector column(s), their weight vectors are summed;
// apm: optional {col, r (rate), mix (weight of the APM), n (buckets)}; returns ideal bits
const cbf = n => Math.log2(n + 1) | 0;
function cost(D, cols, sels, { a = 0.5, w0 = 0.08, lr = 1 / 400, lim = 1e9, apm = null, ex = false, a1 = a, lt = 0, sm = 0, smK = 12, smR = 0, smSel = null, both = 0, cb = 0, off = 0, inc1 = 1, winit = null, wout = null, pa = null } = {}) {
  if (!Array.isArray(sels)) sels = [sels];
  const n = cols.length, N = D.length, ns = sels.length;
  const B = Int8Array.from(D, s => s.b);
  const cnt = cols.map(c => new Float64Array(2 * c.n));
  const CB = cb || 1, wts = sels.map(s => new Float64Array(n * s.n * CB).fill(w0 / ns));
  if (winit) for (const w of wts) for (let q = 0; q < w.length; q++) w[q] = typeof winit == 'function' ? winit(q % n, q / n | 0) : winit[q % n];
  const wi = new Int32Array(n);
  const x = new Float64Array(n), ix = new Int32Array(n), so = new Int32Array(ns);
  const AN = apm ? apm.n || 24 : 0, AT = apm ? new Float64Array(apm.col.n * (AN + 1)) : null;
  if (apm) for (let i = 0; i < AT.length; i++) { const q = (i % (AN + 1)) / AN * 16 - 8; AT[i] = 1 / (1 + Math.exp(-q)); }
  const K1 = smK + 1, SS = K1 * K1, SN = smSel ? smSel.n : 1;
  const SM = sm ? cols.map(() => { const t = new Float64Array(SS * SN * 2); for (let q = 0; q < SS * SN; q++) { const n0 = q % SS % K1, n1 = (q % SS / K1 | 0); t[2 * q] = (n1 + a1) / (n0 + a + n1 + a1); t[2 * q + 1] = 0; } return t; }) : null;
  const sx = new Int32Array(n);
  let bits = 0;
  for (let i = 0; i < N; i++) {
    for (let s = 0; s < ns; s++) so[s] = sels[s][i] * n * CB;
    let t = 0;
    for (let j = 0; j < n; j++) {
      const k = cols[j][i] * 2, c = cnt[j];
      ix[j] = k;
      if (sm) {
        const q = 2 * (((smSel ? smSel[i] : 0) * SS) + Math.min(c[k], smK) + K1 * Math.min(c[k + 1], smK)), t = SM[j];
        sx[j] = q; const pp = Math.min(Math.max(t[q], 1e-4), 1 - 1e-4);
        x[j] = Math.log(pp / (1 - pp));
      } else x[j] = pa && pa[j] ? Math.log((c[k + 1] + pa[j][1]) / (c[k] + pa[j][0])) : off ? Math.log((1 + c[k + 1] / a1) / (1 + c[k] / a)) : Math.log((c[k + 1] + a1) / (c[k] + a));
      wi[j] = cb ? j * CB + Math.min(cbf(c[k] + c[k + 1]), CB - 1) : j;
      let w = 0; for (let s = 0; s < ns; s++) w += wts[s][so[s] + wi[j]];
      t += w * x[j];
    }
    let p = 1 / (1 + Math.exp(-t));
    const b = B[i];
    let pf = p, ai = 0, af = 0;
    if (apm) {
      const q = Math.min(Math.max((t + 8) / 16 * AN, 0), AN - 1e-9), q0 = Math.floor(q);
      af = q - q0; ai = apm.col[i] * (AN + 1) + q0;
      const pa = AT[ai] * (1 - af) + AT[ai + 1] * af;
      pf = p * (1 - apm.mix) + pa * apm.mix;
      AT[ai] += (b - AT[ai]) * apm.r * (1 - af); AT[ai + 1] += (b - AT[ai + 1]) * apm.r * af;
    }
    if (pf < 1e-6) pf = 1e-6; else if (pf > 1 - 1e-6) pf = 1 - 1e-6;
    bits -= Math.log2(b ? pf : 1 - pf);
    const g = (b - p) * (lt ? Math.max(lr, lt / (i + 1)) : lr);
    for (let j = 0; j < n; j++) {
      for (let s = 0; s < ns; s++) wts[s][so[s] + wi[j]] += g * x[j];
      const c = cnt[j]; if (c[ix[j] + b] < lim) c[ix[j] + b] += b ? inc1 : 1;
      if (sm) { const t = SM[j], q = sx[j]; t[q] += (b - t[q]) * (smR || 1 / (t[q + 1]++ + 1.5)); }
    }
  }
  if (wout) wout.push(...wts);
  return bits;
}
module.exports = { decisions, column, cost, L, vc, W };

// 2-layer mixing: one first-layer mixer per selector column, each trained on its own error; their
// stretched outputs are mixed by a final mixer selected by fsel.
function cost2(D, cols, sels, fsel, { a = 0.5, a1 = a, w0 = 0.08, lr = 1 / 400, lr2 = 1 / 400, v0 = null } = {}) {
  const n = cols.length, N = D.length, M = sels.length;
  const B = Int8Array.from(D, s => s.b);
  const cnt = cols.map(c => new Float64Array(2 * c.n));
  const wts = sels.map(s => new Float64Array(n * s.n).fill(w0));
  const fw = new Float64Array(M * fsel.n).fill(v0 == null ? 1 / M : v0);
  const x = new Float64Array(n), ix = new Int32Array(n), sm = new Float64Array(M), pm = new Float64Array(M);
  let bits = 0;
  for (let i = 0; i < N; i++) {
    for (let j = 0; j < n; j++) { const k = cols[j][i] * 2, c = cnt[j]; ix[j] = k; x[j] = Math.log((c[k + 1] + a1) / (c[k] + a)); }
    const fo = fsel[i] * M; let t = 0;
    for (let m = 0; m < M; m++) {
      const w = wts[m], o = sels[m][i] * n; let u = 0;
      for (let j = 0; j < n; j++) u += w[o + j] * x[j];
      sm[m] = u; pm[m] = 1 / (1 + Math.exp(-u)); t += fw[fo + m] * u;
    }
    let p = 1 / (1 + Math.exp(-t)); if (p < 1e-6) p = 1e-6; else if (p > 1 - 1e-6) p = 1 - 1e-6;
    const b = B[i]; bits -= Math.log2(b ? p : 1 - p);
    for (let m = 0; m < M; m++) {
      fw[fo + m] += (b - p) * lr2 * sm[m];
      const w = wts[m], o = sels[m][i] * n, g = (b - pm[m]) * lr;
      for (let j = 0; j < n; j++) w[o + j] += g * x[j];
    }
    for (let j = 0; j < n; j++) cnt[j][ix[j] + b]++;
  }
  return bits;
}
module.exports.cost2 = cost2;
