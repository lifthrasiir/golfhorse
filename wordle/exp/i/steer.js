// node wordle/exp/i/steer.js st_deep.json out_dir [max_builds]
// 1. Scans near-free perturbations (a1c, w0d, lr, single z±1 steps, near-free context swaps)
//    for R=i=1 window hits (v in [63/144+58/144^2, +1/144^2)) using fast 300-decision tv().
// 2. Scores all hits using fast JS trace (or C++ evaluator), sorts by ideal cost.
// 3. Attempts exact holed 3-byte builds (R=i=1, O in {296e3, 297e3}, 9 thresholds) in parallel!
const fs = require('fs');
const path = require('path');
const { Worker, isMainThread, parentPort, workerData } = require('worker_threads');
const { mk2 } = require('./mk2.js');

const LO = 63 / 144 + 58 / 144 ** 2;
const HI = LO + 1 / 144 ** 2;

if (!isMainThread) {
  if (workerData.role === 'scan') {
    const { tv } = require('../h/tv.js');
    parentPort.on('message', ({ src, w0s, lrs, tag }) => {
      const h = [];
      for (const w of w0s) {
        for (const l of lrs) {
          const s2 = src.replace(/\|\|j\/\d+\)/, '||j/' + w + ')').replace(/\)\/\d+,e\+=\+b/, ')/' + l + ',e+=+b');
          const v = tv(s2, 300);
          if (v > LO - 1e-6 && v < HI + 1e-6) h.push([w, l, v]);
        }
      }
      parentPort.postMessage({ tag, h });
    });
  } else if (workerData.role === 'build') {
    const { build } = require('../../build/build.js');
    const Ts = [4e6, 5e6, 6e6, 7e6, 8e6, 9e6, 1e7, 3e6, 2e6];
    parentPort.on('message', ({ src, tag }) => {
      let r = null;
      try {
        r = build(src, { Ts });
      } catch (e) {
        r = { err: String(e) };
      }
      parentPort.postMessage({ tag, r: r && { prog: r.prog, total: r.total, ideal: r.ideal, payload: r.payload, code: r.code, th: r.th, r0: r.r0, err: r.err } });
    });
  }
} else {
  const stPath = process.argv[2];
  const outDir = process.argv[3];
  const maxBuilds = +(process.argv[4] || 100);
  fs.mkdirSync(outDir, { recursive: true });

  const st = JSON.parse(fs.readFileSync(stPath, 'utf8'));
  const { tv } = require('../h/tv.js');
  const baseSrc = mk2({ ...st, ri1: false });
  const baseV = tv(baseSrc, 300);
  console.log('Base state:', stPath, 'data:', st.data, 'tp:', st.tp, 'baseV:', baseV.toFixed(6), 'target:', LO.toFixed(6), '..', HI.toFixed(6));

  // Build perturbation bases around st: a1c in [a1c-25 .. a1c+35], plus single Z +/- 1, plus single order swaps!
  const bases = [];
  const bad = [10, 13, 34, 92];
  const a1c0 = Math.round(st.a1c || 227);
  for (let K = Math.max(150, a1c0 - 30); K <= Math.min(350, a1c0 + 40); K++) {
    bases.push({ ...st, a1c: K, tag: 'K' + K });
  }
  for (let j = 0; j < st.Z.length; j++) {
    for (const dz of [-1, 1]) {
      const nz = st.Z[j] + dz;
      if (nz < 0 || nz > 127 || bad.includes(nz)) continue;
      const Z = [...st.Z]; Z[j] = nz;
      bases.push({ ...st, Z, tag: `z${j}${dz > 0 ? '+' : ''}${dz}` });
    }
  }
  // Adjacent context swaps (very low cost, can shift v significantly!)
  for (let j = 0; j < st.codes.length - 1; j++) {
    const codes = [...st.codes], Z = [...st.Z];
    [codes[j], codes[j + 1]] = [codes[j + 1], codes[j]];
    [Z[j], Z[j + 1]] = [Z[j + 1], Z[j]];
    bases.push({ ...st, codes, Z, tag: `sw${j}` });
  }

  const w0c = Math.round(st.w0d);
  const lrc = Math.round(st.lr);
  const w0s = []; for (let w = Math.max(150, w0c - 45); w <= Math.min(450, w0c + 45); w++) w0s.push(w);
  const lrs = []; for (let l = Math.max(35, lrc - 6); l <= Math.min(85, lrc + 6); l++) lrs.push(l);

  console.log(`Scanning ${bases.length} bases x ${w0s.length} w0 x ${lrs.length} lr = ${bases.length * w0s.length * lrs.length} points...`);

  const NW = 9;
  const ws = Array.from({ length: NW }, () => new Worker(__filename, { workerData: { role: 'scan' } }));
  let q = 0, done = 0;
  const hits = [];

  ws.forEach(w => {
    const nx = () => {
      if (q >= bases.length) {
        if (++done === NW) onScanDone();
        return;
      }
      const k = q++;
      w.once('message', r => {
        r.h.forEach(h => hits.push({ k, w0: h[0], lr: h[1], v: h[2] }));
        nx();
      });
      w.postMessage({ src: mk2({ ...bases[k], ri1: false }), w0s, lrs, tag: k });
    };
    nx();
  });

  function onScanDone() {
    ws.forEach(w => w.terminate());
    console.log(`Found ${hits.length} R=i=1 window hits!`);
    if (hits.length === 0) {
      console.log('No hits found in scan range! Try wider K/swap range.');
      process.exit(1);
    }
    // Sort hits by closeness of (a1c, w0, lr) to optimum first so we try the cheapest ones first!
    hits.sort((a, b) => {
      const ba = bases[a.k], bb = bases[b.k];
      const da = Math.abs((ba.a1c || a1c0) - a1c0) * 0.2 + Math.abs(a.w0 - w0c) * 0.1 + Math.abs(a.lr - lrc) * 1.0 + (ba.tag.startsWith('K') ? 0 : 1.5);
      const db = Math.abs((bb.a1c || a1c0) - a1c0) * 0.2 + Math.abs(b.w0 - w0c) * 0.1 + Math.abs(b.lr - lrc) * 1.0 + (bb.tag.startsWith('K') ? 0 : 1.5);
      return da - db;
    });

    const jobs = [];
    const lim = Math.min(hits.length, maxBuilds);
    for (let idx = 0; idx < lim; idx++) {
      const h = hits[idx];
      const b = bases[h.k];
      for (const O of ['296e3', '297e3']) {
        const stj = { ...b, w0d: h.w0, lr: h.lr, ri1: true, O };
        jobs.push({ idx, stj, src: mk2(stj), desc: `${b.tag} w0=${h.w0} lr=${h.lr} O=${O}` });
      }
    }
    console.log(`Attempting ${jobs.length} exact R=i=1 holed builds across 8 workers...`);
    const NB = 8;
    const bw = Array.from({ length: NB }, () => new Worker(__filename, { workerData: { role: 'build' } }));
    let bq = 0, bdone = 0, okCnt = 0;
    let best = null;

    bw.forEach(w => {
      const nx = () => {
        if (bq >= jobs.length) {
          if (++bdone === NB) {
            bw.forEach(x => x.terminate());
            console.log(`Done! ${okCnt} succeeded. Best total:`, best ? best.total : 'NONE');
            process.exit(0);
          }
          return;
        }
        const j = jobs[bq++];
        w.once('message', ({ r }) => {
          if (r && r.prog) {
            okCnt++;
            console.log(`  [OK #${okCnt}] total=${r.total} (code=${r.code} payload=${r.payload} ideal=${r.ideal.toFixed(2)} th=${r.th}) ${j.desc}`);
            if (!best || r.total < best.total) {
              best = { ...r, stj: j.stj, src: j.src, desc: j.desc };
              fs.writeFileSync(path.join(outDir, 'best.js'), r.prog);
              fs.writeFileSync(path.join(outDir, 'best.tmpl.js'), j.src.replace(/R<\d+e\d+&&/, 'R<' + r.th.toExponential().replace('+', '') + '&&'));
              fs.writeFileSync(path.join(outDir, 'best.st.json'), JSON.stringify(j.stj, null, 2));
            }
          }
          nx();
        });
        w.postMessage({ src: j.src, tag: j.idx });
      };
      nx();
    });
  }
}
