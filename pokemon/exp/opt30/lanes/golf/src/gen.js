// bottom-up enumeration of expressions in j by length; print those plausible as weights
const J=[0,1,2,3,-1,-2,-3,-4,-5,-6,-7,-8,-9,-10,-11,-12,-13,-14,-15,-16,-17,-18,-19,-20];const LM=+process.argv[2]||9;
const P={at:20,un:16,pw:15,mu:14,ad:13,sh:12,rl:11,an:9,xo:8,or:7,lo:4,tr:3};
const L=[[]],seen=new Map;const out=[];
const add=(s,p,v)=>{if(v.every(x=>Object.is(x,v[0]))&&p!=20)return;if(v.some(x=>!isFinite(x)||Math.abs(x)>1e4))return;const k=v.map(x=>(+x).toPrecision(5)).join();const o=seen.get(k);if(o!==undefined&&o>=p)return;seen.set(k,p);(L[s.length]=L[s.length]||[]).push({s,p,v});};
for(let i=1;i<=LM;i++){L[i]=L[i]||[];
 if(i==1){add('j',20,J);for(let c=0;c<10;c++)add(''+c,20,J.map(_=>c))}
 if(i==2)for(let c=1;c<10;c++)add('.'+c,20,J.map(_=>c/10));
 if(i>1){for(const e of L[i-1])if(e.p>=16){add('!'+e.s,16,e.v.map(x=>+!x));add('~'+e.s,16,e.v.map(x=>~x));if(e.s[0]!='-')add('-'+e.s,16,e.v.map(x=>-x))}}
 if(i>3&&i<8)for(const e of L[i-2])if(e.p<20)add('('+e.s+')',20,e.v);
 const bin=(op,pp,lp,rp,f)=>{for(let a=1;a+op.length+1<=i;a++){const b=i-a-op.length;if(a>5&&b>5)continue;for(const x of L[a]){if(x.p<lp)continue;for(const y of L[b]){if(y.p<rp)continue;if(op=='-'&&y.s[0]=='-'||op=='**'&&x.p==16)continue;add(x.s+op+y.s,pp,x.v.map((q,z)=>f(q,y.v[z])))}}}};
 const lim=i<=6;
 bin('**',15,17,15,(a,b)=>a**b);bin('*',14,14,15,(a,b)=>a*b);bin('/',14,14,15,(a,b)=>a/b);bin('%',14,14,15,(a,b)=>a%b);bin('+',13,13,14,(a,b)=>a+b);bin('-',13,13,14,(a,b)=>a-b);
 if(lim){bin('<',11,11,12,(a,b)=>+(a<b));bin('>',11,11,12,(a,b)=>+(a>b));bin('&',9,9,11,(a,b)=>a&b);bin('|',7,7,8,(a,b)=>a|b);bin('^',8,8,9,(a,b)=>a^b);bin('||',4,4,7,(a,b)=>a||b);}else bin('||',4,4,7,(a,b)=>a||b);
 if(i>=5)for(let b=1;b<=i-4;b++)for(let c=1;c+b<=i-3;c++){const a=i-2-b-c;if(a<1||a>3)continue;for(const x of L[a])if(x.p>4)for(const y of L[b])for(const z of L[c]){if(L[b].length*L[c].length>4e5)break;add(x.s+'?'+y.s+':'+z.s,3,x.v.map((q,k)=>q?y.v[k]:z.v[k]))}}
 for(const e of L[i]){const v=e.v;if(v[0]>-.2||v[0]<-1.4)continue;if(v.slice(1).some((x,k)=>k<15&&(x<-.1||x>1.2)))continue;out.push([i+(e.p>=15&&0||2),e.s,v])}
 console.error(i,L[i].length,out.length);if(L[i].length>3e6)break;
}
for(const[o,s,v]of out)console.log([o,s,...v.map(x=>(+x).toFixed(6))].join('\t'));
