const LM=+process.argv[2]||9;const C=[...'123456789'];const ops=['*','%','/','-','+','>>','<<','&','|','^'];const mid=new Set(['A','~A','-A']);
for(const a of ['A','~A','-A'])for(const o of ops)for(const c of C){const s=a+o+c;mid.add(s);for(const o2 of ops)for(const d of C)mid.add(s+o2+d)}
for(const c of C)for(const o of ops)for(const a of ['A','~A']){const s=c+o+a;mid.add(s);for(const o2 of ops)for(const d of C)mid.add(s+o2+d)}
const cl=['l<7','l>6','l<8','l>7','l<6','l>>2','l>>3','l>>1','l>>4','l'];const seen=new Set;
const all=[];for(const m of mid)for(const k of cl)for(const o of ['^','|','&'])all.push(m+o+k);for(const a of ['A','~A'])for(const k of cl)for(const o of ['^','|','&'])for(const o2 of ['%','<<','*'])for(const c of C)all.push(k+o+a+o2+c);
for(const x of ['l<7','l<7^A','l<7|A','l','l>>2','l%7','l>>3','l>>1','l/7|0','l/9|0','l%8','l%9','7/l|0','9/l|0','6/l|0','8/l|0','A?l:7'])all.push(x);
for(const e of all){if(e.length>LM)continue;let f;try{f=new Function('A','l','return +('+e+')')}catch(x){continue}
 const id=new Map([[undefined,0]]),q=[undefined],t=[];let ok=true;for(let i=0;i<q.length&&ok;i++)for(let l=1;l<35;l++){const v=f(q[i],l);if(!isFinite(v)||Math.abs(v)>1e5){ok=false;break}if(!id.has(v)){id.set(v,q.length);q.push(v);if(q.length>120){ok=false;break}}t.push(id.get(v))}
 if(!ok||q.length<3)continue;const key=q.join()+'|'+t.join();if(seen.has(key))continue;seen.add(key);console.log([e.length,e,q.length,...q.slice(1),...t].join(' '))}
