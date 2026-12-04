const fs = require('fs');
const {W, SET, PRE} = require(process.cwd() + '/exp/cm.js');

function build142(tmpl, ths) {
  const B = 142, off = 15, dmin1 = 14, Bn = 142n;
  const RN_RE = /R<\de\d&&\(R\*=B=142,h=h\/B\|0\|\|\(F\+0\)\.charCodeAt\(i\+\+\)\+15,X=X\*B\+--h%B\)/;
  const DEC_RE = /R=\(b=X<\(y=R\/(\+\+t)\|([01])\)\)\?y:\(X-=y,R-y\)/;
  const ORC = "K<0?[...ORD].slice(l+1).some(c=>PRE.has(s+c)):K?PRE.has(s+[...ORD][K]):SET.has(s)";
  const ORD = tmpl.match(/"(_[^"]{30,})"/)[1];
  const t0 = tmpl.replace(RN_RE, '0').replace(DEC_RE, '(b=REC(' + ORC + '))');
  const bits = [], out = [];
  new Function('REC', 'SET', 'PRE', 'ORD', 'console', t0)(
    b => (bits.push(+!!b), !!b), SET, PRE, ORD, {log: s => out.push(s)}
  );
  if (out.length !== W.length || new Set(out).size !== W.length) throw new Error('oracle mismatch');
  const tTrace = tmpl.replace(RN_RE, 'EV.push(0)').replace(DEC_RE, '(b=!!T[I++],EV.push([b,$1]))');
  const EV = [], out2 = [];
  new Function('T', 'EV', 'console', 'var I=0;' + tTrace)(bits, EV, {log: s => out2.push(s)});
  if (out2.length !== W.length) throw new Error('trace mismatch');

  const TAIL_STR = tmpl.slice(tmpl.indexOf('DATA') + 4).slice(0, 12);
  const TAIL = [...TAIL_STR].map(c => c.charCodeAt() + off - 1);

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

  let best = null;
  for (const orBit of [0, 1]) {
    for (const th of ths) {
      let R = 3;
      const dg = [];
      let ok = true;
      for (const e of EV) {
        if (e === 0) {
          if (R < +th) { R *= B; dg.push(0); if (R >= 2147483648) { ok = false; break; } }
        } else {
          const y = (R / e[1]) | orBit;
          if (y < 1 || y >= R) { ok = false; break; }
          if (e[0]) R = y;
          else {
            let carry = y, idx = dg.length - 1;
            while (carry > 0 && idx >= 0) {
              const s = dg[idx] + carry;
              dg[idx] = s % B;
              carry = (s / B) | 0;
              idx--;
            }
            if (carry > 0) { ok = false; break; }
            R -= y;
          }
        }
      }
      if (!ok) continue;
      const Dcnt = dg.length;
      const tailW = Math.min(8, Dcnt);
      let Llo = 0n;
      for (let k = Dcnt - tailW; k < Dcnt; k++) Llo = Llo * Bn + BigInt(dg[k]);
      for (let tl = Math.min(TAIL.length, 6); tl >= 0; tl--) {
        let tv = 0n;
        for (let k = 0; k < tl; k++) tv = tv * Bn + BigInt(TAIL[k]);
        const M = Bn ** BigInt(tl);
        const delta = ((tv - Llo) % M + M) % M;
        if (delta >= BigInt(R)) continue;
        const dg2 = dg.slice();
        let carry = Number(delta), idx = Dcnt - 1;
        while (carry > 0 && idx >= 0) {
          const s = dg2[idx] + carry;
          dg2[idx] = s % B;
          carry = (s / B) | 0;
          idx--;
        }
        if (carry > 0) continue;
        const s = pk(dg2.slice(0, Dcnt - tl));
        if (!s || s.includes('*/') || s.endsWith('*')) continue;
        const prog = tmpl.replace(/R<\de\d/, 'R<' + th).replace(/\/(\+\+t)\|[01]/, '/$1|' + orBit).replace('DATA', () => s);
        if (Buffer.from(prog).toString() !== prog) continue;
        const total = Buffer.byteLength(prog);
        if (!best || total < best.total) {
          best = {prog, total, payload: Buffer.byteLength(s), code: total - Buffer.byteLength(s), th, tl, orBit, tmpl: tmpl.replace(/R<\de\d/, 'R<' + th).replace(/\/(\+\+t)\|[01]/, '/$1|' + orBit)};
        }
        break;
      }
    }
  }
  return best;
}

const orig = fs.readFileSync('entry.tmpl.js', 'utf8').trim();
const tmpl142 = orig
  .replace('B=141', 'B=142')
  .replace('+14', '+15')
  .replace('czwvxqj', 'czvwxqj');

const r = build142(tmpl142, ['8e4']);
console.log(`Built pokemon base-142: ${r.total} B (payload ${r.payload}, code ${r.code}, th ${r.th}, tl ${r.tl}, orBit ${r.orBit})`);
fs.writeFileSync('/tmp/pk_2658.js', r.prog);
fs.writeFileSync('/tmp/pk_2658.tmpl.js', r.tmpl);
