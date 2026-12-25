// node trace.js tmpl.js out.bin : oracle trace [t(after ++),b,reads] per decision from an ANS template
const fs=require('fs');const W=fs.readFileSync(__dirname+'/../pokemon.txt','utf8').split('\n').filter(Boolean),SET=new Set(W),PRE=new Set;for(const w of W){let p='';PRE.add(p);for(const c of w)PRE.add(p+=c)}
const T=fs.readFileSync(process.argv[2],'utf8').trim();const al=T.match(/"([^"]{35})"/)[1];
let O=T.replace(/([$\w])>\w+\?0:\1=.*?\(i\+\+\)\)/,'N++').replace(/b=([$\w])%\+\+t<1,\1=\1\*!b-\1\/t\^-b/,'E.push(++t,b=q,N)');
const m=O.match(/F=\((?:\/\*DATA\*\/)?([\w$])/)[1],L=O.match(/~([\w$])(?:>>\d|\|\d+)/)[1];O=O.replace(/([A-Za-z_$]+)=s=>/,(_,d)=>d+`=(s,x,q=Q(s,${m},${L})!=(s<0),z=N=0)=>`);
if(!/N\+\+/.test(O)||!/E\.push/.test(O)||!/q=Q/.test(O))throw 'pattern '+O;
const E=[],out=[];const Q=(s,p,l)=>{if(s===l){return l?!!al[l]&&PRE.has(p+al[l]):SET.has(p)}for(let k=(l||0)+1;k<al.length;k++)if(PRE.has(p+al[k]))return true;return false};
new Function('console','E','Q','var N;'+O)({log:x=>{out.push(x)}},E,Q);if(out.length!=721||new Set(out).size!=721)throw 'trace '+out.length;
let s=0;const G=E.map(Number);for(let q=0;q<G.length;q+=3){const p=1/G[q];s-=Math.log(G[q+1]?p:1-p)}console.log('decisions',G.length/3,'ideal',s/Math.log(142));fs.writeFileSync(process.argv[3],Buffer.from(new Float64Array(G).buffer));
