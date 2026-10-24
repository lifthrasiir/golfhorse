const {run}=require('./cm4.js');const {O,LN}=require('./cm2.js');const T=require('fs').readFileSync(process.argv[2]||__dirname+'/../src/p6.js','utf8');
const lc=s=>LN(s).slice(0,2)+'|'+O(1)(s);const P=(s,c)=>[c,'P'+O(1)(s)];
const up=(n,b)=>{n[0]*=.9;n[1]*=.9;n[b]++};
const base={a:1/6,lr:1/99,w0:.15,sel:P,nsel:2,up};
const B=s=>[...[0,1,2,3,4,5].map(j=>O(j)(s)),lc(s)];
const V={
 A:{...base,ctx:s=>{const m=s.match(/(\d*)\D(\d*)$/);return [...B(s),m?m[1].length+'_'+m[2].length:'']}},
 Bsh:{...base,ctx:s=>{const m=s.match(/\d*\D\d*$/);return [...B(s),m?m[0].replace(/\d/g,0):'']}},
 D:{...base,ctx:s=>{const m=s.match(/(\d*)\D(\d*)\D(\d*)$/);return [...B(s),m?m[1].length+'_'+m[2].length+'_'+m[3].length:'']}},
 AD:{...base,ctx:s=>{const m=s.match(/(\d*)\D(\d*)$/),k=s.match(/(\d*)\D(\d*)\D(\d*)$/);return [...B(s),m?m[1].length+'_'+m[2].length:'',k?k[1].length+'_'+k[2].length+'_'+k[3].length:'']}},
 Aplus1:{...base,ctx:s=>{const m=s.match(/(\d*)\D(\d*)$/);return [...B(s),m?m[1].length+'_'+m[2].length+s.slice(-1):'']}},
 Bsh_noO5:{...base,ctx:s=>{const m=s.match(/\d*\D\d*$/);return [...B(s).slice(0,5),B(s)[6],m?m[0].replace(/\d/g,0):'']}},
};
const ks=(process.argv[3]||Object.keys(V).join()).split(',');
for(const k of ks)console.log(k,run(T,V[k]).bytes.toFixed(1));
