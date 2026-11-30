// node axs.js state.json : scan "pattern#aux" additions (patterns = current contexts + simple ones, z presets), print best per aux
const fs = require('fs'); const { run, end } = require('./pool.js');
const st = JSON.parse(fs.readFileSync(process.argv[2]));
const AUX = (process.env.AX || 'insk,insu,sibck').split(',');
const pats = [...new Set([...st.feats, '0222222', '2222222', '0222220', '0222200', '0222000', '0220000', '0002222', '1222222'])];
const ZS = (process.env.ZS || '57,81,115').split(',').map(Number);
(async () => { const jobs = [{ ...st }], tag = ['base'];
  for (const a of AUX) for (const p of pats) for (const z of ZS) { jobs.push({ ...st, feats: [...st.feats, p + '#' + a], Z: [...st.Z, z] }); tag.push([a, p, z]); }
  const r = await run(jobs); const b = r[0]; console.log('base', b.toFixed(2));
  const by = {}; r.slice(1).forEach((v, i) => { const [a, p, z] = tag[i + 1]; (by[a] = by[a] || []).push([v - b, p, z]); });
  for (const a of AUX) { const o = by[a].sort((x, y) => x[0] - y[0]); console.log(a.padEnd(7), o.slice(0, 4).map(([d, p, z]) => d.toFixed(1) + ' ' + p + ' z' + z).join(' | ')); }
  end(); })();
