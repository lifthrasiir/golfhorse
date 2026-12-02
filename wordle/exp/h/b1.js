// node b1.js hits.json outdir N : exact builds (R=i=1, O 296e3/297e3, 9 thresholds) of the N cheapest window hits
// node b1.js hits.json outdir N : build top-N candidates with R=i=1 and O in {296e3,297e3}
const fs=require('fs'),{Worker}=require('worker_threads');const {mk}=require(__dirname+'/../../exp/g/mkg.js');
const H=JSON.parse(fs.readFileSync(process.argv[2])).slice(0,+process.argv[4]||40),out=process.argv[3];
const jobs=[];H.forEach((h,i)=>{const t=mk(h.st).replace('R=1;i=3;','R=i=1;');for(const O of['296e3','297e3'])jobs.push({i,cost:h.cost,src:O=='296e3'?t:t.replace('296e3',O)});});
const NW=+(process.env.NW||6);let q=0,done=0,best=null;
for(let k=0;k<NW;k++){const w=new Worker(__dirname+'/bw.js');const nx=()=>{if(q>=jobs.length){if(++done==NW){console.log('best',best&&best.total);process.exit(0);}return;}const j=jobs[q++];w.once('message',r=>{console.log(j.i,j.cost.toFixed(2),r?(r.err||r.total+' th '+r.th):'none');if(r&&r.prog){fs.writeFileSync(out+'/c'+j.i+'_'+r.total+'.js',r.prog);if(!best||r.total<best.total)best=r;}nx();});w.postMessage(j.src);};nx();}
