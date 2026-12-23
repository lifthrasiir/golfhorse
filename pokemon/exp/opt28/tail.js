#!/usr/bin/env node
// Exact base-142 builder with generalized free-identifier tail matching.
// The code right after the payload (`*/s,L,u,l=-1,D=K=>...`) doubles as the last
// digits; every single-letter identifier in that tail can be renamed to any unused
// identifier, so the tail is searched as a digit DFS against [low, low+R).
// Usage: node tail27.js <tmpl.js> [out.js] [out.tmpl.js] [maxTl=10]
const fs = require('fs');
const {W, SET} = require('../cm.js');
const {SET: _S, PRE, W: _W} = require('../cm.js');
// Trace a template: oracle decisions -> [b, 1+t] events, 0 for each renorm check
function traceTmpl(tmpl) {
  const RN_RE = /R<\de\d&&\(R\*=B=142,h=h\/B\|0\|\|\(F\+0\)\.charCodeAt\(i\+\+\)\+15,X=X\*B\+--h%B\)/;
  const DEC_RE = /R=\(b=X<\(y=R\/(\+\+t)\|(\d)\)\)\?y:\(X-=y,R-y\)/;
  const ORC = "K<0?[...ORD].slice(l+1).some(c=>PRE.has(s+c)):K?PRE.has(s+[...ORD][K]):SET.has(s)";
  const ORD = tmpl.match(/"(_[^"]{30,})"/)[1];
  if (!RN_RE.test(tmpl) || !DEC_RE.test(tmpl)) throw new Error('template not canonical');
  const t0 = tmpl.replace(RN_RE, '0').replace(DEC_RE, '(b=REC(' + ORC + '))');
  const bits = [], out0 = [];
  new Function('REC', 'SET', 'PRE', 'ORD', 'console', t0)(b => (bits.push(+!!b), !!b), _S, PRE, ORD, {log: s => out0.push(s)});
  if (out0.length !== _W.length || new Set(out0).size !== _W.length) throw new Error('oracle mismatch: ' + out0.length);
  const tTrace = tmpl.replace(RN_RE, 'EV.push(0)').replace(DEC_RE, '(b=!!T[I++],EV.push([b,$1]))');
  const EV = [], out1 = [];
  new Function('T', 'EV', 'console', 'var I=0;' + tTrace)(bits, EV, {log: s => out1.push(s)});
  if (out1.length !== _W.length) throw new Error('trace mismatch: ' + out1.length);
  let ideal = 0;
  for (const e of EV) if (e && e.length) ideal -= Math.log2(e[0] ? 1 / e[1] : 1 - 1 / e[1]);
  return {EV, ideal: ideal / Math.log2(B)};
}

const B = 142, off = 15, dmin1 = 14;
const BB = 142n;
const THS = [];
for (const e of [3, 4, 5, 6, 7]) for (let m = 1; m <= 9; m++) THS.push(`${m}e${e}`);

// Shortest UTF-8 packing: 1 digit/1 B, 2 digits/2-3 B, 3 digits/3 B, surrogate pair 6 digits/4 B.
function pk142(pd, len) {
  const cost = new Float64Array(len + 1).fill(1e9), step = new Uint8Array(len + 1), INF = 1e8;
  cost[len] = 0;
  const val = (k, n) => { let v = 0; for (let q = n - 1; q >= 0; q--) v = v * B + pd[k + q] + 1; return v - off; };
  const sur = c => c >= 0xD800 && c <= 0xDFFF;
  for (let k = len - 1; k >= 0; k--) {
    const tr = (n, b) => { const c = b + cost[k + n]; if (c < cost[k]) { cost[k] = c; step[k] = n; } };
    let v = val(k, 1);
    if (v >= 0) tr(1, 1);
    if (k + 2 <= len && (v = val(k, 2)) <= 0xFFFF && v >= 128) tr(2, v < 2048 ? 2 : 3);
    if (k + 3 <= len && (v = val(k, 3)) <= 0xFFFF && !sur(v)) tr(3, 3);
    if (k + 6 <= len && (v = val(k, 3)) >= 0xD800 && v < 0xDC00 && (v = val(k + 3, 3)) >= 0xDC00 && v < 0xE000) tr(6, 4);
  }
  if (cost[0] >= INF) return null;
  const cs = [];
  for (let k = 0; k < len;) { const n = step[k]; if (n === 6) { cs.push(val(k, 3), val(k + 3, 3)); } else cs.push(val(k, n)); k += n; }
  return String.fromCharCode(...cs);
}

