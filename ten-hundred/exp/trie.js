// Trie DFS as unary scans over [END,a..z,POP]; measure ideal cost with adaptive binary models.
const fs=require('fs');
const W=fs.readFileSync(__dirname+'/../ten-hundred.txt','utf8').split('\n').filter(x=>x);
// build trie
function node(){return {end:false,ch:{}}}
const root=node();
for(const w of W){let n=root;for(const c of w){n=n.ch[c]||(n.ch[c]=node())}n.end=true}
// events: [ctxs..., bit]
const ev=[];
function dfs(n,path){
  // symbols: 0=END,1..26 letters,27=POP
  const syms=[];if(n.end)syms.push(0);
  for(const c of Object.keys(n.ch).sort())syms.push(c.charCodeAt(0)-96);
  syms.push(27);
  let cur=0,nc=0;
  for(const s of syms){
    for(let k=cur;k<s;k++)ev.push({path,k,b:0,end:n.end,nc,last:cur});
    if(s<27||path.length>0)ev.push({path,k:s,b:1,end:n.end,nc,last:cur});nc++; // POP at root implicit? still encode
    if(s>0&&s<27)dfs(n.ch[String.fromCharCode(96+s)],path+String.fromCharCode(96+s));
    cur=s+1;
  }
}
dfs(root,'');
console.log('events',ev.length);
module.exports={ev,W};
if(require.main===module){
function cost(ctxf,lim,d){const m=new Map();let bits=0;for(const e of ev){const c=ctxf(e);let s=m.get(c);if(!s){s={p:.5,n:0};m.set(c,s)}const p=e.b?s.p:1-s.p;bits-=Math.log2(p);s.n<lim&&s.n++;s.p+=(e.b-s.p)/(s.n+d)}return bits}
const L=p=>p.slice(-1),L2=p=>p.slice(-2);
for(const [name,f] of [['k',e=>e.k],['l1',e=>L(e.path)+e.k],['l2',e=>L2(e.path)+e.k],['l1d',e=>L(e.path)+e.k+':'+Math.min(e.path.length,4)],['l1d2',e=>L(e.path)+e.k+':'+Math.min(e.path.length,2)]])
 for(const lim of [20,60,255])for(const d of [0.5,1.5])console.log(name,lim,d,(cost(f,lim,d)/8).toFixed(0));
}
