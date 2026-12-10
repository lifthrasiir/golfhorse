// node flottery.js q.json TH seconds maxCost seed [alpha]
// Lottery for the R/=8 template: random 1-3 level perturbations of q, exact float encode, tail match, UTF-8 pack.
'use strict';
const fs = require('fs'), f = require('./fenc.js');
const [, , qf, thl = '2e5,3e5,5e5,1e6,2e6,4e6,8e6', secs = '60', maxc = '0.6', seed = '1', alpha = '_oeaiusrylhtnpgwcmkbdqvjfzx'] = process.argv;
const q0 = JSON.parse(fs.readFileSync(qf, 'utf8')), keys = Object.keys(q0);
const THS = thl.split(','), P0 = f.prep(alpha);
const IDS = 'EGHIJKLMNOPSTUVWYZadefgknopqruwx_';
const tail0 = f.TMPL('5e4', alpha).slice(f.TMPL('5e4', alpha).indexOf('/*DATA*/') + 6); // "*/V=1,2,3]..."
let rs = +seed; const rnd = () => (rs = (rs * 1103515245 + 12345) % 2147483648) / 2147483648;

function encodeTicket(q, th, T) {
  T = T || f.replay(P0, q, +th); const inf = f.info(T);
  const B = f.backward(T, null); if (B.fail !== undefined) return { inf };
  const { ty, a1, a2 } = T, { lo, hi } = B, n = ty.length;
  // forward free pass, remember X before each read
  const rop = [], Xr = [], dg = []; let X = 0;
  for (let k = 0; k < n; k++) {
    if (ty[k] == 0) {
      rop.push(k); Xr.push(X);
      let d = 0; while (d <= 141 && X * 142 + d < lo[k + 1]) d++;
      if (d > 141 || X * 142 + d > hi[k + 1]) return { inf };
      dg.push(d); X = X * 142 + d;
    } else if (ty[k] == 1) { const r = X % a2[k]; if (X - r !== a1[k] * a2[k]) return { inf }; X = r; }
    else { const b = X < a1[k]; if (b != !!a2[k]) return { inf }; if (!b) X -= a1[k]; }
    if (!(X >= lo[k + 1] && X <= hi[k + 1])) return { inf };
  }
  const nR = rop.length;
  // simulate ops from op k0 with state X; digit source g(r); returns true if all decisions match
  function sim(k0, X, r0, g, out) {
    let r = r0;
    for (let k = k0; k < n; k++) {
      if (ty[k] == 0) { const d = g(r, X, k); if (d < 0) return false; out[r] = d; X = X * 142 + d; r++; }
      else if (ty[k] == 1) { const q = X % a2[k]; if (X - q !== a1[k] * a2[k]) return false; X = q; }
      else { const b = X < a1[k]; if (b != !!a2[k]) return false; if (!b) X -= a1[k]; }
    }
    return true;
  }
  let best = null;
  for (const id of IDS) {
    const tail = '*/' + id + tail0.slice(3);
    for (let p = nR - 12; p <= nR; p++) {
      // DFS over the free digits in [s, p) (s = p-2), forced from p
      const s = Math.max(0, p - (+process.env.BACK || 3)); let found = null;
      const out = dg.slice();
      (function dfs(r, k, X) {
        if (found) return;
        if (r >= nR || r >= p) { // forced rest
          const o2 = out.slice(); if (sim(k, X, r, rr => tail.charCodeAt(rr - p) + 14, o2)) found = o2; return;
        }
        // advance to read r: k is its op index, X before it
        const L = lo[k + 1], H = hi[k + 1];
        for (let d = 0; d <= 141 && !found; d++) {
          const x = X * 142 + d; if (x < L || x > H) continue;
          out[r] = d;
          // run ops to the next read
          let XX = x, kk = k + 1, ok = true;
          for (; kk < n && ty[kk] != 0; kk++) {
            if (ty[kk] == 1) { const qq = XX % a2[kk]; if (XX - qq !== a1[kk] * a2[kk]) { ok = false; break; } XX = qq; }
            else { const b = XX < a1[kk]; if (b != !!a2[kk]) { ok = false; break; } if (!b) XX -= a1[kk]; }
          }
          if (ok) dfs(r + 1, kk, XX);
        }
      })(s, rop[s], Xr[s]);
      if (!found) continue;
      const pk = f.pack(found.slice(0, p)); if (!pk) continue;
      if (!best || pk.bytes < best.bytes) best = { bytes: pk.bytes, id, p, str: pk.str };
      break;
    }
  }
  return { inf, best, nR };
}
function prog(best, th) {
  let s = f.TMPL(th, alpha).replace('V=1,2,3]', best.id + '=1,2,3]').replace('V*=(', best.id + '*=(').replace('++V|', '++' + best.id + '|');
  return s.replace('/*DATA*/', () => '/*' + best.str + '*/');
}
module.exports = { encodeTicket, prog };
if (require.main === module) {
  const code = Buffer.byteLength(f.TMPL('5e4', alpha)) - 4;
  const t0 = Date.now(); let n = 0, ok = 0, bestB = 1e9;
  const base = f.info(f.replay(P0, q0, 5e4));
  const r0 = encodeTicket(q0, THS[0]); console.log('base info', base.toFixed(3), 'code', code, 'base ticket', r0.best ? r0.best.bytes : '-');
  if (r0.best) { bestB = r0.best.bytes; fs.writeFileSync(`flot_${code + bestB}.js`, prog(r0.best, THS[0])); }
  while (Date.now() - t0 < secs * 1000) {
    const q = { ...q0 }; const nm = 1 + Math.floor(rnd() * 2);
    for (let i = 0; i < nm; i++) { const k = keys[Math.floor(rnd() * keys.length)]; q[k] = Math.max(0, Math.min(7, q[k] + (rnd() < .5 ? -1 : 1))); }
    n++;
    const th = THS[Math.floor(rnd() * THS.length)];
    const T = f.replay(P0, q, +th), c = f.info(T) - base; if (c > +maxc) continue;
    const r = encodeTicket(q, th, T); if (!r.best) continue; ok++;
    if (r.best.bytes < bestB) { bestB = r.best.bytes; const P = prog(r.best, th); const fn = `flot_s${seed}_${Buffer.byteLength(P)}.js`; fs.writeFileSync(fn, P);
      console.log('NEW', Buffer.byteLength(P), 'cost', c.toFixed(3), 'th', th, 'id', r.best.id, 'p', r.best.p, 'nR', r.nR, 'after', n, 'tickets'); }
  }
  console.log('tickets', n, 'encodable', ok, 'best total', code + bestB);
}
