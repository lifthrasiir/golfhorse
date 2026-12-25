// genD.js LEN alphabet > binary rows: per trie node value of A (NaN root). names to stderr file
const fs=require('fs');const LM=+process.argv[2],al=[...process.argv[3]];const W=fs.readFileSync('../pokemon.txt','utf8').trim().split('\n');
const T=[{c:{},p:-1,l:0}];for(const w of W){let n=0;for(const ch of w){if(T[n].c[ch]===undefined){T.push({c:{},p:n,l:al.indexOf(ch)});T[n].c[ch]=T.length-1}n=T[n].c[ch]}}
const ONLY=process.argv[5];const C=[...'123456789'],ops=['*','%','/','-','+','>>','<<','&','|','^'];const mid=new Set(['A','~A','-A']);
for(const a of ['A','~A','-A'])for(const o of ops)for(const c of C){const s=a+o+c;mid.add(s);for(const o2 of ops)for(const d of C)mid.add(s+o2+d)}
for(const c of C)for(const o of ops)for(const a of ['A','~A'])mid.add(c+o+a);
const cl=['l<7','l>6','l<8','l>7','l<6','l>5','l>>2','l>>3','l>>1','l>>4','l','7/l','8/l','6/l','9/l','l/7','l/8'];const all=new Set;
for(const m of mid)for(const k of cl)for(const o of ['^','|','&','+','-'])all.add(m+o+k);
for(const a of ['A','~A','-A'])for(const k of cl)for(const o of ['^','|','&','+','-']){all.add(k+o+a);for(const o2 of ['%','<<','*','/','&','>>'])for(const c of C)all.add(k+o+a+o2+c)}
for(const k of cl)all.add(k);for(const k of cl)for(const c of C)for(const o of ['*','%','&','<<','-','^','+'])all.add(k+o+c);
const seen=new Set,out=[],names=[];const r=new Float64Array(T.length);
if(ONLY){all.clear();ONLY.split(',').forEach(x=>all.add(x))}for(const e of all){if(e.length>LM)continue;let f;try{f=new Function('A','l','return +('+e+')')}catch(x){continue}
 r[0]=NaN;let ok=1;const d=new Set;for(let i=1;i<T.length;i++){const v=r[i]=f(T[i].p?r[T[i].p]:undefined,T[i].l)+0;if(v!==v||Math.abs(v)>1e9){ok=0;break}d.add(v)}
 if(!ok||d.size<2||d.size>1500)continue;const k=Buffer.from(r.buffer).toString('latin1');if(seen.has(k))continue;seen.add(k);out.push(Buffer.from(k,'latin1'));names.push(e)}
fs.writeFileSync(process.argv[4]+'.bin',Buffer.concat(out));fs.writeFileSync(process.argv[4]+'.txt',T.length+'\n'+names.join('\n'));console.log(names.length,T.length)
