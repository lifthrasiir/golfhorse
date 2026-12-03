const fs = require('fs'), cp = require('child_process');
const fast17 = require(process.cwd()+'/exp/fast17.js');
const { trace } = require(process.cwd()+'/build/lib3.js');

const TMPL = fs.readFileSync('entry.tmpl.js', 'utf8');
let P = fs.readFileSync('src/prog.js', 'utf8');
const realCost = s => trace(TMPL, s).ideal / Math.log2(141);
const fCost = s => fast17.cost(s);
const ok = s => {
  fs.writeFileSync('/tmp/chk_f17.js', s);
  try {
    const o = cp.execSync('node exp/check.js /tmp/chk_f17.js', { stdio: 'pipe' }).toString();
    return /ok 176\/176/.test(o) && !/COMPAT/.test(o);
  } catch (e) { return false; }
};

let bestReal = realCost(P);
console.log(`START real=${bestReal.toFixed(2)} B | fast17=${fCost(P).toFixed(2)}`);

// === PART 1: FAST17-PREFILTERED RSWEEP ACROSS ALL CODE LINES ===
{
  const L = P.split('\n');
  const ci = L.findIndex(l => l.startsWith('console.log(`'));
  const g3Idx = L.findIndex(l => l.includes('**4n*'));
  const baseF = fCost(P);
  const lets = 'nkdxijmtsvqeaflrcbuo';
  const cands = [];

  const targetLines = [];
  for (let i = 0; i < ci; i++) targetLines.push(i);
  if (g3Idx >= 0) targetLines.push(g3Idx);

  for (const i of targetLines) {
    const l = L[i];
    if (l.length > 350 || P.split(l).length !== 2) continue;
    const body = l.replace(/\d+n/g, '');
    const ids = new Set((body.match(/(?<![\w.$])[a-z](?![\w$])/g) || []));
    for (const x of ids) {
      for (const y of lets) {
        if (ids.has(y)) continue;
        const re = new RegExp('(?<![\\w.$])' + x + '(?![\\w$])', 'g');
        const nl = l.replace(re, y);
        const np = P.replace(l, () => nl);
        const fc = fCost(np);
        if (fc < baseF - 0.15) cands.push([fc - baseF, `${i+1}:${x}>${y}`, l, nl]);
      }
    }
  }
  cands.sort((a, b) => a[0] - b[0]);
  console.log(`rsweep fast17 candidates (< -0.15): ${cands.length}`);
  for (const [df, lab, a, b] of cands.slice(0, 60)) {
    if (P.split(a).length !== 2) continue;
    const q = P.replace(a, () => b);
    const rc = realCost(q);
    if (rc < bestReal - 0.05 && ok(q)) {
      console.log(`  ACCEPT rename ${lab} (f17 ${df.toFixed(2)}, real ${(rc - bestReal).toFixed(2)}) -> ${rc.toFixed(2)} B`);
      bestReal = rc; P = q;
      fs.writeFileSync('src/prog.js', P);
    }
  }
}

// === PART 2: HELPER ORDER SEARCH (lines 0..27) ===
{
  let L = P.split('\n');
  const okH = arr => {
    const s = arr.slice(0, 28);
    const i = s.findIndex(l => l.startsWith('I='));
    const need = ['R=', 'D=', 'P='];
    if (!arr[0].startsWith('z=') && !arr[0].startsWith('R=')) return false;
    return need.every(p => s.findIndex(l => l.startsWith(p)) < i);
  };
  let bestF = fCost(L.join('\n'));
  for (let pass = 0; pass < 2; pass++) {
    for (let i = 0; i < 28; i++) {
      let bestJ = -1, bestCand = null;
      for (let j = 0; j < 28; j++) {
        if (j === i) continue;
        const M = [...L];
        const [x] = M.splice(i, 1);
        M.splice(j, 0, x);
        if (!okH(M)) continue;
        const fc = fCost(M.join('\n'));
        if (fc < bestF - 0.1) { bestF = fc; bestJ = j; bestCand = M; }
      }
      if (bestCand) {
        const candStr = bestCand.join('\n');
        const rc = realCost(candStr);
        if (rc < bestReal - 0.05 && ok(candStr)) {
          console.log(`  ACCEPT helper move ${i}->${bestJ}: ${rc.toFixed(2)} B`);
          bestReal = rc; L = bestCand; P = candStr;
          fs.writeFileSync('src/prog.js', P);
        }
      }
    }
  }
}

