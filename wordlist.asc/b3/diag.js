const fs = require('fs');
const { trace, W } = require('/Users/senokay/Works/git/golfhorse/wordlist.asc/b2/lib.js');

// Let's instrument entry.tmpl.js directly to get detailed diagnostics
const tmpl = fs.readFileSync('/Users/senokay/Works/git/golfhorse/wordlist.asc/entry.tmpl.js', 'utf8').replace(/\n$/, '');
const ORD = tmpl.match(/'([a-z]{26})'/)[1];
const bits = fs.readFileSync('/Users/senokay/Works/git/golfhorse/wordlist.asc/build/bits-' + ORD + '.bin');

// Instrument v() to log decision type, p, b, calibration bins, context stats
let code = tmpl;
const { DEC } = require('/Users/senokay/Works/git/golfhorse/wordlist.asc/build/lib.js');
const { RN } = require('/Users/senokay/Works/git/golfhorse/wordlist.asc/b2/lib.js');

// Replace DEC and RN and add logging
const traced = code
  .replace(DEC, '($2=!!T[I++],STAT(g,$5,$2,x,C,U))')
  .replace(RN, '$1;');

const byType = {};
const byLetter = {};
const byBin = Array.from({length: 20}, () => ({n:0, sumP:0, sumB:0, bits:0}));
const ctxSeen = new Float64Array(30);
const ctxUnseen = new Float64Array(30);
const ctxHistWrap = new Float64Array(30);
let totalDecisions = 0;
let totalBits = 0;
const log144 = Math.log2(144);

function STAT(g, p, b, x, C, U) {
  totalDecisions++;
  const cost = -Math.log2(b ? p : 1 - p);
  totalBits += cost;
  const tp = g[0] === 'L' ? 'L' : g;
  if (!byType[tp]) byType[tp] = {n:0, ones:0, bits:0};
  byType[tp].n++;
  byType[tp].ones += b ? 1 : 0;
  byType[tp].bits += cost;
  if (g[0] === 'L') {
    if (!byLetter[g]) byLetter[g] = {n:0, ones:0, bits:0};
    byLetter[g].n++;
    byLetter[g].ones += b ? 1 : 0;
    byLetter[g].bits += cost;
  }
  const bin = Math.min(19, Math.floor(p * 20));
  byBin[bin].n++;
  byBin[bin].sumP += p;
  byBin[bin].sumB += b ? 1 : 0;
  byBin[bin].bits += cost;
}

const out = [];
new Function('T', 'STAT', 'console', 'var I=0;' + traced)(bits, STAT, { log: s => out.push(s) });

console.log(`Total decisions: ${totalDecisions}, Total ideal144: ${(totalBits/log144).toFixed(2)} B`);
console.log('\nBy decision type:');
for (const [k, v] of Object.entries(byType).sort((a,b) => b[1].bits - a[1].bits)) {
  console.log(`  ${k.padEnd(10)} n=${String(v.n).padStart(7)} ones=${String(v.ones).padStart(7)} (${(100*v.ones/v.n).toFixed(1).padStart(5)}%)  B144=${(v.bits/log144).toFixed(1).padStart(8)}  bits/dec=${(v.bits/v.n).toFixed(4)}`);
}
console.log('\nBy calibration bin (p in [i/20, (i+1)/20)):');
for (let i = 0; i < 20; i++) {
  const b = byBin[i];
  if (!b.n) continue;
  const mp = b.sumP / b.n, mb = b.sumB / b.n;
  // optimal recalibration saving in this bin (approx KL)
  const kl = b.n * (mb > 0 ? mb * Math.log2(mb / mp) : 0) + b.n * (mb < 1 ? (1 - mb) * Math.log2((1 - mb) / (1 - mp)) : 0);
  console.log(`  [${(i*0.05).toFixed(2)},${((i+1)*0.05).toFixed(2)}) n=${String(b.n).padStart(7)} meanP=${mp.toFixed(4)} meanB=${mb.toFixed(4)} B144=${(b.bits/log144).toFixed(1).padStart(7)} miscal=${(kl/log144).toFixed(2)} B`);
}
console.log('\nBy letter (sorted by cost):');
for (const [k, v] of Object.entries(byLetter).sort((a,b) => b[1].bits - a[1].bits)) {
  console.log(`  ${k} n=${String(v.n).padStart(7)} ones=${String(v.ones).padStart(6)} (${(100*v.ones/v.n).toFixed(1).padStart(5)}%) B144=${(v.bits/log144).toFixed(1).padStart(7)}`);
}
