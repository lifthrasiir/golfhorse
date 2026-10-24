const fs=require('fs');
const W=fs.readFileSync(__dirname+'/../ten-hundred.txt','utf8').split('\n').filter(x=>x);
function node(){return {end:false,ch:{}}}
const root=node();
for(const w of W){let n=root;for(const c of w){n=n.ch[c]||(n.ch[c]=node())}n.end=true}
const sig=new Map();let total=0;
function S(n){total++;const s=(n.end?'!':'')+'('+Object.keys(n.ch).sort().map(c=>c+S(n.ch[c])).join('')+')';n.s=s;sig.set(s,(sig.get(s)||0)+1);return s}
S(root);
console.log('trie nodes',total,'distinct',sig.size);
const arr=[...sig].filter(([s,c])=>c>1&&s!='!()').map(([s,c])=>[c,(s.match(/\(/g).length),s]).sort((a,b)=>b[0]*b[1]-a[0]*a[1]);
console.log(arr.slice(0,40).map(x=>x.join(' ')).join('\n'));
