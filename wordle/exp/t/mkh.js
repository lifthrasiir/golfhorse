// Build + verify HEAD4/5/6/7 entry with all 25 zero-code-byte rounding modes (|0..9, ^1..9, |k, ^k, |B, ^B, |z, ^z)!
const fs = require('fs'), cp = require('child_process'), path = require('path');
const W = path.resolve(__dirname, '../..');

function fmtO(O) {
  if (O === 290000) return '29e4';
  if (O === 300000) return '3e5';
  if (O % 1000 === 0) return (O / 1000) + 'e3';
  return String(O);
}

function makeVars(sch, qch, hk, tailVar) {
  const vars = {
    F:'F', s:'s', k:'k', q:'q', c:'c', Y:'Y', E:'E', d:'d', t:'t',
    x:'x', e:'e', j:'j', i:'i', C:'C', R:'R', B:'B', h:'h', y:'y', X:'X', z:'z', b:'b'
  };
  function assignRole(role, ch) {
    if (!ch || ch === '-' || vars[role] === ch) return;
    const old = vars[role];
    for (const r of Object.keys(vars)) {
      if (vars[r] === ch) { vars[r] = old; break; }
    }
    vars[role] = ch;
  }
  assignRole('s', sch);
  if ((hk === 6 || hk === 7) && qch && qch !== '-') {
    const role2 = (hk === 6 && tailVar === 1) ? 'k' : 'q';
    const old2 = vars[role2];
    if (vars.s === qch) throw new Error('sch === qch');
    for (const r of Object.keys(vars)) {
      if (vars[r] === qch) { vars[r] = old2; break; }
    }
    vars[role2] = qch;
  }
  const vals = Object.values(vars);
  if (new Set(vals).size !== vals.length) throw new Error('var collision: ' + JSON.stringify(vars));
  return vars;
}

function rmExpr(rm, v) {
  if (rm <= 9) return `|${rm}`;
  if (rm <= 18) return `^${rm - 9}`;
  if (rm === 19) return `|${v.k}`;
  if (rm === 20) return `^${v.k}`;
  if (rm === 21) return `|${v.B}`;
  if (rm === 22) return `^${v.B}`;
  if (rm === 23) return `|${v.z}`;
  if (rm === 24) return `^${v.z}`;
  throw new Error('bad rm ' + rm);
}

function applyRm(y, rm, kv, zv) {
  if (rm <= 9) return (y | rm) >>> 0;
  if (rm <= 18) return (y ^ (rm - 9)) >>> 0;
  if (rm === 19) return (y | kv) >>> 0;
  if (rm === 20) return (y ^ kv) >>> 0;
  if (rm === 21) return (y | 144) >>> 0;
  if (rm === 22) return (y ^ 144) >>> 0;
  if (rm === 23) return (y | zv) >>> 0;
  return (y ^ zv) >>> 0;
}

