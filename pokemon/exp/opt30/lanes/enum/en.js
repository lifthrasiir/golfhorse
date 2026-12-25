// enumerate JS expressions: gen(vars{name:Float64Array samples}, maxLen, {lits,ops,un}) -> [[str,prec]] semantically distinct, shortest first
const bin=[['|',1,(a,b)=>a|b],['^',2,(a,b)=>a^b],['&',3,(a,b)=>a&b],['<',5,(a,b)=>+(a<b)],['>',5,(a,b)=>+(a>b)],['>>',6,(a,b)=>a>>b],['<<',6,(a,b)=>a<<b],['+',7,(a,b)=>a+b],['-',7,(a,b)=>a-b],['*',8,(a,b)=>a*b],['/',8,(a,b)=>a/b],['%',8,(a,b)=>a%b],['**',9,(a,b)=>a**b]];
const gen=(vars,max,o={})=>{const n=Object.values(vars)[0].length;const lits=o.lits||['.1','.2','.3','.4','.5','.6','.7','.8','.9','1','2','3','4','5','6','7','8','9'];
 const by=[];const seen=new Set;const out=[];const add=(s,p,v)=>{let h='';for(let i=0;i<n;i++)h+=v[i].toPrecision(7)+',';
  if(seen.has(h+'#'+(p>=(o.keepPrec||11)?1:0))||seen.has(h+'#1'))return;seen.add(h+'#'+(p>=(o.keepPrec||11)?1:0));(by[s.length]=by[s.length]||[]).push([s,p,v]);out.push([s,p,v])};
 const con=l=>new Float64Array(n).fill(+l);
 for(let L=1;L<=max;L++){for(const k in vars)if((o.name&&o.name[k]||k).length==L)add(k,11,vars[k]);for(const l of lits)if(l.length==L)add(l,11,con(l));
  for(const[s,p,v]of by[L-1]||[])if(p>=10){if(!/^[-]/.test(s))add('-'+s,10,v.map(x=>-x));add('~'+s,10,v.map(x=>~x));if(!/^!/.test(s))add('!'+s,10,v.map(x=>+!x))}
  for(const[op,p,f]of bin){if(o.ops&&!o.ops.includes(op))continue;const m=L-op.length;for(let a=1;a<m;a++)for(const x of by[a]||[]){if(op=='**'?x[1]<11:x[1]<p)continue;for(const y of by[m-a]||[]){if(op=='**'?y[1]<9:y[1]<=p)continue;if(op=='-'&&y[0][0]=='-'||op=='+'&&y[0][0]=='+')continue;if(!isNaN(x[0])&&!isNaN(y[0])&&o.nolit)continue;const v=new Float64Array(n);for(let i=0;i<n;i++)v[i]=f(x[2][i],y[2][i]);add(x[0]+op+y[0],p,v)}}}
 }return out};
module.exports={gen};
