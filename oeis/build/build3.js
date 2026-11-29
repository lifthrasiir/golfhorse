// usage: node build/build3.js tmpl.js prog.js out.js [nopack] — base-144 range encoder (bijective digits, UTF-8 1/2/3-byte
// chars, parsed from the end; cf. ../wordle/build/build.js), then RegPack of the decoder after the `g=_=>/*DATA*/0;` prefix.
const fs=require('fs');const {trace}=require('./lib3.js');const {pack}=require('./pack.js');
const [,,TF,PF,OF,NOPACK]=process.argv;
const P=fs.readFileSync(PF,'utf8');
const {tmpl,bits,Q,ideal,or1,TH:TH0,B}=trace(fs.readFileSync(TF,'utf8'),P);
const BB=BigInt(B);
const R0=+((tmpl.match(/R=i=(\d+)/)||[,1])[1]); // initial range: `R=i=5` starts the decoder at R=5 (X then covers only the lower fifth)
const val=B==144?c=>c>>11?c%57344+297361:c+17:c=>c+14;
const digits=c=>{const o=[];for(let h=val(c);h;h=h/B|0)o.push(--h%B);return o};
const TAILS=tmpl.slice(tmpl.indexOf('DATA')+4).match(/^\*\/[^;]*/)[0]+'0';
const TAIL=[...TAILS].flatMap(c=>digits(c.charCodeAt()));
function pk(pd){const cs=[];if(B==141){for(let k=pd.length-1;k>=0;){const x=pd[k];if(x>=13){cs.push(x-13);k--}else{if(k<1)return null;cs.push(1+pd[k-1]+141*(1+x)-14);k-=2}}return String.fromCharCode(...cs.reverse())}
  for(let k=pd.length-1;k>=0;){const x=pd[k];
    if(x>=16){cs.push(x-16);k--}
    else if(x<=12||x==13&&pd[k-1]<48){if(k<1)return null;cs.push(144*x+pd[k-1]+128);k-=2}
    else{if(k<2)return null;const t=((x+1)*144+pd[k-1]+1)*144+pd[k-2]+1-297361;cs.push(t<2048?t+57344:t);k-=3}}
  return String.fromCharCode(...cs.reverse())}
function encode(T){let R=R0,L=0n,D=0;
  for(let j=0;j<Q.length;j++){while(R<T){R*=B;L*=BB;D++}
    const y=or1?R*Q[j]|1:R*Q[j]|0;if(y<1||y>=R)return null;
    if(bits[j])R=y;else{L+=BigInt(y);R-=y}}
  for(let tl=Math.min(TAIL.length,D);tl>=0;tl--){let tv=0n;for(const d of TAIL.slice(0,tl))tv=tv*BB+BigInt(d);
    const M=BB**BigInt(tl),V=L+((tv-L)%M+M)%M;if(V>=L+BigInt(R)||V>=BB**BigInt(D))continue;
    const dg=[];let v=V;for(let j=0;j<D;j++){dg.push(Number(v%BB));v/=BB}dg.reverse();
    const s=pk(dg.slice(0,D-tl));if(s==null||s.includes('*/')||s.endsWith('*'))continue;return s}
  return null}
let payload,th;
for(th of [TH0,8e6,7e6,6e6,5e6,4e6,3e6,1e7]){payload=encode(th);if(payload!=null)break}
if(payload==null)throw 'no encoding';
let prog=tmpl.replace(/R<\d+e\d+;R\*=/,'R<'+th.toExponential().replace('+','')+';R*=').replace(/LEN/g,P.length-1).replace('DATA',()=>payload);
// self-check
{const S='_=>/*'+payload+TAILS;let i=R0>1?R0:5,R=R0,X=0,h=0;
 for(let j=0;j<Q.length;j++){while(R<th){R*=B;h=h||val(S.charCodeAt(i++));X=X*B+--h%B;h=h/B|0}
  const y=or1?R*Q[j]|1:R*Q[j]|0,b=X<y;if(b!=bits[j])throw 'selfcheck failed at '+j;R=b?y:(X-=y,R-y)}}
const k=prog.indexOf('*/0;')+4;const code=prog.slice(k);const pc=NOPACK?code:pack(code);prog=prog.slice(0,k)+pc;
if(Buffer.from(prog).toString()!==prog)throw 'not valid UTF-8';
fs.writeFileSync(OF,prog);
const pb=Buffer.byteLength(payload),n=[0,0,0];for(const c of payload)n[Buffer.byteLength(c)-1]++;
console.error('ideal',(ideal/Math.log2(B)).toFixed(1),'payload',pb,'chars',n.join('/'),'code',code.length,'->',pc.length,'total',Buffer.byteLength(prog),'th',th);
