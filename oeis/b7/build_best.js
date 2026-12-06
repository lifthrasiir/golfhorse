// Fast exact base-142 builder & verifier for our top w=[...x,...z] templates!
const fs = require('fs');
const { pack } = require('../build/pack.js');

const P = fs.readFileSync('src/prog.js', 'utf8');
const baseTmpl = fs.readFileSync('entry.tmpl.js', 'utf8').replace(/\n$/, '');

function makeGjjc(zArr, lr, ini = '.01') {
  return baseTmpl
    .replace(/d=s\.slice\(-1\),z=\[.*?\],o=1/, `z=[${zArr}],o=1`)
    .replace('x=z.map((c,j)=>j+c+o)', 'x=z.map((c,j)=>[j,c,o])')
    .replace('w=[-o,d,[,A.slice(-2),o]].map((c,j)=>g[c]=g[c]||x.map((c,j)=>.08))', `w=[...x,...z].map((c,j)=>g[[j,c]]=g[[j,c]]||x.map((c,j)=>${ini}))`)
    .replace('/9,', `/${lr},`);
}

function buildOne(name, tmpl, beam = 32) {
  const DEC = /([a-zA-Z])=\(b=X<\(y=\1(\*p|\/(\+\+t))(\|0|\|1)\)\)\?y:\(X-=y,\1-y\)/;
  const RN = /for\(([^;]*);([a-zA-Z])<(\d+e\d+);\2\*=(14[124])\)(h=(?:h\/14[124]\|0)?\|\|.*?,X=X\*14[124]\+--h%14[124](?:,h=h\/14[124]\|0)?);/;
  const d = tmpl.match(DEC), r = tmpl.match(RN);
  if (!d || !r) throw new Error('pattern not found');

  const bits = [];
  for (const ch of P) { const v = ch.charCodeAt(); if (v > 127) throw 'non-ascii'; for (let k = 6; k >= 0; k--) bits.push(v >> k & 1); }
  const Q = [];
  const pExpr = d[2] === '*p' ? 'p' : '(1/++t)';
  const traced = tmpl
    .replace(DEC, `(b=!!T[I++],Q.push(${pExpr}),b)`)
    .replace(RN, (m, a) => a + ';')
    .replace(/eval\(s\)(\}?)$/, 'OUT(s)$1')
    .replace(/LEN/g, P.length - 1);
  let got;
  new Function('T', 'Q', 'OUT', 'var I=0;' + traced)(bits, Q, s => got = s);
  if (got !== P || Q.length !== bits.length) throw new Error('trace mismatch');

  const or1 = d[4] === '|1';
  const B = +r[4], BB = BigInt(B);
  const R0 = +((tmpl.match(/[a-zA-Z]=i=(\d+)/) || [, 1])[1]);
  const off = B - 127, dmin1 = B - 128;
  const digits = c => { const o = []; for (let h = c + off; h; h = h / B | 0) o.push(--h % B); return o; };
  const TAILS = tmpl.slice(tmpl.indexOf('DATA') + 4).match(/^\*\/[^;]*/)[0] + '0';
  const TAIL = [...TAILS].flatMap(c => digits(c.charCodeAt()));

  function pk(pd) {
    const cs = [];
    for (let k = pd.length - 1; k >= 0;) {
      const x = pd[k];
      if (x >= dmin1) { cs.push(x - dmin1); k--; }
      else {
        if (k < 1) return null;
        const c = 1 + pd[k - 1] + B * (1 + x) - off;
        if (c > 2047) return null;
        cs.push(c); k -= 2;
      }
    }
    return String.fromCharCode(...cs.reverse());
  }

  function encode(T) {
    let R = R0, L = 0n, D = 0;
    for (let j = 0; j < Q.length; j++) {
      while (R < T) { R *= B; L *= BB; D++; }
      const y = or1 ? R * Q[j] | 1 : R * Q[j] | 0;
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

  let ideal = 0;
  for (let j = 0; j < Q.length; j++) ideal -= Math.log2(bits[j] ? Q[j] : 1 - Q[j]);

  // Try all 3-char exponential thresholds (9e6, 8e6, ..., 1e6, 9e5, ..., 1e7..9e7)
  const ths = [9e6,8e6,7e6,6e6,5e6,4e6,3e6,2e6,1e6,1e7,2e7,3e7,4e7,5e7,6e7,7e7,8e7,9e7,9e5,8e5,7e5,6e5,5e5];
  let bestRes = null;
  for (const th of ths) {
    const payload = encode(th);
    if (payload == null) continue;
    const thStr = th.toExponential().replace('+', '');
    const t2 = tmpl.replace(/<(\d+e\d+);/, `<${thStr};`);
    let prog = t2.replace(/LEN/g, P.length - 1).replace('DATA', () => payload);
    const k = prog.indexOf('*/0;') + 4;
    const code = prog.slice(k);
    const pc = pack(code, beam);
    prog = prog.slice(0, k) + pc;
    if (Buffer.from(prog).toString() !== prog) continue;
    const tot = Buffer.byteLength(prog);
    const pb = Buffer.byteLength(payload);
    console.log(`${name.padEnd(32)} th=${thStr} ideal=${(ideal/Math.log2(B)).toFixed(2)} payload=${pb} packed=${pc.length} total=${tot}`);
    bestRes = { tot, pb, pcLen: pc.length, prog, tmpl: t2, thStr };
    break;
  }
  if (!bestRes) console.log(`${name.padEnd(32)} NO BASE-142 ENCODING (ideal=${(ideal/Math.log2(B)).toFixed(2)})`);
  return bestRes;
}

const z_A1D = `'',s.slice(-1),s.slice(-2),s.slice(-3),s.slice(-5),(A=s.replace(/\\w/g,c=>1/c?0:1)).match(/0*.?.?0*$/),A.slice(-4),A.slice(-8),A.slice(-1),A.slice(-1)+D,D,s.match(/\\w*$/)'`.slice(0,-1);
const z_A1D_line = `'',s.slice(-1),s.slice(-2),s.slice(-3),s.slice(-5),(A=s.replace(/\\w/g,c=>1/c?0:1)).match(/0*.?.?0*$/),A.slice(-4),A.slice(-8),A.slice(-1),A.slice(-1)+D,D,s.match(/\\w*$/),A.match(/.*$/)`;
const z_A1D_line_s7 = `'',s.slice(-1),s.slice(-2),s.slice(-3),s.slice(-5),s.slice(-7),(A=s.replace(/\\w/g,c=>1/c?0:1)).match(/0*.?.?0*$/),A.slice(-4),A.slice(-8),A.slice(-1),A.slice(-1)+D,D,s.match(/\\w*$/),A.match(/.*$/)`;

const cands = [
  ['A1+D+Aline lr=70', makeGjjc(z_A1D_line, 70, '.01')],
  ['A1+D+Aline lr=65', makeGjjc(z_A1D_line, 65, '.01')],
  ['A1+D+Aline lr=60', makeGjjc(z_A1D_line, 60, '.01')],
  ['A1+D+Aline+s7 lr=80', makeGjjc(z_A1D_line_s7, 80, '.01')],
  ['A1+D+Aline+s7 lr=75', makeGjjc(z_A1D_line_s7, 75, '.01')],
  ['A1+D lr=60', makeGjjc(z_A1D, 60, '.01')],
  ['A1+D lr=65', makeGjjc(z_A1D, 65, '.01')],
];

let best = null;
for (const [nm, t] of cands) {
  const r = buildOne(nm, t, 32);
  if (r && (!best || r.tot < best.tot)) best = { nm, ...r };
}
if (best) {
  console.log(`\nBEST: ${best.nm} -> ${best.tot} B (packed=${best.pcLen} + wrapper=11 + payload=${best.pb})`);
  fs.writeFileSync('b7/best_entry.js', best.prog);
  fs.writeFileSync('b7/best_entry.tmpl.js', best.tmpl);
}
