// coordinate descent over continuous params in log space. usage: CD(fn(params)->bytes, init, names)
function CD(fn,p,{rounds=3,steps=[1,.5,.25],log=1}={}){
  let best=fn(p);
  for(const st of steps)for(let r=0;r<rounds;r++){let imp=0;
    for(let k=0;k<p.length;k++)for(const s of [st,-st]){const q=p.slice();q[k]=log?q[k]*Math.exp(s):q[k]+s;const v=fn(q);
      if(v<best-1e-3){best=v;p=q;imp=1;for(;;){const q2=p.slice();q2[k]=log?q2[k]*Math.exp(s):q2[k]+s;const v2=fn(q2);if(v2<best-1e-3){best=v2;p=q2}else break}break}}
    if(log)console.error(st,r,best.toFixed(2),p.map(x=>+x.toPrecision(3)).join(','));if(!imp)break}
  return [best,p];
}
module.exports={CD};
