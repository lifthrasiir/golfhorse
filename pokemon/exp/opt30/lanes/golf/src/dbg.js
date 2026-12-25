const fs=require('fs');const [,,tp,idx]=process.argv;let O=fs.readFileSync(tp,'utf8');
O=O.replace(/\(([$\w])>(\w+)\?0:\1=.*?charCodeAt\(i\+\+\)\),/,'(').replace(/,c\)\)\.map/,',W==IDX&&console.log("K",JSON.stringify([X,s,j,c]),HIST(X.slice(-j)+s+j)),HH(X.slice(-j)+s+j,X+"|"+s+"|"+j),c)).map').replace('b=$%++t<1','b=B[++W*3-2]').replace(/,\$=\$\*!b-\$\/t\^-b/,'');
const B=new Float64Array(new Uint8Array(fs.readFileSync(tp.replace(/\.js.*/,'.bin'))).buffer);const H=new Map;
new Function('B','IDX','HH','HIST','console','var W=0;'+O)(B,+idx,(k,w)=>{H.has(k)||H.set(k,[]);H.get(k).push(w)},k=>[...new Set((H.get(k)||[]).map(x=>x.replace(/^[^|]*?(?=.{0,3}\|)/,'')))].slice(0,12).join('  '),{log:(...a)=>a[0]=='K'&&console.log(...a)});
