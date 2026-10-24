// minimal coder test
const Q=[],bits=[];for(let j=0;j<5000;j++){const p=Math.random()*.98+.01;Q.push(p);bits.push(Math.random()<p?1:0)}
let R=1,L=0n,D=0;
for(let j=0;j<Q.length;j++){for(;R<1<<24;R*=128){L*=128n;D++}const y=R*Q[j]|0;if(bits[j])R=y;else{L+=BigInt(y);R-=y}}
let V=L;const dg=[];for(let j=0;j<D;j++){dg.push(Number(V%128n));V/=128n}dg.reverse();
let i=0,X=0;R=1;let bad=-1;
for(let j=0;j<Q.length;j++){for(;R<1<<24;R*=128)X=X*128+dg[i++];const y=R*Q[j]|0;const b=X<y;R=b?y:(X-=y,R-y);if(+b!==bits[j]){bad=j;break}}
console.log(bad,D,i);
