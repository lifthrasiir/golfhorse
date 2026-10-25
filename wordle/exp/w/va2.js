const V=[];
for(const v of [600,700,900,1e3])V.push(['lr'+v,[["/800;","/"+v+";"]]]);
for(const v of ['.03','.05','.035','.045'])V.push(['w0'+v,[["_=>.04","_=>"+v]]]);
for(const v of ['.2','.22','.26','.28'])V.push(['pri'+v,[["+.24)","+"+v+")"]]]);
for(const v of [6,8])V.push(['inc'+v,[["~~g[e]+7","~~g[e]+"+v]]]);
module.exports=V;
