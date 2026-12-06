// usage: node gswap.js in.js out.js ab [cd...] -- global identifier swaps (same tokenizer as opt.cpp)
const fs=require('fs');const [,,I,O,...pairs]=process.argv;let s=fs.readFileSync(I,'utf8');
const isw=c=>/\w/.test(c||'');
function idpos(s){const r=[];let bt=0,sq=0;for(let i=0;i<s.length;i++){const c=s[i];if(!sq&&c=='`'){bt^=1;continue}if(!bt&&c=="'"){sq^=1;continue}if(bt||sq)continue;
 if(/[a-zA-Z]/.test(c)){const pok=i==0||(!isw(s[i-1])&&(s[i-1]!='.'||s[i-2]=='.'));const nok=!isw(s[i+1]);if(pok&&nok)r.push(i)}}return r}
for(const [a,b] of pairs){const ip=idpos(s);const t=[...s];for(const p of ip){if(s[p]==a)t[p]=b;else if(s[p]==b)t[p]=a}s=t.join('')}
fs.writeFileSync(O,s);
