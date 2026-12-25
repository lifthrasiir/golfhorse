// node enc.js tmpl.js out.js [maxstates=2000] [tm=2,1,0] [dump.bin] : complete build of any template with the uABS coder. See ../NOTES.md "Encoder usage".
const fs=require('fs'),{spawnSync,execFileSync}=require('child_process'),os=require('os');
const [,,tp,out,ms='2000',tms='2,1,0',dump]=process.argv;const N='/home/user/n11/node_modules/node/bin/node',dir=__dirname;const T=fs.readFileSync(tp,'utf8').trim();
const r=T.match(/([$\w])>(\w+)\?0:\1=\1\*(\d+)\+\((\w)=-\4\/(\d+)\|0\|\|/);if(!r)throw 'refill not found';const [,,TH,MU,,D]=r;
const at=T.indexOf('DATA');const a0=T.lastIndexOf('=(',at)+1;const head=T.slice(a0,at),tail=T.slice(at+4,at+14);
let i0=0;const m=T.match(/=(?:i|\w)=(\d+);\w=\(/);if(m)i0=+m[1];if(i0&&i0!=head.length)throw 'i starts at '+i0+', payload at '+head.length;
const bin=dump||out+'.bin';if(!dump)process.stderr.write(execFileSync(N,[dir+'/trace.js',tp,bin]).toString());
for(const tm of tms.split(',')){const a=[bin,TH,MU,D,tail,tm,i0?'':head,ms,'0'];if(i0)a.push(i0,i0);const p=spawnSync(dir+'/'+(process.env.ENC||'ans4'),a,{maxBuffer:1e9});const L=p.stdout.toString().split('\n');process.stderr.write('tm '+tm+': '+p.stderr.toString().split('\n').filter(x=>/^(starts|work)/.test(x)).join('; ')+' -> '+L[0]+'\n');
 if(!/^\d/.test(L[0]))continue;const s=String.fromCharCode(...L[1].trim().split(' ').map(Number));if(s.includes('*/')){console.error('payload contains */, trying next');continue}
 const q=T.replace('DATA',()=>s),b=Buffer.from(q);if(b.toString()!==q)throw 'utf8';fs.writeFileSync(out,b);console.log('bytes',b.length,'code',b.length-L[0].split(' ')[0],'payload',L[0].split(' ')[0]);
 for(const n of[N,'node']){const v=spawnSync(n,[dir+'/../verifier.js',dir+'/../pokemon.txt',out]);console.log(n==N?'V8 7.0:':'node   :',v.stderr.toString().trim().split('\n').pop())}break}
