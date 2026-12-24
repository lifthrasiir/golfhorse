// b4/build4.js — Base-144 range encoder supporting deferred h=h/144|0||(...) templates
// usage: node b4/build4.js tmpl.js out.js [Qcache]
const fs = require('fs');
const path = require('path');

const WL_PATH = path.join(__dirname, '..', 'wordlist.asc');
const W = fs.readFileSync(WL_PATH, 'utf8').split('\n').filter(Boolean);
const RN1 = /for\(([^;]*);d<([^;]+);\)d\*=144,h=h\|\|\(\(y=a\.charCodeAt\(i\+\+\)\)>>11\?y%57344\+297361:y\+17\),f=f\*144\+--h%144,h=h\/144\|0;/;
const RN2 = /for\(([^;]*);d<([^;]+);\)d\*=144,h=h\/144\|0\|\|\(\(y=a\.charCodeAt\(i\+\+\)\)>>11\?y%57344\+297361:y\+17\),f=f\*144\+--h%144;/;
const DEC = /([a-zA-Z_$][\w$]*)=\(([a-zA-Z_$][\w$]*)=([a-zA-Z_$][\w$]*)<\(([a-zA-Z_$][\w$]*)=\1\*([a-zA-Z_$][\w$]*)\|\d\)\)\?\4:\(\3-=\4,\1-\4\)/;
// shorter equivalent: d-=e=d*m|1,(b=f<e)?d=e:f-=e
const DEC2 = /([a-zA-Z_$][\w$]*)-=([a-zA-Z_$][\w$]*)=\1\*([a-zA-Z_$][\w$]*)\|\d,\(([a-zA-Z_$][\w$]*)=([a-zA-Z_$][\w$]*)<\2\)\?\1=\2:\5-=\2/;

function makeBits(b0, b) {
  const rank = {}, rank0 = {};
  [...b].forEach((c, i) => rank[c] = i);
  [...b0].forEach((c, i) => rank0[c] = i);
  function Node() { return { w: 0, ch: [] }; }
  const root = Node();
  for (const w of W) {
    let n = root;
    for (const c of w) {
      let k = n.ch.find(x => x[0] == c);
      if (!k) n.ch.push(k = [c, Node()]);
      n = k[1];
    }
    n.w = 1;
  }
  (function srt(n, isR) {
    const rk = isR ? rank0 : rank;
    n.ch.sort((a, bb) => rk[a[0]] - rk[bb[0]]);
    for (const x of n.ch) srt(x[1], false);
  })(root, true);

  const bits = [];
  (function dfs(n, s) {
    if (s) bits.push(n.w);
    if (!s) {
      for (const ch of n.ch) dfs(ch[1], ch[0]);
      return;
    }
    let last = -1, k = 0;
    for (;;) {
      const c = n.ch[k];
      if (!(k === 0 && !n.w)) bits.push(c ? 1 : 0);
      if (!c) break;
      const r = rank[c[0]];
      for (let l = last + 1; l < 25; l++) {
        bits.push(l === r ? 1 : 0);
        if (l === r) break;
      }
      dfs(c[1], s + c[0]);
      last = r; k++;
    }
  })(root, '');
  return Uint8Array.from(bits);
}

function extractOrders(tmpl) {
  const ms = [...tmpl.matchAll(/'([a-z]{26})'/g)].map(m => m[1]);
  if (ms.length < 2) throw new Error('Expected two 26-char orders (b and b0), found ' + ms.length);
  return { b: ms[0], b0: ms[1] };
}

