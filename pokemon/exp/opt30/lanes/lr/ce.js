// exact entry count mixer with alternative context lists: node ce.js list weightformula
const fs=require('fs'),m=require('./tm.js');const words=fs.readFileSync('/home/user/entry2/pokemon/pokemon.txt','utf8').trim().split('\n');
const al=process.env.AL||"_uoiaeynlrtdsgkbhfmpczwvxqj. -é♀'♂2";
exports.go=(f,wt,al,msh,key)=>{const src=`R=$=i=b=2;F=(X,y/*DATA*/,A,l,D=s=>[${f}].map((j,k)=>j>y||(c=F[c=${key||'X.slice(y-j)+s+j'}]=F[c]||[2,1],t*=(c[1]/c[0])**(${wt}),c)).map(c=>c[b]-=~b,b=ORA(X,l,s,++t))|b)=>D(l)&&!D(${msh||'~l>>3'},l?F(X+"${al}"[l],-~y,3*A%9^l<7):console.log(X))||F(X,y,A,-~l);F(h='')`.replace('++t))|b)','++t)|0)|b)');return m.raw(src,al,words)};
if(require.main===module)for(const a of process.argv.slice(2)){const [f,w,ms,key]=a.split('@');try{console.log(exports.go(f,w||'k**.2-.8',al,ms,key).toFixed(2),a)}catch(e){console.log('ERR',e.message.slice(0,80),a)}}
