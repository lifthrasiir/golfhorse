// rename single-letter identifiers (outside string/regex literals) of a template; usage: node rename.js in.tmpl.js out.tmpl.js
// The map merges names whose scopes do not interfere (checked by hand, verified by an identical trace).
const fs = require('fs');
const MAP = { S: 'a', R: 'd', X: 'f', P: 'n', N: 'o', Z: 'z', V: 't', O: 'm', D: 'p', Y: 'b', G: 'v', L: 'h', H: 'u', B: 'q', K: 'g' };
const t = fs.readFileSync(process.argv[2], 'utf8');
const PRE = 'g=_=>/*DATA*/0;';
const code = t.slice(PRE.length);
// split into literal / non-literal parts: '...' strings and /[...]/g regexes
const parts = code.split(/('[^']*'|\/\[[^\]]*\]\/g)/);
const out = parts.map((p, i) => i % 2 ? p : p.replace(/(?<![.\w$])[A-Za-z_$](?![\w$])/g, c => MAP[c] || c)).join('');
fs.writeFileSync(process.argv[3], PRE + out);
const used = new Set(out.replace(/'[^']*'/g, '')); console.error('uppercase still used:', [...'ABCDEFGHIJKLMNOPQRSTUVWXYZ'].filter(c => used.has(c)).join(''));
