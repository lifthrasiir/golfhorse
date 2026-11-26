const V={};const a=k=>V['M_'+k]=[['D(l>>4)',`D(${k})`]];
for(let n=5;n<=14;n++)a(`l/${n}|0`);for(const n of [13,14,16,17,18])a(`l>${n}`);
for(let o=1;o<=9;o++){a(`l+${o}>>3`);a(`l+${o}>>4`)}a('l-1>>3');a('l-2>>3');a('l-3>>4');a('l-1>>4');
module.exports=V;
