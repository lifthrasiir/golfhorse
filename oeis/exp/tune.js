const {run}=require('./cm.js');const T=require('fs').readFileSync(process.argv[2]||__dirname+'/../src/p2.js','utf8');
const sl=(s,i,j)=>s.slice(Math.max(0,i-j),i);
const word=(s,i)=>{let k=i;while(k>0&&/\w/.test(s[k-1]))k--;return s.slice(k,i)};
const line=(s,i)=>{const k=s.lastIndexOf('\n',i-1)+1;return s.slice(k,k+2)};
const V={
 base:{},
 o6:{ctx:(s,i)=>[0,1,2,3,4,6].map(j=>j+sl(s,i,j))},
 o07:{ctx:(s,i)=>[0,1,2,3,4,5,6,7].map(j=>j+sl(s,i,j))},
 o05w:{ctx:(s,i)=>[...[0,1,2,3,4,5].map(j=>j+sl(s,i,j)),'w'+word(s,i)]},
 o05wl:{ctx:(s,i)=>[...[0,1,2,3,4,5].map(j=>j+sl(s,i,j)),'w'+word(s,i),'l'+line(s,i)+sl(s,i,1)]},
 lr50:{lr:1/50}, lr100:{lr:1/100},
 a14:{a:1/4}, a12:{a:1/2},
 lim30:{lim:30}, lim60:{lim:60}, lim120:{lim:120},
 selc1:{sel:(s,i,c)=>c+'_'+(s[i-1]||'')},
 selcd:{sel:(s,i,c)=>c+'_'+/\d/.test(s[i-1]||'')},
};
for(const k of (process.argv[3]||Object.keys(V).join()).split(','))console.log(k,run(T,V[k]).bytes.toFixed(1));
