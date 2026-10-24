// emits "value k digit" lines for enc --selftest
const out=[];
for(let n=0;n<200000;n++){
  let v=Math.random()*Math.pow(2,Math.floor(Math.random()*120-50));
  if(n%7==0)v=Math.floor(v)+Math.random()*(n%3);
  if(n%11==0)v=-v;
  if(n%13==0)v=Math.floor(v*256)/256;
  const s=v.toString(16);
  for(let k=0;k<20;k++){const d=parseInt(s[k],16);out.push(v.toPrecision(17)+' '+k+' '+(isNaN(d)||s[k]===undefined?-1:d))}
}
process.stdout.write(out.join('\n')+'\n');
