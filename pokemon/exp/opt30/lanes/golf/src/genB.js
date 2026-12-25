const LM=11;const C=[...'123456789'],N=[...C,...C.map(x=>'-'+x),'.1','.2','.5'];const ops=['*','%','/','-','+','>>','<<','&','|','^','**'];const mid=new Set(['A','~A','-A']);
for(const a of ['A','~A','-A'])for(const o of ops)for(const c of N){const s=a+o+c;mid.add(s);for(const o2 of ops)for(const d of N)if((s+o2+d).length<=7)mid.add(s+o2+d)}
for(const c of N)for(const o of ops)for(const a of ['A','~A','-A']){const s=c+o+a;if(s.length<=7)mid.add(s);for(const o2 of ops)for(const d of N){if((s+o2+d).length<=7)mid.add(s+o2+d)}}
const cl=['l<7','l>6','l<8','l>7','l>>2','l>>3','~l>>2','~l>>3','-l>>2','-l>>3','l/6|0','l%2'];
const seen=new Set;const all=[...mid];
for(const m of all)for(const k of cl)for(const o of ['^','|','&','-(',')','+(','r^','r|','rm']){let e;if(o==')')e='~('+m+'^'+k+')';else if(o=='r^')e=k+'^'+m;else if(o=='r|')e=k+'|'+m;else if(o=='rm')e=k+(/^-/.test(m)?m:'-'+m);else e=m+o+k+(o.length>1?')':'');
 if(e.length>LM)continue;let f;try{f=new Function('A','l','return '+e)}catch(x){continue}
 const cut=k.includes('8')||k.includes('>7')?8:7;const id=new Map([[undefined,0]]),q=[undefined],t=[];let ok=true;const reps=/[<>][678]$/.test(k)||/^l[<>][678]/.test(e)?[[3],[20]]:null;
 // full table over l=1..34
 for(let i=0;i<q.length&&ok;i++)for(let l=1;l<35;l++){const v=f(q[i],l);if(!(v<0)||!isFinite(v)){ok=false;break}if(!id.has(v)){id.set(v,q.length);q.push(v);if(q.length>40){ok=false;break}}t.push(id.get(v))}
 if(!ok||q.length<4)continue;const key=t.join()+'|'+q.map(v=>v>=-12&&Number.isInteger(v)?v:'x').join();if(seen.has(key))continue;seen.add(key);console.log([e.length,e.replace(/ /g,''),q.length,...q.slice(1).map(v=>Number.isInteger(v)&&v>=-12?v:-200-id.get(v)),...t].join(' '))}