function tmpl(w) {
  const hk = w.HK || 4, tv = w.var || 0;
  const v = makeVars(w.sch || 's', w.qch || '-', hk, tv);
  const T = String.fromCharCode(...w.codes), P = String.fromCharCode(...w.Z);
  const th = (w.th || 6e6).toExponential().replace('+', '');
  const fmt = x => String(x).replace(/^0\./, '.');
  const O = fmtO(w.O || 290000);
  const W0 = w.w0d == 144 ? v.B : w.w0d;
  const eps = fmt(w.eps ?? .014);
  const lr = w.lr == 1 ? `/++${v.j}` : `/(${w.lr}+${v.j})`;
  const rm = rmExpr(w.rm ?? 0, v);
  let params;
  if (hk === 4) params = `${v.s}/*DATA*/,${v.k}=0,${v.q}`;
  else if (hk === 5) params = tv ? `${v.s},/*DATA*/${v.q},${v.k}=0` : `${v.s},/*DATA*/${v.k}=0,${v.q}`;
  else if (hk === 6) params = tv ? `${v.s},${v.k}/*DATA*/=0,${v.q}` : `${v.s},${v.q}/*DATA*/,${v.k}=0`;
  else if (hk === 7) params = `${v.s},${v.q},/*DATA*/${v.k}=0`;
  else params = `/*DATA*/${v.s},${v.k}=0,${v.q}`;
  return `${v.R}=1;${v.F}=(${params})=>{for(${v.c} of ${v.Y}="${w.Y}")${v.E}=!${v.k}+[${v.d}=${v.s}.length-4,${v.t}=1],${v.x}=[..."${T}"].map((${v.e},${v.j})=>(${v.e}+=[${v.c},...${v.s}.padStart(4),${v.q},${v.d}||${v.c},${v.k},/(.)\\1/.test(${v.s}+${v.c})].map((${v.x},${v.i})=>[,${v.x},${v.Y}.search(${v.x})<6][${v.e}[${v.C}="charCodeAt"]()/3**${v.i}%3|0]),${v.R}<${th}&&(${v.R}*=${v.B}=144,${v.h}=${v.h}/${v.B}|0||(${v.y}=(${v.F}+0)[${v.C}](${v.i}++))+(${v.y}>>11?${O}:17),${v.X}=${v.X}*${v.B}+--${v.h}%${v.B}),${v.z}="${P}"[${v.C}](${v.j}),${v.t}*=(${v.F}[${v.j}]=(~~${v.F}[${v.e}+0]*2**(1-${v.z}%8)+.2)/(~~${v.F}[${v.e}+1]+.9**${v.z}*${v.B}))**(${v.F}[${v.E}+${v.j}]=${v.F}[${v.E}+${v.j}]||${v.j}/${W0}),${v.e})),${v.R}=(${v.b}=${v.X}<(${v.y}=${v.R}/++${v.t}${rm}))?${v.y}:(${v.X}-=${v.y},${v.R}-${v.y}),${v.x}.map((${v.e},${v.j})=>${v.F}[${v.F}[${v.E}+${v.j}]-=(${v.b}-1/${v.t})*(${v.F}[${v.j}]**${eps}-1)${lr},${v.e}+=+${v.b}]=-~${v.F}[${v.e}]),${v.b}&&${v.k}++|(${v.d}?${v.F}:console.log)(${v.s}+(${v.q}=${v.c}))};${v.F}(${v.X}=${v.h}=${v.i}='')`;
}

