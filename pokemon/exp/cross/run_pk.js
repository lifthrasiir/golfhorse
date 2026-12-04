const fs = require('fs');
const { execFileSync } = require('child_process');
const { W } = require(process.cwd() + '/exp/cm.js');

const alpha = [...'_aioruylehtngdskfbmpczwvxqjé .-♂\'2♀'];
const charToId = {};
alpha.forEach((c, i) => charToId[c] = i);

function runCase(name, mode, mShift, div_v, off_v, digs, perm, ordStr, tailStr) {
  const ord = [...ordStr].slice(1).map(c => charToId[c]);
  let inp = `${W.length}\n`;
  for (const w of W) {
    const cs = [...w].map(c => charToId[c]);
    inp += `${cs.length} ${cs.join(' ')}\n`;
  }
  inp += `${mode} ${mShift} ${div_v} ${off_v} ${digs}\n`;
  inp += `${perm.join(' ')}\n`;
  inp += `${ord.join(' ')}\n`;
  inp += `${tailStr}\n`;
  console.log(`=== ${name} ===`);
  const out = execFileSync('/working_dir/c_af4f7cbc20f3b180/artifacts/file_generation/ttl=63d/intermediate/bin/pk_find142', { input: inp, encoding: 'utf8' });
  console.log(out);
}

// orig: [-L,0,t=1,~L,2,3], mode=0 (k+2*(K<0)), mShift=3, /5-1, "92867756", tail="*/s,L,l=-1"
runCase('orig-142 (369B code)', 0, 3, 5, 1, '92867756', [-1,0,1,-2,2,3], '_aioruylehtngdskfbmpczwvxqjé .-♂\'2♀', '*/s,L,l=-1');
// alt: [2,3,~L,-L,0,t=1], mode=2 (k>>(K<0)), mShift=3, /6-.7, "675918", tail="*/s,L,l=-1"
runCase('alt-142 (367B code)', 2, 3, 6, 0.7, '675918', [2,3,-2,-1,0,1], '_aioruylehtngdskfbmpczwvxqjé .-♂\'2♀', '*/s,L,l=-1');
