#!/usr/bin/env node
// mk.js <base.tmpl.js> <alpha|-> <digs|-> [out.js] [out.tmpl.js]  -> build with tail27
const fs=require('fs');const {build}=require('./tail27.js');
let t=fs.readFileSync(process.argv[2],'utf8').trim();
const a=process.argv[3],d=process.argv[4];
if(a&&a!=='-')t=t.replace(/"_[^"]{30,}"/,JSON.stringify(a));
if(d&&d!=='-')t=t.replace(/"\d{6,}"/,'"'+d+'"');
const r=build(t,{maxTl:+(process.env.TL||6)});
if(!r){console.log('FAIL');process.exit(1)}
console.log(`VERIFIED ${r.total} B (code ${r.code} + payload ${r.payload}, ideal142=${r.ideal.toFixed(3)}, th=${r.th}, tl=${r.tl}, orBit=${r.orBit}, map=${JSON.stringify(r.map)})`);
if(process.argv[5])fs.writeFileSync(process.argv[5],r.prog);
if(process.argv[6])fs.writeFileSync(process.argv[6],r.tmpl);
