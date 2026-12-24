#!/usr/bin/env node
// build6.js TMPL OUT [QCACHE]: payload encoder for the real-valued mixed-radix reader (TMPL has the b4/b5 reader; it is replaced here).
// Every payload char y (a raw 0xFF byte reads as U+FFFD) multiplies the range d by h(y) and covers [o(y), o(y)+1)/h(y) of it.
'use strict';
const fs=require('fs'),path=require('path'),crypto=require('crypto');
const ROOT=process.env.WL_ROOT||path.join(__dirname,'..');
const mod=new module.constructor(),B4=path.join(ROOT,'b4/build4.js');mod.filename=B4;mod.paths=module.paths;mod._compile(fs.readFileSync(B4,'utf8').replace(/^#!.*/,'')+';module.exports={trace}',B4);const {trace}=mod.exports;
const O=/d<[^;]+;\)d\*=144,h=h\/144\|0\|\|\(\(y=a\.charCodeAt\(i\+\+\)\)>>11\?y%57344\+297361:y\+17\),f=f\*144\+--h%144;d=\(b=f<\(e=d\*m\|1\)\)\?e:\(f-=e,d-e\)/;
const READ=process.env.READ||'f=f*(h=y>128?y>2047?32e5:21e3:145)+y+(y>128?y>2047?y>57343?3135e3:31371e2:18553:0)';
const MOD=65405;
// float32 cell that rounds the probability: the last million-boundary of the weight pool (behind the last set), or n[1]
let CELL=process.env.CELL||'n[1]';
const reader=(T,rd)=>`d<${T};d*=h)y=a.charCodeAt(i++)%${MOD},${rd};d-=e=d*${CELL},(b=f<e)?d=e:f-=e`;
function tiles(rd){const fn=new Function('y','var f=0,h;'+rd+';return[h,f]');const t=[];
  for(let c=0;c<65536;c++){if(c>=0xD800&&c<0xE000)continue;const y=c%MOD;const len=c==0xFFFD?1:c<128?1:c<2048?2:3;if(c!=0xFFFD&&(y!=c||c==128))continue;const[h,o]=fn(y);t.push({c,y,h,o,len,a:o/h,b:(o+1)/h})}
  // for a position x in [0,1): cheapest char covering it, per length class (sorted by a)
  const cls=[1,2,3].map(l=>t.filter(z=>z.len==l&&z.a<1).sort((p,q)=>p.a-q.a));
  const lam=Math.log(145);
  return x=>{let best=null,bc=1/0;for(const k of cls){let lo=0,hi=k.length-1;while(lo<hi){const m=lo+hi+1>>1;k[m].a<=x?lo=m:hi=m-1}
    for(let i=lo;i>=0&&i>lo-2;i--){const z=k[i];if(z&&x*z.h>=z.o&&x*z.h<z.o+1){const c=z.len*lam-Math.log(z.h);if(c<bc)bc=c,best=z}}}return best}}
function encode(Q,bits,T,rd){
  const pick=tiles(rd),n=Q.length;const phi=new Float64Array(n+1);phi[n]=.5;
  for(let t=n;t--;)phi[t]=bits[t]?Q[t]*phi[t+1]:Q[t]+(1-Q[t])*phi[t+1];
  let d=1,f=0,out=[],fix=0,bytes=0,last=null,force=null;
  for(let t=0;t<n;t++){
    while(d<T){let x=phi[t]*d-f;
      // rounding can leave the target just outside the interval of the previous char: go back and take its neighbour
      if((x<0||x>=1)&&last){if(++fix>999)return{err:t,fix};const L=last;last=null;({t,d,f}=L);bytes-=L.z.len;out.pop();force=x<0?L.z.a-1e-11:L.z.b+1e-11;x=force}
      else if(x<0||x>=1)return{err:t,fix};
      const z=pick(x);if(!z)throw new Error('uncovered '+x);last={t,d,f,z};out.push(z.c);bytes+=z.len;f=f*z.h+z.o;d*=z.h}
    const e=d*Q[t];d-=e;const b=f<e;if(b)d=e;else f-=e;if(b!=!!bits[t])return{err:t,fix}}
  let s='';for(const c of out)s+=String.fromCharCode(c);return{s,fix,bytes}}
if(require.main===module){
  const tmpl=fs.readFileSync(process.argv[2],'utf8').replace(/\n$/,'');if(!O.test(tmpl))throw 'reader pattern not found';// scratch cell for rounding the probability: it must lie outside everything the model reads or writes
  // shortest: one more element in q, behind the last input (the mixer loops must start at the old length)
  const qm=tmpl.match(/q=new Float32Array\((\d+)\)/),qok=qm&&tmpl.split('j='+qm[1]+';j;)').length==3;let QF=x=>x;
  if(!process.env.CELL&&qok&&!process.env.PCELL){CELL='q['+qm[1]+']';QF=x=>x.replace(qm[0],'q=new Float32Array('+(+qm[1]+1)+')')}
  else if(!process.env.CELL){const pm=tmpl.match(/p=new Float32Array\((\d+)e6\)/),pd=tmpl.match(/>>>(\d+)\)\*(\d+)/),pn=tmpl.match(/p=new Float32Array\((\d+e\d+)\)/);
    if(pm)CELL='p['+(pm[1]-1)+'e6]';
    else if(pd&&pn){const c=Math.ceil(2**(32-pd[1])*pd[2]/1e6)*1e6;if(c>=+pn[1])throw 'no free cell in p: set CELL';CELL='p['+c/1e6+'e6]'}
    else throw 'set CELL'}
  const qf=process.argv[4],key=crypto.createHash('md5').update(tmpl).digest('hex');let Q,bits;
  if(qf&&fs.existsSync(qf+'.k6')&&fs.readFileSync(qf+'.k6','utf8')==key){const b=fs.readFileSync(qf);const n=b.length/9;Q=new Float64Array(b.buffer.slice(b.byteOffset,b.byteOffset+8*n));bits=new Uint8Array(b.subarray(8*n))}
  else{const r=trace(tmpl.replace('f=h=u=0;','f=h=u=r=0;')); // trace() returns r
   console.error('ideal144',r.ideal144.toFixed(2));Q=Float64Array.from(r.Q);bits=r.bits;if(qf){fs.writeFileSync(qf,Buffer.concat([Buffer.from(Q.buffer),Buffer.from(bits)]));fs.writeFileSync(qf+'.k6',key)}}
  let mn=1/0;for(let i=0;i<Q.length;i++){const x=Q[i],r=Math.fround(x),u32=2**(Math.floor(Math.log2(x))-23),u64=u32/2**29,g=(u32/2-Math.abs(x-r))/u64;if(g<mn)mn=g;Q[i]=r}console.error('smallest distance to a float32 rounding boundary:',mn.toFixed(0),'double ulps');
  let nat=0;for(let i=0;i<Q.length;i++)nat-=Math.log(bits[i]?Q[i]:1-Q[i]);console.error('entropy in base-144 bytes',(nat/Math.log(144)).toFixed(2));
  // a payload must not contain "*/": try all short thresholds with small shifts of the 3-byte offset (same code length)
  let best=null,st={tried:0,wrong:0,comment:0,ok:0};const t0=Date.now();
  const THS=process.env.THS?process.env.THS.split(','):[6,7,8,9].flatMap(e=>[1,2,3,4,5,6,7,8,9].map(m=>m+'e'+e)),H3=(process.env.H3||'32e5,31e5,3e6,33e5,29e5,28e5,305e4,315e4,295e4,325e4,285e4').split(',');
  // An integer shift of an offset keeps every remainder, so it gives the same payload again; another 3-byte radix does not.
  // Offsets follow from it: the 3-byte range starts where the 2-byte one ends, and the part above the surrogates closes the gap.
  const num=(lo,hi)=>{for(let e=6;e>=0;e--){const v=Math.floor(hi/10**e)*10**e;if(v>=lo)return e>1?v/10**e+'e'+e:''+v}};
  const rdOf=h=>{const H=+h,top=Math.floor((2048+18553)/21e3*H-2048);for(let e=2;e>=0;e--){const c3=Math.floor(top/10**e)*10**e,c4=num(H-65405,c3-2048);if(c4)return READ.replace('32e5',h).replace('31371e2',(''+c3).replace(/00+$/,z=>'e'+z.length)).replace('3135e3',c4)}};
  lot:for(const h of H3){const rd=rdOf(h),c3=h;if(!rd)continue;
    for(const T of THS){if(Date.now()-t0>(+process.env.LSECS||100)*1e3)break lot;st.tried++;
      let r;try{r=encode(Q,bits,+T,rd)}catch(e){r={err:0}}if(r.err!=null){st.wrong++;continue}
      if(r.s.includes('*/')){st.comment++;continue}st.ok++;
      r.tot=r.bytes+.7*rd.length;if(!best||r.tot<best.tot){best={...r,T,rd};console.error('T',T,'3-byte radix',c3,rd,'bytes',r.bytes,'fixups',r.fix)}}}
  console.error(JSON.stringify(st));
  if(!best)throw 'no usable payload';
  const code=QF(tmpl).replace(O,()=>reader(best.T,best.rd)).replace('f=h=u=r=0','f=u=r=0').replace('f=h=u=0','f=u=0').replace('for(m=.99999/',()=>'for(m='+CELL+'=.99999/');if(!code.includes('m='+CELL+'='))throw 'rounding not inserted';
  const parts=code.split('DATA');if(parts.length!=2)throw 'DATA';
  const enc=s=>Buffer.concat(s.split('\uFFFD').flatMap((x,i)=>i?[Buffer.from([255]),Buffer.from(x)]:[Buffer.from(x)]));
  fs.writeFileSync(process.argv[3],Buffer.concat([Buffer.from(parts[0]),enc(best.s),Buffer.from(parts[1])]));
  fs.writeFileSync(process.argv[3]+'.code',parts[1].replace(/^\*\/0;/,''));console.error('best',best.T,best.bytes);
}
module.exports={encode,tiles,reader};
