// usage: node mk.js data.bin out.js [--hash H] [--k K] [--dig D] [--form F] [--init V] [--fwd]
// Assembles the decoder around the encoder's data string and verifies it.
const fs=require('fs'),cp=require('child_process'),path=require('path');
const a=process.argv.slice(2),o={hash:0,k:'9.1',dig:12,form:0,init:1,fwd:false};
for(let j=2;j<a.length;j++){const n=a[j].slice(2);if(n=='fwd')o.fwd=true;else o[n]=a[++j]}
const data=fs.readFileSync(a[0]);
const idx={0:'i/2',1:'++i/2',3:'i/2'}[o.form];
const X='`\u0000`.charCodeAt('+idx+')',K=o.k;
const H={0:`e+=e/${X}`,1:`e+=${X}/e`,2:`e=e/${X}+i`,3:`e=${X}/e+i`,4:`e=~e*${K}+${X}`,5:`e+=e/${X}+i`,
  6:`e=e/${K}+${X}`,7:`e+=e/(${X}+${K})`,8:`e=(e+${X})/${K}`,9:`e=e*${K}%1+${X}`,10:`e/=${X}/i`,11:`e*=i/${X}`,12:`e*=${X}/i`,13:`e=i-e/${X}`,14:`e=e/${X}-i`,15:`e=i/e+${X}`,16:`e=e/${X}+${K}`,17:`e=i-${X}/e`,18:`e=${X}/e-i`}[o.hash];
const D=+o.dig<0?'(e&15).toString(16)':`e.toString(16)[${o.dig}]`;
const T={0:'++i%65',1:'i%65',3:'i++%65'}[o.form];
const body=o.fwd?`w=${T}?w+${D}:[console.log(w)]`:`w=${T}?${D}+w:[console.log(w)]`;
const src=`for(w=e=i=${o.init};${H};)${body}`;
const [pre,post]=src.split('\u0000');
const prog=Buffer.concat([Buffer.from(pre),data,Buffer.from(post)]);
fs.writeFileSync(a[1],prog);
const r=cp.spawnSync('node',[path.join(__dirname,'../verifier.js'),path.join(__dirname,'../sigbovik.txt'),a[1]],{encoding:'utf8'});
console.log(`${prog.length} bytes (code ${pre.length+post.length}, data ${data.length}) ${r.stderr.trim()}`);
process.exit(r.status);
