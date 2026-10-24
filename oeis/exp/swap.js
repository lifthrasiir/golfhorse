// For each candidate {seq, code:[lines to drop]} estimate total packed size if stored as data instead.
// usage: node exp/swap.js prog.js  (candidates below; runs in parallel via child processes)
const fs=require('fs'),cp=require('child_process');
const P=fs.readFileSync(process.argv[2],'utf8');const L=fs.readFileSync(__dirname+'/../oeis.txt','utf8').trim().split('\n');
const C=[
 [124,['for(a=[1,2,2],i=2;a.length<108;)a.push(...Array(a[i]).fill(i++%2+1))','L(108,a)']],
 [79,['S(81,n=>{for(m=n+1,k=1;R(m).some(x=>G(x,m)<2&&R(k).reduce(p=>p*x%m,1)!=1%m);)k++;return k})']],
 [82,['l=(n,m,v)=>n?Math.max(...R(Math.min(n,m)).map(i=>l(n-i-1,i+1,v*(i+1)/G(v,i+1)))):v','S(48,n=>l(n,n,1))']],
 [67,['q=(m,r,k=m+[,r])=>m>r?0:q[k]||(q[k]=+(m==r)+Z(R(m).map(i=>q(2*i+2,r-m+i+1))))','S(41,n=>q(1,n+1))']],
 [139,['A=n=>n<2||[2,6,30,210,2310].includes(e=D(n).filter(P).reduce((a,b)=>a*b))&&A(n/e)','F(54,n=>n&&A(n))']],
 [117,['S(92,n=>Math.max(...D(++n).map(d=>D(n).filter(e=>e>=d&e<d*2.72).length)))']],
 [99,['$=[1n]','S(21,n=>($=[...$,...R(n)].map((_,i)=>z(R(n+1).map(j=>$[i-j]||0n))))[$.length>>1])']],
 [13,['O=(n,k)=>k?Z(D(n).slice(1).map(d=>O(n/d,k-1))):+(n==1)','S(86,n=>n<2?n:Z([1,1,2,5,15,52].map((b,k)=>b*O(n,k+1))))']],
 [23,['S(20,n=>n<2?N(n):z(R(n).slice(1).map(k=>N(C(n,k))*o[k]*o[n-k]))-N(n-1)*o[n-1])']],
 [49,['T(86,(r,c)=>(r-c)%2?0:(-1)**((r-c)/2)*C((r+c)/2,c))']],
 [32,['F(64,n=>R(n+1).some(x=>R(n+1).some(y=>x*x+x*y+y*y==n)))']],
 [29,['F(61,n=>[...\'\'+n].reverse().join``==n)']],
 [85,['S(35,n=>n?Z(o.slice(-(.5+Math.sqrt(2*n)|0))):1)']],
 [154,['l=R(400).filter(x=>x%2)','for(i=1;(k=l[i++])<l.length;)l=l.filter((_,j)=>++j%k)','L(57,l)']],
 [56,['S(38,n=>n?Z(D(n).map(d=>d%2&&M(d)*2**(n/d)))/2/n:1)']],
 [17,['S(92,n=>n<2?n:n%2?o[n>>1]+o[n+1>>1]:o[n/2])']],
 [122,['S(102,n=>2**((v=V(n+1))%4)+8*(v>>2))']],
 [52,['S(108,n=>R(n+1).filter(x=>R(x+1).some(y=>x*x+y*y==n)).length)']],
 [6,['S(63,n=>n%2?n+1>>1:-n/2)']],
 [24,["S(21,n=>'1'.repeat(n)||0)"]],
 [127,['S(84,n=>n?1+o[n-o[o[n-1]-1]]:1)']],
 [68,['S(34,n=>n<2?1:2*o[n-1]-(n%2?0:o[n/2-1]))']],
 [102,['S(18,n=>n?o[n-1]*y(3*n-2)*y(n-1)/(y(2*n-2)*y(2*n-1)):1n)']],
];
const jobs=C.map(([seq,drop])=>{let q=P;for(const d of drop){if(!q.includes(d+'\n'))throw 'missing '+d;q=q.replace(d+'\n','')}q=q.replace('console.log(`','console.log(`'+L[seq-1]+'\n');return [seq,q]});
const tmp=require('os').tmpdir();
const base=JSON.parse(cp.execFileSync('node',['-e',`const {run}=require('${__dirname}/cm4.js');const {O,LN}=require('${__dirname}/cm2.js');const T=require('fs').readFileSync(0,'utf8');console.log(run(T,{a:1/4,sel:(s,c)=>[c,'P'+O(1)(s)],nsel:2,up:(n,b)=>{n[0]*=.97;n[1]*=.97;n[b]++},ctx:s=>[...[0,1,2,3,4,5].map(j=>O(j)(s)),LN(s).slice(0,2)+'|'+O(1)(s)]}).bytes)`],{input:P}));
console.log('base',base.toFixed(1));
let run=0,i=0;const N=8;
function next(){if(i>=jobs.length)return;const [seq,q]=jobs[i++];run++;
 const ch=cp.execFile('node',['-e',`const {run}=require('${__dirname}/cm4.js');const {O,LN}=require('${__dirname}/cm2.js');const T=require('fs').readFileSync(0,'utf8');console.log(run(T,{a:1/4,sel:(s,c)=>[c,'P'+O(1)(s)],nsel:2,up:(n,b)=>{n[0]*=.97;n[1]*=.97;n[b]++},ctx:s=>[...[0,1,2,3,4,5].map(j=>O(j)(s)),LN(s).slice(0,2)+'|'+O(1)(s)]}).bytes)`],(e,out)=>{console.log(seq,(+out-base).toFixed(1));run--;next()});ch.stdin.end(q)}
for(let k=0;k<N;k++)next();
