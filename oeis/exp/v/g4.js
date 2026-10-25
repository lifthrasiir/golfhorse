const T=n=>[[`slice(${n})`,`slice\`${n}\``]];
module.exports=[
['tt-1',T(-1)],['tt-4',T(-4)],['tt-8',T(-8)],['tt-99',T(-99)],
['tt-all',[...T(-1),...T(-4),...T(-8),...T(-99)]],
];
module.exports.push(['pinit',[['p=1/(1+t);for(;','for(p=1/(1+t);']]]);
module.exports.push(['pinit+tt',[['p=1/(1+t);for(;','for(p=1/(1+t);'],[`slice(-1)`,'slice`-1`'],[`slice(-4)`,'slice`-4`'],[`slice(-8)`,'slice`-8`'],[`slice(-99)`,'slice`-99`']]]);
