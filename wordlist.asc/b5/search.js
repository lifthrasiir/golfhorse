// node search.js base.tmpl.js state-prefix [outstanding] [stopfile]: zero-code moves, async greedy over the Windows queue
const fs=require('fs');const [,,base,pre,out='12']=process.argv;const Q='/Users/senokay/Works/tmp/golfhorse-q/';
const IN=()=>Q+(fs.existsSync(Q+'todo/READY')?'todo/':'in/');const TB='20103330003543244544455225';
let cur=fs.readFileSync(fs.existsSync(pre+'.best.js')?pre+'.best.js':base,'utf8').trim(),cost=null,n=Date.now()%1e7,jobs=new Map(),prio=[],tried=new Set();
const R=k=>Math.floor(Math.random()*k),log=s=>{fs.appendFileSync(pre+'.log',s+'\n')};
const orders=t=>[...t.matchAll(/'([a-z]{26})'/g)].map(m=>m[1]);
const mv=(a,i,j,sw)=>{a=[...a];if(sw)[a[i],a[j]]=[a[j],a[i]];else a.splice(j,0,a.splice(i,1)[0]);return a.join('')};
function table(t){return t.match(/x\+'(\d{26})'\[c\]/)[1]}
function mOrd(){const w=R(3)?0:1,i=R(26),d=1+R(R(2)?3:8),j=i+(R(2)?d:-d),sw=R(2);if(j<0||j>25)return null;
 return[(w?'b0':'b')+' '+(sw?'sw':'mv')+i+','+j,t=>{const o=orders(t)[w];let r=t.replace(`'${o}'`,`'${mv(o,i,j,sw)}'`);if(!w){const T=table(t);r=r.split(T).join(mv(T,i,j,sw))}return r}]}
const K=[[/\.1\+u\/200/,()=>['.1+u/150','.1+u/250','.1+u/300','.2+u/300','.2+u/400','.12+u/200','.05+u/150','.15+u/250'][R(8)]],
 [/1\/(\d\d)e3\+1/,x=>`1/${Math.max(10,+x+R(7)-3)}e3+1`],[/<1\?(\d+):/,x=>`<1?${Math.round(x*(.8+Math.random()*.4)/50)*50}:`],
 [/:e\+(\d\d)\)/,x=>`:e+${+x+R(9)-4})`],[/fill\(-\.00(\d\d)\)/,x=>`fill(-.00${String(+x+R(7)-3).padStart(2,0)})`],
 [/fill\(-(\d)\);x/,x=>`fill(-${Math.max(1,+x+R(5)-2)});x`],[/-1\)\*\.(\d);/,x=>`-1)*.${Math.min(9,Math.max(2,+x+R(3)-1))};`],
 [/&63\)\*(\d\d)\^v/,x=>`&63)*${10+R(90)}^v`],[/u==(\d+)&&/,x=>null],[/A\(j\+(\d\d)\+/,()=>`A(j+${43+R(57)}+`]];
function mK(){const k=R(K.length),[re,f]=K[k];return['k'+k,t=>{if(k==8){const d=+t.match(re)[1],e=d+R(5)-2;return t.replace(`u==${d}&&`,`u==${e}&&`).replace(`(u<${d}?`,`(u<${e}?`)}
return t.replace(re,(m,a)=>f(a))}]}
function items(t,open){const r=[];let dep=0,st=open+1,q=0;for(let i=open;;i++){if(!(i<t.length))throw 'items';const c=t[i];if(c=="'"){q^=1;continue}if(q)continue;if('([{'.includes(c)){dep++;continue}if(')]}'.includes(c)){if(!--dep){r.push([st,i]);return r}continue}if(c==','&&dep==1){r.push([st,i]);st=i+1}}}
const L={S:['u=[b,',2],F:['[...[Math.min(h,9)',4],D:['[...u,...[',0]};
const opens={S:t=>t.indexOf('u=[')+2,SU:t=>t.indexOf('...[i=s.slice(w[0])')+3,F:t=>t.lastIndexOf('[',t.indexOf('].map(x=>F+x)')),D:t=>{const i=t.indexOf('[...u,');return i}};
function openBefore(t,end){let d=0;for(let i=end;i>=0;i--){if(t[i]==']'||t[i]==')')d++;if(t[i]=='['||t[i]=='('){if(!--d)return i}}}
const lists={S:t=>t.indexOf('u=[b,')+2,F:t=>openBefore(t,t.indexOf('].map(x=>F+x)')),Y:t=>openBefore(t,t.indexOf('].map(x=>yy+x)')),D:t=>openBefore(t,t.indexOf("].map((c,j)=>A(j+",t.indexOf('[...u,')))};
function mL(){const l='SFYYD'[R(5)],a=Math.random(),b=Math.random();return[l+' ',t=>{const o=lists[l](t),it=items(t,o),tx=it.map(([s,e])=>t.slice(s,e));const lo=(l=='F')?1:(l=='S'?7:0);const i=lo+Math.floor(a*(tx.length-lo)),j=lo+Math.floor(b*(tx.length-lo));if(i==j)return t;
 if(/^i\./.test(tx[i])||0){}[tx[i],tx[j]]=[tx[j],tx[i]];return t.slice(0,o+1)+tx.join()+t.slice(it.at(-1)[1])}]}
const lose={},LIM=30,fam=s=>s.split(' ')[0].replace('*','');function gen(){for(let g=0;;g++){const x=R(10),m=x<4?mOrd():x<7?mK():mL();if(!m||g<400&&lose[fam(m[0])]>=LIM)continue;const t=m[1](cur);if(t==cur||tried.has(t))continue;return[m[0],t,m[1]]}}
function submit(nm,t,f){tried.add(t);const id='s'+pre.replace(/\W/g,'')+(++n);const D=IN();fs.writeFileSync(D+id+'.tmp',t);fs.renameSync(D+id+'.tmp',D+id+'.tmpl.js');jobs.set(id,{nm,t,f,from:cur})}
submit('base',cur,x=>x);
setInterval(()=>{if(fs.existsSync(pre+'.stop')||process.uptime()>+(process.env.SECS||3600)){log('stop');process.exit()}
 for(const[id,J]of jobs){let r;try{r=fs.readFileSync(Q+'out/'+id+'.txt','utf8')}catch{continue}if(!r.trim())continue;jobs.delete(id);const c=+r.split(' ')[1];
  if(J.nm=='base'){cost=c;log('base '+c);continue}
  if(!(c>1e4)){log('ERR '+J.nm+' '+r.slice(0,90));continue}
  lose[fam(J.nm)]=c<J.pc-.3?0:(lose[fam(J.nm)]||0)+1;log((c-J.pc).toFixed(2)+' '+J.nm+' '+c);
  if(c<cost-.2&&J.from==cur){cur=J.t;cost=c;fs.writeFileSync(pre+'.best.js',cur);log('BEST '+c+' '+J.nm)}
  else if(c<J.pc-.5&&J.from!=cur){const t=J.f(cur);if(t!=cur&&!tried.has(t))prio.push([J.nm+'*',t,J.f])}}
 if(cost)while(jobs.size<+out){const g=prio.shift()||gen();if(tried.has(g[1]))continue;submit(...g);[...jobs.values()].pop().pc=cost}},1500);
