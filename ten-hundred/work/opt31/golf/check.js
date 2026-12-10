// node golf/check.js variant.tmpl.js
// Splices the payload of ../../entry.js (1,861 B) into a variant template (which must contain /*DATA*/ once),
// runs it in a child node with a timeout and checks it prints exactly the 963 words.
// Payload decoding only survives if the variant keeps the coder bit-exact: the payload is read from
// (F+0) starting at the index given by i (=R=8 now, i.e. the source of the payload-holding function must have
// exactly 8 chars before "/*"), and the 6 chars right after the payload ("*/V=1,") are read as the last digits,
// so they must stay "*/V=1," too (V may only be renamed to itself).
'use strict';
const fs = require('fs'), path = require('path'), cp = require('child_process');
const root = path.join(__dirname, '../../..');
const entry = fs.readFileSync(path.join(root, 'entry.js'), 'latin1');
const a = entry.indexOf('/*'), b = entry.indexOf('*/', a + 2);
const payload = entry.slice(a + 2, b);           // raw bytes (latin1 view)
const t = fs.readFileSync(process.argv[2], 'latin1').replace(/\r?\n$/, '');
if (t.split('/*DATA*/').length != 2) { console.log('FAIL template must contain /*DATA*/ exactly once'); process.exit(1); }
const prog = t.replace('/*DATA*/', () => '/*' + payload + '*/');
const out = path.join(__dirname, 'last_check.js');
fs.writeFileSync(out, Buffer.from(prog, 'latin1'));
const code = Buffer.byteLength(t, 'latin1') - 4, size = Buffer.byteLength(prog, 'latin1');
const r = cp.spawnSync(process.execPath, [path.join(root, 'verifier.js'), path.join(root, 'ten-hundred.txt'), out], { timeout: 30000, encoding: 'utf8' });
const ok = /Verified/.test((r.stdout || '') + (r.stderr || ''));
console.log((ok ? 'OK ' : 'FAIL ') + 'code ' + code + ' total ' + size + ' (current entry 1861, code 415)' + (ok ? '' : '\n' + ((r.stdout || '') + (r.stderr || '')).slice(-600)));
process.exit(ok ? 0 : 1);
