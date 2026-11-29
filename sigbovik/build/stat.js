// usage: node stat.js 'e=i-e/c' dig [K]  -- mean distinct (d1,d2) pairs over 1-byte chars, and valid fraction
const [expr,dig,K='9']=process.argv.slice(2);
const f=new Function('e','c','i','K','return '+expr.replace(/^e([+\-*/])=/,'e$1=')+'');
const C=[];for(let c=0;c<128;c++)if(c!=13&&c!=92&&c!=96)C.push(c);C.push(0xfffd);
const d=x=>{const s=x.toString(16)[dig];return s===undefined||s=='.'||s=='-'?-1:parseInt(s,16)};
let tot=0,val=0,n=0,cov2=0;
for(let run=0;run<40;run++){let e=2;
  for(let i=2;i<846;i+=2){
    if(i%40==0){const S=new Set();let v=0;
      for(const c of C){const a=f(e,c,i,+K),b=f(a,c,i+1,+K),x=d(a),y=d(b);if(x>=0&&y>=0){v++;S.add(x*16+y)}}
      tot+=S.size;val+=v;n++;}
    // advance with a random char that keeps digits valid
    for(let tries=0;tries<1000;tries++){const c=tries<500?C[Math.random()*C.length|0]:128+Math.random()*1920|0;
      const a=f(e,c,i,+K),b=f(a,c,i+1,+K);if(d(a)>=0&&d(b)>=0&&isFinite(b)){e=b;break}}
  }}
console.log(expr,dig,'distinct',(tot/n).toFixed(1),'valid',(val/n).toFixed(1));
