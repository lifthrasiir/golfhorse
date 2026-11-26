// Trace a base-144 decoder template: true bits in, probabilities out.
// Reader (canonical form): `for(<init>;d<T;)d*=144,h=h||((y=a.charCodeAt(i++))>>11?y%57344+297361:y+17),f=f*144+--h%144,h=h/144|0;`
// Decision: `d=(b=f<(y=d*p|1))?y:(f-=y,d-y)`.
const fs = require('fs');
const { W, DEC } = require('../build/lib.js');
const RN = /for\(([^;]*);d<([^;]+);\)d\*=144,h=h\|\|\(\(y=a\.charCodeAt\(i\+\+\)\)>>11\?y%57344\+297361:y\+17\),f=f\*144\+--h%144,h=h\/144\|0;/;
function bitsFor(ORD) {
  const f = __dirname + '/../build/bits-' + ORD + '.bin';
  if (fs.existsSync(f)) return fs.readFileSync(f);
  process.env.ORD = ORD;
  const { D } = require('../exp/h1.js');
  const b = Buffer.from(D.map(d => d.b)); fs.writeFileSync(f, b); return b;
}
function trace(tmpl) {
  tmpl = tmpl.replace(/\n$/, '');
  const ORD = tmpl.match(/'([a-z]{26})'/)[1];
  const bits = bitsFor(ORD);
  const rn = tmpl.match(RN);
  if (!DEC.test(tmpl) || !rn) throw 'pattern not found';
  const traced = tmpl.replace(DEC, '($2=!!T[I++],Q.push($5))').replace(RN, '$1;');
  const out = [], Q = [];
  const t0 = Date.now();
  new Function('T', 'Q', 'console', 'var I=0;' + traced)(bits, Q, { log: s => out.push(s) });
  const ms = Date.now() - t0;
  const set = new Set(W);
  if (out.length !== W.length || new Set(out).size !== W.length || !out.every(w => set.has(w))) throw 'trace output mismatch ' + out.length;
  if (Q.length !== bits.length) throw 'decision count mismatch ' + Q.length + ' vs ' + bits.length;
  let ideal = 0; Q.forEach((p, j) => ideal -= Math.log2(bits[j] ? p : 1 - p));
  return { tmpl, bits, Q, T: +rn[2], ideal144: ideal / Math.log2(144), code: Buffer.byteLength(tmpl) - 4, ms };
}
module.exports = { trace, W, RN };
if (require.main === module) {
  const r = trace(fs.readFileSync(process.argv[2], 'utf8'));
  console.log('ideal144', r.ideal144.toFixed(0), 'code', r.code, 'total', (r.ideal144 + r.code).toFixed(0), 'ms', r.ms);
  if (process.argv[3]) fs.writeFileSync(process.argv[3], Buffer.from(new Float64Array(r.Q).buffer));
}
