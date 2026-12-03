// node wordle/exp/i/build_hits.js hits.json out_dir [N]
const fs = require('fs');
const path = require('path');
const { Worker, isMainThread, parentPort } = require('worker_threads');
const { mk2 } = require('./mk2.js');

if (!isMainThread) {
  const { build } = require('../../build/build.js');
  const Ts = [4e6, 5e6, 6e6, 7e6, 8e6, 9e6, 1e7, 3e6, 2e6];
  parentPort.on('message', ({ src, tag }) => {
    let r = null;
    try { r = build(src, { Ts }); } catch (e) { r = { err: String(e) }; }
    parentPort.postMessage({ tag, r: r && { prog: r.prog, total: r.total, ideal: r.ideal, payload: r.payload, code: r.code, th: r.th, r0: r.r0, err: r.err } });
  });
} else {
  const hits = JSON.parse(fs.readFileSync(process.argv[2], 'utf8'));
  const outDir = process.argv[3];
  const N = Math.min(hits.length, +(process.argv[4] || 150));
  fs.mkdirSync(outDir, { recursive: true });

  const jobs = [];
  for (let i = 0; i < N; i++) {
    const h = hits[i];
    for (const O of ['296e3', '297e3']) {
      const st = { ...h, ri1: true, O };
      jobs.push({ i, st, src: mk2(st), desc: `#${i} K=${h.a1c} w0=${h.w0d} lr=${h.lr} O=${O} cost=${h.cost.toFixed(2)}` });
    }
  }
  console.log(`Running ${jobs.length} exact R=i=1 holed builds on 8 workers...`);
  const NW = 8;
  const ws = Array.from({ length: NW }, () => new Worker(__filename));
  let q = 0, done = 0, ok = 0;
  let best = null;

  ws.forEach(w => {
    const nx = () => {
      if (q >= jobs.length) {
        if (++done === NW) {
          ws.forEach(x => x.terminate());
          console.log(`Finished! ${ok} valid builds. Best total:`, best ? best.total : 'NONE');
          process.exit(0);
        }
        return;
      }
      const j = jobs[q++];
      w.once('message', ({ r }) => {
        if (r && r.prog) {
          ok++;
          console.log(`  [OK #${ok}] total=${r.total} (code=${r.code} payload=${r.payload} ideal=${r.ideal.toFixed(2)} th=${r.th}) ${j.desc}`);
          if (!best || r.total < best.total) {
            best = { ...r, st: j.st, src: j.src, desc: j.desc };
            const tmpl = j.src.replace(/R<\d+e\d+&&/, 'R<' + r.th.toExponential().replace('+', '') + '&&');
            fs.writeFileSync(path.join(outDir, 'best.js'), r.prog);
            fs.writeFileSync(path.join(outDir, 'best.tmpl.js'), tmpl);
            fs.writeFileSync(path.join(outDir, 'best.st.json'), JSON.stringify(j.st, null, 2));
          }
        }
        nx();
      });
      w.postMessage({ src: j.src, tag: j.i });
    };
    nx();
  });
}
