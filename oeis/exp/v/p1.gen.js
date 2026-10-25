const fs=require('fs');const E=fs.readFileSync(__dirname+'/../../oeis.txt','utf8').trim().split('\n');
const D=i=>[E[i-1]+'\n',''];
const U='u=(n,r)=>N(r)*y(3*n+r-1)/y(n)/y(2*n+r)\nS(22,n=>(3n*u(++n,1)-u(n,2)+(n%2?5n*u(n>>1,2):6n*u(n/2,1))+(n%4-1?0n:2n*u(n>>2,1)))/8n)\n';
const SG='L(36,[2520,5616,6048,7920,20160,25920,29120,62400,95040,126000,175560,...R(72).filter(q=>q>4&&Y(q)).map(q=>q*(q*q-1)/(q%2+1))].sort((a,b)=>a-b))\n';
const at=(anchor,ins)=>[anchor,anchor+ins];
const last='console.log(`';const bef=(ins)=>[last,ins+last];
const V=[
 ['5036 end',[D(94),bef(U)]],
 ['5036 afterS18',[D(94),at('S(18,n=>n?o[n-1]*y(3*n-2)*y(n-1)/(y(2*n-2)*y(2*n-1)):1n)\n',U)]],
 ['5036 afterT55',[D(94),at('T(55,(r,c)=>y(r)/y(r-c))\n',U)]],
 ['1034 end',[[E[175]+'\n',''],bef(SG)]],
 ['1034 afterF',[[E[175]+'\n',''],at('F(64,n=>n==1||Y(n))\n',SG)]],
];
fs.writeFileSync(__dirname+'/p1.json',JSON.stringify(V));
