const fs=require("fs"),cp=require("child_process");const b=JSON.parse(fs.readFileSync(process.argv[2]));const F=process.argv[3];
const tmp="/private/tmp/claude-501/s/809978512244/scratchpad/t9_"+F+".json";
const ev=s=>{fs.writeFileSync(tmp,JSON.stringify(s).replace("{","{\"layout\": \"c,ps,q,dm,k_comma\","));return +cp.execSync(`FEAT=${F} DMODE=1 NOTUNE=1 wordle/exp/j/deep9b ${tmp} /dev/null 8 1 0.9 225 0 0`).toString().match(/data=([\d.]+)/)[1]};
const base=ev(b);const out=[];
for(let j=0;j<b.codes.length;j++){const s=JSON.parse(JSON.stringify(b));s.codes[j]+=6561;out.push([j,(ev(s)-base).toFixed(2)])}
out.sort((x,y)=>x[1]-y[1]);console.log("FEAT",F,"base",base,out.slice(0,8).map(x=>x.join(":")).join(" "));
