// hybrid: online learning (current entry) with per-(K[0],j) initial weights; coordinate descent on levels
const fs=require('fs');const {trace}=require('../../build/lib2.js');
let t=fs.readFileSync(__dirname+'/../../entry.tmpl.js','utf8').replace('F[m]=F[m]||.2','F[m]=F[m]||IN[[K[0],j]]');
const LEV=process.env.LEV||'m/7-.4';const lev=new Function('m','return '+LEV);
globalThis.IN=new Proxy({},{get:(o,k)=>k in o.__proto__?undefined:(k in VAL?lev(VAL[k]):(SEEN.add(k),.2))});
var VAL={},SEEN=new Set();
const ev=()=>trace(t).ideal7;
let base=ev();console.log('online base',base.toFixed(1),'keys',[...SEEN].join(' '));
const keys=[...SEEN];for(const k of keys)VAL[k]=4; // ~.17
let best=ev();console.log('all lev4',best.toFixed(1));
for(let pass=0;pass<3;pass++){let imp=0;for(const k of keys){let cur=VAL[k];for(let v=0;v<8;v++){if(v==cur)continue;VAL[k]=v;const c=ev();if(c<best-.01){best=c;imp=1;cur=v;console.log(k,v,best.toFixed(1))}else VAL[k]=cur}}
  if(!imp)break}
console.log('final',best.toFixed(1),'side',(keys.length*3/7).toFixed(1),JSON.stringify(VAL));
