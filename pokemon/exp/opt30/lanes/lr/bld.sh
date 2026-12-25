# bld.sh NAME HEADCHAR TH MAXS al f upd t init ms
N=/home/user/n11/node_modules/node/bin/node; cd /home/user/w/lr
$N -e '
const {tpl}=require("./nt.js");const [,nm,h,TH,al,f,u,t,init,ms]=process.argv;let s=tpl({al,f,h:"0",u,t,init,ms:+ms,TH,cls:process.env.CLS,gd:process.env.GD});
let q=0;s=s.replace("($/*DATA*/","("+h+"/*DATA*/");const parts=s.split(/("_[^"]*")/).map((p,i)=>i%2?p:p.replace(/\$(?=[.+,)])/g,h));s=parts.join("");
if(h!="$"){const re=new RegExp("(?<![\\w$.])"+h+"(?![\\w$])","g");}
require("fs").writeFileSync("enc/"+nm+".tmpl.js",s);console.log(s)' "$1" "$2" "$3" "$5" "$6" "$7" "$8" "$9" "${10}"
cd enc; $N trace.js $1.tmpl.js $1.bin; for D in ${DS:-142}; do for tm in 2 1 0; do sed "s/-h\/142/-h\/$D/" $1.tmpl.js > $1.$D.js; timeout ${TO:-100} ./ans4 $1.bin $3 142 $D '*/,?,?' $tm "($2/*" $4 0 > $1.out 2>$1.err; tail -1 $1.err; grep -q '^no' $1.out && continue; $N build4.js $1.$D.js $1.out $1.$D.out.js; $N ../../v7.js $1.$D.out.js; break; done; done
