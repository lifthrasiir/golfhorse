// co.js prog.js seconds seed out.json [init.json] : anneal packed decoder size + ideal payload over context order, constants, spellings, letters
const fs=require('fs'),cp=require('child_process');const {pack}=require('../build/pack.js');
const [,,PF,SEC,SEED,OUT,INIT]=process.argv;let sd=+SEED*7919+1;const rnd=n=>{sd=(sd*1103515245+12345)%2147483648;return Math.floor(sd/2147483648*n)};
const srv=cp.spawn(__dirname+'/srv',[PF]);let q=[];let buf='';srv.stdout.on('data',d=>{buf+=d;let k;while((k=buf.indexOf('\n'))>=0){q.shift()(+buf.slice(0,k));buf=buf.slice(k+1)}});
const ev=l=>new Promise(r=>{q.push(r);srv.stdin.write(l+'\n')});
const CX={s6:'s.slice(-6)',s4:'s.slice(-4)',s1D:'s.slice(-1)+D',s2D:'s.slice(-2)+D',A9:'A.slice(-9)',A7:'A.slice(-7)',A5:'A.slice(-5)',A6:'A.slice(-6)',A3:'A.slice(-3)',A2:'A.slice(-2)',Aline:'A.match(/.*$/)',A8:'A.slice(-8)',A4:'A.slice(-4)',A1:'A.slice(-1)',A1D:'A.slice(-1)+D',s5:'s.slice(-5)',s2:'s.slice(-2)',s3:'s.slice(-3)',s1:'s.slice(-1)',word:'s.match(/\\w*$/)',D:'D',num:'A.match(/0*.?.?0*$/)',e:'1'};
const AD='(A=s.replace(/\\w/g,c=>1/c?0:1))';
const TAIL=['e-=y=e/++t^1,(b=X<y)?e=y:X-=y,UPD,o+=o+b','e-=y=e/++t^1,b=X<y,b?e=y:X-=y,UPD,o+=o+b','e-=y=e/++t^1,b=X<y,UPD,b?e=y:X-=y,o+=o+b','e-=y=e/++t^1,b=X<y,UPD,o+=o+b,b?e=y:X-=y','e-=y=e/++t^1,UPDb,o+=o+b,b?e=y:X-=y'];
const UPD=['x.map((c,j)=>(BXRATE,CNT))'],CNT=['g[c+b]=WA-~(g[c+b]*WM),g[c+!b]*=LM','g[c+!b]*=LM,g[c+b]=WA-~(g[c+b]*WM)','g[c+b]=WA-~(WM*g[c+b]),g[c+!b]*=LM'];
const RATE=['R=(b-1/t)*q[j]/LR,w.map(q=>q[j]-=R*=DC)','R=q[j]*(b-1/t)/LR,w.map(q=>q[j]-=R*=DC)','R=q[j]/LR*(b-1/t),w.map(q=>q[j]-=R*=DC)','R=(b-1/t)/LR*q[j],w.map(q=>q[j]-=R*=DC)','CNT2,R=(b-1/t)*q[j]/LR,w.map(q=>q[j]-=R*=DC)'];
const WS=['w=[...x=z.map((c,j)=>[c,j,o]),...z].map((c,j)=>g[[c,j]]=g[[c,j]]||x.map((c,j)=>IN))','w=[...x=z.map((c,j)=>[c,j,o]),...z].map((c,j)=>g[[c,j]]=g[[c,j]]||z.map((c,j)=>IN))','w=[...x=z.map((c,j)=>[c,j,o]),...z].map((c,j)=>g[c=[c,j]]=g[c]||x.map((c,j)=>IN))','x=z.map((c,j)=>[c,j,o]),w=[...x,...z].map((c,j)=>g[[c,j]]=g[[c,j]]||x.map((c,j)=>IN))'];const DM=['D-=(o==169)-(o==168)'],PQ=['c=-~g[c+!1]/-~g[c+!0],w.map(q=>t*=c**q[j]),1-c**-AL','c=-~g[c+!1]/-~g[c+!0],w.map(q=>t*=c**q[j]),1-1/c**AL'];
const f=x=>(''+x).replace(/^0\./,'.');
const gen=x=>{let d=0;const z=x.o.map(k=>{let s=CX[k];if(!d&&s[0]=='A'){d=1;s=AD+s.slice(1)}return s}).join(',');
 let u=TAIL[x.tl].replace('UPDb',UPD[0].replace('BX','b=X<y,')).replace('UPD',UPD[0].replace('BX',''));let r=RATE[x.rt];if(r.startsWith('CNT2,'))u=u.replace('RATE,CNT','CNT,'+r.slice(5));else u=u.replace('RATE',()=>r);u=u.replace('CNT',()=>CNT[x.cn]);
 let t="for(e=i=5,X=h=s=D='';!s[8900];s+=String.fromCharCode(o-128),D-=(o==169)-(o==168))for(z=["+z+"],o=1;o<128;"+u+")for("+WS[x.ws||0]+",q=x.map((c,j)=>("+PQ[x.pq]+"),t=1);e<9e6;e*=142)h=h/142|0||15+(g+0).charCodeAt(i++),X=X*142+--h%142;eval(s)";
 t=t.replace(/WA/g,x.wa).replace(/WM/g,f(x.wm)).replace(/LM/g,f(x.lm)).replace(/LR/g,x.lr).replace(/DC/g,f(x.d)).replace(/AL/g,f(x.al)).replace(/IN/g,f(x.in));
 if(x.pm)t=t.replace(/(?<![\w$\\])[A-Za-z](?![\w$])/g,(c,i)=>{return x.pm[c]||c});return t};
