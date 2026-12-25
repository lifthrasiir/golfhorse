// enumerate class rules A'=expr(A,l) with negative values usable directly as a context number; print transition tables
const C=[...'123456789'],at=['A',...C];const un=['A','~A','-A'];const mid=new Set;
const ops=['*','%','/','-','+','>>','<<','&','|','^','**'];
for(const a of ['A','~A','-A'])for(const o of ops)for(const c of C){mid.add(a+o+c);for(const o2 of ops)for(const d of [...C,'-'+1,'-9','-8','-7']){mid.add(a+o+c+o2+d);for(const o3 of ['%','-','|','&','^'])for(const e of ['9','8','7','6','5','-9','-8'])if((a+o+c+o2+d+o3+e).length<=8)mid.add(a+o+c+o2+d+o3+e)}}
for(const c of [...C,'-9','-8','-7'])for(const o of ops)for(const c2 of ['A','~A'])for(const o2 of ops)for(const d of ['',...C])for(const o3 of ['','%','-','|','&'])for(const e of ['9','8','7']){const s=c+o+c2+(d?o2+d:'')+(o3?o3+e:'');if(s.length<=8)mid.add(s)}
const seen=new Set;let n=0;
for(const m of mid)for(const cls of ['l<7','l>6'])for(const o of ['^','|','-(','+(']){const ex=m+o+cls+(o.length>1?')':'');for(const e2 of [ex,'~('+ex+')']){if(e2.length>13)continue;let f;try{f=new Function('A','l','return '+e2)}catch(e){continue}
 const id=new Map([[undefined,0]]),q=[undefined],t=[];let ok=true;for(let i=0;i<q.length&&ok;i++)for(const l of[3,20]){const v=f(q[i],l);if(!(v<=-1)||v<-9999){ok=false;break}if(!id.has(v)){id.set(v,q.length);q.push(v);if(q.length>14){ok=false;break}}t.push(id.get(v))}
 if(!ok||q.length<4)continue;const k=q.join()+'|'+t.join();if(seen.has(k))continue;seen.add(k);console.log([e2.length,e2.replace(/ /g,''),q.length,...q.slice(1).map(v=>Number.isInteger(v)?v:-200-id.get(v)),...t].join(' '))}}
