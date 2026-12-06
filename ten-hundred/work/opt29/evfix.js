// node evfix.js tmpl [repl..]: ideal cost (B142) of a template with fixed weights; prints code+data
const fs=require('fs'),b6=require('../../build/build6.js');
function score(t){
  t=t.replace(/\n$/,'');
  const ORD=t.match(/'_([a-z]{26})'/)[1];
  const bits=b6.bitsFor(ORD,!t.includes('&&!C('));
  let u=t.replace('/*DATA*/','').replace(/R<\d+e\d&&\(R\*=B=142,h=h\/B\|0\|\|\(F\+0\)\.charCodeAt\(i\+\+\)\+15,X=X\*B\+--h%B\)/,'0');
  const DEC='R=(b=X<(y=R/++t|0))?y:(X-=y,R-y)'; if(!u.includes(DEC))throw 'nodec';
  u=u.split(DEC).join('b=BIT(++t)');
  u=u.replace(/F\(X=h='',\[R=i=\d+\]\)/,"F('',[2])");
  let I=0,c=0,out=[];
  new Function('BIT','console','var R,X,h,i,t,c,m,b,y,B,F,n,k;'+u)(T=>{const b=bits[I++];c+=b?Math.log(T):Math.log(T/(T-1));return b},{log:s=>out.push(s)});
  if(out.length!=b6.WORDS.length)throw 'out '+out.length;
  const data=c/Math.log(142), code=Buffer.byteLength(t)-4;
  return {data,code,tot:data+code};
}
module.exports={score};
if(require.main===module){let t=fs.readFileSync(process.argv[2],'utf8');for(const a of process.argv.slice(3)){const[x,y]=JSON.parse(a);if(!t.includes(x))throw 'missing '+x;t=t.split(x).join(y)}
const s=score(t);console.log('data',s.data.toFixed(2),'code',s.code,'TOT',s.tot.toFixed(2));}
