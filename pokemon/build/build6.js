// usage: node build6.js tmpl.js out.js [fit-ms] -- encoder for semi-static weight templates with either digit reader.
// The weight levels are fitted by fit.js (on the 7-bit form of the template, which exp/ss/sb.js can dump); build5.js does the coding.
const fs=require('fs');const B5=require('./build5.js');const {fit}=require('./fit.js');
const R7="R<9e6&&(R<<=7,X=X<<7|(F+0).charCodeAt(i++))",R141="R<9e6&&(R*=141,h=(h/141|0)||(F+0).charCodeAt(i++)+14,X=X*141+--h%141)";
const to7=src=>src.replace(/\n$/,'').replace(R141,R7);
function build(src,o){
  const r=fit(to7(src),o||{ms:20000});
  const b=B5.build(src,m=>r.levels[m+'']);b.est=r.total;b.nk=r.nk;b.levels=r.levels;return b}
module.exports={build,to7};
if(require.main===module){const r=build(fs.readFileSync(process.argv[2],'utf8'),{ms:+process.argv[4]||20000});if(process.argv[3])fs.writeFileSync(process.argv[3],r.prog);
  console.error('est7',r.est.toFixed(1),'sets',r.nk,'payload',r.payload,'code',r.code,'total',r.total,'th',r.th,'base',r.B)}
