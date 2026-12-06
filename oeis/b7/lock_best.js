// Build guaranteed base-141 AND search base-142 for A1+D+Aline (ideal=2739.98) and A1+D (ideal=2746.69)!
const fs = require('fs');
const { pack } = require('../build/pack.js');

const P = fs.readFileSync('src/prog.js', 'utf8');
const baseTmpl = fs.readFileSync('entry.tmpl.js', 'utf8').replace(/\n$/, '');

function makeGjjc(zArr, lr, B = 142, ini = '.01') {
  let t = baseTmpl
    .replace(/d=s\.slice\(-1\),z=\[.*?\],o=1/, `z=[${zArr}],o=1`)
    .replace('x=z.map((c,j)=>j+c+o)', 'x=z.map((c,j)=>[j,c,o])')
    .replace('w=[-o,d,[,A.slice(-2),o]].map((c,j)=>g[c]=g[c]||x.map((c,j)=>.08))', `w=[...x,...z].map((c,j)=>g[[j,c]]=g[[j,c]]||x.map((c,j)=>${ini}))`)
    .replace('/9,', `/${lr},`);
  if (B === 141) {
    t = t.replace(/142/g, '141').replace('15+', '14+');
  }
  return t;
}

function tryBuild(name, tmpl, ths, beam = 32) {
  const DEC = /([a-zA-Z])=\(b=X<\(y=\1(\*p|\/(\+\+t))(\|0|\|1)\)\)\?y:\(X-=y,\1-y\)/;
  const RN = /for\(([^;]*);([a-zA-Z])<(\d+e\d+);\2\*=(14[124])\)(h=(?:h\/14[124]\|0)?\|\|.*?,X=X\*14[124]\+--h%14[124](?:,h=h\/14[124]\|0)?);/;
  const d = tmpl.match(DEC), r = tmpl.match(RN);
  const bits = [];
  for (const ch of P) { const v = ch.charCodeAt(); for (let k = 6; k >= 0; k--) bits.push(v >> k & 1); }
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
    console.log(`HIT ${name.padEnd(28)} B=${B} th=${thStr} ideal=${(ideal/Math.log2(B)).toFixed(2)} payload=${pb} packed=${pc.length} total=${tot}`);
    return { tot, pb, pcLen: pc.length, prog, tmpl: t2, thStr, B };
  }
  console.log(`MISS ${name.padEnd(27)} B=${B} ideal=${(ideal/Math.log2(B)).toFixed(2)}`);
  return null;
}

const z_A1D_line = `'',s.slice(-1),s.slice(-2),s.slice(-3),s.slice(-5),(A=s.replace(/\\w/g,c=>1/c?0:1)).match(/0*.?.?0*$/),A.slice(-4),A.slice(-8),A.slice(-1),A.slice(-1)+D,D,s.match(/\\w*$/),A.match(/.*$/)`;
const safeThs = [9e6,8e6,7e6,6e6,5e6,4e6,3e6,2e6,1e6,9e5,8e5,7e5,6e5,5e5,4e5,3e5,2e5,1e5,1e7];

// 1. Guaranteed base-141 baseline first!
let best = tryBuild('A1+D+Aline lr=65', makeGjjc(z_A1D_line, 65, 141, '.01'), [9e6, 8e6, 7e6]);
if (best) {
  fs.writeFileSync('b7/best_entry.js', best.prog);
  fs.writeFileSync('b7/best_entry.tmpl.js', best.tmpl);
}

// 2. Quick search for base-142 across lr=61..72 (each trace ~4s, ~200 threshold checks total -> very high hit probability!)
for (const lr of [64, 66, 63, 67, 62, 68, 61, 69, 71, 72]) {
  const r = tryBuild(`A1+D+Aline lr=${lr}`, makeGjjc(z_A1D_line, lr, 142, '.01'), safeThs);
  if (r && (!best || r.tot < best.tot)) {
    best = r;
    fs.writeFileSync('b7/best_entry.js', best.prog);
    fs.writeFileSync('b7/best_entry.tmpl.js', best.tmpl);
    break; // Stop immediately once we hit a valid base-142!
  }
}
if (best) console.log(`\nFINAL BEST: total=${best.tot} B (packed=${best.pcLen} + wrapper=11 + payload=${best.pb}, B=${best.B}, th=${best.thStr})`);
