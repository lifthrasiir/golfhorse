const fs=require('fs');const T0=fs.readFileSync(__dirname+'/../../entry.tmpl.js','utf8').trim();
const rep=(t,a,b)=>{if(!t.includes(a))throw 'missing '+a;return t.split(a).join(b)};
function deferred(eps,w0,list,base){
 let t=T0;
 t=rep(t,'E=!k+[d=s.length-4,t=1],x=[..."','E='+list+',[..."');
 t=rep(t,'].map((e,j)=>(e+=[c,','].map((e,j)=>(v=u*(F[j]**'+eps+'-1)/(3+j),F[F[e]+=+b]=-~F[F[e]],F[e]=e+=[c,');
 t=rep(t,'t*=(F[j]=','E.map((G,i)=>t*=(F[j]=');
 t=rep(t,'**(F[E+j]=F[E+j]||j/237),e)),','**(F[G+j]=(F[O[i]+j]-=v,F[G+j]||j/'+w0+'))))),');
 t=t.replace(/,x\.map\(\(e,j\)=>F\[F\[E\+j\]-=\(b-1\/t\)\*\(F\[j\]\*\*\.02-1\)\/\(3\+j\),e\+=\+b\]=-~F\[e\]\),/,',u=b-1/t,O=E,');
 t=rep(t,"F(X=h='')","F(X=h=O=u=b='')");
 return t;
}
module.exports=[
 ['def_base', deferred('.02',237,'[!k+[d=s.length-4,t=1]]')],
 ['def_GGc', deferred('.005',711,'[G=!k+[d=s.length-4,t=1],G,c]')],
];
if(require.main===module)for(const [n,t] of module.exports)console.log(n,t.length-4,t);
