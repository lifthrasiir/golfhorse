// node mkt.js "hd2 line" TH out.tmpl D: build template from a head line ('(X/*' or '(X,y/*')
const [,,line,TH,out,D]=process.argv;const [id,head,MU,o,um,hi,al]=line.split('\t');const n=head[1],two=head.length>4,n2=two?head[3]:0;const el=[["A-20","t=1","-y","3"],["t=1","A-20","-y","3"],["A-20","t=1","3","-y"],["t=1","A-20","3","-y"]][o].join();
const cls=um=='1'?'A%3*3^l<7':'3*A%9^l<7';
let T=`F=(X${two?',y/*DATA*/':'/*DATA*/,y'},A,l,D=s=>[0,2,~y,${el}].map((j,k)=>j>y||(@>${TH}?0:@=@*${MU}+(h=-h/${D||MU}|0||(F+0).charCodeAt(i++)),c=F[c=X.slice(y-j)+s+j]=F[c]||[2,1],t*=(c[0]/c[1])**(k**.2-.8),c)).map(c=>c[+b]-=~b,b=@%++t<1,@=@*!b-@/t^-b)|b)=>D(l)&&!D(~l>>3,l?F(X+"${al}"[l],-~y,${cls}):console.log(X))||F(X,y,A,-~l);F(@=i=h='')`;
const m={X:n};if(two)m.y=n2;const taken=new Set(Object.values(m));for(const q of ['F','y','A','l','D','s','j','k','h','i','c','t','b','@']){if(m[q])continue;const w=(q=='@'?['$','z','x','Z']:[q,'Q','R','T','U','V','W','P','O','N']).find(x=>!taken.has(x));m[q]=w;taken.add(w)}
T=T.split(/("_[^"]*")/).map((p,i)=>i%2?p:p.replace(/@|(?<![.\w$])[A-Za-z](?![\w$])/g,x=>m[x]||x)).join('');
require('fs').writeFileSync(out,T);console.log(Buffer.byteLength(T)-4);
