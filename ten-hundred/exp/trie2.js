const fs=require('fs');
const ORD=process.env.ORD||'abcdefghijklmnopqrstuvwxyz';
const W=fs.readFileSync(__dirname+'/../ten-hundred.txt','utf8').split('\n').filter(x=>x);
function node(){return {end:false,ch:{}}}
const root=node();
for(const w of W){let n=root;for(const c of w){n=n.ch[c]||(n.ch[c]=node())}n.end=true}
// event: t: 'M' more-child, 'E' end flag, 'L' letter unary (k=candidate 0..25)
const ev=[];
function dfs(n,path){
  const cs=Object.keys(n.ch).map(c=>ORD.indexOf(c)).sort((a,b)=>a-b);
  let last=-1,nc=0;
  const base={path,end:n.end};
  for(let i=0;i<=cs.length;i++){
    const more=i<cs.length?1:0;
    if(!(path==''&&false))ev.push({...base,t:'M',nc,last,b:more,endk:i>0?n.end:-1});
    if(i==0&&cs.length>0)ev.push({...base,t:'E',nc,b:+n.end});
    if(!more)break;
    const c=cs[i];
    for(let k=last+1;k<=Math.min(c,24);k++)ev.push({...base,t:'L',k,nc,last,b:+(k==c)});
    // hmm: if c==25 the last decision at k=24 is 0 and z implied
    dfs(n.ch[ORD[c]],path+ORD[c]);
    last=c;nc++;
  }
}
dfs(root,'');
module.exports={ev,W};
