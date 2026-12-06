const W=require('fs').readFileSync(__dirname+'/../../ten-hundred.txt','utf8').split('\n').filter(Boolean);
const root={};for(const w of W){let n=root;for(const c of w)n=n[c]=n[c]||{};n.END=1}
let te=0;const reg=new Map();let de=0;
function sig(n){const ks=Object.keys(n).filter(k=>k!='END').sort();te+=ks.length;const s=(n.END?'!':'')+ks.map(k=>k+sig(n[k])).join(',');if(!reg.has(s)){reg.set(s,reg.size);de+=ks.length}return '#'+reg.get(s)}
sig(root);console.log('trie edges',te,'dawg states',reg.size,'dawg edges',de);
