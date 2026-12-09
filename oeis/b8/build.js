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
  const RN = /for\(([^;]*);([a-zA-Z])<(\d+e\d+);\2\*=(14[124])\)(h=(?:h\/14[124]\|0)?\|\|.*?,X=X\*14[124]\+--h%14[124](?:,h=h\/14[124]\|0)?);/;
  const d = tmpl.match(DEC), rn = tmpl.match(RN);
  if (!d || !rn) throw 'pattern not found';
  const bits = [];
  for (const ch of P) { const v = ch.charCodeAt(); if (v > 127) throw 'non-ASCII prog'; for (let k = 6; k >= 0; k--) bits.push(v >> k & 1); }
  const Q = [];
  const pExpr = d[2] === '*p' ? 'p' : '(1/(U[I-1]=++t))';
  const traced = tmpl.replace(DEC, `(b=!!T[I++],Q.push(${pExpr}),b)`).replace(RN, (m, a) => a + ';')
    .replace(/eval\(s\)(\}?)$/, 'OUT(s)$1').replace(/LEN/g, P.length - 1);
  let got;
  const U = [];
  new Function('T', 'Q', 'U', 'OUT', 'var I=0;' + traced)(bits, Q, U, s => got = s);
  if (got !== P || Q.length !== bits.length) throw new Error('trace mismatch');
  const rop = d[4][0], rk = +d[4][1];
  const rnd = (R, j) => { const v = d[2] === '*p' ? R * Q[j] : R / U[j]; return rop === '|' ? v | rk : v ^ rk; };
  const B = +rn[4], BB = BigInt(B);
  const R0 = +((tmpl.match(/[a-zA-Z]=i=(\d+)/) || [, 1])[1]);
  const off = B - 127, dmin1 = B - 128;
  const digits = c => { const o = []; for (let h = c + off; h; h = h / B | 0) o.push(--h % B); return o; };
  const TAILS = tmpl.slice(tmpl.indexOf('DATA') + 4).match(/^\*\/[^;]*/)[0] + '0';
  const TAIL = [...TAILS].flatMap(c => digits(c.charCodeAt()));
  let ideal = 0;
  for (let j = 0; j < Q.length; j++) ideal -= Math.log2(bits[j] ? Q[j] : 1 - Q[j]);
  ideal /= Math.log2(B);
  exports.ideal = ideal;
  function pk(pd) {
    const cs = [];
    for (let k = pd.length - 1; k >= 0;) {
      const x = pd[k];
      if (x >= dmin1) { cs.push(x - dmin1); k--; }
      else { if (k < 1) return null; const c = 1 + pd[k - 1] + B * (1 + x) - off; if (c > 2047) return null; cs.push(c); k -= 2; }
    }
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
      if (s == null || s.includes('*/') || s.endsWith('*')) continue;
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
