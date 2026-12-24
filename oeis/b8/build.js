// usage: node b8/build.js tmpl.js prog.js out.js [beam=32] [th1,th2,...]
// Generic builder for the `w=[...x,...z]` templates (base 141 or 142, read from the template).
// Trace mode runs the template itself (encoder == decoder model), then range-codes with the
// first threshold that yields a valid 1/2-byte UTF-8 payload, RegPacks the decoder and self-checks.
// Prints: ideal, payload, packed, total, th.  Exit code 2 if no encoding found.
const fs = require('fs');
const { pack } = require('../build/pack.js');
const [, , TF, PF, OF, BEAM = '32', THS] = process.argv;
const P = fs.readFileSync(PF, 'utf8');
const tmpl = fs.readFileSync(TF, 'utf8').replace(/\n$/, '');
const r = exports.build = build(tmpl, P, +BEAM, THS ? THS.split(',').map(Number) : null);
if (!r) { console.log('NO ENCODING ideal=' + exports.ideal); process.exit(2); }
if (OF) fs.writeFileSync(OF, r.prog);
console.log(`ideal=${r.ideal.toFixed(2)} B=${r.B} th=${r.thStr} payload=${r.pb} packed=${r.pc} total=${r.tot}`);

function build(tmpl, P, beam, ths) {
  const DEC = /([a-zA-Z])=\(b=X<\(y=\1(\*p|\/(\+\+t))(\|\d|\^\d)\)\)\?y:\(X-=y,\1-y\)/;
  // compact tail: e-=y=e/++t^1, then X<y (value) and b?e=y:X-=y anywhere later
  const DEC2 = /([a-zA-Z])-=([a-zA-Z])=\1\/\+\+([a-zA-Z])(\|\d|\^\d),/;
  const RN = /for\(([^;]*);([a-zA-Z])<(\d+e\d+);\2\*=(14[124])\)(([a-zA-Z])=(?:\6\/14[124]\|0)?\|\|.*?,([a-zA-Z])=\7\*14[124]\+--\6%14[124](?:,\6=\6\/14[124]\|0)?);/;
  const d2 = tmpl.match(DEC2), d = d2 ? [0, d2[1], '/++t', '++t', d2[4]] : tmpl.match(DEC), rn = tmpl.match(RN);
  if (!d || !rn) throw 'pattern not found';
  const bits = [];
  for (const ch of P) { const v = ch.charCodeAt(); if (v > 127) throw 'non-ASCII prog'; for (let k = 6; k >= 0; k--) bits.push(v >> k & 1); }
  const Q = [];
  const pExpr = d[2] === '*p' ? 'p' : '(1/(U[I-1]=++t))';
  let src = tmpl;
  if (d2) {
    const [, E, Y, T1] = d2, X = rn[7];
    src = src.replace(DEC2, `Q.push(1/(U[I]=++${T1})),${Y}=!!T[I++],`).replace(`${X}<${Y}`, Y);
    const upd = new RegExp(`\\?${E}=${Y}:(\\(${X}-=${Y}\\)|${X}-=${Y})`);
    if (!upd.test(src)) throw 'update pattern not found';
    src = src.replace(upd, '?0:0');
  }
  const traced = src.replace(DEC, `(b=!!T[I++],Q.push(${pExpr}),b)`).replace(RN, (m, a) => a + ';')
    .replace(/eval\(([a-zA-Z])\)(\}?)$/, 'OUT($1)$2').replace(/LEN/g, P.length - 1);
  let got;
  const U = [];
  new Function('T', 'Q', 'U', 'OUT', 'var I=0;' + traced)(bits, Q, U, s => got = s);
  if (got !== P || Q.length !== bits.length) throw new Error('trace mismatch');
  const rop = d[4][0], rk = +d[4][1];
  const rnd = (R, j) => { const v = d[2] === '*p' ? R * Q[j] : R / U[j]; return rop === '|' ? v | rk : v ^ rk; };
  const B = +rn[4], BB = BigInt(B);
  const R0 = +((tmpl.match(/for\([a-zA-Z]=[a-zA-Z]=(\d+)/) || [, 1])[1]);
  const off = B - 127, dmin1 = B - 128;
  const digits = c => { const o = []; for (let h = c + off; h; h = h / B | 0) o.push(--h % B); return o; };
  const TAILS = tmpl.slice(tmpl.indexOf('DATA') + 4).match(/^\*\/[^;]*/)[0] + '0';
  const TAIL = [...TAILS].flatMap(c => digits(c.charCodeAt()));
  let ideal = 0;
  for (let j = 0; j < Q.length; j++) ideal -= Math.log2(bits[j] ? Q[j] : 1 - Q[j]);
  ideal /= Math.log2(B);
  exports.ideal = ideal;
  // shortest UTF-8 packing (DP over digit positions): 1-, 2- and 3-byte chars; a char is 1-3 digits, low digit first.
  // State 1 = the last char is '*', which must not be followed by '/' (a payload may end in '*': `**/` closes the comment).
  function pk(pd) {
    const n = pd.length, cost = [0, 1].map(() => new Float64Array(n + 1).fill(Infinity)), from = [[], []];
    cost[0][0] = 0;
    for (let k = 1; k <= n; k++) for (let w = 1, v = 0; w <= 3 && w <= k; w++) {
      v = 0; for (let q = k - 1; q >= k - w; q--) v = v * B + pd[q] + 1;
      const c = v - off;
      if (c < 0 || c > 65535 || c >= 0xD800 && c < 0xE000) continue;
      const t = +(c === 42);
      for (const f of c === 47 ? [0] : [0, 1]) {
        const x = cost[f][k - w] + (c < 128 ? 1 : c < 2048 ? 2 : 3);
        if (x < cost[t][k]) { cost[t][k] = x; from[t][k] = [w, c, f]; }
      }
    }
    let st = +(cost[1][n] < cost[0][n]);
    if (cost[st][n] === Infinity) return null;
    const cs = [];
    for (let k = n; k > 0;) { const [w, c, f] = from[st][k]; cs.push(c); k -= w; st = f; }
    return String.fromCharCode(...cs.reverse());
  }
  function encode(T) {
    let R = R0, L = 0n, D = 0;
    for (let j = 0; j < Q.length; j++) {
      while (R < T) { R *= B; L *= BB; D++; }
      const y = rnd(R, j);
      if (y < 1 || y >= R) return null;
      if (bits[j]) R = y; else { L += BigInt(y); R -= y; }
    }
    for (let tl = Math.min(TAIL.length, D); tl >= 0; tl--) {
      let tv = 0n;
      for (const dg0 of TAIL.slice(0, tl)) tv = tv * BB + BigInt(dg0);
      const M = BB ** BigInt(tl), V = L + ((tv - L) % M + M) % M;
      if (V >= L + BigInt(R) || V >= BB ** BigInt(D)) continue;
      const dg = []; let v = V;
      for (let j = 0; j < D; j++) { dg.push(Number(v % BB)); v /= BB; }
      dg.reverse();
      const s = pk(dg.slice(0, D - tl));
      if (s == null) continue;
      if (s.includes('*/')) throw 'comment closed early';
      return s;
    }
    return null;
  }
  const th0 = +tmpl.match(/<(\d+e\d+);/)[1];
  ths = ths || [th0, 9e6, 8e6, 7e6, 6e6, 5e6, 4e6, 3e6, 2e6, 1e6, 1e7, 2e7, 3e7];
  for (const th of ths) {
    const payload = encode(th);
    if (payload == null) continue;
    const thStr = th.toExponential().replace('+', '');
    const t2 = tmpl.replace(/<(\d+e\d+);/, `<${thStr};`);
    let prog = t2.replace(/LEN/g, P.length - 1).replace('DATA', () => payload);
    // self-check: decode bits with the real digit reader
    {
      const S = '_=>/*' + payload + TAILS; let i = R0, R = R0, X = 0, h = 0;
      for (let j = 0; j < Q.length; j++) {
        while (R < th) { R *= B; h = h || off + S.charCodeAt(i++); X = X * B + --h % B; h = h / B | 0; }
        const y = rnd(R, j), b = X < y;
        if (b != bits[j]) throw 'selfcheck failed at ' + j;
        R = b ? y : (X -= y, R - y);
      }
    }
    const k = prog.indexOf('*/0;') + 4;
    const pc = pack(prog.slice(k), beam);
    prog = prog.slice(0, k) + pc;
    if (Buffer.from(prog).toString() !== prog) continue;
    return { prog, tmpl: t2, thStr, B, ideal, pb: Buffer.byteLength(payload), pc: pc.length, tot: Buffer.byteLength(prog) };
  }
  return null;
}