const okp=t=>t.includes('match(/')&&t.includes("/\\w");
const line=x=>[x.d,x.lr,x.al,x.in,x.wa,x.wm,x.lm,x.o.join(',')].join(' ');
const V='eiXhsDzAobytxcjRqwLkmnuvprB'.split('');
let b=INIT?JSON.parse(fs.readFileSync(INIT)):{o:'Aline,A8,s5,s2,word,A1,s3,s1,D,num,A4,A1D,e'.split(','),d:.94,lr:22,al:.1,in:.01,wa:5,wm:.8,lm:.93,tl:0,rt:0,cn:0,pq:0};
const r2=(v,n=100)=>Math.round(v*n)/n;const memo=new Map();const sc=async(x,cut)=>{const p=pack(gen(x),4).length;if(p+x.id0>cut)return[1e9,p,0];const l=line(x);let v=memo.get(l);if(v==null){v=await ev(l);if(!(v>0))v=1e9;memo.set(l,v)}return[p+v,p,v]};
(async()=>{b.id0=0;let B=await sc(b,1e9);console.log(B,gen(b).length);let G=B,GX=b;const lb=B[2]-3;const T0=Date.now();let n=0;const save=()=>{fs.writeFileSync(OUT,JSON.stringify({...GX,score:G,code:gen(GX)}))};save();
while(Date.now()-T0<SEC*1e3){n++;const x=JSON.parse(JSON.stringify(b));x.id0=lb;const m=rnd(12);if(m<6){const N=x.o.length,i=rnd(N),j=rnd(N);const kk=Object.keys(CX),nw=kk[rnd(kk.length)];if(!rnd(8)){const w=rnd(3);if(w==0&&N>10)x.o.splice(i,1);else if(x.o.includes(nw))continue;else if(w==1)x.o.splice(i,0,nw);else x.o[i]=nw}else if(rnd(2)){[x.o[i],x.o[j]]=[x.o[j],x.o[i]]}else{const[s]=x.o.splice(i,1);x.o.splice(j,0,s)}}
 else if(m<10)switch(rnd(7)){case 0:x.d=r2(x.d+(rnd(2)?.01:-.01));if(x.d>1)continue;break;case 1:x.lr=rnd(4)?Math.max(3,x.lr+rnd(9)-4):[9,14,15,22,5,8,28,31][rnd(8)];break;case 2:x.al=[.1,.2,.05,.07,.15,.9,.3,.14][rnd(8)];break;case 3:x.in=[.01,.02,.005,.015,.93,.1,0][rnd(4)];break;case 4:x.wa+=rnd(2)?1:-1;break;case 5:x.wm=[.8,.7,.75,.9,.85][rnd(5)];break;case 6:x.lm=[.9,.91,.92,.93,.94,.95,x.d][rnd(7)]}
 else if(m==10){x.tl=rnd(TAIL.length);if(rnd(2))x.rt=rnd(4);if(!rnd(3))x.cn=rnd(3);if(!rnd(3))x.ws=rnd(4)}else{const pm=x.pm||{};const a=V[rnd(V.length)],c=V[rnd(V.length)];if(a==c)continue;for(const z of [a,c])pm[z]=pm[z]||z;[pm[a],pm[c]]=[pm[c],pm[a]];x.pm=pm}
 const s=await sc(x,B[0]+2);if(s[0]<=B[0]||rnd(1e5)/1e5<Math.exp(-(s[0]-B[0])/.35)){b=x;B=s;if(s[0]<G[0]-.01){G=s;GX=x;save();console.log(((Date.now()-T0)/1e3|0)+'s',n,G.map(v=>v.toFixed(2)).join(' '))}}if(B[0]>G[0]+3){b=GX;B=G}}
console.log('n',n,JSON.stringify(GX));srv.kill()})();
