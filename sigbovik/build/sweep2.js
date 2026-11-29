// usage: node sweep2.js beam outfile [maxcode]   -- runs enc on every frame, appends "data code total | args"
const fs=require('fs'),cp=require('child_process'),{HASHES,build,encArgs}=require('./frames');
const [beam,out,maxc='83',filt='']=process.argv.slice(2);
const done=new Set(fs.existsSync(out)?fs.readFileSync(out,'utf8').split('\n').map(l=>l.split('| ')[1]).filter(Boolean):[]);
const frames=[];
for(const h in HASHES){const hasK=HASHES[h][0].includes('K');
  for(const k of hasK?[2,3,5,6,7,9]:[0]) for(let dig=5;dig<=13;dig++)
  for(const [r,hh,t] of [[0,0,0],[0,0,1],[1,0,1],[0,1,1],[1,1,1]]){
    const f={hash:+h,k,dig,r,h:hh,t,fwd:t==0};
    if(!HASHES[h][1]&&hh!=r&&t==1)continue; // h irrelevant: keep one
    const b=build(f,'');if(!b||b.code>+maxc)continue;
    const a=encArgs(f);if(filt&&!a.includes(filt))continue;frames.push([f,b.code,a]);}
}
console.error(frames.length+' frames');
for(const [f,code,a] of frames){if(done.has(a))continue;
  const r=cp.spawnSync('./enc',['--beam',beam,'--threads','10',...a.split(' ')],{encoding:'utf8'});
  const m=/^(\d+)$/m.exec(r.stdout);const d=m?+m[1]:9999;
  fs.appendFileSync(out,`${d} ${code} ${d+code} | ${a}\n`);
}
