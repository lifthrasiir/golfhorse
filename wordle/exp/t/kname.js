// node kname.js tmpl.js : builds the template with the identifier k renamed to every free 1-char name, and every threshold
const fs = require('fs'), lib = require('../../build/lib.js');
const tr0 = lib.trace; let cache = null;
lib.trace = src => cache || (cache = tr0(src));
const { build } = require('../../build/build.js');
const tm = fs.readFileSync(process.argv[2], 'utf8');
const code = tm.replace(/"[^"]*"/g, '""');
const used = new Set(code.match(/[A-Za-z_$][A-Za-z0-9_$]*/g).filter(x => x.length == 1));
const names = [...'abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_$'].filter(n => !used.has(n) || n == 'k');
const reps = ['k=0)', '!k+', ',k,', 'k++'];
for (const r of reps) if (tm.split(r).length != 2) throw 'rep ' + r;
const Ts = (process.env.TS || '5e6,8e6,7e6,6e6,4e6,3e6,1e7,9e6,2e6').split(',').map(Number);
let best = 1e9;
for (const n of names) {
  let t = tm; for (const r of reps) t = t.replace(r, r.replace('k', n));
  for (const th of Ts) {
    const r = build(t, { Ts: [th] });
    if (!r) continue;
    if (r.total <= best) { best = r.total; console.log(n, th, r.total, r.payload, r.ideal.toFixed(2)); if (process.argv[3]) fs.writeFileSync(process.argv[3] + '.' + r.total + '.' + n + '.js', r.prog); }
  }
}
