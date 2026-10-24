const {make}=require('./model.js');
const V={
 base:{},
 mixK:{mix:K=>K},
 mixK2:{mix:K=>K.slice(0,2)},
 lr02:{lr:0.02},
 lr004:{lr:0.004},
};
for(const [n,o] of Object.entries(V))console.log(n,(make(o)().bits/8).toFixed(1));
