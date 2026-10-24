// Generates a decoder template from a feature list.  node mk.js feats(comma) [out]
// Each feature g<m>_<n>[k|q] becomes one char c with (c+243).toString(3) = '1' + 4 position digits + flag digit:
// position digit 2 = exact letter, 1 = vowel class, 0 = ignored; flag 1 = previous child, 2 = children so far.
const fs = require('fs');
function specChar(n) {
  const [, m, v, f] = n.match(/^g(\d+)_(\d+)([kq]?)$/);
  const d = [0, 1, 2, 3].map(i => m >> i & 1 ? 2 : v >> i & 1 ? 1 : 0).concat(f == 'k' ? 2 : f == 'q' ? 1 : 0);
  return String.fromCharCode(d.reduce((a, x) => a * 3 + x, 0));
}
function tmpl(feats, o = {}) {
  const { w0 = '.05', lr = 500, pri = '.32', inc = 4, T = '9e6', Y = 'eaoiuysrltndcpmhgbkfwvzjxq', kc = 'k>2?2:k' } = o;
  const S = feats.map(specChar).join('');
  if (/["\\\n\r]/.test(S)) throw 'unsafe spec char';
  return `g=_=>/*DATA*/0;U=[...g+0].flatMap(c=>(c=c.charCodeAt())>127?[(c+=17920)/141|0,c%141]:c);R=i=5;X=0;Y="${Y}";` +
    `T=[..."${S}"];` +
    `F=(s,k=0,q,D=c=>(x=T.map(t=>(t=(t.charCodeAt()+243).toString(3))+s.replace(/./g,(x,i)=>t[++i]>1?x:t[i]&Y.search(x)<6)+c+[,q,k][t[5]]),` +
    `w=g[e=[s.length,${kc}]]=g[e]||x.map(_=>${w0}),t=1,` +
    `z=x.map((e,j)=>(R<${T}&&(R*=141,X=X*141+U[i++]),t*=(e=-~g[e+!1]/(~~g[e+!0]+${pri}))**w[j],Math.log(e))),` +
    `p=1/(1+t),R=(b=X<(y=R*p|0))?y:(X-=y,R-y),x.map((e,j)=>{w[j]-=(b-p)*z[j]/${lr};g[e+b]=~~g[e+b]+${inc}}),b))=>` +
    `[...Y].map(c=>D(c)&&((s[3]?console.log:F)(s+c),k+=k<3,q=c));F('')`;
}
module.exports = { tmpl, specChar };
if (require.main === module) {
  const t = tmpl(process.argv[2].split(','), JSON.parse(process.argv[4] || '{}'));
  if (process.argv[3]) fs.writeFileSync(process.argv[3], t); else console.log(t);
}