// === PART 3: DELTA-BLOCK ORDER SEARCH (fast17 1500 iters, verify with real trace) ===
{
  const lines = P.split('\n');
  const aIdx = lines.indexOf('A=0');
  const endIdx = lines.findIndex(l => l.startsWith('L(31,t='));
  const pre = lines.slice(0, aIdx + 1);
  const post = lines.slice(endIdx);
  let K = 0;
  let blk = lines.slice(aIdx + 1, endIdx).map(l => {
    const m = l.match(/^([STFL])\(A([+-]=)(\d+),(.*)$/);
    K = m[2] === '+=' ? K + +m[3] : K - +m[3];
    return [m[1], K, m[4]];
  });
  const emit = b => {
    let prev = 0;
    return b.map(([f, k, r]) => {
      const d = k - prev; prev = k;
      return `${f}(A${d < 0 ? '-=' + -d : '+=' + d},${r}`;
    });
  };
  const build = b => [...pre, ...emit(b), ...post].join('\n');
  let bestF = fCost(build(blk));
  let bestBlk = blk;
  let rs = 42;
  const rnd = () => (rs = Math.imul(rs ^ rs >>> 15, 0x2c1b3c6d) + 0x6d2b79f5 >>> 0, (rs >>> 0) / 4294967296);
  const mv = a => { a = a.slice(); const i = rnd()*a.length|0, j = rnd()*a.length|0; const [x] = a.splice(i,1); a.splice(j,0,x); return a; };
  const sw = a => { a = a.slice(); const i = rnd()*a.length|0, j = rnd()*a.length|0; [a[i],a[j]] = [a[j],a[i]]; return a; };
  const seg = a => { a = a.slice(); const i = rnd()*a.length|0, l = 1+(rnd()*8|0), j = rnd()*(a.length-l)|0; const s = a.splice(i,l); a.splice(j,0,...s); return a; };
  const rev = a => { a = a.slice(); const i = rnd()*a.length|0, l = 2+(rnd()*10|0); a.splice(i,l,...a.slice(i,i+l).reverse()); return a; };

  let fImps = 0;
  for (let it = 0; it < 1200; it++) {
    const r = rnd();
    const nb = r < .4 ? mv(bestBlk) : r < .65 ? sw(bestBlk) : r < .85 ? seg(bestBlk) : rev(bestBlk);
    const fc = fCost(build(nb));
    if (fc < bestF - 0.02) {
      bestF = fc; bestBlk = nb; fImps++;
      if (fImps % 5 === 0) {
        const cand = build(bestBlk);
        const rc = realCost(cand);
        if (rc < bestReal - 0.05 && ok(cand)) {
          console.log(`  ACCEPT block it=${it} f17=${bestF.toFixed(2)} real=${rc.toFixed(2)} B`);
          bestReal = rc; P = cand;
          fs.writeFileSync('src/prog.js', P);
        }
      }
    }
  }
  const cand = build(bestBlk);
  const rc = realCost(cand);
  if (rc < bestReal - 0.05 && ok(cand)) {
    console.log(`  ACCEPT block final real=${rc.toFixed(2)} B`);
    bestReal = rc; P = cand;
    fs.writeFileSync('src/prog.js', P);
  }
}

console.log(`DONE real=${bestReal.toFixed(2)} B`);
