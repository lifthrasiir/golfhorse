// usage: node b5/ord.js base.tmpl.js prefix -> variants with adjacent swaps in b (child order) and b0 (root order)
const fs = require('fs'), path = require('path');
const t = fs.readFileSync(process.argv[2], 'utf8').replace(/\n$/, ''); const pre = process.argv[3] || 'o';
const b = t.match(/b='([a-z]{26})'/)[1], b0 = t.match(/of'([a-z]{26})'/)[1], ph = t.match(/'(\d{26})'/)[1];
const sw = (s, i) => s.slice(0, i) + s[i + 1] + s[i] + s.slice(i + 2);
for (let i = 0; i < 25; i++) {
  const nb = sw(b, i), nph = sw(ph, i);
  fs.writeFileSync(path.join(__dirname, 'v', `${pre}_b${i}.tmpl.js`), t.replace(`b='${b}'`, `b='${nb}'`).split(`'${ph}'`).join(`'${nph}'`));
  fs.writeFileSync(path.join(__dirname, 'v', `${pre}_r${i}.tmpl.js`), t.replace(`of'${b0}'`, `of'${sw(b0, i)}'`));
}
