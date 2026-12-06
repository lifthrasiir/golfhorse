#!/usr/bin/env node
// Fast base-142 rare-char swap finder for any u2 template
const fs = require('fs');
const {build142, traceTmpl} = require('./build_u2.js');

const tmplPath = process.argv[2];
const outJs = process.argv[3];
const outTmpl = process.argv[4];
const maxTrials = +(process.argv[5] || 80);

const orig = fs.readFileSync(tmplPath, 'utf8').trim();
const baseAlpha = orig.match(/"(_[^"]{30,})"/)[1];
const baseOrd = [...baseAlpha];

let best = null;
let seed = 20261206;
function rand() { seed = (seed * 1664525 + 1013904223) >>> 0; return seed / 4294967296; }

for (let trial = 0; trial < maxTrials; trial++) {
  const ord = baseOrd.slice();
  if (trial > 0) {
    // Low-cost perturbations: 1 adjacent swap in 8..33 + 1..2 rare swaps in 24..34
    const a = 8 + (rand() * 26 | 0);
    [ord[a], ord[a + 1]] = [ord[a + 1], ord[a]];
    const b = 24 + (rand() * 11 | 0);
    const c = 24 + (rand() * 11 | 0);
    [ord[b], ord[c]] = [ord[c], ord[b]];
  }
  const candAlpha = ord.join('');
  const tmpl = orig.replace(baseAlpha, candAlpha);
  const tr = traceTmpl(tmpl);
  const codeLen = Buffer.byteLength(tmpl) - 4;
  if (best && codeLen + tr.ideal > best.total + 1.8) continue;
  const r = build142(tmpl);
  if (r && (!best || r.total < best.total)) {
    best = r;
    console.log(`[trial=${trial}] NEW BEST: ${r.total} B (code ${r.code} + payload ${r.payload}, ideal142=${r.ideal.toFixed(3)}, th=${r.th}, tl=${r.tl}, orBit=${r.orBit}, s=${r.sNew}, L=${r.lNew})`);
    if (outJs) fs.writeFileSync(outJs, r.prog);
    if (outTmpl) fs.writeFileSync(outTmpl, r.tmpl);
  }
}
if (!best) { console.error('No hit found'); process.exit(1); }
console.log(`FINAL BEST: ${best.total} B`);
