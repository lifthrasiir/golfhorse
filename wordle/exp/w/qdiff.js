const {trace}=require(__dirname+"/../../build/lib.js");const fs=require("fs");
const A1=trace(fs.readFileSync(process.argv[2],"utf8")),A2=trace(fs.readFileSync(process.argv[3],"utf8"));
let n=0;for(let j=0;j<A1.Q.length;j++)if(A1.Q[j]!=A2.Q[j]){if(n++<3)console.log(j,A1.Q[j],A2.Q[j]);}
console.log("ndiff",n,A1.ideal,A2.ideal);
