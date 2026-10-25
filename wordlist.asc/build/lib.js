// trace a decoder template: feed true bits (from exp/h1.js decision list), collect probabilities.
const fs = require('fs');
const W = fs.readFileSync(__dirname + '/../wordlist.asc', 'utf8').split('\n').filter(x => x);
const DEC = /(\w)=\((\w)=(\w)<\((\w)=\1\*(\w)\|[01]\)\)\?\4:\(\3-=\4,\1-\4\)/;
const RN = /for\(([^;]*);(\w)<(\de\d);\2\*=128\)(\w)=\4\*128\+(?:\((\w)\.charCodeAt\((\w)\+\+\)&127\)|\w\.charCodeAt\(\w\+\+\)%128);?/;
function bitsFor(ORD) {
  const f = __dirname + '/bits-' + ORD + '.bin';
  if (fs.existsSync(f)) return fs.readFileSync(f);
  process.env.ORD = ORD;
  const { D } = require('../exp/h1.js');
  const b = Buffer.from(D.map(d => d.b)); fs.writeFileSync(f, b); return b;
}
function trace(tmpl) {
  tmpl = tmpl.replace(/\n$/, '');
  const ORD = tmpl.match(/'([a-z]{26})'/)[1];
  const bits = bitsFor(ORD);
  if (!DEC.test(tmpl) || !RN.test(tmpl)) throw 'pattern not found';
  const traced = tmpl.replace(DEC, '($2=!!T[I++],Q.push($5))').replace(RN, '$1;');
  const out = [], Q = [];
  const t0 = Date.now();
  new Function('T', 'Q', 'console', 'var I=0;' + traced)(bits, Q, { log: s => out.push(s) });
  const ms = Date.now() - t0;
  const set = new Set(W);
  if (out.length !== W.length || new Set(out).size !== W.length || !out.every(w => set.has(w))) throw 'trace output mismatch ' + out.length;
  if (Q.length !== bits.length) throw 'decision count mismatch ' + Q.length + ' vs ' + bits.length;
  let ideal = 0; Q.forEach((p, j) => ideal -= Math.log2(bits[j] ? p : 1 - p));
  return { tmpl, bits, Q, ideal7: ideal / 7, code: tmpl.length - 4, total: ideal / 7 + tmpl.length - 4, ms };
}
module.exports = { trace, W, DEC, RN };
if (require.main === module) {
  const r = trace(fs.readFileSync(process.argv[2], 'utf8'));
  console.log('ideal7', r.ideal7.toFixed(0), 'code', r.code, 'total', r.total.toFixed(0), 'ms', r.ms);
}
if (require.main === module && process.env.SPLIT) {
  process.env.ORD = fs.readFileSync(process.argv[2], 'utf8').match(/'([a-z]{26})'/)[1];
  const { D } = require('../exp/h1.js');
  const r = trace(fs.readFileSync(process.argv[2], 'utf8')); const bt = [0, 0, 0];
  r.Q.forEach((p, j) => bt[D[j].t] -= Math.log2(r.bits[j] ? p : 1 - p));
  console.log('E,M,L', bt.map(x => (x / 7) | 0).join(','));
}
