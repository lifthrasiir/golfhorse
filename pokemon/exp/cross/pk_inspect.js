const fs = require('fs');
const {W, SET, PRE} = require(process.cwd() + '/exp/cm.js');

function rangeEncodeFast(EV, B, th, R0, orBit) {
  let R = R0;
  const dg = [];
  for (const e of EV) {
    if (e === 0) {
      if (R < th) {
        R *= B;
        dg.push(0);
        if (R >= 2147483648) return null;
      }
    } else {
      const y = (R / e[1]) | orBit;
      if (y < 1 || y >= R) return null;
      if (e[0]) R = y;
      else {
        let carry = y, idx = dg.length - 1;
        while (carry > 0 && idx >= 0) {
          const s = dg[idx] + carry;
          dg[idx] = s % B;
          carry = (s / B) | 0;
          idx--;
        }
        if (carry > 0) return null;
        R -= y;
      }
    }
  }
  return {dg, R};
}

function inspect(name, tmpl, B, R0Override) {
  const off = B - 127;
  const dmin1 = B - 128;
  const RN_RE = new RegExp(`R<\\de\\d&&\\(R\\*=B=${B},h=h\\/B\\|0\\|\\|\\(F\\+0\\)\\.charCodeAt\\(i\\+\\+\\)\\+${off},X=X\\*B\\+--h%B\\)`);
  const DEC_RE = /R=\(b=X<\(y=R\/(\+\+t)\|([01])\)\)\?y:\(X-=y,R-y\)/;
  const ORC = "K<0?[...ORD].slice(l+1).some(c=>PRE.has(s+c)):K?PRE.has(s+[...ORD][K]):SET.has(s)";
  const ORD = tmpl.match(/"(_[^"]{30,})"/)[1];
  const t0 = tmpl.replace(RN_RE, '0').replace(DEC_RE, '(b=REC(' + ORC + '))');
  const bits = [], out = [];
  new Function('REC', 'SET', 'PRE', 'ORD', 'console', t0)(
    b => (bits.push(+!!b), !!b), SET, PRE, ORD, {log: s => out.push(s)}
  );
  const tTrace = tmpl.replace(RN_RE, 'EV.push(0)').replace(DEC_RE, '(b=!!T[I++],EV.push([b,$1]))');
  const EV = [], out2 = [];
  new Function('T', 'EV', 'console', 'var I=0;' + tTrace)(bits, EV, {log: s => out2.push(s)});
  let ideal = 0;
  for (const e of EV) if (e && e.length) ideal -= Math.log2(e[0] ? 1 / e[1] : 1 - 1 / e[1]);

  const res1 = rangeEncodeFast(EV, B, 8e5, 1, 0);
  const cv = (res1.dg[0] + (res1.dg[1] + res1.dg[2] / B) / B) / B;
  console.log(`${name}: B=${B} code=${Buffer.byteLength(tmpl)-4} ideal=${(ideal/Math.log2(B)).toFixed(2)} init_cv=${cv.toFixed(6)} EV=${EV.length}`);

  const PRE_STR = '(/*';
  const I0 = R0Override ?? +(tmpl.match(/R=i=(\d+);/) || [0, 3])[1];
  const R0 = I0;
  const val = c => c + off;
  const digits = c => { const o = []; for (let h = val(c); h; h = h / B | 0) o.push(--h % B); return o; };
  const HEAD = [...PRE_STR.slice(I0)].flatMap(c => digits(c.charCodeAt())), HK = HEAD.length;
  const TAIL = [...tmpl.slice(tmpl.indexOf('DATA') + 4).slice(0, 12)].flatMap(c => digits(c.charCodeAt()));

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

  const THS = [];
  for (const exp of [3,4,5,6]) for (let m = 1; m <= 9; m++) THS.push(`${m}e${exp}`);
  THS.push('1e7');

  let best = null, okCnt = 0;
  for (const orBit of [0, 1]) {
    for (const th of THS) {
      const res = rangeEncodeFast(EV, B, +th, R0, orBit);
      if (!res) continue;
      const {dg, R} = res;
      let headOk = true;
      for (let k = 0; k < HK; k++) if (dg[k] !== HEAD[k]) headOk = false;
      if (!headOk) continue;
      const Dcnt = dg.length;
      const tailW = Math.min(8, Dcnt);
      let Llo = 0n;
      const Bn = BigInt(B);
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
        let hOk = true;
        for (let k = 0; k < HK; k++) if (dg2[k] !== HEAD[k]) hOk = false;
        if (!hOk) continue;
        const s = pk(dg2.slice(HK, Dcnt - tl));
        if (!s || s.includes('*/') || s.endsWith('*')) continue;
        okCnt++;
        const prog = tmpl.replace(/R<\de\d/, 'R<' + th).replace(/\/(\+\+t)\|[01]/, '/$1|' + orBit).replace('DATA', () => s);
        const total = Buffer.byteLength(prog);
        if (!best || total < best.total) best = {prog, total, payload: Buffer.byteLength(s), th, tl, orBit};
        break;
      }
    }
  }
  if (best) {
    console.log(`  HIT! total=${best.total} (payload=${best.payload}, code=${best.total-best.payload}, th=${best.th}, tl=${best.tl}, orBit=${best.orBit}, hits=${okCnt})`);
  } else {
    console.log(`  no hit across ${THS.length*2} (th,orBit) combos`);
  }
}

const orig = fs.readFileSync('entry.tmpl.js', 'utf8').trim();
const alt = fs.readFileSync('exp/fw/alt_rshift_2661.tmpl.js', 'utf8').trim();
inspect('orig-141', orig, 141);
inspect('orig-142', orig.replace('B=141', 'B=142').replace('+14', '+15'), 142);
inspect('alt-142', alt.replace('B=141', 'B=142').replace('+14', '+15'), 142);
