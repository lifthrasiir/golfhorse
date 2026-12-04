const fs = require('fs');
const {W, SET, PRE} = require(process.cwd() + '/exp/cm.js');
const orig = fs.readFileSync('entry.tmpl.js', 'utf8').trim();
const B = 141, off = 14;
const RN_RE = new RegExp(`R<\\de\\d&&\\(R\\*=B=${B},h=h\\/B\\|0\\|\\|\\(F\\+0\\)\\.charCodeAt\\(i\\+\\+\\)\\+${off},X=X\\*B\\+--h%B\\)`);
const DEC_RE = /R=\(b=X<\(y=R\/(\+\+t)\|([01])\)\)\?y:\(X-=y,R-y\)/;
console.log('RN match:', RN_RE.test(orig), 'DEC match:', DEC_RE.test(orig));
console.log('ORD match:', orig.match(/"([^"]{30,})"/)[1]);
