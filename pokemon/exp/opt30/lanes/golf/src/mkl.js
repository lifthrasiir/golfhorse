// node mkl.js "hl3 line" out.tmpl [D] : LR template (md21) from a line
const [,,line,out,D]=process.argv;const [TH,,,head,MU,,um,,al]=line.split('\t');const u=+um,d=4+u%5,t0=3-((u/10|0)%3),q0=1+((u/30|0)%3);const n=head[1];
let L=['1','2','3','b/2-y',...((u/5|0)%2?['-y','~l*9-A']:['~l*9-A','-y']),'~y'];L[t0-1]='t='+t0;const T_=(+TH).toExponential().replace('+','');
let T=`F=(X/*DATA*/,y,A,l,D=s=>[${L}].map((j,k)=>(@>${T_}?0:@=@*${MU}+(h=-h/${D||MU}|0||(F+0).charCodeAt(i++)),c=F[c=[X.slice(y-j),s>>k*k/${d},j]]=F[c]||[1,${q0}],t*=c[0],c)).map(c=>c[0]*=1+(1/t-b)/(c[1]+=b),b=@%++t<1,@=@*!b-@/t^-b)|b)=>D(l)&&!D(~l>>3,l?F(X+"${al}"[l],-~y,3*A%9^l<7):console.log(X))||F(X,y,A,-~l);F(@=i=h=b='')`;
const m={X:n},taken=new Set([n]);for(const q of ['F','y','A','l','D','s','j','k','h','i','c','t','b','@']){const w=(q=='@'?['$','z','x','Z']:[q,'Q','R','T','U','V','W']).find(x=>!taken.has(x));m[q]=w;taken.add(w)}
T=T.split(/("_[^"]*")/).map((p,i)=>i%2?p:p.replace(/@|(?<![.\w$])[A-Za-z](?![\w$])/g,x=>m[x]||x)).join('');require('fs').writeFileSync(out,T);
