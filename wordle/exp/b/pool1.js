// one round of adds from a start set, for several aux pools; reports top per aux (objective = data + T bytes, aux=2B)
const { AUX } = require('./bfs.js'); const { run, close } = require('./par.js')(9); const fs = require('fs');
const cur = JSON.parse(fs.readFileSync(process.argv[2])); const aux = process.argv[3].split(',');
const fb = ([v, a]) => a === '' ? (v < 128 ? 1 : 2) : 2, tb = f => f.reduce((s, x) => s + fb(x), 0);
const vs = []; for (let f = 0; f < 3; f++) { vs.push(f * 81); for (let p = 0; p < 4; p++) for (let d = 1; d < 3; d++) vs.push(f * 81 + d * 3 ** (3 - p)); }
const VS = process.env.ALLV ? [...Array(243).keys()] : vs;
const jobs = [{ d: 'base', feats: cur }]; for (const a of aux) for (const v of VS) jobs.push({ d: a + ' ' + v.toString(3).padStart(5, '0'), feats: [...cur, [v, a]] });
run(jobs).then(r => { r = r.map((x, i) => x + tb(jobs[i].feats)); console.log('base', r[0].toFixed(1)); const o = r.slice(1).map((x, i) => [x, jobs[i + 1].d]).sort((a, b) => a[0] - b[0]); for (const a of aux) console.log(a, o.filter(x => x[1].startsWith(a + ' ')).slice(0, 3).map(x => x[1].split(' ')[1] + ' ' + x[0].toFixed(1)).join(' | ')); close(); });
