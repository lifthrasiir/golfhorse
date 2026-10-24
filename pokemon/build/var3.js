// count-based inputs: log((n1+1)/(n0+1)) with each observation adding k+1
const cnt=(k,w,lr)=>[["c=Math.log(1/(g[c]=g[c]||.5)-1)","c=Math.log(-~g[c+!0]/-~g[c+!1])"],["1/(1+Math.exp(t))","1/(1+Math.exp(-t))"],["w[j]-=(b-p)*q[j]/70;g[c]+=(b-g[c])/(g[c+'q']=-~g[c+'q']+.5)","w[j]+=(b-p)*q[j]/"+lr+";g[c+b]="+k+"-~g[c+b]"],["x.map(_=>.3)","x.map(_=>"+w+")"]];
module.exports={};
for(const k of ['','1','3'])for(const w of ['.2','.3','.4'])for(const lr of [40,70,120])module.exports['k'+k+'w'+w+'lr'+lr]=cnt(k,w,lr);
