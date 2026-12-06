// node mk1.js ORDERS STREAM [KEY] > tmpl
const [o,s,k]=process.argv.slice(2);
process.stdout.write(`F=(/*DATA*/$,A,C=D=>[${o}].map(j=>(c=F[c=D+A.slice(-j)+j]=F[c]||[3,1],R<4e5&&(R*=B=142,h=h/B|0||(F+0).charCodeAt(i++)+15,X=X*B+--h%B),t*=(c[0]/c[1])**(F[m=[${k||'D/0,j,!A[j]'}]]=F[m]||.6-(X-(X%=R/=8))/R/7),c)).map(c=>c[+b]+=6,R=(b=X<(y=R/++t|0))?y:(X-=y,R-y))|b)=>[...'_oeiauyrlhntspgwcmdkfbvzxqj'].some((a,l)=>C(l)&&!C(~l>>3,l?F($+a,${s}):console.log($)));F(X=h='',[R=i=2])`);
