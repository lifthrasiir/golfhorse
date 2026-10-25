const A="[0,1,2,3,-L].map(j=>[c=j+s.slice(L-j)+K";
const r=x=>[[A,"[0,1,2,3,-L,"+x+"].map(j=>[c=(j.big?j:j+s.slice(L-j))+K"]];
module.exports={
skip1:r("'a'+s[L-2]"),
skip2:r("'b'+s.slice(L-3,L-1)"),
first:r("'c'+s[0]"),
firstL:r("'d'+s[0]+L"),
last1L:r("'e'+s[L-1]+L"),
vow:r("'f'+s.slice(L-4).replace(/[aeiouy]/g,1).replace(/[^1]/g,0)"),
};
