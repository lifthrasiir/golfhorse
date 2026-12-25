// node build.js tmpl digitsfile T MU H OFF X0 tm out [headlen]
const fs=require('fs');let [,,tp,df,T,MU,H,OFF,X0,tm,out,hl]=process.argv;MU=+MU;H=+H;OFF=+OFF;tm=+tm;hl=+hl||0;
let D=fs.readFileSync(df,'utf8').split('\n')[1].trim().split(' ').map(Number).slice(hl);
const cp=(d,L)=>{if(L==1){const v=d[0]-OFF;return v>=0&&v<128&&d[0]>0?[1,[v]]:0}if(L==2){if(!(d[1]>0))return 0;const v=d[1]*H+d[0]-OFF;return v<128?0:[v<2048?2:3,[v]]}
if(L==3){if(!(d[2]>0))return 0;const v=(d[2]*H+d[1])*H+d[0]-OFF;return v>65535||v>=0xd800&&v<0xe000?0:[3,[v]]}
if(!(d[2]>0&&d[5]>0))return 0;const a=(d[2]*H+d[1])*H+d[0]-OFF,b=(d[5]*H+d[4])*H+d[3]-OFF;return a>=0xd800&&a<0xdc00&&b>=0xdc00&&b<0xe000?[4,[a,b]]:0};
const n=D.length,f=Array(n+1).fill(1e9),pr=[];f[n]=0;for(let i=n-1;i>=0;i--)for(const L of[1,2,3,6]){if(i+L>n)continue;const r=cp(D.slice(i,i+L),L);if(r&&r[0]+f[i+L]<f[i])f[i]=r[0]+f[i+L],pr[i]=[L,r[1]]}
let s='',i=0;while(i<n){s+=String.fromCharCode(...pr[i][1]);i+=pr[i][0]}
if(/\*\/|^\/$/.test(s)||s.endsWith('*'))throw 'comment '+s.indexOf('*/');
let t=fs.readFileSync(tp,'utf8').trim();const p=t.replace('DATA',()=>s);const b=Buffer.from(p);if(b.toString()!==p)throw 'utf8';fs.writeFileSync(out,b);console.log('bytes',b.length,'payload',f[0]);