function trace(tmpl) {
  tmpl = tmpl.replace(/\n$/, '');
  const { b, b0 } = extractOrders(tmpl);
  const bits = makeBits(b0, b);
  const rn = tmpl.match(RN2) || tmpl.match(RN1);
  if (!(DEC.test(tmpl) || DEC2.test(tmpl)) || !rn) throw new Error('RN or DEC pattern not found');
  const traced = tmpl.replace(DEC, '($2=!!T[I++],Q.push($5))').replace(DEC2, '$4=!!T[I++],Q.push($3)').replace(RN2, '$1;').replace(RN1, '$1;');
  const out = [], Q = [];
  const t0 = Date.now();
  const fn = new Function('T', 'Q', 'console', 'var I=0;' + traced + ';return {r:r, plen:p.length};');
  const stats = fn(bits, Q, { log: s => out.push(s) });
  const ms = Date.now() - t0;
  console.error('pool used:', stats.r, '/', stats.plen, '(' + (100 * stats.r / stats.plen).toFixed(1) + '%)');
  if (stats.r + 200 >= stats.plen) throw new Error('POOL OVERFLOW: ' + stats.r + ' >= ' + stats.plen);
  const set = new Set(W);
  if (out.length !== W.length || new Set(out).size !== W.length || !out.every(w => set.has(w)))
    throw new Error('trace output mismatch: ' + out.length + ' vs ' + W.length);
  if (Q.length !== bits.length)
    throw new Error('decision count mismatch: ' + Q.length + ' vs ' + bits.length);
  let ideal = 0;
  for (let j = 0; j < Q.length; j++) ideal -= Math.log2(bits[j] ? Q[j] : 1 - Q[j]);
  return { tmpl, bits, Q, T: rn[2], ideal144: ideal / Math.log2(144), code: Buffer.byteLength(tmpl) - 4, ms };
}

