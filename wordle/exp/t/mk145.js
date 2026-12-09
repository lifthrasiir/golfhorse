// node mk145.js wins.json out_prefix [N] : entry-style base-145 templates from steer145 wins; build (build/build.js), verify, keep the best
const fs = require('fs'), cp = require('child_process'), path = require('path');
const lib = require('../../build/lib.js'); const tr0 = lib.trace; let CANON = null, TC = {};
lib.trace = src => { const c = CANON || src; return { ...(TC[c] || (TC = { [c]: tr0(c) })[c]), tmpl: src }; }; // trace the unrenamed template, encode the renamed one
const { build } = require('../../build/build.js');
const W = path.resolve(__dirname, '../..');
const RMS = ['|0','|1','|2','|3','|4','|5','|6','|7','|8','|9','^1','^2','^3','^4','^5','^6','^7','^8','^9'];
const ren = (t, map) => t.split(/("[^"]*")/).map((p, i) => i % 2 ? p : p.replace(/(?<![\w$])(?<!(?<!\.)\.)[A-Za-z_$](?![\w$])/g, m => map[m] || m)).join('');
function tmpl(w) {
  const fmt = x => String(x).replace(/^0\./, '.');
  const T = String.fromCharCode(...w.codes), P = String.fromCharCode(...w.Z);
  const th = w.th.toExponential().replace('+', '');
  let t = `R=1;F=(j,z/*DATA*/,k=0)=>{for(c of Y="${w.Y}")E=!k+[d=j.length-4,t=1],x=[..."${T}"].map((e,s)=>(e+=[c,...j.padStart(4),z,d||c,k,/(.)\\1/.test(j+c)].map((x,i)=>[,x,Y.search(x)<6][e[C="charCodeAt"]()/3**i%3|0]),R<${th}&&(R*=B=145,h=h/B|0||(y=-~(F+0)[C](i++)%65534)+(y>>11?${w.O % 10000 ? w.O / 1000 + "e3" : w.O / 10000 + "e4"}:17),X=X*B+--h%B),q="${P}"[C](s),t*=(F[s]=(~~F[e+0]*2**(1-q%8)+.2)/(~~F[e+1]+.9**q*B))**(F[E+s]=F[E+s]||s/${w.w0d}),e)),R=(b=X<(y=R/++t${RMS[w.rm]}))?y:(X-=y,R-y),x.map((e,s)=>F[F[E+s]-=(b-1/t)*(F[s]**${fmt(w.eps)}-1)/++s,e+=+b]=-~F[e]),b&&k++|(d?F:console.log)(j+(z=c))};F(X=h=i='')`;
  const sch = w.sch, qch = w.qch == '-' ? null : w.qch;
  let kn = 'k'; while (kn == sch || kn == qch) kn = kn == 'k' ? 'a' : String.fromCharCode(kn.charCodeAt() + 1);
  let zn = 'z'; while (zn == sch || zn == qch || zn == kn) zn = zn == 'z' ? 'A' : String.fromCharCode(zn.charCodeAt() + 1);
  if (w.HK == 6 || w.HK == 7) zn = qch;
  const want = { j: sch, z: zn, k: kn };
  const code = t.replace(/"[^"]*"/g, '""'); const ids = [...new Set(code.match(/(?<![\w$])(?<!(?<!\.)\.)[A-Za-z_$](?![\w$])/g))];
  const map = { ...want }; const taken = new Set(Object.values(want));
  const free = [...'abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_$'].filter(n => !ids.includes(n) && !taken.has(n));
  for (const v of ids) if (!(v in want) && taken.has(v)) map[v] = free.shift();
  CANON = t; t = ren(t, map);
  const [S, Z, K] = [map.j, map.z, map.k];
  const params = { 4: `${S}/*DATA*/,${Z},${K}=0`, 5: `${S},/*DATA*/${Z},${K}=0`, 6: `${S},${Z}/*DATA*/,${K}=0`, 7: `${S},${Z},/*DATA*/${K}=0` }[w.HK];
  return t.replace(/F=\([^)]*\)=>/, 'F=(' + params + ')=>').replace(/F=\(/, (map.F || 'F') + '=(');
}
module.exports = { tmpl };
if (require.main === module) {
  let ws = JSON.parse(fs.readFileSync(process.argv[2], 'utf8')); ws = ws.slice(0, +(process.argv[4] || 10));
  let best = null;
  for (const w of ws) {
    const t = tmpl(w); let r;
    try { r = build(t, { Ts: [w.th] }); } catch (e) { console.log('err', String(e).slice(0, 100)); continue; }
    if (!r) { console.log('fail', w.total, w.HK, w.sch, w.qch, RMS[w.rm], w.th); continue; }
    console.log('built', r.total, 'code', r.code, 'payload', r.payload, 'ideal', r.ideal.toFixed(2), 'HK', w.HK, RMS[w.rm], w.th);
    if (!best || r.total < best.total) { best = r; fs.writeFileSync(process.argv[3] + '.js', r.bytes); fs.writeFileSync(process.argv[3] + '.tmpl.js', t); }
  }
  if (best) console.log('VERIFY', best.total, cp.execSync(`node ${W}/verifier.js ${W}/wordle.txt ${process.argv[3]}.js 2>&1`).toString().trim());
}
