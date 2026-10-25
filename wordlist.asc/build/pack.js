// Dictionary packer (RegPack-compatible "shift" format) optimized by simulated annealing.
// usage: [GAPS=3,2] node build/pack.js code.js [million-iterations] [seed] > packed.js (deterministic)
// Output: for(J=`...`;G=/[^ -~]/.exec(J);)with(J.split(G))J=join(shift());(0,eval)(J)
// (indirect eval: a direct eval makes every global lookup in the unpacked code ~20% slower)
// The dictionary D is a set of substrings of the code. Every string (the code and every
// dictionary entry) is optimally parsed (DP) into literals and tokens for shorter entries.
// Layout: def1 t1 def2 t2 ... defk tk main, shortest entries first, so the leftmost token
// is always the next one to expand and each def only refers to already expanded tokens.
const fs = require('fs');
let TOKENS = [...Array(32).keys()].filter(c => c != 13).map(c => String.fromCharCode(c)).concat(['\x7f']);
let CLS = '[^ -~]';
if (process.env.NTOK) TOKENS = [...Array(+process.env.NTOK).keys()].map(c => String.fromCharCode(0x100 + c));
// token set = control chars, DEL and the printable chars not in the code that sit in runs of >= minGap;
// the regexp is a negated class of the remaining printable chars
function mkClass(code, minGap) {
  const bad = new Set([...code, '\r', '`', '\\', '$']);
  const free = c => !bad.has(String.fromCharCode(c));
  const freed = new Set();
  for (let c = 32; c < 127;) { if (!free(c)) { c++; continue; } let e = c; while (e < 127 && free(e)) e++; if (e - c >= minGap) for (let k = c; k < e; k++) freed.add(k); c = e; }
  let cls = '[^';
  for (let c = 32; c < 127;) { if (freed.has(c)) { c++; continue; } let e = c; while (e + 1 < 127 && !freed.has(e + 1)) e++;
    const ch = String.fromCharCode; cls += e == c ? ch(c) : e == c + 1 ? ch(c) + ch(e) : ch(c) + '-' + ch(e); c = e + 1; }
  cls += ']';
  const toks = [...Array(32).keys()].filter(c => c != 13).concat([127], [...freed]).map(c => String.fromCharCode(c));
  let re; try { re = new RegExp(cls); } catch (e) { return null; }
  for (let c = 0; c < 128; c++) { const ch = String.fromCharCode(c); if (re.test(ch) != (toks.includes(ch) || c == 13)) return null; }
  return { cls, toks };
}

function prep(code) {
  const N = code.length;
  // candidates: substrings with >= 2 non-overlapping occurrences
  const cand = []; const seen = new Map();
  for (let L = 2; L <= N / 2; L++) {
    let any = false;
    for (let i = 0; i + L <= N; i++) {
      const s = code.substr(i, L);
      if (seen.has(s)) continue;
      const pos = []; let j = code.indexOf(s);
      for (let k = j; k >= 0; k = code.indexOf(s, k + 1)) pos.push(k);
      seen.set(s, null);
      if (pos.length < 2) continue;
      // non-overlapping count
      let n = 0, last = -1e9; for (const p of pos) if (p >= last + L) n++, last = p;
      if (n < 2) continue;
      if (n * (L - 1) - L - 1 <= -2 && L > 2) { /* keep: could help as part of hierarchy */ }
      any = true; cand.push({ s, L, pos, n });
    }
    if (!any) break;
  }
  return cand;
}

// parse cost of code[a,b) using dictionary entries (array of cand objects), excluding entries of length >= b-a
function parseCost(D, a, b, back) {
  const n = b - a; const f = new Int32Array(n + 1).fill(1e9); f[0] = 0;
  const edges = []; // [start, len, idx]
  for (let q = 0; q < D.length; q++) {
    const d = D[q]; if (d.L >= n) continue;
    for (const p of d.pos) { if (p < a) continue; if (p + d.L > b) break; edges.push(p - a, d.L, q); }
  }
  // bucket edges by start
  const head = new Int32Array(n + 1).fill(-1), nxt = new Int32Array(edges.length / 3);
  for (let e = 0; e < edges.length / 3; e++) { const s = edges[3 * e]; nxt[e] = head[s]; head[s] = e; }
  const from = back ? new Int32Array(n + 1) : null, via = back ? new Int32Array(n + 1) : null;
  for (let i = 0; i < n; i++) {
    const c = f[i] + 1;
    if (c < f[i + 1]) { f[i + 1] = c; if (back) from[i + 1] = i, via[i + 1] = -1; }
    for (let e = head[i]; e >= 0; e = nxt[e]) {
      const L = edges[3 * e + 1];
      if (c < f[i + L]) { f[i + L] = c; if (back) from[i + L] = i, via[i + L] = edges[3 * e + 2]; }
    }
  }
  if (!back) return f[n];
  const seq = []; for (let i = n; i > 0; i = from[i]) seq.push(via[i] < 0 ? [a + i - 1] : [a + from[i], via[i]]);
  return { cost: f[n], seq: seq.reverse() };
}

