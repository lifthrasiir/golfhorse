// node mk6.js "h6 line" out.tmpl [D]
const [,,line,out,D]=process.argv;const [,,head,TH,MU,cfg,,al,,cd]=line.split('\t');const cu=['2','1.8','1.6','1.9'][cfg%4],cc=[2.6,2.4,2.5,2.7,2.8,2.3,2.2,2.9][(cfg>>2)%8],ini=cfg>>7&1?`[${cc},2+!y]`:`[${cc}-!y,2]`,ms=cfg>>5&1?7:15,LL=(cfg>>8&1?'t=2,1':'t=1,2')+(cfg>>6&1?',4':'');const T_=(+TH).toExponential().replace('+','').replace(/^(\d)\.(\d)e3/,'$1$2e2');
const hv=head.slice(1,-2).split(','),ps=['X','y','A','l'];
const T=`F=(${ps.slice(0,hv.length)}/*DATA*/,${ps.slice(hv.length)},D=s=>[3,-y,~l/${cd||9}-A,~y,${LL}].map(j=>j>y||(@>${T_}?0:@=@*${MU}+(h=-h/${D||MU}|0||(F+0).charCodeAt(i++)),c=F[c=X.slice(y-j)+s+j]=F[c]||${ini},t*=c[0]/c[1],c)).map(c=>c[+b]+=b||${cu}/t,b=@%++t<1,@=@*!b-@/t^-b)|b)=>D(l)&&!D(~l|${ms},l?F(X+"${al}"[l],-~y,3*A%9^l<7):console.log(X))||F(X,y,A,-~l);F(@=i=h='')`;
const m={};hv.forEach((v,i)=>m[ps[i]]=v);const taken=new Set(hv);for(const q of ['F','X','y','A','l','D','s','j','h','i','c','t','b','@']){if(m[q])continue;const w=(q=='@'?['$','_','Z','M']:[q,'Q','R','T','U','V','W']).find(x=>!taken.has(x));m[q]=w;taken.add(w)}
require('fs').writeFileSync(out,T.split(/("_[^"]*")/).map((p,i)=>i%2?p:p.split('DATA').map(z=>z.replace(/@|(?<![.\w$])[A-Za-z](?![\w$])/g,x=>m[x]||x)).join('DATA')).join(''));
require('fs').writeFileSync(out+'.canon.js',T.replace('/*DATA*/','').replace('F=(','F=(/*DATA*/').replace(/@/g,'$'));
