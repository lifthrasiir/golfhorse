const fs = require('fs');
// Load ten-hundred's sb.js to dump stretches and test fixed weights!
const { dump } = require(process.cwd() + '/ten-hundred/build/sb.js');
const tmpl = fs.readFileSync('ten-hundred/entry.tmpl.js', 'utf8').trim();
// Check what dump returns
console.log('sb.js keys:', Object.keys(require(process.cwd() + '/ten-hundred/build/sb.js')));