if (require.main === module) {
  const tmpl0 = fs.readFileSync(process.argv[2], 'utf8').replace(/\n$/, '');
  const outPath = process.argv[3];
  const qc = process.argv[4];
  const keyStr = tmpl0.replace(/d<[^;]+;/, '').replace(/;d=\d+;/, ';');
  let r;
  if (qc && fs.existsSync(qc) && fs.existsSync(qc + '.key') && fs.readFileSync(qc + '.key', 'utf8') === keyStr) {
    const buf = fs.readFileSync(qc);
    const Q = new Float64Array(buf.buffer, buf.byteOffset, buf.length / 8);
    const { b, b0 } = extractOrders(tmpl0);
    r = { tmpl: tmpl0, Q, bits: makeBits(b0, b) };
    let ideal = 0;
    for (let j = 0; j < Q.length; j++) ideal -= Math.log2(r.bits[j] ? Q[j] : 1 - Q[j]);
    console.error('cached Q: ideal144', (ideal / Math.log2(144)).toFixed(2));
  } else {
    r = trace(tmpl0);
    console.error('traced: ideal144', r.ideal144.toFixed(2), 'code', r.code, 'ms', r.ms);
    if (qc) {
      fs.writeFileSync(qc, Buffer.from(new Float64Array(r.Q).buffer));
      fs.writeFileSync(qc + '.key', keyStr);
    }
  }

  if (!outPath) process.exit(0);

  const { bits, Q } = r;
  const B = 144;
  const val = c => c >> 11 ? c % 57344 + 297361 : c + 17;
  const digits = c => { const o = []; for (let h = val(c); h; h = h / 144 | 0) o.push(--h % 144); return o; };
  const TAIL = [...'*/00'].flatMap(c => digits(c.charCodeAt()));

  function pack(pd) {
    const cs = [];
    for (let k = pd.length - 1; k >= 0;) {
      const x = pd[k];
      if (x >= 16) { cs.push(x - 16); k--; }
      else if (x <= 12 || x == 13 && pd[k - 1] < 48) { if (k < 1) return null; cs.push(144 * x + pd[k - 1] + 128); k -= 2; }
      else { if (k < 2) return null; const t = ((x + 1) * 144 + pd[k - 1] + 1) * 144 + pd[k - 2] + 1 - 297361; cs.push(t < 2048 ? t + 57344 : t); k -= 3; }
    }
    return String.fromCharCode(...cs.reverse());
  }

  function encode(TH, K) {
    const L = []; let R = +(tmpl0.match(/;d=(\d+);/) || [0, 1])[1];
    const add = y => { for (let j = L.length - 1; y; j--) { y += L[j]; L[j] = y % B; y = Math.floor(y / B); } };
    for (let j = 0; j < Q.length; j++) {
      for (; R < TH;) { R *= B; L.push(0); }
      const y = R * Q[j] | K;
      if (y < 1 || y >= R) return null;
      if (bits[j]) R = y; else { add(y); R -= y; }
    }
    const D = L.length;
    const lowN = n => { let v = 0; for (let j = D - n; j < D; j++) v = v * B + L[j]; return v; };
    for (let tl = Math.min(TAIL.length, 4); tl >= 0; tl--) {
      let tv = 0; for (const c of TAIL.slice(0, tl)) tv = tv * B + c;
      const M = B ** tl, lo = lowN(tl), dd = ((tv - lo) % M + M) % M;
      if (dd >= R) continue;
      const V = L.slice(); let y = dd; let ov = false;
      for (let j = V.length - 1; y; j--) { if (j < 0) { ov = true; break; } y += V[j]; V[j] = y % B; y = Math.floor(y / B); }
      if (ov) continue;
      const s = pack(V.slice(0, D - tl));
      if (s == null) continue;
      if (s.includes('*/')) return { bad: s.split('*/').length - 1 };
      return { s, tl };
    }
    return null;
  }

  const defaultThs = ['25e5','9e6','8e6','7e6','6e6','5e6','4e6','3e6','2e6','1e7','1e6'];
  for (let k = 11; k <= 99; k++) if (k % 10) defaultThs.push(k + 'e5');
  for (let k = 9; k <= 99; k++) defaultThs.push('M/' + k);
  const THS = (process.env.THS || defaultThs.join(',')).split(',');
  let best = null;
  const KS = (process.env.KS || '1').split(',');
  outer: for (const K of KS) for (const th of THS) {
    const tm = tmpl0.replace(/d<[^;]+;/, 'd<' + th + ';').replace(/\*([a-zA-Z_$][\w$]*)\|\d(\)\)\?|,\()/, (_, v, z) => '*' + v + '|' + K + z);
    const MM = 2 ** +(tmpl0.match(/M=1<<(\d+)/) || [0, 28])[1];
    const thv = th.startsWith('M/') ? MM / +th.slice(2) : +th;
    const e = encode(thv, +K);
    if (!e || e.bad) { continue; }
    const prog = tm.replace('DATA', () => e.s);
    const sz = Buffer.byteLength(prog);
    console.error('th', th, 'total', sz);
    if (!best || sz < best.sz) best = { prog, sz, th: thv, thStr: th, s: e.s, K: +K };
    if (!process.env.ALL) break outer;
  }
  if (!best) { console.error('no encoding'); process.exit(2); }
  if (Buffer.from(best.prog).toString() !== best.prog) throw new Error('not valid UTF-8');
  fs.writeFileSync(outPath, best.prog);
  {
    const S = '_=>/*' + best.s + '*/00';
    let i = 5, R = +(tmpl0.match(/;d=(\d+);/) || [0, 1])[1], X = 0, h = 0;
    for (let j = 0; j < Q.length; j++) {
      for (; R < +best.th;) { R *= B; h = (h / B | 0) || val(S.charCodeAt(i++)); X = X * B + --h % B; }
      const y = R * Q[j] | best.K, b = X < y;
      if (+b !== bits[j]) throw new Error('selfcheck failed at ' + j);
      R = b ? y : (X -= y, R - y);
    }
  }
  const n = [0, 0, 0];
  for (const c of best.s) n[Buffer.byteLength(c) - 1]++;
  console.error('K', best.K, 'payload', Buffer.byteLength(best.s), 'chars', n.join('/'), 'th', best.thStr, 'total', best.sz);
}
