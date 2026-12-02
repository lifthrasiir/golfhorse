// truncated trace: code value v (R0=1) from first N decisions
const { bits: mk } = require(__dirname+'/../../exp/bits.js');
const DECD = /R=\(b=X<\(y=R\/\+\+t\|0\)\)\?y:\(X-=y,R-y\)/;
const cache={};
function tv(tmpl,N=300){
  const Y = tmpl.match(/Y="([a-z]{26})"/)[1];
  const bits=cache[Y]||(cache[Y]=mk(Y));
  const tr=tmpl.replace(DECD,'(b=!!__T[__I++],__Q.push(++t),__I>=__N&&__X())');
  const Q=[];try{new Function('__T','__Q','__N','__X','console','var __I=0;'+tr)(bits,Q,N,()=>{throw 0},{log(){}});}catch(e){if(e!==0)throw e}
  let lo=0,w=1;for(let j=0;j<Q.length;j++){const p=1/Q[j];if(bits[j])w*=p;else{lo+=w*p;w*=1-p;}}
  return lo;
}
module.exports={tv};
if(require.main===module)console.log(tv(require('fs').readFileSync(process.argv[2],'utf8')));
