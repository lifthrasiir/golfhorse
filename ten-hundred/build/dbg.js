const fs=require('fs'),vm=require('vm');const src=fs.readFileSync(process.argv[2],'utf8');
const ctx={console:{log:()=>{}},DB:[]};vm.createContext(ctx);
try{vm.runInContext(src.replace('return b}','DB.push(+b);return b}'),ctx)}catch(e){}
const {make}=require('../exp/model.js');const bits=[];make({ord:src.match(/O='(\w+)'/)[1],efirst:1,bis:(l,h)=>l})((b)=>bits.push(b));
let j=0;while(j<bits.length&&ctx.DB[j]===bits[j])j++;console.log('first mismatch',j,ctx.DB.length,bits.length);
const S=vm.runInContext('S',ctx);const e=src.indexOf('*/')+3;console.log(S.length,e,[...S].findIndex((c,i)=>c!==src[i]));
