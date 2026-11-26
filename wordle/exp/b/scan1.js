const { T0, AUX } = require('./bfs.js'); const { run, close } = require('./par.js')();
const vs = []; for (let f = 0; f < 3; f++) { vs.push(f * 81); for (let p = 0; p < 4; p++) for (let d = 1; d < 3; d++) vs.push(f * 81 + d * 3 ** (3 - p)); }
const aux = Object.keys(AUX).filter(a => a);
const jobs = []; for (const a of aux) for (const v of vs) jobs.push({ d: a + ' ' + v.toString(3).padStart(5, '0'), feats: [...T0, [v, a]] });
run([{ feats: T0 }, ...jobs]).then(r => { console.log('base', r[0].toFixed(1)); const o = r.slice(1).map((x, i) => [x, jobs[i].d]).sort((a, b) => a[0] - b[0]); for (const a of aux) console.log(a, o.filter(x => x[1].startsWith(a + ' ')).slice(0, 3).map(x => x[1].split(' ')[1] + ' ' + x[0].toFixed(1)).join(' | ')); close(); });