// Rename identifiers (single-letter tokens outside string literals) by map
function renameIds(tmpl, map) {
  const parts = tmpl.split(/("[^"]*")/);
  for (let i = 0; i < parts.length; i += 2) {
    parts[i] = parts[i].replace(/(?<![.\w$])[A-Za-z_$](?![\w$])/g, m => {
      // keep numeric exponent like 4e4 untouched: lookbehind excludes digits
      return map[m] ?? m;
    });
  }
  return parts.join('');
}

function encode(EV, th, orBit, R0 = 3) {
  let R = R0, D = 0;
  const dg = new Uint8Array(EV.length / 2 + 100 | 0);
  for (let i = 0; i < EV.length; i++) {
    const e = EV[i];
    if (e === 0) {
      if (R < th) { R *= B; dg[D++] = 0; if (R >= 2147483648) return null; }
    } else {
      const y = (R / e[1]) | orBit;
      if (y < 1 || y >= R) return null;
      if (e[0]) R = y;
      else {
        let carry = y, idx = D - 1;
        while (carry > 0 && idx >= 0) {
          const s = dg[idx] + carry;
          dg[idx] = s % B; carry = (s / B) | 0; idx--;
        }
        if (carry > 0) return null;
        R -= y;
      }
    }
  }
  return {dg: dg.subarray(0, D), D, R};
}

// Parse the tail: returns array of {fixed digit} or {name}
function tailSpec(tmpl, maxTl) {
  const after = tmpl.slice(tmpl.indexOf('DATA') + 4);
  const spec = [];
  const toks = after.slice(0, maxTl);
  for (let i = 0; i < toks.length; i++) {
    const ch = toks[i];
    const prev = after[i - 1] || '', next = after[i + 1] || '';
    const isId = /[A-Za-z_$]/.test(ch) && !/[\w$.]/.test(prev) && !/[\w$]/.test(next);
    spec.push(isId ? {name: ch} : {d: ch.charCodeAt() + off - 1});
  }
  return spec;
}

function* tailSearch(spec, tl, lowv, R, cands) {
  // Find assignments with (T - lowv) mod M < R
  const M = BB ** BigInt(tl);
  const ivs = [];
  const hi = lowv + R;
  if (hi <= M) ivs.push([lowv, hi]); else { ivs.push([lowv, M]); ivs.push([0n, hi - M]); }
  const pw = []; for (let r = 0; r <= tl; r++) pw.push(BB ** BigInt(r));
  const asg = {}; const usedNew = new Set();
  function* rec(i, P) {
    const r = tl - i;
    const lo = P * pw[r], up = (P + 1n) * pw[r];
    if (!ivs.some(([a, b]) => lo < b && up > a)) return;
    if (i === tl) { yield {T: P, asg: {...asg}}; return; }
    const sp = spec[i];
    if (sp.d !== undefined) { yield* rec(i + 1, P * BB + BigInt(sp.d)); return; }
    if (asg[sp.name] !== undefined) { yield* rec(i + 1, P * BB + BigInt(asg[sp.name].charCodeAt() + off - 1)); return; }
    for (const c of cands[sp.name]) {
      if (usedNew.has(c)) continue;
      asg[sp.name] = c; usedNew.add(c);
      yield* rec(i + 1, P * BB + BigInt(c.charCodeAt() + off - 1));
      usedNew.delete(c); delete asg[sp.name];
    }
  }
  yield* rec(0, 0n);
}

function build(tmpl, opts = {}) {
  tmpl = tmpl.trim();
  const maxTl = opts.maxTl ?? 10;
  const tr = opts.trace || traceTmpl(tmpl);
  const {EV, ideal} = tr;
  const codeLen = Buffer.byteLength(tmpl) - 4;
  const noStr = tmpl.replace(/"[^"]*"/g, '');
  const used = new Set(noStr.match(/(?<![.\w$])[A-Za-z_$](?![\w$])/g) || []);
  const FREE = [...'$ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz_'].filter(ch => !used.has(ch));
  const spec = tailSpec(tmpl, maxTl);
  const names = [...new Set(spec.filter(x => x.name).map(x => x.name))];
  const cands = {};
  for (const n of names) cands[n] = [n, ...FREE];
  let best = null;
  const ths = opts.ths || THS;
  const head = +((tmpl.match(/^R=i=(\d);/) || [0, 3])[1]);
  const st = 3 - head;
  const HEADD = [61, 56].slice(2 - st);
  const headOk = d => HEADD.every((x, q) => d[q] === x);
  if (head < 1 || head > 3) throw new Error('unsupported head');
  for (const orBit of opts.orBits || [0, 1, 2, 3, 4, 5, 6, 7, 8, 9]) for (const th of ths) {
    const enc = encode(EV, +th, orBit, head);
    if (!enc) continue;
    if (!headOk(enc.dg)) continue;
    const {dg, D, R} = enc;
    for (let tl = Math.min(maxTl, D); tl >= 0; tl--) {
      if (best && codeLen + D - st - tl - 6 >= best.total) break;
      let lowv = 0n;
      for (let k = D - tl; k < D; k++) lowv = lowv * BB + BigInt(dg[k]);
      // rename-free part of the tail must stay consistent: spec covers all of tl
      let found = null;
      for (const {T, asg} of tailSearch(spec, tl, lowv, BigInt(R), cands)) {
        const M = BB ** BigInt(tl);
        let delta = ((T - lowv) % M + M) % M;
        const dg2 = dg.slice();
        let idx = D - 1;
        let carry = delta;
        while (carry > 0n && idx >= 0) {
          const s = BigInt(dg2[idx]) + carry;
          dg2[idx] = Number(s % BB); carry = s / BB; idx--;
        }
        if (carry > 0n) continue;
        if (!headOk(dg2)) continue;
        const s = String.fromCharCode(...[...(pk142(dg2.subarray(st), D - st - tl) ?? '\uffff')].map(c => c.charCodeAt()));
        if (s === '\uffff') continue;
        if (!s || s.includes('*/') || s.endsWith('*') || s.endsWith('/')) continue;
        const map = {};
        for (const n of names) if (asg[n] !== undefined && asg[n] !== n) map[n] = asg[n];
        const tm2 = renameIds(tmpl, map)
          .replace(/R<\de\d/, 'R<' + th)
          .replace(/\/(\+\+t)\|\d/, '/$1|' + orBit);
        const prog = tm2.replace('DATA', () => s);
        if (Buffer.from(prog).toString('utf8') !== prog) continue;
        found = {prog, tmpl: tm2, total: codeLen + Buffer.byteLength(s), payload: Buffer.byteLength(s), code: codeLen, th, tl, orBit, map, ideal, R};
        break;
      }
      if (found && (!best || found.total < best.total)) best = found;
    }
  }
  if (best) {
    const got = [];
    new Function('console', best.prog)({log: s => got.push(s)});
    if (got.length !== W.length || new Set(got).size !== W.length || !got.every(w => SET.has(w))) {
      throw new Error('SELF-CHECK FAILED! got=' + got.length);
    }
  }
  return best;
}

module.exports = {build, encode, pk142, renameIds, traceTmpl};

if (require.main === module) {
  const tmpl = fs.readFileSync(process.argv[2], 'utf8').trim();
  const r = build(tmpl, {maxTl: +(process.argv[5] || 10)});
  if (!r) { console.error('No valid encoding'); process.exit(1); }
  console.log(`VERIFIED ${r.total} B (code ${r.code} + payload ${r.payload}, ideal142=${r.ideal.toFixed(3)}, th=${r.th}, tl=${r.tl}, orBit=${r.orBit}, map=${JSON.stringify(r.map)})`);
  if (process.argv[3]) fs.writeFileSync(process.argv[3], r.prog);
  if (process.argv[4]) fs.writeFileSync(process.argv[4], r.tmpl);
}