function cost(code, D) {
  let c = parseCost(D, 0, code.length);
  for (const d of D) c += parseCost(D, d.pos[0], d.pos[0] + d.L) + 1;
  return c;
}

function emit(code, D) {
  D = D.slice().sort((x, y) => x.L - y.L);
  const tok = new Map(D.map((d, q) => [q, TOKENS[q]]));
  const render = (a, b) => parseCost(D, a, b, true).seq.map(e => e.length == 1 ? code[e[0]] : tok.get(e[1])).join('');
  let J = '';
  D.forEach((d, q) => { J += render(d.pos[0], d.pos[0] + d.L) + tok.get(q); });
  J += render(0, code.length);
  return 'for(J=`' + J + '`;G=/' + CLS + '/.exec(J);)with(J.split(G))J=join(shift());(0,eval)(J)';
}

function unpack(packed) { let out; new Function('eval', packed)(s => out = s); return out; }

function anneal(code, cand, iters, seed) {
  let rnd = seed >>> 0 || 1; const R = () => ((rnd = Math.imul(rnd ^ rnd >>> 15, 0x2c1b3c6d) + 0x9e3779b9 | 0) >>> 0) / 4294967296;
  const bySub = new Map(cand.map(c => [c.s, c]));
  let D = [], cur = cost(code, D), best = cur, bestD = D.slice();
  const T0 = 2.0, T1 = 0.05; let it = 0, T = T0;
  while (true) {
    if (it >= iters) break; if ((it & 255) == 0) T = T0 * Math.pow(T1 / T0, it / iters);
    it++;
    const nd = D.slice(); const r = R();
    if (r < 0.35 || D.length == 0) { if (nd.length >= TOKENS.length) continue; const c = cand[R() * cand.length | 0]; if (nd.includes(c)) continue; nd.push(c); }
    else if (r < 0.55) { nd.splice(R() * nd.length | 0, 1); }
    else { // mutate: extend/shrink one entry
      const q = R() * nd.length | 0, d = nd[q]; const p = d.pos[R() * d.pos.length | 0]; const m = R() * 4 | 0;
      const a = p + (m == 0 ? -1 : m == 1 ? 1 : 0), b = p + d.L + (m == 2 ? -1 : m == 3 ? 1 : 0);
      if (a < 0 || b > code.length || b - a < 2) continue;
      const c = bySub.get(code.slice(a, b)); if (!c || nd.includes(c)) continue; nd[q] = c;
    }
    const nc = cost(code, nd);
    if (nc <= cur || R() < Math.exp((cur - nc) / T)) { D = nd; cur = nc; if (cur < best) best = cur, bestD = D.slice(); }
  }
  return { D: bestD, cost: best, it };
}

module.exports = { prep, cost, emit, unpack, anneal };
if (require.main === module) {
  const code = fs.readFileSync(process.argv[2], 'utf8').replace(/\n$/, '');
  if (/[`\\]|\$\{/.test(code)) throw 'code needs escaping';
  const cand = prep(code);
  const iters = 1e6 * +(process.argv[3] || 4), seed = +(process.argv[4] || 1);
  let r, best = 1e9;
  for (const g of (process.env.GAPS || '99,3,2').split(',').map(Number)) {
    const k = mkClass(code, g); if (!k) { console.error('gap', g, 'invalid class'); continue; }
    TOKENS = k.toks; const rr = anneal(code, cand, iters, seed); const tot = rr.cost + k.cls.length;
    console.error('gap', g, k.cls, 'tokens', k.toks.length, 'cost', rr.cost, '+cls', tot);
    if (tot < best) best = tot, r = { ...rr, k };
  }
  TOKENS = r.k.toks; CLS = r.k.cls;
  const out = emit(code, r.D);
  if (unpack(out) !== code) throw 'roundtrip failed';
  console.error('cand', cand.length, 'iters', r.it, 'dict', r.D.length, 'cost', r.cost, 'packed', Buffer.byteLength(out));
  process.stdout.write(out);
}
