const J = [{ name: 'base', o: {} }];
for (const c0 of [100, 400, 1600]) for (const c1 of [.3, 1, 3]) for (const floor of [0, 1]) J.push({ name: `dk c0=${c0} c1=${c1} fl=${floor}`, o: { c0, c1, floor } });
const sels = { dk3: 'd=>d.s.length*3+Math.min(d.k,2)', dkc: 'd=>(d.s.length*2+!d.k)*26+Y.indexOf(d.c)', dkv: 'd=>(d.s.length*2+!d.k)*2+V(d.c)',
  dkl: 'd=>(d.s.length*2+!d.k)*27+(d.s?Y.indexOf(d.s.slice(-1))+1:0)', dk5: 'd=>d.s.length*6+Math.min(d.k,5)' };
for (const [k, s] of Object.entries(sels)) for (const [c0, c1] of [[0, 0], [100, 1], [400, 1], [100, 3]]) J.push({ name: `${k} c0=${c0} c1=${c1}`, o: { sel: s, c0, c1 } });
module.exports = J;
