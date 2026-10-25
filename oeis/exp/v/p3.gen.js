const fs=require('fs');const E=fs.readFileSync(__dirname+'/../../oeis.txt','utf8').trim().split('\n');
const P=fs.readFileSync(__dirname+'/../../src/p2.js','utf8');
const grp=(lines,seq)=>[...lines.map(l=>{if(!P.includes(l+'\n'))throw l;return [l+'\n','']}),['console.log(`','console.log(`'+E[seq-1]+'\n']];
const V=[
 ['lucky',grp(['l=R(400).filter(x=>x%2)','for(i=1;(k=l[i++])<l.length;)l=l.filter((_,j)=>++j%k)','L(57,l)'],154)],
 ['landau',grp(['l=(n,m,v)=>n?Math.max(...R(Math.min(n,m)).map(i=>l(n-i-1,i+1,v*(i+1)/G(v,i+1)))):v','S(48,n=>l(n,n,1))'],82)],
 ['q',grp(['q=(m,r,k=m+[,r])=>m>r?0:q[k]||(q[k]=+(m==r)+Z(R(m).map(i=>q(2*i+2,r-m+i+1))))','S(41,n=>q(1,n+1))'],67)],
 ['A',grp(['A=n=>n<2||[2,6,30,210,2310].includes(e=D(n).filter(P).reduce((a,b)=>a*b))&&A(n/e)','L(54,R(2311).filter(n=>n&&A(n)))'],139)],
 ['kendall',grp(['$=[1n]','S(21,n=>($=[...$,...R(n)].map((_,i)=>z(R(n+1).map(j=>$[i-j]||0n))))[$.length>>1])'],99)],
 ...JSON.parse(fs.readFileSync(__dirname+'/p2.json','utf8')),
];
fs.writeFileSync(__dirname+'/p3.json',JSON.stringify(V));
