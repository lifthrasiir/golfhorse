// root-specific order test: node rootord.js ROOTORD [INNER]
const fs=require('fs');const {trace,trieP,W}=require('./lib.js');
const base=fs.readFileSync('base.tmpl.js','utf8');const Y0=process.argv[3]||"aieouyrhlndtwcgbsfmkpqvzxj. é'-♀2♂";
const R0=process.argv[2];
const t=base.replace(/F\(s\+"[^"]*"\[l\]/,'F(s+(L?"'+Y0+'":"'+R0+'")[l]');
const r=trace(t,()=>trieP(W,s=>s?Y0:R0),Y0);console.log(R0,'data',r.ideal7.toFixed(1),'code',r.code,'total',r.total.toFixed(1));