function buildH(src, w) {
  const v = makeVars(w.sch || 's', w.qch || '-', w.HK || 4, w.var || 0);
  const { bits: mk, W: WORDS } = require('../bits.js');
  const Y = w.Y;
  const bits = mk(Y);
  const B = 144, BB = 144n, O = w.O || 290000, th = w.th || 6e6, rm = w.rm ?? 0;
  const E = ch => ch.replace(/[.*+?^${}()|[\]\\]/g, '\\$&');
  const rnRe = new RegExp(`${E(v.R)}<(\\d+e\\d+|\\d+)&&\\(${E(v.R)}\\*=${E(v.B)}=144,${E(v.h)}=${E(v.h)}\\/${E(v.B)}\\|0\\|\\|\\(${E(v.y)}=\\(${E(v.F)}\\+0\\)\\[${E(v.C)}\\]\\(${E(v.i)}\\+\\+\\)\\)\\+\\(${E(v.y)}>>11\\?[^)]+\\),${E(v.X)}=${E(v.X)}\\*${E(v.B)}\\+--${E(v.h)}%${E(v.B)}\\),`);
  const decRe = new RegExp(`${E(v.R)}=\\(${E(v.b)}=${E(v.X)}<\\(${E(v.y)}=${E(v.R)}\\/\\+\\+${E(v.t)}[|^][0-9A-Za-z_$]\\)\\)\\?${E(v.y)}:\\(${E(v.X)}-=${E(v.y)},${E(v.R)}-${E(v.y)}\\)`);
  if (!rnRe.test(src) || !decRe.test(src)) throw new Error('pattern mismatch in buildH');
  const traced = src.replace(decRe, `(${v.b}=!!__T[__I++],__Q.push(++${v.t}),__K.push(typeof ${v.k}<'u'?${v.k}:0))`).replace(rnRe, '');
  const out = [], Q = [], KV = [];
  new Function('__T', '__Q', '__K', 'console', `var __I=0,${v.B}=144;` + traced)(bits, Q, KV, { log: s => out.push(s) });
  if (out.length !== WORDS.length || new Set(out).size !== WORDS.length || Q.length !== bits.length)
    throw new Error('trace mismatch ' + out.length + ' ' + Q.length);
  let ideal = 0; Q.forEach((t, j) => { const p = 1 / t; ideal -= Math.log2(bits[j] ? p : 1 - p); });

  const fnStart = src.indexOf(`${v.F}=(`) + 2;
  const dataPos = src.indexOf('DATA*/');
  const PRE = src.slice(fnStart, dataPos);
  const AFTER = src.slice(dataPos + 4, src.lastIndexOf(`};${v.F}(`) + 1);
  const val = c => c >> 11 ? c + O : c + 17;
  const digits = c => { const o = []; for (let h = val(c); h; h = h / 144 | 0) o.push(--h % 144); return o; };
  const HEAD = [...PRE].flatMap(c => digits(c.charCodeAt())), HK = HEAD.length;
  const TAIL = [...AFTER.slice(0, 12)].flatMap(c => digits(c.charCodeAt()));
  let HV = 0n; for (const d of HEAD) HV = HV * BB + BigInt(d);
  const char3 = x => { const t = x - O; return t >= 2048 && t <= 65535 && (t < 55296 || t >= 57344) ? t : null; };
  function pack(pd) {
    const cs = [];
    for (let k = pd.length - 1; k >= 0;) {
      const x = pd[k];
      if (x >= 16) { cs.push(x - 16); k--; }
      else if (x <= 12 || x == 13 && pd[k - 1] < 48) { if (k < 1) return null; cs.push(144 * x + pd[k - 1] + 128); k -= 2; }
      else { if (k < 2) return null; const t = char3(((x + 1) * 144 + pd[k - 1] + 1) * 144 + pd[k - 2] + 1); if (t == null) return null; cs.push(t); k -= 3; }
    }
    return String.fromCharCode(...cs.reverse());
  }
  const zv = w.Z[w.Z.length - 1];
  let R = 1, L = 0n, D = 0;
  for (let j = 0; j < Q.length; j++) {
    while (R < th) { R *= B; L *= BB; D++; }
    const y = applyRm((R / Q[j]) | 0, rm, KV[j], zv);
    if (y < 1 || y >= R) return null;
    if (bits[j]) R = y; else { L += BigInt(y); R -= y; }
  }
  let payload = null;
  for (let tl = Math.min(TAIL.length, D); tl >= 0; tl--) {
    let tv = 0n; for (const d of TAIL.slice(0, tl)) tv = tv * BB + BigInt(d);
    const M = BB ** BigInt(tl), HB = HV * BB ** BigInt(D - HK), lo = L > HB ? L : HB, V = lo + ((tv - lo) % M + M) % M;
    if (V >= L + BigInt(R) || V >= BB ** BigInt(D) || V >= HB + BB ** BigInt(D - HK)) continue;
    const dg = []; let vv = V; for (let j = 0; j < D; j++) { dg.push(Number(vv % BB)); vv /= BB; } dg.reverse();
    const s = pack(dg.slice(HK, D - tl)); if (s == null || s.includes('*/')) continue;
    payload = s; break;
  }
  if (payload == null) return null;
  const prog = src.replace('DATA', () => payload);
  if (Buffer.from(prog).toString() !== prog) throw new Error('not valid UTF-8');
  return { prog, ideal: ideal / Math.log2(B), payload: Buffer.byteLength(payload), code: Buffer.byteLength(src) - 4, total: Buffer.byteLength(prog), PRE };
}

module.exports = { tmpl, buildH };
if (require.main === module) {
  let ws = JSON.parse(fs.readFileSync(process.argv[2], 'utf8'));
  if (!Array.isArray(ws)) ws = [ws];
  const pre = process.argv[3] || path.join(__dirname, 'best_h4');
  let best = null;
  for (const w of ws.slice(0, +(process.env.CNT || 5))) {
    const t = tmpl(w);
    const r = buildH(t, w);
    if (!r) { console.log('fail', w.total, w.HK, w.sch, w.rm); continue; }
    console.log(`built total=${r.total} (code ${r.code} + payload ${r.payload}, ideal ${r.ideal.toFixed(2)}, PRE=${JSON.stringify(r.PRE)}, th=${w.th}, rm=${w.rmstr||w.rm}, HK=${w.HK})`);
    if (!best || r.total < best.r.total) best = { r, t };
  }
  if (!best) process.exit(1);
  fs.writeFileSync(pre + '.tmpl.js', best.t);
  fs.writeFileSync(pre + '.js', best.r.prog);
  const vv = cp.execSync(`node ${W}/verifier.js ${W}/wordle.txt ${pre}.js 2>&1`).toString().trim();
  console.log('VERIFY', best.r.total, vv.split('\n').slice(-2).join(' | '));
}
