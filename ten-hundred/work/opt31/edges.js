const f=require('./fenc.js');
function edges(T,B){const {ty,a1,a2}=T,{lo,hi}=B;let X=0,ev=[];
 for(let k=0;k<ty.length;k++){
  if(ty[k]==0){const L=lo[k+1],H=hi[k+1];let d=0;while(d<=141&&X*142+d<L)d++;
    if(d>141||X*142+d>H){ // no lattice point: cheat, record window width in pre-read coords
      ev.push([k,(H-L)]);X=Math.max(L,0);continue;}
    X=X*142+d;}
  else if(ty[k]==1){const q=X%a2[k];if(X-q!==a1[k]*a2[k]){ev.push([k,'w']);X=Math.max(lo[k+1],0);}else X=q;}
  else{const b=X<a1[k];if(b!=!!a2[k]){ev.push([k,'d']);X=Math.max(lo[k+1],0);}else if(!b)X-=a1[k];}
  if(!(X>=lo[k+1]&&X<=hi[k+1])){ev.push([k,'out']);X=Math.max(lo[k+1],0);}
 }return ev;}
module.exports={edges};
if(require.main===module){const q=require('./q_entry.json');
 const T=f.trace(f.TMPL(process.argv[2]||'5e4','_oeaiusrylhtnpgwcmkbdqvjfzx'),q);const B=f.backward(T,null);
 const e=edges(T,B);console.log(e.length,JSON.stringify(e.slice(0,30)));}
