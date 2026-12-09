const fs=require('fs');const {trace}=require(__dirname+'/../../build/lib.js');
const r=trace(fs.readFileSync(__dirname+'/../../entry.tmpl.js','utf8'));const Y=r.tmpl.match(/Y="([a-z]{26})"/)[1];
const W=fs.readFileSync(__dirname+'/../../wordle.txt','utf8').trim().split('\n');const pre=new Set();W.forEach(w=>{for(let n=1;n<=5;n++)pre.add(w.slice(0,n))});
let i=0,out=[];(function rec(s){for(const c of Y){const b=pre.has(s+c);const p=1/r.Q[i++];if(b){if(s.length<4){out.push(s+c+' '+p);rec(s+c)}}}})('');
fs.writeFileSync('pp.txt',out.join('\n')+'\n');
