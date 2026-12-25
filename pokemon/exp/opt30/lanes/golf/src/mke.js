// node mke.js "hl4 line" out.tmpl [D] : equal-weight count template from a line
const [,,line,out,D]=process.argv;const [TH,,,head,MU,,um,,al]=line.split('\t');const n=head[1],two=head.length>4;const T_=(+TH).toExponential().replace('+','');
const [neg,cm,cd]=[[0,0,9],[1,1,6],[0,0,8],[0,0,40],[0,1,6],[1,1,7],[1,1,8],[1,1,9],[0,1,7],[0,0,6],[1,1,5],[0,1,99]][+um];
let T=`F=(X${two?',y/*DATA*/':'/*DATA*/,y'},A,l,D=s=>[3,~l${cm?'*':'/'}${cd}-A,~y,1,-y,t=2].map(j=>(@>${T_}?0:@=@*${MU}+(h=-h/${D||MU}|0||(F+0).charCodeAt(i++)),c=F[c=X.slice(${neg?'':'y'}-j)+s+j]=F[c]||[2,2],t*=c[0]/c[1],c)).map(c=>c[+b]+=b||2/t,b=@%++t<1,@=@*!b-@/t^-b)|b)=>D(l)&&!D(~l>>3,l?F(X+"${al}"[l],-~y,3*A%9^l<7):console.log(X))||F(X,y,A,-~l);F(@=i=h='')`;
const m={X:n};if(two)m.y=head[3];const taken=new Set(Object.values(m));for(const q of ['F','y','A','l','D','s','j','h','i','c','t','b','@']){if(m[q])continue;const w=(q=='@'?['$','z','x','Z']:[q,'Q','R','T','U','V','W']).find(x=>!taken.has(x));m[q]=w;taken.add(w)}
T=T.split(/("_[^"]*")/).map((p,i)=>i%2?p:p.replace(/@|(?<![.\w$])[A-Za-z](?![\w$])/g,x=>m[x]||x)).join('');require('fs').writeFileSync(out,T);
