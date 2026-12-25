const fs=require('fs');const al="_uoiaeynlrtdsgkbhfmpczwvxqj. -é♀'♂2";const L=s=>Buffer.byteLength(s);
const wrap=(ctx,k,body,upd,t)=>`R=$=i=2;F=(X,y/**/,A,l,D=s=>[${ctx}].map(${k}=>j>y||(${body})).map(c=>${upd},R-=V=R/++t|3)|${t}?$-=V:!(R=V))=>D(l)&&!D(~l>>3,l?F(X+"${al}"[l],-~y,3*A%9^l<7):console.log(X))||F(X,y,A,-~l);F(h='')`;
const rn="R<1e5&&(R*=B=142,h=h/B|0||(0+F).charCodeAt(i++)+15,$=$*B-h--%B)";
const o={base:wrap("0,2,~y,A-20,t=1,-y,3","(j,k)",`c=F[c=X.slice(y-j)+s+j]=F[c]||[2,1],${rn},t*=(c[1]/c[0])**(k**.2-.8),c`,"c[b=$>V|0]-=~b","b"),
oe:wrap("2,~y,A-20,t=1,-y,3,4","j",`c=F[c=X.slice(y-j)+s+j]=F[c]||[3,2],${rn},t*=c[1]/c[0],c`,"c[b=$>V|0]+=b?1/t:1-1/t","b"),
online:wrap("2,~y,A-20,t=1,-y,3","j",`${rn},t*=F[c=X.slice(y-j)+s+j]=F[c]||.8,c`,"F[c]*=(2+1/t+($>V))/3","$>V"),
chain:wrap("~y,0,A-20,t=1,-y,2,3","j",`c=F[c=X.slice(y-j)+s+j]=F[c]||[9,0],${rn},t=(c[1]+9*t)/c[0],c`,"c[b=$>V|0]++","b")};
for(const n in o){new Function(o[n]);console.log(n,L(o[n]))}
